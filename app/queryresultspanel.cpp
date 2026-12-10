#include "appearancecolors.h"
#include "queryresultspanel.h"
#include "csvformat.h"
#include "queryresultsmodel.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QTabBar>
#include <QFontDatabase>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QTextCursor>
#include <QStackedWidget>
#include <QPushButton>
#include <QUrl>

QueryResultsPanel::QueryResultsPanel(QWidget *parent) : QWidget(parent)
{
    setObjectName("WorkbenchResultsPage");
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(10, 10, 10, 10);
    auto *tools = new QHBoxLayout; controls = tools;
    summary = new QLabel(tr("Right-click a MIB object to start a query."), this); summary->setObjectName("ResultsSummary");
    summary->setTextFormat(Qt::PlainText); summary->setWordWrap(true);
    summary->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); layout->addWidget(summary);
    groupContext = new QLabel(this); groupContext->setObjectName("MacroRunContext");
    groupContext->setTextFormat(Qt::PlainText); groupContext->setWordWrap(true);
    groupContext->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); groupContext->hide(); layout->addWidget(groupContext);
    groupSelector = new QComboBox(this); groupSelector->setObjectName("ResultsGroup");
    groupSelector->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    groupSelector->setMinimumContentsLength(16);
    groupSelector->setAccessibleName(tr("Result group")); groupSelector->hide(); layout->addWidget(groupSelector);
    // A macro with several groups (objects and values, then one grid per table) shows one group at a
    // time. A row of tabs makes every group visible and one click away; the combo box stays as the list
    // the tabs mirror.
    groupTabs = new QTabBar(this); groupTabs->setObjectName("ResultsGroupTabs");
    groupTabs->setExpanding(false); groupTabs->setUsesScrollButtons(true); groupTabs->setElideMode(Qt::ElideRight);
    groupTabs->setDrawBase(true); groupTabs->setAccessibleName(tr("Result group")); groupTabs->hide(); layout->addWidget(groupTabs);
    connect(groupTabs, &QTabBar::currentChanged, this, [this](int index) {
        if (index >= 0 && index != groupSelector->currentIndex()) groupSelector->setCurrentIndex(index);
    });
    connect(groupSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
        const QSignalBlocker blocker(groupTabs);
        if (index >= 0 && index < groupTabs->count()) groupTabs->setCurrentIndex(index);
    });
    groupStatus = new QLabel(this); groupStatus->setObjectName("ResultsGroupStatus");
    groupStatus->setTextFormat(Qt::PlainText); groupStatus->setWordWrap(true);
    groupStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); groupStatus->hide(); layout->addWidget(groupStatus);
    connect(groupSelector, &QComboBox::currentIndexChanged, this, [this] { showGroup(); });
    filter = new QLineEdit(this); filter->setObjectName("ResultsFilter");
    filter->setPlaceholderText(tr("Filter results…")); filter->setClearButtonEnabled(true); filter->setMinimumWidth(120);
    filter->setAccessibleName(tr("Filter results")); tools->addWidget(filter, 1);
    tableLayout = new QComboBox(this); tableLayout->setObjectName("ResultsTableLayout");
    tableLayout->setAccessibleName(tr("Results presentation"));
    tableLayout->setToolTip(tr("Show Grid, Bindings or Text from the captured results. Switching views sends no requests."));
    tools->addWidget(tableLayout);
    display = new QComboBox(this); display->setObjectName("ResultsDisplayMode");
    display->addItems({tr("Interpreted"), tr("Raw")}); display->setAccessibleName(tr("Value display"));
    tools->addWidget(display); layout->addLayout(tools);
    auto *copyText = new QPushButton(tr("Copy Text"), this); copyText->setObjectName("ResultsCopyText");
    copyText->setToolTip(tr("Copy filtered results to the clipboard as detailed plain text. For spreadsheet rows and columns, right-click the table and copy as CSV."));
    tools->addWidget(copyText); connect(copyText, &QPushButton::clicked, this, [this] {
        filterRows(); // Apply any filter edit still waiting for the debounce timer.
        QApplication::clipboard()->setText(textContent());
    });
    auto *status = new AppearanceColors::SemanticLabel({}, AppearanceColors::SemanticLabel::RequestStatus, this); status->setObjectName("StructuredQueryStatus");
    status->setTextFormat(Qt::PlainText); status->setWordWrap(true);
    status->hide(); layout->addWidget(status);
    results = new QTableView(this); results->setObjectName("StructuredQueryResults");
    results->setItemDelegate(new AppearanceColors::ItemDelegate(results));
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results->setSelectionBehavior(QAbstractItemView::SelectItems);
    results->setSelectionMode(QAbstractItemView::SingleSelection);
    results->setAlternatingRowColors(true); results->setWordWrap(false);
    results->verticalHeader()->hide(); results->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    results->setContextMenuPolicy(Qt::CustomContextMenu);
    results->horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);
    results->horizontalHeader()->setToolTip(tr("Right-click for column options."));
    results->horizontalHeader()->setResizeContentsPrecision(128);
    responseModel = new QueryResultsModel(this); responseProxy = new QueryResultsProxy(this);
    responseProxy->setSourceModel(responseModel); responseProxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    responseProxy->setDynamicSortFilter(true); results->setModel(responseProxy);
    results->setSortingEnabled(true);
    views = new QStackedWidget(this); views->addWidget(results);
    text = new QTextBrowser(views); text->setObjectName("ResultsText");
    text->setProperty("appearance.html-adapted", true); // Native palette colours; no legacy HTML ink to remap on insertion.
    text->setOpenLinks(false); text->setOpenExternalLinks(false); text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    views->addWidget(text); layout->addWidget(views, 1);
    textTimer = new QTimer(this); textTimer->setSingleShot(true);
    connect(textTimer, &QTimer::timeout, this, &QueryResultsPanel::renderTextBatch);
    connect(text, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
        if (url.scheme() != QStringLiteral("binding")) return;
        const QString identity = QUrl::fromPercentEncoding(url.toString().mid(QStringLiteral("binding:").size()).toLatin1());
        const auto index = responseProxy->mapFromSource(responseModel->indexForIdentity(identity));
        if (!index.isValid()) return;
        results->setCurrentIndex(index); inspectCell(true);
    });
    text->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(text, &QWidget::customContextMenuRequested, this, [this](const QPoint &point) {
        const int generation = layoutGeneration;
        const QUrl url(text->anchorAt(point));
        const QString identity = QUrl::fromPercentEncoding(url.toString().mid(8).toLatin1());
        const QString oid = url.scheme() == QStringLiteral("binding")
            ? responseProxy->mapFromSource(responseModel->indexForIdentity(identity)).data(OidRole).toString() : QString();
        auto *menu = text->createStandardContextMenu();
        menu->addSeparator(); auto *watch = menu->addAction(tr("Watch this value")); watch->setEnabled(!oid.isEmpty());
        auto *copy = menu->addAction(tr("Copy results as text"));
        auto *chosen = menu->exec(text->viewport()->mapToGlobal(point));
        if (generation == layoutGeneration) {
            if (chosen == watch && !oid.isEmpty()) emit watchRequested(oid);
            else if (chosen == copy) {
                filterRows();
                QApplication::clipboard()->setText(textContent());
            }
        }
        delete menu;
    });
    connect(results->selectionModel(), &QItemSelectionModel::currentChanged, this, [this] { inspectCell(results->hasFocus()); });
    connect(results, &QTableView::clicked, this, [this] { inspectCell(true); });
    results->installEventFilter(this);
    connect(results, &QWidget::customContextMenuRequested, this, &QueryResultsPanel::showValueMenu);
    connect(results->horizontalHeader(), &QWidget::customContextMenuRequested, this, &QueryResultsPanel::showColumnMenu);
    connect(tableLayout, &QComboBox::currentIndexChanged, this, &QueryResultsPanel::changeTableLayout);
    setProperty("workbenchFocusTarget", QStringLiteral("StructuredQueryResults"));
    auto *debounce = new QTimer(this); debounce->setSingleShot(true); debounce->setInterval(100);
    connect(filter, &QLineEdit::textChanged, debounce, [debounce]() { debounce->start(); });
    connect(debounce, &QTimer::timeout, this, &QueryResultsPanel::filterRows);
    connect(display, &QComboBox::currentIndexChanged, this, &QueryResultsPanel::updateDisplay);
    auto *progressTimer = new QTimer(this); progressTimer->setInterval(200);
    connect(progressTimer, &QTimer::timeout, this, [this]() {
        if (elapsed.isValid() && finishedMs < 0) updateSummary();
    });
    progressTimer->start(); configureView();
}
void QueryResultsPanel::addControl(QWidget *widget) { controls->addWidget(widget); }

