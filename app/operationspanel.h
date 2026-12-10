#ifndef OPERATIONSPANEL_H
#define OPERATIONSPANEL_H

#include "mibactivity.h"

#include <QDateTime>
#include <QList>
#include <QWidget>
#include <QStringList>
#include <functional>

class QAction;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class RequestLog;

class OperationsPanel final : public QWidget
{
    Q_OBJECT
public:
    OperationsPanel(RequestLog *log, QAction *stop, QWidget *parent = nullptr);
    void setActiveOperation(const QString &description);
    void setBackgroundTasks(const QStringList &tasks);
    void addBackgroundCompletion(const MibTaskCompletion &completion);
    int backgroundProblemCount() const;
    void showBackgroundProblems();
    void setRetryHandlers(std::function<QString(const MibTaskRetry &)> blockReason,
                          std::function<void(const MibTaskRetry &)> retryTask);

signals:
    void backgroundHistoryChanged();

private:
    void refreshRecentRequests();
    void refreshBackgroundHistory(bool preserveSelection = false);
    void appendHistoryRow(const QStringList &cells, int tone, quint64 recordId = 0);
    MibTaskRetry selectedRetry() const;
    void updateRetry();

    enum HistoryKind { Queries, BackgroundWork, BackgroundProblems };
    struct BackgroundEntry {
        QDateTime finished;
        MibTaskCompletion completion;
        quint64 id;
    };
    QList<BackgroundEntry> backgroundHistory;
    quint64 nextBackgroundId = 1;
    std::function<QString(const MibTaskRetry &)> retryBlockReason;
    std::function<void(const MibTaskRetry &)> retryTask;
    QComboBox *historyKind;
    QPushButton *retryButton;

    RequestLog *log;
    QLabel *active;
    QLabel *background;
    QLabel *recentHeading;
    QTableWidget *recent;
};

#endif
