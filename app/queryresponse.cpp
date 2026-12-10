#include "queryresponse.h"
#include "inspectorlayout.h"
#include "snmptableoperation.h"
#include <QByteArray>
#include <QTextDocument>

// Compare decimal components without floating point (Counter64 can exceed 2^53).
int QueryNaturalCompare(const QString &a, const QString &b)
{
    const auto numeric = [](const QString &text) {
        if (text.isEmpty()) return false;
        const auto parts = (text.startsWith('-') ? text.mid(1) : text).split('.');
        for (const auto &part : parts) {
            if (part.isEmpty()) return false;
            for (const QChar ch : part) if (ch < QLatin1Char('0') || ch > QLatin1Char('9')) return false;
        }
        return !text.startsWith('-') || parts.size() == 1;
    };
    const bool numericA = numeric(a), numericB = numeric(b);
    if (numericA != numericB) return numericA ? -1 : 1;
    if (!numericA) return QString::localeAwareCompare(a, b);
    const bool negativeA = a.startsWith('-'), negativeB = b.startsWith('-');
    if (negativeA != negativeB) return negativeA ? -1 : 1;
    const auto partsA = (negativeA ? a.mid(1) : a).split('.');
    const auto partsB = (negativeB ? b.mid(1) : b).split('.');
    int comparison = 0;
    for (int i = 0; i < qMin(partsA.size(), partsB.size()); ++i) {
        auto left = partsA[i], right = partsB[i];
        while (left.size() > 1 && left.startsWith('0')) left.remove(0, 1);
        while (right.size() > 1 && right.startsWith('0')) right.remove(0, 1);
        comparison = left.size() < right.size() ? -1 : left.size() > right.size() ? 1 : QString::compare(left, right);
        if (comparison) break;
    }
    if (!comparison) comparison = partsA.size() < partsB.size() ? -1 : partsA.size() > partsB.size() ? 1 : 0;
    return negativeA ? -comparison : comparison;
}

QueryResultValue CaptureQueryValue(const MibEnvironmentPtr &environment, const Oid &oid,
                                  const Vb &binding, const QDateTime &received, QueryResultValue::Origin origin)
{
    QueryResultValue value;
    value.origin = origin;
    const auto resolved = ResolveMibObject(environment, oid);
    value.oid = QString::fromLatin1(oid.get_printable());
    value.object = resolved.node && !resolved.node->qualifiedName.isEmpty() ? resolved.node->qualifiedName
        : resolved.node ? resolved.node->name : value.oid;
    value.instance = resolved.instanceSuffix.join('.');
    value.syntax = resolved.node ? (!resolved.node->syntaxName.isEmpty() ? resolved.node->syntaxName : resolved.node->typeId)
        : SnmpSyntaxName(binding.get_syntax());
    const auto check = CheckMibValue(resolved, binding, origin == QueryResultValue::SetRequested);
    value.type = check.receivedType; value.raw = check.rawValue;
    value.interpreted = RenderMibValue(resolved, binding);
    value.received = check.rawValue == check.receivedType ? check.receivedType
        : QStringLiteral("%1: %2").arg(check.receivedType, check.rawValue);
    // Attempts have no received-value metadata, even if an error PDU echoed them.
    if (origin == QueryResultValue::SetRequested) value.received.clear();
    value.warnings = check.warnings.join(QStringLiteral("  "));
    value.time = received.toString(QStringLiteral("HH:mm:ss.zzz"));
    value.source = std::make_shared<const QueryCapturedValue>(QueryCapturedValue{binding, environment, received});
    return value;
}

QueryTableResponse CaptureQueryTable(const SnmpTableResult &table)
{
    QueryTableResponse response;
    const auto captured = QDateTime::currentDateTime();
    for (const auto &column : table.columns) response.columns << column.name;
    response.rows.reserve(table.rows.size());
    for (const auto &row : table.rows) {
        QueryResultTableRow result; result.instance = row.instance; result.index = row.indexText;
        for (int column = 0; column < table.columns.size(); ++column) {
            if (column >= row.cells.size() || !row.cells[column].available) result.cells.append(QueryResultValue{});
            else {
                auto value = CaptureQueryValue(table.environment, row.cells[column].varbind.get_oid(), row.cells[column].varbind, captured);
                value.index = row.indexText; result.cells.append(std::move(value));
            }
        }
        response.rows.append(std::move(result));
    }
    return response;
}