bool QueryResultsPanel::isTableResult() const { return responseModel->isTableResponse(); }

QString QueryResultsPanel::headerKey() const
{
    return shownGroupId + (responseModel->isGrid() ? ":grid" : isTableResult() ? ":bindings" : ":flat");
}

void QueryResultsPanel::configureView()
{
    auto *header = results->horizontalHeader();
    const bool grid = responseModel->isGrid();
    results->setShowGrid(grid);
    const bool textual = groupText.value(shownGroupId);
    { const QSignalBlocker blocked(tableLayout);
        tableLayout->clear();
        if (isTableResult()) tableLayout->addItem(tr("Grid"), 0);
        tableLayout->addItem(tr("Bindings"), 1); tableLayout->addItem(tr("Text"), 2);
        tableLayout->setCurrentIndex(tableLayout->findData(textual ? 2 : grid ? 0 : 1));
    }
    views->setCurrentWidget(textual ? static_cast<QWidget *>(text) : results);
    setProperty("workbenchFocusTarget", textual ? QStringLiteral("ResultsText") : QStringLiteral("StructuredQueryResults"));
    const auto &visibility = grid ? tableVisibility : flatVisibility;
    for (int column = 0; column < responseModel->columnCount(); ++column) {
        const QString name = responseModel->headerData(column, Qt::Horizontal, Qt::DisplayRole).toString();
        const bool defaultVisible = grid ? column != responseModel->columnCount()-1
            : column == 0 || column == 4 || column == 8 || column == 9;
        results->setColumnHidden(column, !visibility.value(name, defaultVisible));
        header->setSectionResizeMode(column, QHeaderView::Interactive);
        results->setColumnWidth(column, grid ? (column == 0 ? 280 : 190) : column == 0 ? 220 : column == 9 ? 150 : 190);
    }
    for (int visual = 0; visual < header->count(); ++visual)
        if (header->visualIndex(visual) != visual) header->moveSection(header->visualIndex(visual), visual);
    if (!grid && header->count() > 9) header->moveSection(header->visualIndex(9), 0);
    header->setStretchLastSection(false);
    results->sortByColumn(-1, Qt::AscendingOrder);
    const QByteArray saved = tableHeaders.value(headerKey());
    if (saved.isEmpty() || !header->restoreState(saved)) {
        if (grid) fitGridColumns();
    }
    rebuildText();
}

