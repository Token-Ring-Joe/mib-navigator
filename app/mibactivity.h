#ifndef MIBACTIVITY_H
#define MIBACTIVITY_H

#include <QString>

// Result published by the component that owns the task. Operations retains a
// short session history of these outcomes without changing the task lifecycle.
enum class MibTaskOutcome { Completed, Issues, Failed, Cancelled, Superseded };
enum class MibRetryAction { None, CheckDependencies, RefreshIanaCatalog };

struct MibTaskRetry {
    MibRetryAction action = MibRetryAction::None;
    QString libraryRoot;
};

struct MibTaskCompletion {
    QString task;
    QString subject;
    MibTaskOutcome outcome;
    QString detail;
    MibTaskRetry retry{};
};

#endif