QString QueryValueInspectorHtml(const QueryResultValue &value)
{
    const QString origin = value.origin == QueryResultValue::SetRequested ? QObject::tr("Requested SET value — not confirmed by the device.")
        : value.origin == QueryResultValue::SetReturned ? QObject::tr("Value returned by SET — MIB context captured with this response.")
        : value.problem.isEmpty() ? QObject::tr("Received value — MIB context captured with this response.") : QObject::tr("Unavailable read");
    const QString heading = QStringLiteral("<h3>%1</h3>").arg(value.object.toHtmlEscaped());
    const QString table = QStringLiteral("<table cellpadding=\"2\" cellspacing=\"0\">");
    QString binding = QStringLiteral("<p style=\"margin-top: 0px\">%1</p>").arg(origin.toHtmlEscaped()) + table;
    QString definition;
    const auto row = [](QString &column, const QString &name, const QString &text) {
        if (!text.isEmpty()) column += QStringLiteral("<tr><td valign=\"top\"><b>%1:</b></td><td>%2</td></tr>")
            .arg(name.toHtmlEscaped(), Qt::convertFromPlainText(text));
    };
    row(binding, QObject::tr("OID"), value.oid);
    row(binding, value.origin == QueryResultValue::SetRequested ? QObject::tr("Requested type") : QObject::tr("Received type"), value.type);
    row(binding, QObject::tr("Index"), value.index);
    row(binding, QObject::tr("Interpreted value"), value.interpreted);
    row(binding, QObject::tr("Raw value"), value.raw);
    row(binding, QObject::tr("Warnings"), value.warnings);
    row(binding, QObject::tr("Problem"), value.problem);
    if (value.source) {
        row(binding, QObject::tr("Captured"), value.source->received.toString(Qt::ISODateWithMs));
        OctetStr bytes;
        if (value.source->binding.get_syntax() == sNMP_SYNTAX_OCTETS &&
            value.source->binding.get_value(bytes) == SNMP_CLASS_SUCCESS) {
            const QByteArray octets(reinterpret_cast<const char *>(bytes.data()), bytes.len());
            row(binding, QObject::tr("Hexadecimal octets"), octets.isEmpty() ? QObject::tr("(empty)")
                : QString::fromLatin1(octets.toHex(' ')));
        }
        const auto resolved = ResolveMibObject(value.source->environment, value.source->binding.get_oid());
        if (const auto *node = resolved.node) {
            definition = QStringLiteral("<p style=\"margin-top: 0px\"><b>%1</b></p>")
                .arg(QObject::tr("MIB definition").toHtmlEscaped());
            if (!node->description.isEmpty()) definition += Qt::convertFromPlainText(node->description);
            definition += table;
            row(definition, QObject::tr("Module"), node->moduleIdentity);
            row(definition, QObject::tr("Syntax"), node->syntaxName.isEmpty() ? node->typeId : node->syntaxName);
            QString access;
            switch (node->access) {
            case MibEnvironmentAccess::NotAccessible: access = "not-accessible"; break;
            case MibEnvironmentAccess::Notify: access = "notify"; break;
            case MibEnvironmentAccess::ReadOnly: access = "read-only"; break;
            case MibEnvironmentAccess::ReadWrite: {
                const auto *entry = resolved.environment->nodeByOid(node->rowOid);
                access = entry && entry->creatable ? "read-create" : "read-write"; break;
            }
            case MibEnvironmentAccess::NotImplemented: access = "not-implemented"; break;
            case MibEnvironmentAccess::Install: access = "install"; break;
            case MibEnvironmentAccess::InstallNotify: access = "install-notify"; break;
            case MibEnvironmentAccess::ReportOnly: access = "report-only"; break;
            case MibEnvironmentAccess::EventOnly: access = "event-only"; break;
            default: break;
            }
            row(definition, QObject::tr("Access"), access);
            row(definition, QObject::tr("Display hint"), node->displayHint);
            row(definition, QObject::tr("Units"), node->units);
            QStringList constraints;
            const auto number = [](const MibEnvironmentValue &v) {
                return !v.canonicalText.isEmpty() ? v.canonicalText
                    : v.isSigned ? QString::number(v.signedValue) : QString::number(v.unsignedValue);
            };
            for (const auto &range : node->constraints)
                constraints << QStringLiteral("%1%2 .. %3")
                    .arg(range.isSizeConstraint ? QObject::tr("Size: ") : QString(),
                         number(range.minimum), number(range.maximum));
            row(definition, QObject::tr("Range / size"), constraints.join('\n'));
            QStringList names;
            for (const auto &named : node->namedValues)
                names << QStringLiteral("%1 (%2)").arg(named.name, number(named.value));
            row(definition, QObject::tr("Values"), names.join('\n'));
            definition += QStringLiteral("</table>");
            if (!node->reference.isEmpty()) definition += QStringLiteral("<p><b>%1</b></p>%2")
                .arg(QObject::tr("Reference").toHtmlEscaped(), Qt::convertFromPlainText(node->reference));
        } else {
            definition = QStringLiteral("<p style=\"margin-top: 0px\">%1</p>")
                .arg(QObject::tr("No definition in the captured MIB context.").toHtmlEscaped());
        }
    }
    return heading + InspectorColumns(binding + QStringLiteral("</table>"), definition, 50);
}

QString QueryValueText(const QueryResultValue &value, bool raw)
{
    QStringList lines;
    lines << (value.object + (value.instance.isEmpty() ? QString() : "." + value.instance));
    lines << QObject::tr("OID: %1").arg(value.oid);
    const QString label = value.origin == QueryResultValue::SetRequested ? QObject::tr("Requested SET value (unconfirmed)")
        : value.origin == QueryResultValue::SetReturned ? QObject::tr("Returned SET value") : QObject::tr("Value");
    if (value.source || value.problem.isEmpty())
        lines << QStringLiteral("%1 [%2]: %3").arg(label, value.type, raw ? value.raw : value.interpreted);
    if (!value.index.isEmpty()) lines << QObject::tr("Index: %1").arg(value.index);
    if (!value.warnings.isEmpty()) lines << QObject::tr("Warnings: %1").arg(value.warnings);
    if (!value.problem.isEmpty()) lines << QObject::tr("Problem: %1").arg(value.problem);
    return lines.join('\n');
}