void QueryResultsPanel::fitGridColumns()
{
    auto *header = results->horizontalHeader();
    // Keep outlier values from taking over the grid. Headers can still fit
    // their full names, and the user can drag any column beyond this limit.
    const int valueLimit = 40 * results->fontMetrics().horizontalAdvance(QLatin1Char('0'));
    for (int column = 0; column < header->count(); ++column) {
        if (header->isSectionHidden(column)) continue;
        results->resizeColumnToContents(column);
        const int width = qMax(header->sectionSizeHint(column), qMin(valueLimit, header->sectionSize(column)));
        header->resizeSection(column, width);
    }
}

void QueryResultsPanel::beginQuery(const QString &object, const QString &oid)
{
    changingTable = true; ++layoutGeneration;
    responseModel->setValues({}); responseProxy->setFilterFixedString({});
    changingTable = false; emit inspectionChanged({}, {}, false);
    shownGroupId.clear(); groupGrid.clear(); groupText.clear(); tableHeaders.clear();
    outcome.clear(); requestTotal = objectTotal = -1; textTimer->stop(); text->clear(); textRows = 0;
    groups.clear(); groupSelector->hide(); groupContext->hide(); groupStatus->hide();
    { const QSignalBlocker blocker(groupTabs); while (groupTabs->count()) groupTabs->removeTab(0); }
    groupTabs->hide();
    queryObject = object; queryOid = oid; finishedMs = -1; elapsed.start();
    configureView(); filter->clear(); warnings = 0; emit warningsChanged(0);
    if (auto *status = findChild<QLabel *>("StructuredQueryStatus")) { status->clear(); status->hide(); }
    updateSummary();
    if (!object.isEmpty()) emit queryStarted();
}

