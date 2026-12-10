#ifndef REQUESTLOGPANEL_H
#define REQUESTLOGPANEL_H

#include <QWidget>

class QPushButton;
class QLabel;
class QLineEdit;
class QTableWidget;
class RequestLog;
struct RequestLogEntry;

// The Log tab: one row per request, newest last, with how it ended.
class RequestLogPanel : public QWidget
{
    Q_OBJECT
public:
    enum class View { Log, QueryProblems };
    explicit RequestLogPanel(RequestLog *log, QWidget *parent = nullptr, View view = View::Log);
    void focusRequest(quint64 id);

signals:
    void showRequestInLog(quint64 id);

private:
    bool includes(const RequestLogEntry &entry) const;
    void append(const RequestLogEntry &entry);
    void pruneEvictedRows();
    void updateControls();
    quint64 selectedRequestId() const;
    int rowOf(quint64 id) const;
    void fill(int row, const RequestLogEntry &entry);

    RequestLog *log;
    View view;
    QTableWidget *table;
    QLabel *hint;
    QLineEdit *filter = nullptr;
    QPushButton *copyButton;
    QPushButton *clearButton = nullptr;
};

#endif
