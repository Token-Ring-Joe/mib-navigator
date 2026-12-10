#include "appearancecolors.h"
#include "requestlogpanel.h"

#include "requestlog.h"

#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTableWidget>
#include <QVBoxLayout>

namespace { enum Column { Time, Operation, Target, Identity, Object, Result, Objects, Took, Detail, ColumnCount }; }

RequestLogPanel::RequestLogPanel(RequestLog *requestLog, QWidget *parent, View mode)
    : QWidget(parent), log(requestLog), view(mode)
{
    const bool problems = view == View::QueryProblems;
    setObjectName(problems ? QStringLiteral("WorkbenchQueryProblemsPage") : QStringLiteral("WorkbenchLogPage"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    auto *bar = new QHBoxLayout;
    hint = new QLabel(this);
    hint->setObjectName(problems ? QStringLiteral("QueryProblemsHint") : QStringLiteral("RequestLogHint"));
    hint->setWordWrap(true);
    if (problems) {
        filter = new QLineEdit(this);
        filter->setObjectName(QStringLiteral("QueryProblemsFilter"));
        filter->setPlaceholderText(tr("Filter query problems…"));
        filter->setAccessibleName(tr("Filter query problems"));
        filter->setToolTip(tr("Filter by operation, target, OID, outcome or detail."));
        filter->setClearButtonEnabled(true);
        bar->addWidget(filter, 1);
    }
    bar->addWidget(hint, 1);
    copyButton = new QPushButton(problems ? tr("Copy report") : tr("Copy all"), this);
    copyButton->setObjectName(problems ? QStringLiteral("QueryProblemsCopy") : QStringLiteral("LogCopy"));
    copyButton->setToolTip(tr("Copy as tab-separated text, for a ticket or a bug report"));
    bar->addWidget(copyButton);
    QPushButton *showInLog = nullptr;
    if (problems) {
        showInLog = new QPushButton(tr("Show in Log"), this);
        showInLog->setObjectName(QStringLiteral("QueryProblemsShowInLog"));
        showInLog->setEnabled(false);
        bar->addWidget(showInLog);
    } else {
        clearButton = new QPushButton(tr("Clear"), this);
        clearButton->setObjectName(QStringLiteral("RequestLogClear"));
        bar->addWidget(clearButton);
        connect(clearButton, &QPushButton::clicked, log, &RequestLog::clear);
    }
    layout->addLayout(bar);

    table = new QTableWidget(0, ColumnCount, this);
    table->setObjectName(problems ? QStringLiteral("QueryProblemsTable") : QStringLiteral("RequestLogTable"));
    table->setAccessibleName(problems ? tr("Query problems") : tr("Request log"));
    table->setItemDelegate(new AppearanceColors::ItemDelegate(table));
    table->setHorizontalHeaderLabels({tr("Time"), tr("Operation"), tr("Target"), tr("Identity"), tr("Object"),
                                      tr("Result"), tr("Objects"), tr("Took"), tr("Detail")});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(Detail, QHeaderView::Stretch);
    if (showInLog) {
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        connect(table, &QTableWidget::itemSelectionChanged, showInLog,
                [this, showInLog] { showInLog->setEnabled(selectedRequestId() != 0); });
        const auto openSelection = [this] {
            const quint64 id = selectedRequestId();
            if (id && log->entry(id)) emit showRequestInLog(id);
        };
        connect(showInLog, &QPushButton::clicked, this, openSelection);
        connect(table, &QTableWidget::cellDoubleClicked, this, openSelection);
        for (const int column : {Identity, Objects, Took}) table->setColumnHidden(column, true);
        for (const int column : {Operation, Target, Object}) {
            table->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Interactive);
            table->setColumnWidth(column, (column == Object ? 24 : 16) * fontMetrics().horizontalAdvance(QLatin1Char('0')));
        }
    }
    layout->addWidget(table, 1);
    setProperty("workbenchFocusTarget", filter ? filter->objectName() : table->objectName());
    if (filter) {
        connect(filter, &QLineEdit::textChanged, this, [this] {
            table->setRowCount(0);
            for (const auto &entry : log->entries())
                if (includes(entry)) append(entry);
            updateControls();
        });
    }

    for (const auto &entry : log->entries())
        if (includes(entry)) append(entry);
    updateControls();
    connect(log, &RequestLog::entryAdded, this, [this](quint64 id) {
        const auto *scroll = table->verticalScrollBar();
        const bool follow = view == View::Log && !table->selectionModel()->hasSelection() &&
            scroll->value() == scroll->maximum();
        pruneEvictedRows();
        if (view == View::Log) {
            if (const auto *entry = log->entry(id)) append(*entry);
            if (follow) table->scrollToBottom();
        }
        updateControls();
    });
    connect(log, &RequestLog::entryChanged, this, [this](quint64 id) {
        const auto *entry = log->entry(id);
        if (!entry || !includes(*entry)) return;
        const int row = rowOf(id);
        if (row >= 0) fill(row, *entry);
        else append(*entry);
        updateControls();
    });
    connect(log, &RequestLog::cleared, this, [this]() {
        table->setRowCount(0);
        updateControls();
    });
    connect(copyButton, &QPushButton::clicked, this, [this]() {
        if (view == View::Log) {
            QApplication::clipboard()->setText(RequestLogAsText(log->entries()));
            return;
        }
        QList<RequestLogEntry> entries;
        for (const auto &entry : log->entries())
            if (includes(entry)) entries.append(entry);
        QApplication::clipboard()->setText(RequestLogAsText(entries));
    });
}

bool RequestLogPanel::includes(const RequestLogEntry &entry) const
{
    if (view == View::Log) return true;
    if (!IsForegroundRequestProblem(entry)) return false;
    const QString term = filter->text().trimmed();
    return term.isEmpty() || entry.operation.contains(term, Qt::CaseInsensitive) ||
        entry.target.contains(term, Qt::CaseInsensitive) || entry.oid.contains(term, Qt::CaseInsensitive) ||
        RequestOutcomeText(entry.outcome).contains(term, Qt::CaseInsensitive) ||
        entry.detail.contains(term, Qt::CaseInsensitive);
}

void RequestLogPanel::append(const RequestLogEntry &entry)
{
    int row = table->rowCount();
    // Retain request order even if an earlier request reports its failure late.
    while (row > 0 && table->item(row - 1, Time)->data(Qt::UserRole).toULongLong() > entry.id) --row;
    table->insertRow(row);
    for (int column = 0; column < ColumnCount; ++column)
        table->setItem(row, column, new QTableWidgetItem);
    table->item(row, Time)->setData(Qt::UserRole, QVariant::fromValue(entry.id));
    fill(row, entry);
}

void RequestLogPanel::pruneEvictedRows()
{
    if (log->entries().isEmpty()) { table->setRowCount(0); return; }
    const quint64 oldest = log->entries().first().id;
    while (table->rowCount() && table->item(0, Time)->data(Qt::UserRole).toULongLong() < oldest)
        table->removeRow(0);
}

void RequestLogPanel::updateControls()
{
    const bool hasRows = table->rowCount() > 0;
    copyButton->setEnabled(hasRows);
    if (clearButton) clearButton->setEnabled(hasRows);
    const QString text = view == View::QueryProblems
        ? hasRows ? tr("%n matching query problem(s)", nullptr, table->rowCount())
                  : filter->text().trimmed().isEmpty() ? tr("No foreground query problems this session.")
                                                     : tr("No query problems match the filter.")
        : hasRows ? tr("Requests this session and how they ended. Passwords and communities are never logged.")
                  : tr("The request log is empty. Start a query from the MIB tree. Passwords and communities are never logged.");
    if (hint->text() != text) hint->setText(text);
}

quint64 RequestLogPanel::selectedRequestId() const
{
    const auto *item = table->item(table->currentRow(), Time);
    return item && item->isSelected() ? item->data(Qt::UserRole).toULongLong() : 0;
}

void RequestLogPanel::focusRequest(quint64 id)
{
    const int row = rowOf(id);
    if (row < 0) return;
    table->setCurrentCell(row, Time, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    table->scrollToItem(table->item(row, Time), QAbstractItemView::PositionAtCenter);
    table->setFocus();
}

int RequestLogPanel::rowOf(quint64 id) const
{
    for (int row = table->rowCount() - 1; row >= 0; --row)
        if (table->item(row, Time)->data(Qt::UserRole).toULongLong() == id) return row;
    return -1;
}

void RequestLogPanel::fill(int row, const RequestLogEntry &entry)
{
    const bool running = entry.outcome == RequestOutcome::Running;
    const QStringList cells{entry.started.toString(QStringLiteral("HH:mm:ss.zzz")), entry.operation, entry.target, entry.identity,
                            entry.oid, RequestOutcomeText(entry.outcome), running ? QString() : QString::number(entry.objects),
                            running ? QString() : tr("%1 ms").arg(entry.durationMs), entry.detail};
    auto tone = AppearanceColors::None;
    if (entry.outcome == RequestOutcome::Failed || entry.outcome == RequestOutcome::TimedOut ||
        entry.outcome == RequestOutcome::Refused) tone = AppearanceColors::Error;
    else if (entry.outcome == RequestOutcome::Stopped) tone = AppearanceColors::Warning;
    for (int column = 0; column < ColumnCount; ++column) {
        QTableWidgetItem *item = table->item(row, column);
        item->setText(cells.at(column));
        item->setData(AppearanceColors::ToneRole, tone);
        if (column == Object || column == Time) item->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        if (column == Target || column == Object || column == Detail) item->setToolTip(QStringLiteral("<p>%1</p>")
            .arg(cells.at(column).toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
    }
}
