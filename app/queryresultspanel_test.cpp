#include "queryresultspanel.h"
#include "appearancecolors.h"
#include "csvformat.h"
#include "mibproblemsexport.h"
#include <QTemporaryDir>
#include <QFile>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QHeaderView>
#include <QTabBar>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QTableView>
#include <QIcon>
#include "queryresultsmodel.h"
#include <QTimer>
#include <cstdio>
#include <functional>

namespace {
int failures = 0;
void check(bool ok, const char *why) { if (!ok) { ++failures; std::fprintf(stderr, "FAIL: %s\n", why); } }
void settle() { QEventLoop loop; QTimer::singleShot(120, &loop, &QEventLoop::quit); loop.exec(); }
QueryResultValue value(QString oid, QString raw, QString interpreted = {})
{
    QueryResultValue v; v.oid = oid; v.object = "IF-MIB::ifInOctets"; v.instance = oid.section('.', -1);
    v.raw = raw; v.interpreted = interpreted.isEmpty() ? raw : interpreted;
    v.syntax = "Counter32"; v.type = "Counter32"; v.received = "Counter32: " + raw; v.time = "12:34:56.789";
    return v;
}
// Exercise real popup actions through keyboard activation, using the offscreen Qt platform.
void chooseMenu(const std::function<void()> &open, const QString &name, bool enabled = true)
{
    QTimer::singleShot(0, [name, enabled]() {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        check(menu, "popup opens"); if (!menu) return;
        QAction *chosen = nullptr;
        for (auto *action : menu->actions()) if (action->text() == name) { chosen = action; break; }
        check(chosen && chosen->isEnabled() == enabled, "requested popup action has the expected state");
        if (!chosen || !enabled) { menu->close(); return; }
        menu->setActiveAction(chosen); QKeyEvent key(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(menu, &key);
    });
    open();
}
}
int RunQueryTableWorkflowChecks();
int RunQueryBindingWorkflowChecks();
int RunQueryTextWorkflowChecks();

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (app.arguments().contains("--table-workflow")) return RunQueryTableWorkflowChecks();
    if (app.arguments().contains("--binding-workflow")) return RunQueryBindingWorkflowChecks();
    if (app.arguments().contains("--text-workflow")) return RunQueryTextWorkflowChecks();
    QueryResultsPanel panel; panel.resize(1200, 600); panel.show();
    auto *table = panel.table();
    auto *tableView = panel.tableView();
    const auto gridCell = [tableView](int row, int column) { return tableView->model()->index(row, column); };
    auto *filter = panel.findChild<QLineEdit *>("ResultsFilter");
    auto *display = panel.findChild<QComboBox *>("ResultsDisplayMode");
    auto *summary = panel.findChild<QLabel *>("ResultsSummary");
    check(panel.csvRecords().isEmpty(), "empty results have no export");
    int starts = 0;
    QObject::connect(&panel, &QueryResultsPanel::queryStarted, &panel, [&starts]() { ++starts; });
    int emptyActivations = 0;
    const auto inspection = QObject::connect(&panel, &QueryResultsPanel::inspectionChanged, &panel,
        [&](const QString &, const QString &, bool activate) { emptyActivations += activate; });
    QFocusEvent focus(QEvent::FocusIn, Qt::TabFocusReason); QApplication::sendEvent(table, &focus);
    check(emptyActivations == 0, "tabbing through empty Results cannot claim the Inspector from the tree");
    QObject::disconnect(inspection);
    panel.beginQuery({}, {});
    check(starts == 0, "clearing presentation does not request navigation");
    panel.beginQuery("Get ifInOctets", "1.3.6.1.2.1.2.2.1.10");
    check(summary->text().contains("Waiting for the first response"), "busy empty Results does not claim completion");
    auto warned = value("1.3.6.1.2.1.2.2.1.10.2", "4294967295", "4,294,967,295 octets");
    warned.warnings = "Unexpected received type";
    panel.appendValue(warned); panel.finishQuery();
    check(starts == 1, "only a named query start requests navigation, never value delivery or completion");
    check(!table->isColumnHidden(0) && !table->isColumnHidden(4) && !table->isColumnHidden(8) &&
          table->isColumnHidden(2) && table->isColumnHidden(5), "flat queries default to Object.Instance, Value, Type");
    check(table->model()->index(0, 0).data().toString() == "ifInOctets.2" && table->model()->index(0, 9).data().toString() == "IF-MIB" &&
          table->model()->index(0, 4).data().toString() == warned.interpreted &&
          table->model()->index(0, 8).data().toString() == "Counter32", "flat row contains module, object.instance, interpreted value and received type");
    filter->setText("IF-MIB"); settle();
    check(table->model()->rowCount() == 1, "the filter still finds a row by its module name");
    filter->setText("no-such-module"); settle();
    check(table->model()->rowCount() == 0, "a module name that is not in the row does not match");
    filter->clear(); settle();
    check(!table->isColumnHidden(9) && table->horizontalHeader()->visualIndex(9) == 0 &&
          table->horizontalHeader()->visualIndex(0) == 1, "Module is shown first, before Object.Instance");
    check(table->isColumnHidden(3), "Syntax stays hidden by default; the received Type is what Results shows");
    check(table->model()->index(0, 4).data(AppearanceColors::LinkInkRole).toBool() &&
          !table->model()->index(0, 0).data(AppearanceColors::LinkInkRole).toBool(),
          "the Value column is drawn in the same theme link colour the Log uses for a value");
    {
        const auto records = panel.csvRecords();
        check(!records.isEmpty() && records[0].size() >= 4 && records[0][0] == "Module" &&
              records[0][1] == "Object.Instance" && records[1][0] == "IF-MIB" && records[1][1] == "ifInOctets.2",
              "flat CSV follows the displayed column order, Module first");
    }
    check(panel.warningCount() == 1 && !table->model()->index(0, 0).data(Qt::DecorationRole).value<QIcon>().isNull() &&
          table->model()->index(0, 4).data(Qt::ToolTipRole).toString().contains(warned.raw) &&
          table->model()->index(0, 4).data(Qt::ToolTipRole).toString().contains(warned.warnings), "warnings have an icon and raw-value explanation");
    display->setCurrentIndex(1);
    check(table->model()->index(0, 4).data().toString() == warned.raw && panel.oidAt(0, 4) == warned.oid, "Raw changes presentation without changing the watched OID");
    chooseMenu([&]() { emit table->horizontalHeader()->customContextMenuRequested(QPoint(10, 10)); }, "OID");
    check(!table->isColumnHidden(2), "header menu exposes optional metadata");
    check(summary->text().contains("1 row(s)") && summary->text().contains("1.3.6.1.2.1.2.2.1.10") &&
          !summary->text().contains("Running"), "summary identifies the query, count and elapsed time");
    // Snapshot ownership: changing a source value cannot mutate displayed data.
    warned.raw = "changed source";
    check(table->model()->index(0, 4).data().toString() == "4294967295", "result metadata is copied, independent of its source");

