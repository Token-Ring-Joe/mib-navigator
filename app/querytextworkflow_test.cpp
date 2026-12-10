#include "queryresultspanel.h"
#include "queryresultsmodel.h"
#include "snmpquerytext.h"
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QTextBrowser>
#include <QTimer>
#include <QMouseEvent>
#include <QMenu>
#include <QKeyEvent>
#include <QTextDocumentFragment>
#include <cstdio>

namespace {
class SetTransport final : public ISnmpTransport {
public:
    SnmpRequestConfig settings;
    int mode = 0, calls = 0;
    const SnmpRequestConfig &config() const override { return settings; }
    SnmpTransportResult execute(const SnmpTransportRequest &request) override {
        ++calls; SnmpTransportResult out; out.transportStatus = SNMP_CLASS_SUCCESS;
        out.status = mode == 2 ? SnmpOperationStatus::Timeout : mode == 3 ? SnmpOperationStatus::TransportFailure : SnmpOperationStatus::Success;
        if (mode == 2 || mode == 3 || mode == 5) return out;
        if (mode == 4) {
            out.pdu.set_type(sNMP_PDU_REPORT); Vb report(Oid("1.3.6.1.6.3.15.1.1.5.0")); report.set_value(1); out.pdu += report; return out;
        }
        for (int i = 0; i < request.pdu.get_vb_count(); ++i) {
            Vb vb; request.pdu.get_vb(vb, i);
            if (mode == 6) vb.set_exception_status(sNMP_SYNTAX_NOSUCHINSTANCE);
            else vb.set_value(mode == 1 ? "untrusted error echo" : "confirmed device value");
            out.pdu += vb;
        }
        if (mode == 1) {
            out.status = SnmpOperationStatus::SnmpError;
            out.snmpErrorStatus = settings.version == SnmpRequestVersion::V1 ? SNMP_ERROR_READ_ONLY : SNMP_ERROR_NOT_WRITEABLE;
            out.snmpErrorIndex = 2; out.pdu.set_error_status(out.snmpErrorStatus); out.pdu.set_error_index(2);
        }
        return out;
    }
};
}

