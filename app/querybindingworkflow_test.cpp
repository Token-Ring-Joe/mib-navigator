#include "queryresultspanel.h"
#include "queryresultsmodel.h"
#include "fakesnmpagent.h"
#include "mibenvironmentextractor.h"
#include "mibenvironmentregistry.h"
#include "snmpquerytext.h"
#include "snmpwalkasyncrunner.h"
#include "smi.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLineEdit>
#include <QPersistentModelIndex>
#include <QTableView>
#include <QTextBrowser>
#include <QTextDocumentFragment>
#include <QTimer>
#include <atomic>
#include <cstdio>

// Request -> typed capture -> incremental model -> visible Results/Inspector. No sockets.
int RunQueryBindingWorkflowChecks()
{
    int failures = 0;
    const auto check = [&](bool ok, const char *message) {
        if (!ok) { ++failures; std::fprintf(stderr, "FAIL: %s\n", message); }
    };
    const auto settle = [] { QEventLoop loop; QTimer::singleShot(130, &loop, &QEventLoop::quit); loop.exec(); };
    smiInit("binding-results-workflow");
    const QString root = QStringLiteral(SNMPB_SOURCE_DIR);
    const QString path = root + "/libsmi/mibs/ietf" + QDir::listSeparator() + root + "/libsmi/mibs/iana";
    smiSetPath(path.toLocal8Bit().constData());
    smiSetFlags((smiGetFlags() | SMI_FLAG_ERRORS) & ~SMI_FLAG_NODESCR);
    check(smiLoadModule("IF-MIB") && smiLoadModule("SNMPv2-MIB"), "load scalar and table-column metadata");
    MibEffectivePlan plan; plan.sha256 = "binding-workflow";
    for (SmiModule *module = smiGetFirstModule(); module; module = smiGetNextModule(module)) {
        MibEffectivePlanMember member; member.identity = QString::fromLatin1(module->name);
        member.provider.canonicalPath = QString::fromLocal8Bit(module->path);
        plan.members << member; plan.effectiveModules << member.identity;
    }
    auto environment = MibEnvironmentExtractor().extract(plan);
    check(environment && environment->nodeByOid("1.3.6.1.2.1.1.1"), "capture scalar MIB context");
    MibEnvironmentRegistry::publish(environment);
    smiExit();

    QueryResultsPanel panel; panel.resize(1200, 600); panel.show();
    auto *view = panel.table();
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(view->model());
    auto *model = qobject_cast<QueryResultsModel *>(proxy->sourceModel());
    auto *display = panel.findChild<QComboBox *>("ResultsDisplayMode");
    auto *filter = panel.findChild<QLineEdit *>("ResultsFilter");
    QString inspectedOid, inspector;
    int starts = 0, resets = 0, insertions = 0;
    QObject::connect(&panel, &QueryResultsPanel::inspectionChanged, &panel,
        [&](const QString &oid, const QString &html) {
            inspectedOid = oid; inspector = QTextDocumentFragment::fromHtml(html).toPlainText().simplified();
        });
    QObject::connect(&panel, &QueryResultsPanel::queryStarted, &panel, [&] { ++starts; });
    QObject::connect(model, &QAbstractItemModel::modelReset, &panel, [&] { ++resets; });
    QObject::connect(model, &QAbstractItemModel::rowsInserted, &panel, [&] { ++insertions; });
    const Oid oper("1.3.6.1.2.1.2.2.1.8.2");
    QueryResultValue retained;
    for (const auto version : {SnmpRequestVersion::V1, SnmpRequestVersion::V2c, SnmpRequestVersion::V3}) {
        SnmpRequestConfig config; config.version = version; config.address = "192.0.2.1"; config.port = "161";
        config.maxRepetitions = 2;
        FakeSnmpAgent transport(config); transport.addInteger(oper.get_printable(), 1);
        transport.addString("1.3.6.1.2.1.1.1.0", "<script>device & text</script>");
        for (const auto operation : {SnmpRequestOperation::Get, SnmpRequestOperation::GetNext, SnmpRequestOperation::GetBulk}) {
            if (version == SnmpRequestVersion::V1 && operation == SnmpRequestOperation::GetBulk) continue;
            const Oid asked = operation == SnmpRequestOperation::Get ? oper : Oid("1.3.6.1.2.1.2.2.1.8");
            auto response = SnmpSingleOperation(SnmpRequestContext(config, operation, environment), {Vb(asked)}).execute(transport);
            auto text = FormatSingleResult(response, [&](const Oid &oid) { return ResolveMibObject(environment, oid); }, false);
            check(response.status == SnmpOperationStatus::Success && !text.rows.isEmpty() && text.rows[0].oid == oper,
                  "Get/GetNext/GetBulk deliver the expected binding through the real formatter");
            panel.beginQuery("Read", asked.get_printable());
            QList<QueryResultValue> values;
            for (const auto &row : text.rows) values << CaptureQueryValue(row.resolved.environment, row.oid, row.vb);
            panel.appendValues(values); panel.finishQuery();
            view->setCurrentIndex(proxy->index(0, 4));
            check(inspectedOid == oper.get_printable() && inspector.contains("up(1)") && inspector.contains("read-only") &&
                  inspector.contains("The current operational state"), "read Inspector uses typed value and captured definition");
            retained = model->values().first();
            const auto source = retained.source;
            response.pdu.clear(); text = {}; values.clear();
            const int requests = transport.requestCount(), navigations = starts;
            display->setCurrentIndex(1); view->sortByColumn(4, Qt::DescendingOrder);
            filter->setText(oper.get_printable()); settle();
            check(proxy->rowCount() == 1 && proxy->index(0, 4).data().toString() == "1" &&
                  panel.csvRecords().size() == 2 && model->values().first().source == source,
                  "Raw, sorting, filtering and CSV project the retained read without replacing typed storage");
            check(transport.requestCount() == requests && starts == navigations, "read presentation sends no requests or navigation");
            display->setCurrentIndex(0);
        }
    }
    // Macro reads may request the same OID more than once. Their read IDs own selection.
    auto first = retained, second = retained;
    first.id = "first-read"; second.id = "second-read";
    const auto received = QDateTime::fromString("2026-11-30T12:34:56.123Z", Qt::ISODateWithMs);
    Vb binary(Oid("1.3.6.1.2.1.1.1.0")); binary.set_value(OctetStr::from_hex_string("003cff263e"));
    auto exact = CaptureQueryValue(environment, binary.get_oid(), binary, received); exact.id = "binary-read";
    QueryResultValue missing; missing.id = "missing-read"; missing.oid = "1.3.6.1.2.1.1.1.999";
    missing.object = "Missing read"; missing.problem = "No such exact instance";
    QueryResultGroup group{"reads", "Objects and values", {}, {first, second, exact, missing}};
    panel.beginGroups("Macro", "Captured target and credential"); panel.updateGroups({group}, "Running");
    view->setCurrentIndex(proxy->index(1, 4));
    QPersistentModelIndex previous(view->currentIndex());
    group.values.prepend(missing); group.values[0].id = "another-failure";
    panel.updateGroups({group}, "Finished");
    check(!previous.isValid() && view->currentIndex().row() == 2 &&
          view->currentIndex().data(QueryResultRoles::IdentityRole).toString() == second.id,
          "macro refresh reacquires the specific duplicate-OID read by ID after reset");
    view->setCurrentIndex(proxy->mapFromSource(model->indexForIdentity(exact.id)));
    MibEnvironmentRegistry::publish({}); environment.reset(); binary.set_value("changed");
    panel.updateGroups({group}, "Profile changed");
    check(inspector.contains("00 3c ff 26 3e") && inspector.contains("2026-11-30T12:34:56.123Z") &&
          inspector.contains("A textual description"), "binary bytes, original read time and MIB context survive source/profile changes");
    view->setCurrentIndex(proxy->mapFromSource(model->indexForIdentity(missing.id)));
    display->setCurrentIndex(1);
    check(view->currentIndex().data().toString() == missing.problem && panel.oidAt(view->currentIndex().row(), 4).isEmpty() &&
          inspectedOid == missing.oid && inspector.contains(missing.problem), "unavailable Macro reads retain their explanation and requested OID without Watch");
    filter->setText("nothing matches"); settle();
    check(proxy->rowCount() == 0 && inspectedOid.isEmpty(), "filtering out a read clears stale inspection");
    environment = retained.source->environment;

    // Real asynchronous Walk delivery stays incremental, ordered, and cancellable under load.
    SnmpRequestConfig config; config.version = SnmpRequestVersion::V2c;
    config.address = "192.0.2.1"; config.port = "161"; config.maxRepetitions = 100;
    for (int mode = 0; mode < 3; ++mode) {
        auto transport = std::make_unique<FakeSnmpAgent>(config);
        for (int i = 1; i <= 20000; ++i)
            transport->addInteger(QString("1.3.6.1.4.1.64994.1.%1").arg(i).toLatin1().constData(), i);
        auto requests = std::make_shared<std::atomic<int>>(0);
        transport->setFailure([requests, mode](int request, SnmpTransportResult *answer) {
            ++*requests;
            if (mode != 2 || request != 3) return false;
            answer->status = SnmpOperationStatus::Timeout; return true;
        });
        panel.beginQuery("Walk", "1.3.6.1.4.1.64994.1"); display->setCurrentIndex(1); panel.showText();
        const int resetsBefore = resets, insertionsBefore = insertions;
        SnmpWalkAsyncRunner runner; QEventLoop loop; QTimer limit, heartbeat;
        limit.setSingleShot(true); int beats = 0, delivered = 0, largestBatch = 0;
        bool done = false; SnmpWalkResult ended; QPersistentModelIndex selected;
        qint64 longestDelivery = 0;
        QObject::connect(&heartbeat, &QTimer::timeout, &loop, [&] { ++beats; });
        QObject::connect(&limit, &QTimer::timeout, &loop, [&] { runner.cancel(); loop.quit(); });
        QObject::connect(&runner, &SnmpWalkAsyncRunner::progress, &panel, [&](const QVector<Vb> &batch) {
            QElapsedTimer elapsed; elapsed.start();
            QList<QueryResultValue> values; values.reserve(batch.size());
            for (const auto &vb : batch) values << CaptureQueryValue(environment, vb.get_oid(), vb);
            panel.appendValues(values); delivered += batch.size(); largestBatch = qMax(largestBatch, int(batch.size()));
            longestDelivery = qMax(longestDelivery, elapsed.elapsed());
            if (!selected.isValid()) { view->setCurrentIndex(proxy->index(0, 4)); selected = view->currentIndex(); }
            if (mode == 1 && delivered >= 500) runner.cancel();
        });
        QObject::connect(&runner, &SnmpWalkAsyncRunner::completed, &loop, [&](const SnmpWalkResult &result) {
            ended = result; done = true; panel.finishQuery(); loop.quit();
        });
        heartbeat.start(1); limit.start(20000);
        check(runner.start(SnmpRequestContext(config, SnmpRequestOperation::Walk, environment),
              Oid("1.3.6.1.4.1.64994.1"), std::move(transport)), "start in-memory asynchronous Walk");
        loop.exec(); runner.wait(3000);
        // Exercise Text with actual worker deliveries, including Stop and timeout,
        // rather than only publishing a finished snapshot to the presenter.
        QEventLoop rendered; QTimer renderPoll, renderLimit; renderLimit.setSingleShot(true);
        QObject::connect(&renderPoll, &QTimer::timeout, &rendered, [&] {
            if (panel.renderedTextRows() == proxy->rowCount()) rendered.quit();
        });
        QObject::connect(&renderLimit, &QTimer::timeout, &rendered, &QEventLoop::quit);
        renderPoll.start(10); renderLimit.start(20000); rendered.exec();
        check(panel.renderedTextRows() == delivered && panel.textView()->toPlainText().contains("1.3.6.1.4.1.64994.1.1"),
              "Text renders the exact complete or partial bindings delivered by the asynchronous Walk");
        check(done && delivered == model->rowCount() && delivered == ended.objects && delivered > 0 &&
              resets == resetsBefore && insertions > insertionsBefore && largestBatch <= SnmpWalkAsyncRunner::kDeliveryChunk,
              "Walk publishes bounded inserted batches without resets or dropped values");
        check(selected.isValid() && selected.data().toString() == "1" && longestDelivery < 1500,
              "appends preserve selected indexes and each UI delivery stays within budget");
        if (mode == 0) check(ended.status == SnmpOperationStatus::Complete && delivered == 20000 && beats > 1,
                            "large Walk delivers every object while servicing the event loop");
        else if (mode == 1) check(ended.status == SnmpOperationStatus::Cancelled && delivered < 20000,
                                 "Stop cancels further requests and retains inspectable partial values");
        else check(ended.status == SnmpOperationStatus::Timeout && delivered == 200,
                   "timeout retains the exact bindings received before failure");
        const int requestsBefore = requests->load();
        view->setCurrentIndex(proxy->index(0, 4)); display->setCurrentIndex(0);
        check(inspectedOid == "1.3.6.1.4.1.64994.1.1" && inspector.contains("Raw value") &&
              requests->load() == requestsBefore, "completed and partial Walk values stay inspectable without requests");
        std::fprintf(stderr, "INFO: Walk mode %d: %d bindings, %d batches, %lld ms longest delivery\n",
                     mode, delivered, insertions-insertionsBefore, static_cast<long long>(longestDelivery));
    }
    panel.beginQuery("Next query", "1.3.6.1");
    check(model->values().isEmpty() && !model->response() && inspectedOid.isEmpty(), "new query releases old bindings and inspection");
    return failures ? 1 : 0;
}