void QueryResultsPanel::appendValue(const QueryResultValue &value) { appendValues({value}); }

void QueryResultsPanel::appendValues(const QList<QueryResultValue> &values)
{
    if (isTableResult() || values.isEmpty()) return;
    const bool first = responseModel->rowCount() == 0;
    const int previousWarnings = warnings;
    responseModel->appendValues(values);
    warnings = responseModel->warningCount();
    if (warnings != previousWarnings) emit warningsChanged(warnings);
    // The model inserts just this batch. Summaries are coalesced by the existing timer.
    if (first) updateSummary();
    if (isText()) {
        if (responseProxy->sortColumn() >= 0) rebuildText();
        else if (!textTimer->isActive()) textTimer->start();
    }
}

void QueryResultsPanel::showTable(const QStringList &columns, const QList<QueryResultTableRow> &rows)
{
    QueryResultGroup table; table.isTable = true; table.columns = columns; table.rows = rows;
    showResponse(std::move(table));
}

void QueryResultsPanel::showResponse(QueryResultGroup group)
{
    const bool same = shownGroupId == group.id && isTableResult() == group.isTable;
    const QString identity = same ? results->currentIndex().data(IdentityRole).toString() : QString();
    const int column = results->currentIndex().column();
    const int scroll = results->verticalScrollBar()->value();
    tableHeaders[headerKey()] = results->horizontalHeader()->saveState();
    changingTable = true; ++layoutGeneration; shownGroupId = group.id;
    if (group.isTable) {
        responseModel->setResponse(std::make_shared<const QueryTableResponse>(QueryTableResponse{group.columns, group.rows}));
        responseModel->setGrid(!groupText.value(shownGroupId) && groupGrid.value(shownGroupId, true));
    } else responseModel->setValues(group.values);
    responseModel->setRaw(display->currentIndex() == 1);
    configureView(); filterRows(); changingTable = false;
    restoreSelection(identity);
    if (same && !responseModel->isGrid() && results->currentIndex().isValid() && column >= 0 && column < responseModel->columnCount()) {
        const QSignalBlocker blocked(results->selectionModel());
        results->setCurrentIndex(responseProxy->index(results->currentIndex().row(), column));
    }
    if (same) results->verticalScrollBar()->setValue(scroll);
    warnings = responseModel->warningCount();
    emit warningsChanged(warnings);
}

void QueryResultsPanel::changeTableLayout()
{
    const QString identity = results->currentIndex().data(IdentityRole).toString();
    tableHeaders[headerKey()] = results->horizontalHeader()->saveState();
    changingTable = true; ++layoutGeneration;
    const int mode = tableLayout->currentData().toInt();
    groupText[shownGroupId] = mode == 2;
    if (mode != 2) groupGrid[shownGroupId] = mode == 0;
    responseModel->setGrid(mode == 0);
    configureView(); filterRows(); changingTable = false;
    restoreSelection(identity);
}