int RunQueryTextWorkflowChecks()
{
    int failures = 0;
    const auto check = [&](bool ok, const char *message) { if (!ok) { ++failures; std::fprintf(stderr, "FAIL: %s\n", message); } };
    QueryResultsPanel panel; panel.resize(1200, 600); panel.show();
    auto *view = panel.table(); auto *proxy = qobject_cast<QSortFilterProxyModel *>(view->model());
    auto *model = qobject_cast<QueryResultsModel *>(proxy->sourceModel());
    auto *mode = panel.findChild<QComboBox *>("ResultsTableLayout");
    auto *display = panel.findChild<QComboBox *>("ResultsDisplayMode");
    auto *filter = panel.findChild<QLineEdit *>("ResultsFilter");
    const auto awaitText = [&] {
        QEventLoop loop; QTimer poll, limit; limit.setSingleShot(true);
        QObject::connect(&poll, &QTimer::timeout, &loop, [&] { if (panel.renderedTextRows() == proxy->rowCount()) loop.quit(); });
        QObject::connect(&limit, &QTimer::timeout, &loop, &QEventLoop::quit);
        poll.start(10); limit.start(20000); loop.exec();
        check(panel.renderedTextRows() == proxy->rowCount(), "Text renders all visible bindings within the deadline");
    };
    QString inspectedOid, inspector;
    QObject::connect(&panel, &QueryResultsPanel::inspectionChanged, &panel,
        [&](const QString &oid, const QString &html) { inspectedOid = oid; inspector = html; });
    MibEnvironmentNodeRecord declared; declared.name = "integerObject"; declared.baseType = MibEnvironmentBaseType::Integer32;
    MibResolvedObject resolved; resolved.node = &declared;
    Vb attempted(Oid("1.3.6.1.4.1.64994.1.0")); attempted.set_value("wrong type");
    const auto warning = CheckMibValue(resolved, attempted, true).warnings.join(' ');
    check(warning.contains("the request uses") && !warning.contains("the device sent"), "requested-value diagnostics never attribute an attempt to the device");
    for (const auto version : {SnmpRequestVersion::V1, SnmpRequestVersion::V2c, SnmpRequestVersion::V3}) {
        for (int scenario = 0; scenario < 7; ++scenario) {
            SetTransport transport; transport.settings.version = version; transport.mode = scenario;
            transport.settings.address = "192.0.2.1"; transport.settings.port = "161";
            Vb first(Oid("1.3.6.1.2.1.1.5.0")); first.set_value("requested <script> & value");
            Vb second(Oid("1.3.6.1.2.1.1.6.0")); second.set_value(OctetStr::from_hex_string("003cff26"));
            auto response = SnmpSingleOperation(SnmpRequestContext(transport.settings, SnmpRequestOperation::Set), {first, second}).execute(transport);
            const auto formatted = FormatSetResult(response, [](const Oid &oid) { return ResolveMibObject({}, oid); });
            check(response.requested.size() == 2 && formatted.rows.size() == 2 && formatted.requests == 1,
                  "SET request/formatter retain all attempted values across success, error, timeout, REPORT and empty response");
            panel.beginQuery("Set", first.get_printable_oid());
            QList<QueryResultValue> values;
            for (const auto &row : formatted.rows) {
                auto v = CaptureQueryValue(row.resolved.environment, row.oid, row.vb, QDateTime::currentDateTime(),
                    row.requestedOnly ? QueryResultValue::SetRequested : QueryResultValue::SetReturned);
                v.problem = row.problem; values << v;
            }
            panel.appendValues(values); panel.setOutcome(QTextDocumentFragment::fromHtml(formatted.statusHtml).toPlainText(), scenario != 0);
            panel.setRequestTotals(formatted.requests, formatted.objects); panel.finishQuery();
            const auto source = model->values().first().source;
            first.set_value("mutated"); response = {}; values.clear();
            view->setCurrentIndex(proxy->index(0, 4)); panel.showText(); awaitText();
            const auto text = panel.textContent();
            check(model->values().first().source == source && panel.textView()->toPlainText().contains("OID:") &&
                  text.contains("Total # of Requests = 1") && text.contains("Total # of Objects = 2"), "Text and Copy Text share typed bindings and captured request totals");
            if (scenario == 0) check(text.contains("Returned SET value") && text.contains("confirmed device value") &&
                                     model->values().first().source->binding.get_oid().len() > 0 && !panel.oidAt(0,4).isEmpty(),
                                     "successful SET displays only returned values and remains watchable");
            else check(text.contains("Requested SET value (unconfirmed)") && !text.contains("untrusted error echo") &&
                       text.contains("requested <script> & value") && panel.oidAt(0,4).isEmpty() &&
                       proxy->index(0,5).data().toString().isEmpty() && inspector.contains("not confirmed"),
                       "failed SET displays attempts distinctly, escapes markup, and cannot offer them as received Watch values");
            if (scenario == 1) check(formatted.rows[1].problem.contains("Failing binding"), "SET error-index identifies the failing requested binding");
            if (scenario != 0) check(proxy->index(0,4).data(Qt::ToolTipRole).toString().contains("Requested type:") &&
                                      !proxy->index(0,4).data(Qt::ToolTipRole).toString().contains("Received type:"),
                                      "unconfirmed SET tooltips describe the requested type without claiming a received value");
            if (version == SnmpRequestVersion::V2c && scenario == 1) {
                filter->setText("unconfirmed"); QEventLoop filtered; QTimer::singleShot(150, &filtered, &QEventLoop::quit); filtered.exec();
                check(proxy->rowCount() == 2, "filter finds the unconfirmed state shown in SET results");
                filter->clear(); QEventLoop cleared; QTimer::singleShot(150, &cleared, &QEventLoop::quit); cleared.exec();
            }
            if (scenario == 2 || scenario == 3) check(text.contains("outcome is unknown"), "missing acknowledgement does not claim the SET failed to apply");
            view->setCurrentIndex(proxy->index(1,4));
            auto *browser = panel.textView();
            const auto link = browser->document()->find("Inspect"); browser->setTextCursor(link);
            const QPoint point = browser->cursorRect(link).center() - QPoint(5,0);
            QMouseEvent press(QEvent::MouseButtonPress, QPointF(point), QPointF(browser->viewport()->mapToGlobal(point)), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QMouseEvent release(QEvent::MouseButtonRelease, QPointF(point), QPointF(browser->viewport()->mapToGlobal(point)), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(browser->viewport(), &press); QApplication::sendEvent(browser->viewport(), &release);
            check(inspectedOid == "1.3.6.1.2.1.1.5.0", "clicking a real Text link selects its received binding in Inspector");
            emit panel.textView()->anchorClicked(QUrl("binding:binding%3A2"));
            check(inspectedOid == "1.3.6.1.2.1.1.6.0", "Text Inspect links reacquire the captured binding by stable identity");
            if (scenario != 0) check(QTextDocumentFragment::fromHtml(inspector).toPlainText().simplified().contains("00 3c ff 26") &&
                                      !inspector.contains("<script>"), "Inspector preserves requested binary bytes and escapes source text");
            display->setCurrentIndex(1); awaitText(); display->setCurrentIndex(0); awaitText();
            panel.findChild<QPushButton *>("ResultsCopyText")->click();
            check(QApplication::clipboard()->text() == panel.textContent() && transport.calls == 1,
                  "value modes, inspection and Copy Text never repeat a SET");
            mode->setCurrentIndex(0); check(proxy->rowCount() == 2 && model->values().first().source == source,
                                          "returning to Bindings keeps the same captured SET values");
        }
    }
    // Sparse tables: Text is the binding projection, with decoded index information.
    Vb vb(Oid("1.3.6.1.4.1.64994.1.1")); vb.set_value(9);
    auto v = CaptureQueryValue({}, vb.get_oid(), vb); v.index = "port=1";
    panel.beginQuery("Sparse table", "1.3.6.1.4.1.64994"); panel.showTable({"count", "missing"}, {{"1", "port=1", {v,{}}}});
    const auto snapshot = model->response(); view->setCurrentIndex(proxy->index(0,1)); panel.showText(); awaitText();
    check(proxy->rowCount() == 1 && model->response() == snapshot && panel.textContent().contains("Index: port=1") &&
          !panel.textView()->toPlainText().contains("—"), "table Text retains shared storage, index decoding and only actual bindings");
    mode->setCurrentIndex(0); check(model->isGrid() && model->response() == snapshot, "Grid remains available after table Text");
    // Copy immediately after editing the filter, without processing its debounce timer.
    const auto captured = [](const char *oid, const char *text) {
        Vb vb{Oid(oid)}; vb.set_value(text); return CaptureQueryValue({}, vb.get_oid(), vb);
    };
    const auto kept = captured("1.3.6.1.4.1.64994.1.1", "kept-port");
    const auto excluded = captured("1.3.6.1.4.1.64994.1.2", "excluded-port");
    const auto status = captured("1.3.6.1.4.1.64994.2.1", "up");
    auto *copy = panel.findChild<QPushButton *>("ResultsCopyText");
    for (bool table : {false, true}) {
        panel.beginQuery("Clipboard filter", "1.3.6.1.4.1.64994");
        if (table) panel.showTable({"name", "status"}, {{"1", "port=1", {kept,status}}, {"2", "port=2", {excluded,{}}}});
        else panel.appendValues({kept, excluded});
        panel.finishQuery();
        filter->setText("kept-port"); copy->click();
        auto clipboard = QApplication::clipboard()->text();
        check(proxy->rowCount() == 1 && clipboard.contains("kept-port") && !clipboard.contains("excluded-port"),
              "Copy Text immediately applies the latest filter in both Grid and Bindings");
        if (table) check(clipboard.contains("up"), "Grid Copy Text includes all actual bindings of each matching row");
        filter->clear(); copy->click();
        check(QApplication::clipboard()->text().contains("excluded-port"), "Copy Text immediately applies a cleared filter");
        filter->setText("no matching clipboard value"); copy->click();
        check(proxy->rowCount() == 0 && !QApplication::clipboard()->text().contains("kept-port"),
              "Copy Text cannot leak stale values when the newest filter matches nothing");
        filter->clear(); copy->click(); panel.showText(); awaitText();
        filter->setText("kept-port");
        QTimer::singleShot(0, [&] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            check(menu, "Text clipboard context menu opens"); if (!menu) return;
            for (auto *action : menu->actions()) if (action->text() == "Copy results as text") {
                menu->setActiveAction(action);
                QKeyEvent key(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QApplication::sendEvent(menu, &key); return;
            }
            check(false, "Text clipboard action is present"); menu->close();
        });
        emit panel.textView()->customContextMenuRequested(QPoint(1,1));
        clipboard = QApplication::clipboard()->text();
        check(proxy->rowCount() == 1 && clipboard.contains("kept-port") && !clipboard.contains("excluded-port"),
              "Text context-menu copy also applies the newest filter before copying");
    }
    // Streamed large data: rendering is bounded and never steals a new query's UI state.
    panel.beginQuery("Large Walk", "1.3.6.1.4.1.64994"); panel.showText();
    int beats = 0; QTimer heartbeat; QObject::connect(&heartbeat, &QTimer::timeout, &panel, [&] { ++beats; }); heartbeat.start(1);
    for (int batch = 0; batch < 40; ++batch) {
        QList<QueryResultValue> values;
        for (int i = 0; i < 500; ++i) {
            const int number = batch*500+i; Vb value(Oid(QString("1.3.6.1.4.1.64994.1.%1").arg(number).toLatin1().constData()));
            value.set_value(number); values << CaptureQueryValue({}, value.get_oid(), value);
        }
        panel.appendValues(values);
    }
    QElapsedTimer render; render.start(); awaitText(); heartbeat.stop();
    check(beats > 1 && panel.textView()->toPlainText().contains("1.3.6.1.4.1.64994.1.19999"), "20000 bindings render completely while servicing the event loop");
    std::fprintf(stderr, "INFO: Text 20000 bindings: %lld ms, %d heartbeats\n", static_cast<long long>(render.elapsed()), beats);
    filter->setText("1.19999"); QEventLoop debounce; QTimer::singleShot(150, &debounce, &QEventLoop::quit); debounce.exec(); awaitText();
    check(proxy->rowCount() == 1 && panel.textView()->toPlainText().contains("1.19999"), "Text respects the same binding filter");
    panel.beginQuery("Retired render", "1.3.6.1"); panel.showText(); panel.appendValue(v);
    panel.beginQuery("Next query", "1.3.6.1"); QApplication::processEvents();
    check(panel.textView()->toPlainText().isEmpty() && panel.renderedTextRows() == 0, "queued Text work cannot repopulate a replaced response");
    return failures ? 1 : 0;
}
