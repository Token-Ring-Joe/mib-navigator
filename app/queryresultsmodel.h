#ifndef QUERYRESULTSMODEL_H
#define QUERYRESULTSMODEL_H

#include "queryresponse.h"
#include <QAbstractTableModel>
#include <QSortFilterProxyModel>

// Presentation model only. Switching projection never executes an SNMP operation.
class QueryResultsModel final : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit QueryResultsModel(QObject *parent = nullptr);
    void setResponse(std::shared_ptr<const QueryTableResponse> response);
    void setValues(const QList<QueryResultValue> &values);
    void appendValues(const QList<QueryResultValue> &values);
    bool isTableResponse() const { return bool(snapshot); }
    // Borrow only until the next insertion/reset; published bindings themselves are immutable.
    const QList<QueryResultValue> &values() const { return flatValues; }
    void setGrid(bool grid);
    bool isGrid() const { return snapshot && grid; }
    void setRaw(bool raw);
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    const QueryResultValue *valueAt(const QModelIndex &index) const;
    QModelIndex indexForOid(const QString &oid) const;
    QModelIndex indexForIdentity(const QString &identity) const;
    int warningCount() const { return warnings; }
    const std::shared_ptr<const QueryTableResponse> &response() const { return snapshot; }
private:
    std::shared_ptr<const QueryTableResponse> snapshot;
    QList<QueryResultValue> flatValues;
    quint64 nextIdentity = 0;
    QList<QPair<int, int>> bindings; // locations in snapshot, never value copies
    bool grid = true, raw = false;
    int warnings = 0;
};

class QueryResultsProxy final : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
};

#endif