void QueryResultsPanel::restoreSelection(const QString &identity)
{
    const auto index = responseProxy->mapFromSource(responseModel->indexForIdentity(identity));
    {
        const QSignalBlocker blocked(results->selectionModel());
        if (index.isValid()) results->setCurrentIndex(index);
        else { results->clearSelection(); results->setCurrentIndex({}); }
    }
    inspectCell();
}

void QueryResultsPanel::inspectCell(bool activate)
{
    if (changingTable) return;
    const auto index = responseProxy->mapToSource(results->currentIndex());
    if (const auto *value = responseModel->valueAt(index)) {
        const QString oid = value->oid, html = QueryValueInspectorHtml(*value);
        emit inspectionChanged(oid, html, activate);
    } else emit inspectionChanged({}, index.isValid()
        ? tr("<p>Select a received value to inspect it. Index and unavailable cells are not received bindings.</p>")
        : tr("<p>Select a result value to see its details.</p>"), activate);
}

bool QueryResultsPanel::eventFilter(QObject *watched, QEvent *event)
{
    // Tabbing through an empty Results view does not select a response to inspect.
    if (watched == results && event->type() == QEvent::FocusIn && results->currentIndex().isValid()) inspectCell(true);
    return QWidget::eventFilter(watched, event);
}

void QueryResultsPanel::finishQuery()
{
    finishedMs = elapsed.isValid() ? elapsed.elapsed() : 0;
    filterRows();
}

void QueryResultsPanel::beginGroups(const QString &name, const QString &captured)
{
    beginQuery(name, {});
    { const QSignalBlocker blocker(groupSelector); groupSelector->clear(); }
    { const QSignalBlocker blocker(groupTabs); while (groupTabs->count()) groupTabs->removeTab(0); }
    groupContext->setText(captured); groupContext->setToolTip(captured); groupContext->show();
}
void QueryResultsPanel::updateGroups(const QList<QueryResultGroup> &incoming, const QString &status, bool failed)
{
    const QString selected = groupSelector->currentData().toString();
    groups = incoming;
    bool same = groupSelector->count() == groups.size();
    for (int i = 0; same && i < groups.size(); ++i)
        same = groupSelector->itemData(i).toString() == groups[i].id && groupSelector->itemText(i) == groups[i].name;
    if (!same) {
        const QSignalBlocker blocker(groupSelector);
        groupSelector->clear();
        for (const auto &group : groups) {
            groupSelector->addItem(group.name, group.id);
            groupSelector->setItemData(groupSelector->count() - 1, group.name, Qt::ToolTipRole);
        }
        const int index = groupSelector->findData(selected);
        groupSelector->setCurrentIndex(index >= 0 ? index : 0);
        const QSignalBlocker tabsBlocked(groupTabs);
        while (groupTabs->count()) groupTabs->removeTab(0);
        for (const auto &group : groups) {
            groupTabs->addTab(group.name);
            groupTabs->setTabToolTip(groupTabs->count() - 1, group.name);
        }
        groupTabs->setCurrentIndex(groupSelector->currentIndex());
    }
    groupSelector->setVisible(false);
    groupTabs->setVisible(groups.size() > 1);
    setOutcome(status, failed);
    showGroup();
}
void QueryResultsPanel::showGroup()
{
    const int group = groupSelector->currentIndex();
    if (group < 0 || group >= groups.size()) return;
    {
        const QSignalBlocker blocked(this);
        showResponse(groups[group]);
    }
    groupStatus->setText(groups[group].status); groupStatus->setVisible(!groups[group].status.isEmpty());
    warnings = 0;
    for (const auto &item : groups) {
        for (const auto &value : item.values) warnings += !value.warnings.isEmpty();
        for (const auto &row : item.rows) for (const auto &cell : row.cells) warnings += !cell.warnings.isEmpty();
    }
    inspectCell(); updateSummary(); emit warningsChanged(warnings);
}

void QueryResultsPanel::updateDisplay()
{
    responseModel->setRaw(display->currentIndex() == 1); filterRows();
}

