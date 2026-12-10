#include "queryresultspanel.h"
#include "queryresultsmodel.h"
#include "fakesnmpagent.h"
#include "snmptableoperation.h"
#include "mibenvironmentextractor.h"
#include "mibenvironmentregistry.h"
#include "smi.h"
#include <QApplication>
#include <QAbstractTextDocumentLayout>
#include <QComboBox>
#include <QElapsedTimer>
#include <QDir>
#include <QEventLoop>
#include <QHeaderView>
#include <QLineEdit>
#include <QPersistentModelIndex>
#include <QTableView>
#include <QTimer>
#include <QTextDocumentFragment>
#include <QTextBlock>
#include <QTextDocument>
#include <cstdio>

// The real table traversal feeds the real response capture, Qt projections and Inspector.
// The transport is entirely in memory; this test cannot contact a device.
int RunQueryTableWorkflowChecks()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const char *message) {
        if (!ok) { ++failures; std::fprintf(stderr, "FAIL: %s\n", message); }
    };
    const auto settle = [] { QEventLoop loop; QTimer::singleShot(130, &loop, &QEventLoop::quit); loop.exec(); };
    smiInit("table-results-workflow");
    const QString root = QStringLiteral(SNMPB_SOURCE_DIR);
    const QString path = root + "/libsmi/mibs/ietf" + QDir::listSeparator() + root + "/libsmi/mibs/iana";
    smiSetFlags((smiGetFlags() | SMI_FLAG_ERRORS) & ~SMI_FLAG_NODESCR);
    smiSetPath(path.toLocal8Bit().constData());
    check(smiLoadModule("IF-MIB"), "load representative standard table and its imports");
    MibEffectivePlan plan; plan.sha256 = "table-workflow";
    for (SmiModule *module = smiGetFirstModule(); module; module = smiGetNextModule(module)) {
        MibEffectivePlanMember member; member.identity = QString::fromLatin1(module->name);
        member.provider.canonicalPath = QString::fromLocal8Bit(module->path);
        plan.members << member; plan.effectiveModules << member.identity;
    }
    auto environment = MibEnvironmentExtractor().extract(plan);
    check(environment && environment->nodeByOid("1.3.6.1.2.1.2.2.1.8"), "capture immutable table definitions");
    MibEnvironmentRegistry::publish(environment);
    smiExit(); // Every following action must work with no live parser.

    QueryResultsPanel panel; panel.resize(1200, 600); panel.show();
    auto *view = panel.tableView();
    auto *layout = panel.findChild<QComboBox *>("ResultsTableLayout");
    auto *display = panel.findChild<QComboBox *>("ResultsDisplayMode");
    auto *filter = panel.findChild<QLineEdit *>("ResultsFilter");
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(view->model());
    auto *model = qobject_cast<QueryResultsModel *>(proxy->sourceModel());
    QString inspectedOid, inspector, inspectorHtml;
    QObject::connect(&panel, &QueryResultsPanel::inspectionChanged, &panel,
        [&](const QString &oid, const QString &html) {
            inspectedOid = oid; inspectorHtml = html;
            inspector = QTextDocumentFragment::fromHtml(html).toPlainText().simplified();
        });
    int starts = 0;
    QObject::connect(&panel, &QueryResultsPanel::queryStarted, &panel, [&] { ++starts; });
    const QString rowOid = "1.3.6.1.2.1.2.2.1";
    const QString operOid = rowOid + ".8.2";
    SnmpTablePlan tablePlan; tablePlan.rowOid = Oid(rowOid.toLatin1().constData());
    tablePlan.columns = {{"ifDescr", Oid((rowOid+".2").toLatin1().constData())},
                         {"ifOperStatus", Oid((rowOid+".8").toLatin1().constData())},
                         {"ifInOctets", Oid((rowOid+".10").toLatin1().constData())}};
    tablePlan.indexSpecs = {{"ifIndex", MibEnvironmentBaseType::Integer32, -1, false, false}};
    for (const auto version : {SnmpRequestVersion::V1, SnmpRequestVersion::V2c, SnmpRequestVersion::V3}) {
        SnmpRequestConfig config; config.version = version; config.address = "192.0.2.1";
        config.port = "161"; config.maxRepetitions = 2;
        FakeSnmpAgent transport(config);
        transport.addString((rowOid+".2.2").toLatin1().constData(), "eth2");
        transport.addInteger(operOid.toLatin1().constData(), 1);
        transport.addString((rowOid+".2.10").toLatin1().constData(), "eth10");
        // Sparse: one row has no description; another has an invalid enumeration.
        transport.addInteger((rowOid+".8.10").toLatin1().constData(), 99);
        transport.addInteger((rowOid+".10.3").toLatin1().constData(), 7);
        SnmpCancellationToken token;
        auto result = SnmpTableOperation(SnmpRequestContext(config, SnmpRequestOperation::Walk, environment), tablePlan).execute(transport, token);
        check(result.status == SnmpOperationStatus::Complete && result.rows.size() == 3, "sparse table traverses through the real operation");
        auto response = CaptureQueryTable(result);
        panel.beginQuery("Table ifTable", rowOid); panel.showTable(response.columns, response.rows); panel.finishQuery();
        check(layout->currentIndex() == 0 && model->isGrid() && proxy->rowCount() == 3, "each new table defaults to Grid");
        const auto selected = proxy->mapFromSource(model->indexForOid(operOid));
        view->setCurrentIndex(selected);
        check(inspectedOid == operOid && inspector.contains("up(1)") && inspector.contains("read-only") &&
              inspector.contains("The current operational state"), "cell Inspector includes received value and captured MIB definition");
        QTextDocument rendered;
        rendered.setHtml(inspectorHtml);
        rendered.setTextWidth(900);
        const auto oidText = rendered.find(operOid);
        const auto definition = rendered.find("MIB definition");
        const auto *documentLayout = rendered.documentLayout();
        const auto oidBounds = documentLayout->blockBoundingRect(oidText.block());
        const auto definitionBounds = documentLayout->blockBoundingRect(definition.block());
        check(!oidText.isNull() && !definition.isNull() && definitionBounds.left() > oidBounds.left() &&
              definitionBounds.top() <= oidBounds.top(),
              "table Inspector renders the MIB definition beside the captured binding");
        const auto snapshot = model->response();
        QPersistentModelIndex stale(selected);
        const int requests = transport.requestCount();
        const int navigations = starts;
        layout->setCurrentIndex(1);
        check(!stale.isValid() && proxy->rowCount() == 5 && inspectedOid == operOid, "Bindings reacquires selection by OID after reset and omits missing cells");
        check(model->response() == snapshot, "Grid and Bindings retain the exact same response storage");
        display->setCurrentIndex(1);
        check(view->currentIndex().data().toString() == "1" && inspectedOid == operOid, "raw display preserves binding identity");
        view->sortByColumn(2, Qt::DescendingOrder);
        filter->setText(operOid); settle();
        check(proxy->rowCount() == 1 && panel.csvRecords().size() == 2, "binding filter and CSV refer to the same visible value");
        MibEnvironmentRegistry::publish({}); environment.reset(); result = {}; response = {};
        layout->setCurrentIndex(0);
        check(proxy->rowCount() == 1 && inspectedOid == operOid && inspector.contains("The current operational state"),
              "Inspector survives parser shutdown, active profile removal and source-result destruction");
        filter->clear(); settle();
        check(panel.csvRecords().size() == 4 && model->warningCount() >= 1, "grid exports rows and retains mismatch warnings");
        check(transport.requestCount() == requests && starts == navigations, "layout, raw, sort, filter, CSV and Inspector send no requests or navigation");
        // Use the retained immutable environment for the next protocol variant.
        environment = snapshot->rows[0].cells[0].source->environment;
        auto partialConfig = config; partialConfig.maxRepetitions = 1;
        FakeSnmpAgent partial(partialConfig);
        partial.addString((rowOid+".2.2").toLatin1().constData(), "eth2");
        partial.addInteger(operOid.toLatin1().constData(), 1);
        partial.addInteger((rowOid+".10.3").toLatin1().constData(), 7);
        partial.setFailure([](int request, SnmpTransportResult *answer) {
            if (request != 2) return false;
            answer->status = SnmpOperationStatus::Timeout; return true;
        });
        const auto incomplete = SnmpTableOperation(SnmpRequestContext(partialConfig, SnmpRequestOperation::Walk, environment), tablePlan).execute(partial, token);
        check(incomplete.status == SnmpOperationStatus::Timeout && !incomplete.rows.isEmpty(), "timeout retains rows received before the failure");
        const auto partialResponse = CaptureQueryTable(incomplete);
        panel.beginQuery("Partial table", rowOid); panel.showTable(partialResponse.columns, partialResponse.rows); panel.finishQuery();
        const int gridRows = proxy->rowCount(); layout->setCurrentIndex(1);
        check(gridRows == incomplete.rows.size() && proxy->rowCount() > 0, "partial table remains inspectable in Grid and Bindings");
        display->setCurrentIndex(0);
    }

    // Binary values and Counter64 are retained as typed copies, not recovered from printable text.
    SnmpTableResult exact; exact.environment = environment;
    exact.columns = {{"binary", Oid("1.3.6.1.4.1.64994.1")}, {"counter", Oid("1.3.6.1.4.1.64994.2")}};
    SnmpTableRow row; row.instance = "1"; row.cells.resize(2);
    row.cells[0].available = true; row.cells[0].varbind.set_oid(Oid("1.3.6.1.4.1.64994.1.1"));
    row.cells[0].varbind.set_value(OctetStr::from_hex_string("0061ff3c263e"));
    row.cells[1].available = true; row.cells[1].varbind.set_oid(Oid("1.3.6.1.4.1.64994.2.1"));
    row.cells[1].varbind.set_value(Counter64(0xffffffff, 0xffffffff)); exact.rows << row;
    const auto response = CaptureQueryTable(exact);
    panel.beginQuery("Exact values", "1.3.6.1.4.1.64994"); panel.showTable(response.columns, response.rows); panel.finishQuery();
    view->setCurrentIndex(proxy->index(0, 1));
    check(inspector.contains("00 61 ff 3c 26 3e") && !inspector.contains("<script>"), "Inspector retains embedded NUL/non-UTF8 octets with exact hexadecimal display");
    OctetStr retained; response.rows[0].cells[0].source->binding.get_value(retained);
    check(retained.len() == 6 && retained[0] == 0 && retained[2] == 255, "typed storage retains all original octets");
    view->setCurrentIndex(proxy->index(0, 2));
    check(inspector.contains("18446744073709551615"), "Inspector preserves full Counter64 precision");
    view->setCurrentIndex(proxy->index(0, 0));
    check(inspectedOid.isEmpty(), "Index is never presented as a received binding");
    filter->setText("no matching values"); settle();
    check(proxy->rowCount() == 0 && panel.csvRecords().size() == 1 && inspectedOid.isEmpty(), "filtered-empty view clears stale inspection but retains CSV header");
    filter->clear(); settle();
    QueryResultGroup group{"table", "Captured table", {}, {}, true, response.columns, response.rows};
    QueryResultGroup other{"other", "Other table", {}, {}, true, response.columns, response.rows};
    panel.beginGroups("Macro", "Captured connection"); panel.updateGroups({group, other}, "Running");
    layout->setCurrentIndex(1); view->setCurrentIndex(proxy->index(0, 4));
    const auto selectedOid = inspectedOid;
    panel.updateGroups({group, other}, "Finished");
    check(!model->isGrid() && inspectedOid == selectedOid, "macro background updates retain Bindings and OID selection");
    auto *groups = panel.findChild<QComboBox *>("ResultsGroup");
    groups->setCurrentIndex(1); check(model->isGrid(), "new macro table group defaults independently to Grid");
    groups->setCurrentIndex(0); check(!model->isGrid(), "returning to a table group restores its chosen layout");

    // Larger table model: no per-cell QTableWidgetItem population or value duplication per view.
    QList<QueryResultTableRow> large;
    for (int i = 0; i < 10000; ++i) {
        QueryResultTableRow item; item.instance = QString::number(i);
        Vb bytes(Oid(QString("1.3.6.1.4.1.64994.1.%1").arg(i).toLatin1().constData()));
        bytes.set_value(OctetStr::from_hex_string("0061ff3c263e"));
        Vb counter(Oid(QString("1.3.6.1.4.1.64994.2.%1").arg(i).toLatin1().constData()));
        counter.set_value(Counter64(0xffffffff, static_cast<unsigned long>(i)));
        item.cells = {CaptureQueryValue(environment, bytes.get_oid(), bytes), CaptureQueryValue(environment, counter.get_oid(), counter)};
        large.append(item);
    }
    panel.beginQuery("Large table", "1.3.6.1.4.1.64994");
    QElapsedTimer timer; timer.start(); panel.showTable(response.columns, large); layout->setCurrentIndex(1);
    check(proxy->rowCount() == 20000 && timer.elapsed() < 1500, "10000-row table projects to 20000 bindings within the UI budget");
    std::fprintf(stderr, "INFO: 10000 rows / 20000 bindings: %lld ms\n", static_cast<long long>(timer.elapsed()));
    panel.beginQuery("Next query", "1.3.6.1");
    check(!model->response() && layout->count() == 2 && inspectedOid.isEmpty(), "a new query releases the prior response and clears table inspection");
    return failures ? 1 : 0;
}