    panel.beginQuery("Table ifTable", "1.3.6.1.2.1.2.2");
    auto high = value("1.3.6.1.2.1.2.2.1.10.10", "18446744073709551615"); high.type = "Counter64";
    auto lower = value("1.3.6.1.2.1.2.2.1.10.2", "18446744073709551614"); lower.type = "Counter64";
    auto text = value("1.3.6.1.2.1.2.2.1.2.10", "link,\"up\"\nsecond line"); text.type = "OctetString";
    auto mismatch = value("1.3.6.1.2.1.2.2.1.2.3", "3", "up(3)"); mismatch.warnings = "Outside declared range";
    panel.showTable({"ifInOctets", "ifDescr"}, {{"10", "ifIndex=10", {high, text}},
        {"2", "ifIndex=2", {lower, {}}}, {"3", "ifIndex=3", {{}, mismatch}}});
    panel.finishQuery();
    check(panel.isTableResult() && tableView->model()->rowCount() == 3 && tableView->model()->columnCount() == 4 &&
          tableView->model()->headerData(0, Qt::Horizontal).toString() == "Index" && tableView->isColumnHidden(3), "table results form a grid with one row per instance");
    check(tableView->horizontalHeader()->visualIndex(0) == 0 && tableView->horizontalHeader()->visualIndex(1) == 1,
          "table results keep their natural column order (Module is only for flat results)");
    const int initialIndexWidth = tableView->columnWidth(0);
    check(tableView->showGrid() && initialIndexWidth < tableView->columnWidth(1) && initialIndexWidth < 280,
          "Grid separates cells and gives compact indexes less room than long counters");
    auto *layoutChoice = panel.findChild<QComboBox *>("ResultsTableLayout");
    tableView->setColumnWidth(0, 300);
    layoutChoice->setCurrentIndex(layoutChoice->findData(1));
    check(!tableView->showGrid(), "Bindings keeps its row presentation");
    layoutChoice->setCurrentIndex(layoutChoice->findData(0));
    check(tableView->showGrid() && tableView->columnWidth(0) == 300,
          "switching views restores the Grid manual width");
    chooseMenu([&]() { emit tableView->horizontalHeader()->customContextMenuRequested(QPoint(10, 10)); }, "Fit columns to contents");
    check(tableView->columnWidth(0) == initialIndexWidth,
          "the header action refits the Grid after a manual resize");
    check(panel.oidAt(0, 1) == high.oid && panel.oidAt(0, 0).isEmpty() && panel.oidAt(1, 2).isEmpty(),
          "only actual grid values carry watchable OIDs");
    check(panel.warningCount() == 1 && gridCell(2, 1).data(Qt::DecorationRole).value<QIcon>().isNull() && !gridCell(2, 2).data(Qt::DecorationRole).value<QIcon>().isNull(),
          "table warnings identify the affected cell");
    tableView->sortByColumn(0, Qt::AscendingOrder);
    check(gridCell(0, 0).data().toString() == "ifIndex=2" && gridCell(2, 0).data().toString() == "ifIndex=10", "Index sorts by numeric instance");
    tableView->sortByColumn(1, Qt::AscendingOrder);
    check(gridCell(0, 1).data().toString() == lower.raw && gridCell(1, 1).data().toString() == high.raw,
          "Counter64 sorting preserves values above floating-point precision");
    filter->setText(high.oid); settle();
    check(tableView->model()->rowCount() == 1 && gridCell(0, 1).data().toString() == high.raw && panel.csvRecords().size() == 2 &&
          summary->text().contains("1 of 3"), "filter searches OID metadata and updates the visible count and CSV");
    tableView->sortByColumn(1, Qt::DescendingOrder); settle();
    check(panel.csvRecords().size() == 2 && panel.csvRecords()[1][0] == "ifIndex=10",
          "sorting filtered rows keeps the matching instance visible");
    tableView->sortByColumn(1, Qt::AscendingOrder); settle();
    filter->clear(); settle();
    const QString csv = FormatCsv(panel.csvRecords());
    check(csv.startsWith("Index,ifInOctets,ifDescr\r\n") && csv.contains("\"link,\"\"up\"\"\nsecond line\""),
          "table CSV exports visible columns in sorted order with quoted raw values");
    check(panel.csvRecords().last().at(1).isEmpty(), "unavailable cells export as empty values");
    int watches = 0; QString watched;
    QObject::connect(&panel, &QueryResultsPanel::watchRequested, [&](const QString &oid) { ++watches; watched = oid; });
    auto menuAt = [&](int row, int column) { const auto point = tableView->visualRect(gridCell(row, column)).center();
        emit tableView->customContextMenuRequested(point); };
    chooseMenu([&]() { menuAt(1, 1); }, "Watch this value");
    check(watches == 1 && watched == high.oid, "grid Watch action captures the selected cell's full instance OID");
    chooseMenu([&]() { menuAt(2, 1); }, "Watch this value", false);
    chooseMenu([&]() { menuAt(0, 0); }, "Watch this value", false);
    chooseMenu([&]() { menuAt(1, 1); }, "Copy table as CSV");
    check(QApplication::clipboard()->text() == csv, "grid context menu copies the displayed table");
    display->setCurrentIndex(0);
    check(gridCell(2, 2).data().toString() == mismatch.interpreted, "table display toggle restores interpreted values");
    chooseMenu([&]() { emit tableView->horizontalHeader()->customContextMenuRequested(QPoint(10, 10)); }, "Instance");
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(tableView->model());
    const auto capturedTable = qobject_cast<QueryResultsModel *>(proxy->sourceModel())->response();
    panel.beginQuery("Repeated table", "1.3.6.1.2.1.2.2");
    panel.showTable(capturedTable->columns, capturedTable->rows); panel.finishQuery();
    check(!tableView->isColumnHidden(3), "table column choices survive a new query as they did before the model migration");
    panel.beginQuery("Walk", "1.3.6.1");
    check(!panel.isTableResult() && !table->isColumnHidden(2) && table->model()->rowCount() == 0 && panel.warningCount() == 0,
          "table-to-flat transition resets data and restores flat column choices");
    for (const auto &raw : {QString("10"), QString("2"), QString("11x"), QString("-2"), QString("-10")})
        panel.appendValue(value("1.2.3.0", raw));
    table->sortByColumn(4, Qt::AscendingOrder);
    check(table->model()->index(0, 4).data().toString() == "-10" && table->model()->index(1, 4).data().toString() == "-2" &&
          table->model()->index(2, 4).data().toString() == "2" && table->model()->index(3, 4).data().toString() == "10" && table->model()->index(4, 4).data().toString() == "11x",
          "mixed numeric and textual values have consistent sorting");
    filter->setText("no such value"); settle();
    check(panel.csvRecords().size() == 1 && summary->text().contains("0 of 5"), "empty filter results retain a useful header and count");
    panel.beginQuery("Get", "1.3.6.1"); panel.appendValue(value("1.3.6.1.1.0", "7")); panel.finishQuery();
    filter->setText("nothing matches this filter"); settle();
    check(summary->text().contains("No rows match the filter") && table->model()->rowCount() == 0,
          "filtered-empty results explain how to restore the retained data");
    filter->clear(); settle();
    check(table->model()->rowCount() == 1 && !summary->text().contains("No rows match"),
          "clearing the filter restores results and removes empty guidance");
    starts = 0;
    auto capturedValue = value("1.3.6.1.2.1.1.1.0", "42"); capturedValue.id = "captured-value";
    auto unavailable = value("1.3.6.1.2.1.1.2.0", ""); unavailable.id = "unavailable";
    unavailable.problem = "No such exact instance";
    QueryResultGroup reads{"values", "Objects and values", {}, {capturedValue, unavailable}};
    QueryResultGroup deferred{"table-id", "Interface table", "Table retrieval is not available yet.", {}};
    panel.beginGroups("Macro: Essentials", "Target: captured-target | Credential: Lab | Profile: captured-profile");
    panel.updateGroups({reads, deferred}, "Running: first batch");
    auto *macroStatus = panel.findChild<QLabel *>("StructuredQueryStatus");
    macroStatus->setProperty("failed", true);
    panel.updateGroups({reads, deferred}, "Running: next batch");
    check(!macroStatus->property("failed").toBool(), "a new grouped update cannot inherit an earlier request's error styling");
    auto *selector = panel.findChild<QComboBox *>("ResultsGroup");
    check(selector && selector->count() == 2 && table->model()->rowCount() == 2 && starts == 1 &&
        panel.findChild<QLabel *>("MacroRunContext")->text().contains("captured-target"), "grouped run captures its header and navigates only at explicit start");
    check(panel.oidAt(1, 4).isEmpty() && table->model()->index(1, 4).data().toString() == unavailable.problem,
        "unavailable read explains its failure and has no Watch action");
    display->setCurrentIndex(1);
    check(table->model()->index(1, 4).data().toString() == unavailable.problem, "Raw mode cannot erase an unavailable-read explanation");
    selector->setCurrentIndex(1);
    panel.updateGroups({reads, deferred}, "Partial: table deferred");
    check(selector->currentData().toString() == "table-id" && table->model()->rowCount() == 0 && starts == 1 &&
        panel.findChild<QLabel *>("ResultsGroupStatus")->text().contains("not available"), "background delivery preserves the chosen independent group and explains unsupported tables");
    selector->setCurrentIndex(0); table->setCurrentIndex(table->model()->index(0, 4)); filter->setText("42"); settle();
    panel.updateGroups({reads, deferred}, "Finished");
    check(table->currentIndex().isValid() && table->currentIndex().data(QueryResultsPanel::IdentityRole).toString() == "captured-value" &&
        filter->text() == "42" && table->model()->rowCount() == 1 && starts == 1,
        "group updates reacquire selection by stable ID and retain filter/navigation");
    check(panel.csvRecords().size() == 2, "CSV contains only selected-group visible rows");
    {   // A table group shows one grid with a column per object; switching groups swaps the layout.
        filter->clear(); settle();
        QueryResultGroup grid{"grid", "ifTable", {}, {}, true, {"ifDescr", "ifSpeed"}, {}};
        QueryResultTableRow first; first.instance = "1"; first.index = "ifIndex=1";
        first.cells = {value("1.3.6.1.2.1.2.2.1.2.1", "eth0"), value("1.3.6.1.2.1.2.2.1.5.1", "100")};
        QueryResultTableRow second; second.instance = "2"; second.index = "ifIndex=2";
        second.cells = {value("1.3.6.1.2.1.2.2.1.2.2", "eth1"), QueryResultValue{}};   // sparse: no ifSpeed
        grid.rows = {first, second};
        panel.updateGroups({reads, grid}, "Table delivered");
        auto *groups = panel.findChild<QComboBox *>("ResultsGroup");
        auto *tabs = panel.findChild<QTabBar *>("ResultsGroupTabs");
        check(tabs && tabs->count() == 2 && !tabs->isHidden() && groups->isHidden() &&
              tabs->tabText(0) == groups->itemText(0) && tabs->tabText(1) == groups->itemText(1),
              "a macro with several groups shows one tab per group, so every group is visible");
        if (tabs) {
            tabs->setCurrentIndex(1);
            check(groups->currentIndex() == 1 && panel.isTableResult(), "clicking a group tab shows that group");
            tabs->setCurrentIndex(0);
            check(groups->currentIndex() == 0 && !panel.isTableResult(), "clicking the first tab returns to the first group");
            groups->setCurrentIndex(1);
            check(tabs->currentIndex() == 1, "the tabs follow the group list when the group changes another way");
        }
        groups->setCurrentIndex(1);
        check(panel.isTableResult() && tableView->model()->rowCount() == 2 && tableView->model()->columnCount() == 4 &&
              tableView->model()->headerData(1, Qt::Horizontal).toString() == "ifDescr" && gridCell(1, 2).data(QueryResultsPanel::MissingRole).toBool(),
              "a table group shows one grid with a column per object and a marked missing cell");
        check(panel.csvRecords().size() == 3, "CSV of a table group has a header and one record per row");
        panel.updateGroups({reads, grid}, "Table updated");
        check(panel.isTableResult() && tableView->model()->rowCount() == 2, "a background update keeps the chosen table group");
        groups->setCurrentIndex(0);
        check(!panel.isTableResult() && table->model()->rowCount() == 2 && table->model()->columnCount() == 10,
              "switching back to the flat group restores the object/value layout");
    }
    filter->clear(); QueryResultGroup large{"large", "Large scalar group", {}, {}};
    qint64 longestUpdate = 0;
    for (int i = 0; i < 1024; ++i) {
        auto item = capturedValue; item.id = QString::number(i); item.oid = QString("1.3.6.1.4.1.64994.%1.0").arg(i);
        large.values.append(item);
        if ((i + 1) % 128 == 0) {
            QElapsedTimer elapsed; elapsed.start(); panel.updateGroups({large}, "Running large macro");
            longestUpdate = qMax(longestUpdate, elapsed.elapsed());
        }
    }
    std::fprintf(stderr, "INFO: largest grouped update through 1024 values: %lld ms\n", static_cast<long long>(longestUpdate));
    check(table->model()->rowCount() == 1024 && longestUpdate < 1500, "large grouped deliveries remain bounded and responsive");
    panel.beginGroups(QString(256, 'X'), QString(512, 'Y'));
    auto longGroup = reads; longGroup.name = QString(1024, 'Z');
    panel.updateGroups({longGroup}, "Finished"); panel.resize(1024, 720); QApplication::processEvents();
    check(panel.minimumSizeHint().width() <= 1024 && selector->minimumSizeHint().width() < 400,
        "long saved captions and captured names cannot force a wide main window");
    panel.beginQuery("Get after macro", "1.3.6.1");
    check(panel.findChild<QTabBar *>("ResultsGroupTabs")->isHidden() && panel.findChild<QTabBar *>("ResultsGroupTabs")->count() == 0,
        "an ordinary query shows no group tabs");
    check(selector->isHidden() && panel.findChild<QLabel *>("MacroRunContext")->isHidden() && table->model()->rowCount() == 0,
        "ordinary queries retire grouped presentation without retaining old macro state");
    MibProblem problem; problem.module = "Vendor-MIB"; problem.file = QString::fromUtf8("/mibs/réseau.mib");
    problem.line = 17; problem.why = "missing \"quoted\" import, with comma\nsecond line";
    problem.suggestion = "Keep the original"; problem.requestedBy = {"ROOT-A", "ROOT-B"};
    problem.parserTag = "import-not-found";
    const QString problemCsv = MibProblemsAsCsv({problem}, {0, -1, 9});
    check(problemCsv.contains("\"missing \"\"quoted\"\" import, with comma\nsecond line\"") &&
          problemCsv.contains(problem.file) && problemCsv.contains("ROOT-A; ROOT-B") && problemCsv.contains("17"),
          "Problems CSV keeps quoted/multiline diagnostics, full paths, dependencies and line numbers");
    QTemporaryDir exportDir; QString exportError;
    const auto exportPath = exportDir.filePath("problems.csv");
    check(exportDir.isValid() && SaveMibProblemsCsv(exportPath, problemCsv, &exportError) && exportError.isEmpty(),
          "Problems CSV saves atomically");
    QFile exported(exportPath);
    check(exported.open(QIODevice::ReadOnly) && exported.readAll() == problemCsv.toUtf8(),
          "exported Problems bytes match the UTF-8 CSV snapshot");
    check(!SaveMibProblemsCsv(exportDir.path(), problemCsv, &exportError) && !exportError.isEmpty(),
          "Problems export reports a deterministic destination failure");
    return failures ? 1 : 0;
}