void QueryResultsPanel::filterRows()
{
    const QString selected = results->currentIndex().data(IdentityRole).toString();
    {
        const QSignalBlocker blocked(results->selectionModel());
        responseProxy->setFilterFixedString(filter->text().trimmed());
    }
    updateSummary();
    if (!changingTable) restoreSelection(selected);
    rebuildText();
}

bool QueryResultsPanel::isText() const { return views->currentWidget() == text; }
void QueryResultsPanel::showText() { tableLayout->setCurrentIndex(tableLayout->findData(2)); }
void QueryResultsPanel::setOutcome(const QString &value, bool failed)
{
    outcome = value;
    auto *label = findChild<QLabel *>("StructuredQueryStatus");
    label->setText(value); label->setToolTip(value); label->setProperty("failed", failed);
    label->style()->unpolish(label); label->style()->polish(label); label->setVisible(!value.isEmpty());
}
void QueryResultsPanel::setRequestTotals(int requests, int objects) { requestTotal = requests; objectTotal = objects; }
QString QueryResultsPanel::textHeading() const
{
    QStringList lines{queryObject};
    if (!queryOid.isEmpty()) lines << tr("Query OID: %1").arg(queryOid);
    if (!groups.isEmpty()) lines << groupContext->text() << groupSelector->currentText() << groupStatus->text();
    return lines.join('\n');
}
QString QueryResultsPanel::textContent() const
{
    QStringList lines{textHeading()};
    for (int row = 0; row < responseProxy->rowCount(); ++row) {
        // Text always uses the Bindings projection; CSV can continue using the grid.
        if (responseModel->isGrid()) {
            for (int col = 1; col + 1 < responseProxy->columnCount(); ++col)
                if (const auto *v = responseModel->valueAt(responseProxy->mapToSource(responseProxy->index(row, col))))
                    lines << QueryValueText(*v, display->currentIndex() == 1);
        } else if (const auto *v = responseModel->valueAt(responseProxy->mapToSource(responseProxy->index(row, 4))))
            lines << QueryValueText(*v, display->currentIndex() == 1);
    }
    lines << outcome;
    if (requestTotal >= 0) lines << tr("Total # of Requests = %1").arg(requestTotal);
    if (objectTotal >= 0) lines << tr("Total # of Objects = %1").arg(objectTotal);
    return lines.join("\n\n");
}
void QueryResultsPanel::rebuildText()
{
    textTimer->stop(); textRows = 0;
    if (!isText()) return;
    text->clear(); textTimer->start();
}
void QueryResultsPanel::renderTextBatch()
{
    if (!isText()) return;
    const bool follow = finishedMs < 0 && text->verticalScrollBar()->maximum() > 0 &&
        text->verticalScrollBar()->value() == text->verticalScrollBar()->maximum();
    QTextCursor cursor(text->document()); cursor.movePosition(QTextCursor::End); cursor.beginEditBlock();
    if (!text->document()->isEmpty()) cursor.insertBlock();
    const int end = qMin(textRows + 250, responseProxy->rowCount());
    QString html;
    for (; textRows < end; ++textRows) {
        const auto index = responseProxy->index(textRows, 4);
        const auto *value = responseModel->valueAt(responseProxy->mapToSource(index));
        if (!value) continue;
        const QString identity = index.data(IdentityRole).toString();
        html += QStringLiteral("<p><a href=\"binding:%1\">%2</a><br>%3</p>")
            .arg(QString::fromLatin1(QUrl::toPercentEncoding(identity)), tr("Inspect").toHtmlEscaped(),
                 Qt::convertFromPlainText(QueryValueText(*value, display->currentIndex() == 1)));
    }
    cursor.insertHtml(html); cursor.endEditBlock();
    if (follow) text->verticalScrollBar()->setValue(text->verticalScrollBar()->maximum());
    if (textRows < responseProxy->rowCount()) textTimer->start();
}
void QueryResultsPanel::updateSummary()
{
    if (!elapsed.isValid()) { summary->setText(tr("Right-click a MIB object to start a query.")); return; }
    const int count = responseModel->rowCount();
    const int visible = responseProxy->rowCount();
    const bool bindings = isTableResult() && !responseModel->isGrid();
    const QString rows = visible == count
        ? (bindings ? tr("%1 binding(s)") : tr("%1 row(s)")).arg(visible)
        : (bindings ? tr("%1 of %2 binding(s)") : tr("%1 of %2 row(s)")).arg(visible).arg(count);
    QStringList parts;
    if (!queryObject.isEmpty()) parts << queryObject;
    if (!queryOid.isEmpty()) parts << queryOid;
    parts << rows << (finishedMs < 0 ? tr("Running…") : tr("%1 s").arg(finishedMs/1000.0, 0, 'f', 2));
    if (visible == 0 && count > 0)
        parts << tr("No rows match the filter. Clear the filter to see all results.");
    else if (count == 0 && finishedMs < 0)
        parts << tr("Waiting for the first response…");
    summary->setText(parts.join(QStringLiteral("  |  ")));
}
QString QueryResultsPanel::oidAt(int row, int column) const
{
    return activeView()->model()->index(row, column).data(OidRole).toString();
}
QList<QStringList> QueryResultsPanel::csvRecords() const
{
    QList<QStringList> records;
    auto *view = activeView(); auto *model = view->model();
    if (responseModel->rowCount() == 0) return records;
    QList<int> shown;
    for (int visual = 0; visual < model->columnCount(); ++visual) {
        const int column = view->horizontalHeader()->logicalIndex(visual);
        if (column >= 0 && !view->isColumnHidden(column)) shown << column;
    }
    QStringList header;
    for (const int column : shown) header << model->headerData(column, Qt::Horizontal).toString();
    records << header;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (view->isRowHidden(row)) continue;
        QStringList record;
        for (const int column : shown) {
            const auto index = model->index(row, column);
            record << (index.data(MissingRole).toBool() ? QString() : index.data().toString());
        }
        records << record;
    }
    return records;
}
void QueryResultsPanel::showColumnMenu(const QPoint &position)
{
    auto *view = activeView(); auto *model = view->model();
    QMenu menu(view); const int generation = layoutGeneration;
    QAction *fit = nullptr;
    if (responseModel->isGrid()) {
        fit = menu.addAction(tr("Fit columns to contents"));
        menu.addSeparator();
    }
    for (int column = 0; column < model->columnCount(); ++column) {
        auto *action = menu.addAction(model->headerData(column, Qt::Horizontal).toString());
        action->setCheckable(true); action->setChecked(!view->isColumnHidden(column)); action->setData(column);
    }
    if (auto *chosen = menu.exec(view->horizontalHeader()->mapToGlobal(position)); chosen && generation == layoutGeneration) {
        if (chosen == fit) {
            filterRows();
            fitGridColumns();
            return;
        }
        const int column = chosen->data().toInt();
        int visible = 0; for (int i = 0; i < model->columnCount(); ++i) visible += !view->isColumnHidden(i);
        if (!chosen->isChecked() && visible == 1) return;
        view->setColumnHidden(column, !chosen->isChecked());
        (responseModel->isGrid() ? tableVisibility : flatVisibility).insert(chosen->text(), chosen->isChecked());
    }
}
void QueryResultsPanel::showValueMenu(const QPoint &position)
{
    auto *view = activeView();
    const int generation = layoutGeneration;
    const QString oid = view->indexAt(position).data(OidRole).toString();
    QMenu menu(view);
    auto *watch = menu.addAction(tr("Watch this value")); watch->setEnabled(!oid.isEmpty());
    menu.addSeparator();
    auto *copy = menu.addAction(responseModel->isGrid() ? tr("Copy table as CSV") : tr("Copy results as CSV"));
    copy->setEnabled(csvRecords().size() > 1);
    auto *chosen = menu.exec(view->viewport()->mapToGlobal(position));
    if (generation != layoutGeneration) return;
    if (chosen == watch) emit watchRequested(oid);
    else if (chosen == copy) QApplication::clipboard()->setText(FormatCsv(csvRecords()));
}
