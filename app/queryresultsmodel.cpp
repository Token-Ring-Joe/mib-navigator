#include "queryresultsmodel.h"
#include "appearancecolors.h"
#include <QFontDatabase>

QueryResultsModel::QueryResultsModel(QObject *parent) : QAbstractTableModel(parent) {}

void QueryResultsModel::setResponse(std::shared_ptr<const QueryTableResponse> response)
{
    beginResetModel();
    snapshot = std::move(response); flatValues.clear(); bindings.clear(); warnings = 0; nextIdentity = 0;
    if (snapshot) for (int row = 0; row < snapshot->rows.size(); ++row)
        for (int column = 0; column < qMin(snapshot->columns.size(), snapshot->rows[row].cells.size()); ++column) {
            const auto &value = snapshot->rows[row].cells[column];
            if (value.oid.isEmpty()) continue;
            bindings.append({row, column});
            warnings += !value.warnings.isEmpty();
        }
    endResetModel();
}

void QueryResultsModel::setValues(const QList<QueryResultValue> &values)
{
    beginResetModel();
    snapshot.reset(); bindings.clear(); flatValues = values; warnings = 0; nextIdentity = 0;
    for (auto &value : flatValues) {
        if (value.id.isEmpty()) value.id = QStringLiteral("binding:%1").arg(++nextIdentity);
        warnings += !value.warnings.isEmpty();
    }
    endResetModel();
}

void QueryResultsModel::appendValues(const QList<QueryResultValue> &values)
{
    if (snapshot || values.isEmpty()) return;
    const int first = flatValues.size();
    beginInsertRows({}, first, first + values.size()-1);
    for (auto value : values) {
        if (value.id.isEmpty()) value.id = QStringLiteral("binding:%1").arg(++nextIdentity);
        warnings += !value.warnings.isEmpty();
        flatValues.append(std::move(value));
    }
    endInsertRows();
}

void QueryResultsModel::setGrid(bool value)
{
    if (grid == value) return;
    beginResetModel(); grid = value; endResetModel();
}

void QueryResultsModel::setRaw(bool value)
{
    if (raw == value) return;
    raw = value;
    if (rowCount() && columnCount()) emit dataChanged(index(0, 0), index(rowCount()-1, columnCount()-1));
}

int QueryResultsModel::rowCount(const QModelIndex &parent) const
{ return parent.isValid() ? 0 : !snapshot ? flatValues.size() : grid ? snapshot->rows.size() : bindings.size(); }
int QueryResultsModel::columnCount(const QModelIndex &parent) const
{ return parent.isValid() ? 0 : isGrid() ? snapshot->columns.size()+2 : 10; }

QVariant QueryResultsModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole || section < 0 || section >= columnCount()) return {};
    if (isGrid()) return section == 0 ? tr("Index") : section == columnCount()-1 ? tr("Instance") : snapshot->columns[section-1];
    const QStringList labels{tr("Object.Instance"), tr("Instance"), tr("OID"), tr("Syntax"), tr("Value"),
                             tr("Received"), tr("Warnings"), tr("Time"), tr("Type"), tr("Module")};
    return labels[section];
}

const QueryResultValue *QueryResultsModel::valueAt(const QModelIndex &index) const
{
    if (!index.isValid() || index.model() != this || index.row() >= rowCount() || index.column() >= columnCount()) return nullptr;
    if (!snapshot) return &flatValues[index.row()];
    const auto location = grid ? QPair<int, int>(index.row(), index.column()-1) : bindings[index.row()];
    if (location.second < 0 || location.second >= snapshot->columns.size() ||
        location.second >= snapshot->rows[location.first].cells.size()) return nullptr;
    const auto &value = snapshot->rows[location.first].cells[location.second];
    return value.oid.isEmpty() ? nullptr : &value;
}

