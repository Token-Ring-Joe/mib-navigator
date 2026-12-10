#include "operationspanel.h"

#include "appearancecolors.h"
#include "requestlog.h"

#include <QAction>
#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

namespace {
bool isBackgroundProblem(const MibTaskCompletion &completion)
{
    return completion.outcome == MibTaskOutcome::Issues || completion.outcome == MibTaskOutcome::Failed;
}
}

OperationsPanel::OperationsPanel(RequestLog *log, QAction *stop, QWidget *parent)
    : QWidget(parent), log(log)
{
    setObjectName(QStringLiteral("WorkbenchOperationsPage"));
    setProperty("workbenchFocusTarget", QStringLiteral("OperationsRecentRequests"));
    auto *layout = new QVBoxLayout(this);
    auto *toolbar = new QHBoxLayout;
    active = new QLabel(this);
    active->setObjectName(QStringLiteral("OperationsActive"));
    active->setTextFormat(Qt::PlainText);
    active->setWordWrap(true);
    active->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    toolbar->addWidget(active, 1);
    auto *stopButton = new QToolButton(this);
    stopButton->setObjectName(QStringLiteral("OperationsStop"));
    stopButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    stopButton->setDefaultAction(stop);
    toolbar->addWidget(stopButton);
    layout->addLayout(toolbar);

    background = new QLabel(this);
    background->setObjectName(QStringLiteral("OperationsBackground"));
    background->setTextFormat(Qt::PlainText);
    background->setWordWrap(true);
    background->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    layout->addWidget(background);

    auto *historyControls = new QHBoxLayout;
    auto *historyLabel = new QLabel(tr("History"), this);
    historyKind = new QComboBox(this);
    historyKind->setObjectName(QStringLiteral("OperationsHistoryKind"));
    historyKind->setAccessibleName(tr("Operations history"));
    historyKind->addItems({tr("Queries"), tr("Background MIB work"), tr("Background MIB problems")});
    historyLabel->setBuddy(historyKind);
    historyControls->addWidget(historyLabel);
    historyControls->addWidget(historyKind);
    recentHeading = new QLabel(this);
    recentHeading->setWordWrap(true);
    recentHeading->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    historyControls->addWidget(recentHeading, 1);
    retryButton = new QPushButton(tr("Retry"), this);
    retryButton->setObjectName(QStringLiteral("OperationsRetry"));
    historyControls->addWidget(retryButton);
    layout->addLayout(historyControls);
    recent = new QTableWidget(0, 5, this);
    recent->setObjectName(QStringLiteral("OperationsRecentRequests"));
    recent->setItemDelegate(new AppearanceColors::ItemDelegate(recent));
    recent->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recent->setSelectionBehavior(QAbstractItemView::SelectRows);
    recent->setSelectionMode(QAbstractItemView::SingleSelection);
    recent->setAlternatingRowColors(true);
    recent->setWordWrap(false);
    recent->verticalHeader()->hide();
    recent->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    recent->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    layout->addWidget(recent, 1);
    connect(recent, &QTableWidget::itemSelectionChanged, this, &OperationsPanel::updateRetry);
    connect(retryButton, &QPushButton::clicked, this, [this] {
        const auto retry = selectedRetry();
        if (retry.action != MibRetryAction::None && retryTask && retryBlockReason &&
            retryBlockReason(retry).isEmpty())
            retryTask(retry);
        updateRetry();
    });
    connect(historyKind, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index == Queries) refreshRecentRequests();
        else refreshBackgroundHistory();
    });

    connect(log, &RequestLog::entryChanged, this, [this](quint64 id) {
        if (const auto *entry = this->log->entry(id); entry && entry->origin == RequestOrigin::Foreground)
            refreshRecentRequests();
    });
    connect(log, &RequestLog::entryAdded, this, [this](quint64) {
        if (historyKind->currentIndex() != Queries || recent->rowCount() == 0) return;
        // A background poll can evict a retained foreground record from the bounded log.
        const auto oldest = recent->item(recent->rowCount() - 1, 0)->data(Qt::UserRole).toULongLong();
        if (!this->log->entry(oldest)) refreshRecentRequests();
    });
    connect(log, &RequestLog::cleared, this, &OperationsPanel::refreshRecentRequests);
    setActiveOperation({});
    setBackgroundTasks({});
    refreshRecentRequests();
}

void OperationsPanel::setBackgroundTasks(const QStringList &tasks)
{
    updateRetry();
    const QString description = tasks.isEmpty() ? tr("No background MIB work running.")
        : tr("Background MIB work: %1").arg(tasks.join(QStringLiteral(" · ")));
    if (background->text() == description) return;
    background->setText(description);
    background->setToolTip(description);
}

void OperationsPanel::setActiveOperation(const QString &description)
{
    active->setText(description.isEmpty() ? tr("No foreground query running.") : description);
    active->setToolTip(active->text());
}

void OperationsPanel::refreshRecentRequests()
{
    if (historyKind->currentIndex() != Queries) return;
    constexpr int limit = 12;
    recent->setRowCount(0);
    recent->setAccessibleName(tr("Recent query requests"));
    recent->setHorizontalHeaderLabels({tr("Time"), tr("Request"), tr("Target"), tr("Outcome"), tr("Detail")});
    recent->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    const auto &entries = log->entries();
    for (auto it = entries.crbegin(); it != entries.crend() && recent->rowCount() < limit; ++it) {
        const auto &entry = *it;
        if (entry.origin != RequestOrigin::Foreground || entry.outcome == RequestOutcome::Running) continue;
        const auto tone = entry.outcome == RequestOutcome::Succeeded ? AppearanceColors::Success
            : entry.outcome == RequestOutcome::Stopped ? AppearanceColors::Warning : AppearanceColors::Error;
        appendHistoryRow({entry.started.toString(QStringLiteral("HH:mm:ss")), entry.operation, entry.target,
                          RequestOutcomeText(entry.outcome), entry.detail}, tone, entry.id);
    }
    recentHeading->setText(recent->rowCount() ? QString() : tr("No finished query requests in Log."));
    updateRetry();
}

