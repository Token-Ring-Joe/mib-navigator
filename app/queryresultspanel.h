#ifndef QUERYRESULTSPANEL_H
#define QUERYRESULTSPANEL_H

#include "queryresponse.h"
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QTabBar;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QTableView;
class QueryResultsModel;
class QueryResultsProxy;
class QTextBrowser;
class QStackedWidget;
class QTimer;

struct QueryResultGroup {
    QString id, name, status;
    QList<QueryResultValue> values;      // flat group: one row per object/value
    bool isTable = false;                // table group: one grid with a column per object
    QStringList columns;
    QList<QueryResultTableRow> rows;
};

class QueryResultsPanel : public QWidget
{
    Q_OBJECT
public:
    enum Role { OidRole = QueryResultRoles::OidRole, InterpretedRole, RawRole, WarningRole,
                SearchRole, MissingRole, SortRole, IdentityRole, ProblemRole };
    explicit QueryResultsPanel(QWidget *parent = nullptr);
    void addControl(QWidget *widget);
    void beginQuery(const QString &object, const QString &oid);
    void appendValue(const QueryResultValue &value);
    void appendValues(const QList<QueryResultValue> &values);
    void showTable(const QStringList &columns, const QList<QueryResultTableRow> &rows);
    void finishQuery();
    void beginGroups(const QString &name, const QString &captured);
    void updateGroups(const QList<QueryResultGroup> &groups, const QString &status, bool failed = false);
    QTableView *table() const { return results; }
    QTableView *tableView() const { return results; }
    QTableView *activeView() const { return results; }
    bool isTableResult() const;
    QString oidAt(int row, int column) const;
    QList<QStringList> csvRecords() const;
    int warningCount() const { return warnings; }
    QString textContent() const;
    void setOutcome(const QString &text, bool failed);
    void setRequestTotals(int requests, int objects);
    void showText();
    QTextBrowser *textView() const { return text; }
    int renderedTextRows() const { return textRows; }
signals:
    void queryStarted();
    void watchRequested(const QString &oid);
    void warningsChanged(int count);
    void inspectionChanged(const QString &oid, const QString &html, bool activate);
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
private:
    void updateDisplay();
    void filterRows();
    void updateSummary();
    void showColumnMenu(const QPoint &position);
    void showValueMenu(const QPoint &position);
    void showGroup();
    void showResponse(QueryResultGroup group);
    void changeTableLayout();
    void configureView();
    void fitGridColumns();
    QString headerKey() const;
    void inspectCell(bool activate = false);
    void restoreSelection(const QString &identity);
    bool isText() const;
    void rebuildText();
    void renderTextBatch();
    QString textHeading() const;
    QHBoxLayout *controls;
    QTableView *results;
    QueryResultsModel *responseModel;
    QueryResultsProxy *responseProxy;
    QComboBox *tableLayout;
    QTextBrowser *text;
    QStackedWidget *views;
    QTimer *textTimer;
    int textRows = 0;
    QString outcome;
    int requestTotal = -1, objectTotal = -1;
    QHash<QString, bool> groupText;
    QString shownGroupId;
    QHash<QString, bool> groupGrid;
    QHash<QString, QByteArray> tableHeaders;
    bool changingTable = false;
    QLabel *summary;
    QLabel *groupContext, *groupStatus;
    QComboBox *groupSelector;   // holds the group list; the tabs below are what the user sees
    QTabBar *groupTabs;
    QList<QueryResultGroup> groups;
    QLineEdit *filter;
    QComboBox *display;
    QElapsedTimer elapsed;
    QString queryObject, queryOid;
    qint64 finishedMs = -1;
    int warnings = 0, layoutGeneration = 0;
    QHash<QString, bool> flatVisibility, tableVisibility;
};
#endif
