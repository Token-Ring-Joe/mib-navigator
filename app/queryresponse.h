#ifndef QUERYRESPONSE_H
#define QUERYRESPONSE_H

#include "mibvaluesemantics.h"
#include <QDateTime>
#include <memory>

namespace QueryResultRoles {
    enum Role { OidRole = Qt::UserRole + 1, InterpretedRole, RawRole, WarningRole,
                SearchRole, MissingRole, SortRole, IdentityRole, ProblemRole };
}

// A captured binding owns its typed SNMP++ copy and immutable interpretation context.
// Neither a parser pointer nor a model index is retained across view/profile changes.
struct SnmpTableResult;

struct QueryCapturedValue {
    Vb binding;
    MibEnvironmentPtr environment;
    QDateTime received;
};

struct QueryResultValue {
    QString object, instance, oid, syntax, type, interpreted, raw, received, warnings, time;
    QString id, problem;
    enum Origin { Received, SetReturned, SetRequested } origin = Received;
    QString index;
    std::shared_ptr<const QueryCapturedValue> source;
};

struct QueryResultTableRow {
    QString instance, index;
    QList<QueryResultValue> cells; // an empty OID denotes an unavailable cell
};

// Grid and Bindings are projections of this one immutable, in-memory response.
struct QueryTableResponse {
    QStringList columns;
    QList<QueryResultTableRow> rows;
};

QueryResultValue CaptureQueryValue(const MibEnvironmentPtr &environment, const Oid &oid,
                                  const Vb &binding,
                                  const QDateTime &received = QDateTime::currentDateTime(),
                                  QueryResultValue::Origin origin = QueryResultValue::Received);
QueryTableResponse CaptureQueryTable(const SnmpTableResult &table);
QString QueryValueInspectorHtml(const QueryResultValue &value);
QString QueryValueText(const QueryResultValue &value, bool raw);
int QueryNaturalCompare(const QString &left, const QString &right);

#endif