QVariant QueryResultsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.row() >= rowCount() || index.column() >= columnCount()) return {};
    const bool grid = isGrid();
    const int column = index.column();
    if (grid && (column == 0 || column == columnCount()-1)) {
        const auto &row = snapshot->rows[index.row()];
        if (role == Qt::DisplayRole) return column == 0 && !row.index.isEmpty() ? row.index : row.instance;
        if (role == QueryResultRoles::SortRole) return row.instance;
        if (role == QueryResultRoles::SearchRole) return row.instance + " " + row.index;
        if (role == Qt::ToolTipRole) return tr("Instance: %1").arg(row.instance);
        return {};
    }
    const auto *value = valueAt(index);
    if (!value) {
        if (role == Qt::DisplayRole) return QStringLiteral("—");
        if (role == Qt::ToolTipRole) return tr("This instance has no value for this column.");
        if (role == QueryResultRoles::MissingRole) return true;
        return {};
    }
    if (role == QueryResultRoles::OidRole) return value->problem.isEmpty() && value->origin != QueryResultValue::SetRequested ? value->oid : QString();
    if (role == QueryResultRoles::IdentityRole) return value->id.isEmpty() ? value->oid : value->id;
    if (role == QueryResultRoles::ProblemRole) return value->problem;
    if (role == QueryResultRoles::InterpretedRole) return value->interpreted;
    if (role == QueryResultRoles::RawRole) return value->raw;
    if (role == QueryResultRoles::WarningRole) return value->warnings;
    if (role == QueryResultRoles::SearchRole)
        return QStringList{value->object, value->instance, value->oid, value->syntax, value->type,
                           value->interpreted, value->raw, value->received, value->warnings, value->time, value->problem, value->index,
                           value->origin == QueryResultValue::SetRequested ? tr("Requested (unconfirmed)")
                           : value->origin == QueryResultValue::SetReturned ? tr("Returned SET value") : QString()}.join(' ');
    if (role == Qt::ToolTipRole) return tr("OID: %1\nSyntax: %2\n").arg(value->oid, value->syntax)
        + (value->origin == QueryResultValue::SetRequested ? tr("Requested type: %1") : tr("Received type: %1")).arg(value->type)
        + tr("\nRaw value: %1").arg(value->raw) + (value->warnings.isEmpty() ? QString() : "\n" + value->warnings)
        + (value->problem.isEmpty() ? QString() : "\n" + value->problem);
    if (role == AppearanceColors::LinkInkRole) return !grid && column == 4 && value->problem.isEmpty();
    if (role == AppearanceColors::ToneRole) return !value->problem.isEmpty() ? AppearanceColors::Error : value->warnings.isEmpty() ? AppearanceColors::None : AppearanceColors::Warning;
    if (role == Qt::DecorationRole && (!value->warnings.isEmpty() || !value->problem.isEmpty()) && (grid || column == 0))
        return QApplication::style()->standardIcon(value->problem.isEmpty() ? QStyle::SP_MessageBoxWarning : QStyle::SP_MessageBoxCritical);
    if (role == Qt::FontRole && (grid || column == 1 || column == 2 || column == 4 || column == 5))
        return QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (role == QueryResultRoles::SortRole) {
        if (grid || column == 4) return value->raw;
        return data(index, Qt::DisplayRole);
    }
    if (role != Qt::DisplayRole) return {};
    if (grid || column == 4) {
        const QString shown = raw ? value->raw : value->interpreted;
        return value->origin == QueryResultValue::SetRequested ? tr("Requested (unconfirmed): %1 — %2").arg(shown, value->problem)
            : !value->problem.isEmpty() ? value->problem : shown;
    }
    const auto separator = value->object.indexOf(QStringLiteral("::"));
    const QString module = separator > 0 ? value->object.left(separator) : QString();
    const QString name = separator > 0 ? value->object.mid(separator+2) : value->object;
    switch (column) {
    case 0: return name + (value->instance.isEmpty() ? QString() : "." + value->instance);
    case 1: return value->instance;
    case 2: return value->oid;
    case 3: return value->syntax;
    case 5: return value->received;
    case 6: return value->warnings;
    case 7: return value->time;
    case 8: return value->type;
    case 9: return module;
    default: return {};
    }
}

QModelIndex QueryResultsModel::indexForOid(const QString &oid) const
{
    if (oid.isEmpty()) return {};
    if (!snapshot) {
        for (int row = 0; row < flatValues.size(); ++row) if (flatValues[row].oid == oid) return index(row, 4);
        return {};
    }
    for (int i = 0; i < bindings.size(); ++i) {
        const auto [row, column] = bindings[i];
        if (snapshot->rows[row].cells[column].oid == oid) return grid ? index(row, column+1) : index(i, 4);
    }
    return {};
}

QModelIndex QueryResultsModel::indexForIdentity(const QString &identity) const
{
    if (identity.isEmpty()) return {};
    if (snapshot) return indexForOid(identity);
    for (int row = 0; row < flatValues.size(); ++row)
        if (flatValues[row].id == identity) return index(row, 4);
    return {};
}

bool QueryResultsProxy::lessThan(const QModelIndex &left, const QModelIndex &right) const
{ return QueryNaturalCompare(left.data(QueryResultRoles::SortRole).toString(), right.data(QueryResultRoles::SortRole).toString()) < 0; }

bool QueryResultsProxy::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    if (filterRegularExpression().pattern().isEmpty()) return true;
    const auto *table = qobject_cast<const QueryResultsModel *>(sourceModel());
    const int columns = table && !table->isGrid() ? 1 : sourceModel()->columnCount(parent);
    for (int column = 0; column < columns; ++column)
        if (sourceModel()->index(row, column, parent).data(QueryResultRoles::SearchRole)
                .toString().contains(filterRegularExpression())) return true;
    return false;
}