void OperationsPanel::addBackgroundCompletion(const MibTaskCompletion &completion)
{
    constexpr int limit = 24;
    backgroundHistory.prepend({QDateTime::currentDateTime(), completion, nextBackgroundId++});
    if (backgroundHistory.size() > limit) backgroundHistory.removeLast();
    if (historyKind->currentIndex() != Queries) refreshBackgroundHistory(true);
    emit backgroundHistoryChanged();
}

int OperationsPanel::backgroundProblemCount() const
{
    return static_cast<int>(std::count_if(backgroundHistory.cbegin(), backgroundHistory.cend(),
        [](const BackgroundEntry &entry) { return isBackgroundProblem(entry.completion); }));
}

void OperationsPanel::showBackgroundProblems()
{
    historyKind->setCurrentIndex(BackgroundProblems);
}

void OperationsPanel::refreshBackgroundHistory(bool preserveSelection)
{
    // A completion can insert or evict rows. Restore selection by identity.
    const auto *selected = recent->item(recent->currentRow(), 0);
    const quint64 selectedId = preserveSelection && selected && selected->isSelected()
        ? selected->data(Qt::UserRole).toULongLong() : 0;
    const QSignalBlocker blocker(recent);
    recent->setRowCount(0);
    const bool problemsOnly = historyKind->currentIndex() == BackgroundProblems;
    recent->setAccessibleName(problemsOnly ? tr("Background MIB problems") : tr("Recent background MIB tasks"));
    recent->setHorizontalHeaderLabels({tr("Finished"), tr("Task"), tr("Subject"), tr("Outcome"), tr("Detail")});
    if (recent->horizontalHeader()->sectionResizeMode(2) != QHeaderView::Interactive) {
        recent->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
        recent->setColumnWidth(2, 180);
    }
    for (const auto &entry : backgroundHistory) {
        if (problemsOnly && !isBackgroundProblem(entry.completion)) continue;
        QString outcome;
        auto tone = AppearanceColors::None;
        switch (entry.completion.outcome) {
        case MibTaskOutcome::Completed: outcome = tr("Completed"); tone = AppearanceColors::Success; break;
        case MibTaskOutcome::Issues: outcome = tr("With issues"); tone = AppearanceColors::Warning; break;
        case MibTaskOutcome::Failed: outcome = tr("Failed"); tone = AppearanceColors::Error; break;
        case MibTaskOutcome::Cancelled: outcome = tr("Cancelled"); break;
        case MibTaskOutcome::Superseded: outcome = tr("Superseded"); break;
        }
        appendHistoryRow({entry.finished.toString(QStringLiteral("HH:mm:ss")), entry.completion.task,
                          entry.completion.subject, outcome, entry.completion.detail}, tone, entry.id);
        if (entry.id == selectedId) recent->selectRow(recent->rowCount() - 1);
    }
    recentHeading->setText(recent->rowCount() ? QString()
        : problemsOnly ? tr("No background MIB problems in recent history.")
                       : tr("No background MIB tasks have finished this session."));
    updateRetry();
}

void OperationsPanel::setRetryHandlers(std::function<QString(const MibTaskRetry &)> blockReason,
                                       std::function<void(const MibTaskRetry &)> launch)
{
    retryBlockReason = std::move(blockReason);
    retryTask = std::move(launch);
    updateRetry();
}

MibTaskRetry OperationsPanel::selectedRetry() const
{
    if (historyKind->currentIndex() == Queries) return {};
    const auto *item = recent->item(recent->currentRow(), 0);
    if (!item || !item->isSelected()) return {};
    const quint64 id = item->data(Qt::UserRole).toULongLong();
    for (const auto &entry : backgroundHistory)
        if (entry.id == id && entry.completion.outcome == MibTaskOutcome::Failed)
            return entry.completion.retry;
    return {};
}

void OperationsPanel::updateRetry()
{
    retryButton->setVisible(historyKind->currentIndex() != Queries);
    const auto retry = selectedRetry();
    const QString reason = retry.action == MibRetryAction::None || !retryTask || !retryBlockReason
        ? tr("Select a failed dependency check or IANA catalog refresh.") : retryBlockReason(retry);
    retryButton->setEnabled(reason.isEmpty());
    retryButton->setToolTip(reason.isEmpty()
        ? (retry.action == MibRetryAction::RefreshIanaCatalog ? tr("Fetch the IANA catalog again.")
                                                           : tr("Check dependencies in the same Library again."))
        : reason);
}

void OperationsPanel::appendHistoryRow(const QStringList &cells, int tone, quint64 recordId)
{
    const int row = recent->rowCount();
    recent->insertRow(row);
    for (int column = 0; column < cells.size(); ++column) {
        auto *item = new QTableWidgetItem(cells[column].simplified());
        item->setToolTip(QStringLiteral("<p>%1</p>").arg(cells[column].toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
        if (column == 0 && recordId) item->setData(Qt::UserRole, recordId);
        if (column == 3) item->setData(AppearanceColors::ToneRole, tone);
        recent->setItem(row, column, item);
    }
}
