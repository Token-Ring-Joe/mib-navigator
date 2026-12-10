#ifndef WORKBENCHSHELL_H
#define WORKBENCHSHELL_H

#include <QHash>
#include <QList>
#include <QObject>

class QAction;
class QBoxLayout;
class QDockWidget;
class QGridLayout;
class QLabel;
class QMainWindow;
class QMenu;
class QSplitter;
class QTabWidget;
class QToolBar;
class QToolButton;
class QWidget;

// Permanent workspaces own the existing feature widgets. The shared bottom panel is
// presentation only: hiding it or changing workspaces never changes operation lifetimes.
class WorkbenchShell final : public QObject
{
    Q_OBJECT
public:
    struct Documents {
        QWidget *results = nullptr;
        QWidget *library = nullptr; // contains Library | Profiles | Editor
        QWidget *editor = nullptr;
        QWidget *search = nullptr;
        QWidget *traps = nullptr;
        QWidget *watch = nullptr; // permanent local Query tab
        QWidget *macros = nullptr; // offline definitions; execution is owned outside the widget
    };
    struct BottomPages {
        QWidget *operations = nullptr; // foreground SNMP activity
        QWidget *log = nullptr; // shared request history
        QWidget *problems = nullptr; // shown only while the MIBs workspace is active
        QWidget *queryProblems = nullptr; // foreground request problems in Query
    };

    WorkbenchShell(QMainWindow *window, QWidget *centralRoot, QGridLayout *centralLayout,
                   QWidget *header, QWidget *treePane, QTabWidget *workspaces,
                   const Documents &pages, QWidget *inspector, const BottomPages &bottom,
                   QObject *parent = nullptr, QBoxLayout *connectionRow = nullptr);

    void openDocument(QWidget *document);
    void closeDocument(QWidget *document); // only the optional Search page can close
    void showResults();
    void setResultsNote(const QString &note);
    void showBottomPage(QWidget *page); // explicit user navigation opens the shared panel
    void setBottomPageNote(QWidget *page, const QString &note);
    void setBottomPageVisible(QWidget *page, bool visible);
    void showMibLibrary(int mode); // 0 Library, 1 Profiles, 2 Editor
    void setPanelExpanded(bool expanded);
    bool isPanelExpanded() const { return panelExpanded; }
    void setActivityCounts(int running, int queryProblems, int mibProblems, int backgroundProblems);
    void setQueryControls(QWidget *controls);
    bool isFullPage() const;
    void restorePresentationState();
    void savePresentationState() const;

    QDockWidget *bottomDock() const { return bottomPanel; }
    QSplitter *treeSplitter() const { return contentSplitter; }
    QMenu *viewMenu() const { return view; }
    QToolBar *header() const { return headerBar; }

signals:
    void mibLibraryModeRequested(int mode);
    void backgroundProblemsRequested();

private:
    void buildViewMenu(QMainWindow *window);
    void showBackgroundProblems();
    void updatePanelControls();
    void updateBottomPages();
    void rememberBottomPage(QWidget *page);

    QMainWindow *mainWindow;
    QTabWidget *workspaceTabs;
    QTabWidget *queryTabs;
    QWidget *queryPage;
    Documents workbenchPages;
    QHash<QWidget *, QString> workspaceTitles;
    QHash<QWidget *, QString> bottomTitles;
    QHash<QWidget *, QString> bottomIds;
    QSplitter *contentSplitter;
    QWidget *inspectorPage;
    QDockWidget *bottomPanel;
    QTabWidget *bottomTabs;
    QToolBar *headerBar;
    QToolButton *panelButton;
    QLabel *activityStatus;
    QToolButton *problemButton;
    QAction *queryProblemsLink;
    QAction *mibProblemsLink;
    QAction *backgroundProblemsLink;
    QMenu *view = nullptr;
    int panelHeight = 300;
    QWidget *problemPage = nullptr; // owned by bottomTabs
    QWidget *queryProblemPage = nullptr; // owned by bottomTabs
    bool problemsAvailable = false;
    bool panelExpanded = false;
    QString sharedPanelId = QStringLiteral("inspector");
    bool preferProblemsInMibs = false;
    bool preferProblemsInQuery = false;
    QString pendingPanelId; // wait for the initial MIB report before restoring Problems
};

#endif
