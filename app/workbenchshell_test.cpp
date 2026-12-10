#include "workbenchshell.h"
#include "startupcoordinator.h"
#include "mainwindowlayout.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QGridLayout>
#include <QMainWindow>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QKeyEvent>
#include <QToolButton>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QSettings>
#include <QSplitter>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cstdio>

namespace {
int failures = 0;
void check(bool condition, const char *message)
{
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}
}

int main(int argc, char **argv)
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("MibNavigatorWorkbenchTest"));
    QCoreApplication::setApplicationName(QStringLiteral("Shell"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QTemporaryDir settingsRoot;
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsRoot.path());

    QMainWindow window;
    StartupCoordinator coordinator;
    const quint64 firstStartup = coordinator.begin();
    coordinator.advance(firstStartup, StartupState::ShellReady);
    check(coordinator.state() == StartupState::ShellReady,
          "startup coordinator did not advance current generation");
    const quint64 secondStartup = coordinator.begin();
    coordinator.advance(firstStartup, StartupState::Ready);
    check(coordinator.state() == StartupState::ShellStarting &&
          !coordinator.accepts(firstStartup),
          "startup coordinator accepted a stale generation");
    coordinator.cancel();
    coordinator.advance(secondStartup, StartupState::Ready);
    check(coordinator.state() == StartupState::Cancelling &&
          !coordinator.accepts(secondStartup),
          "startup coordinator accepted publication after cancellation");
    const QList<QRect> screens{{-2560, 0, 2560, 1392}, {0, 0, 2194, 1186},
                               {2560, 0, 1920, 1032}};
    const QRect valid(-2200, 80, 1400, 900);
    check(SafeRestoredWindowGeometry(valid, screens) == valid,
          "valid multi-monitor geometry was changed");
    check(SafeRestoredWindowGeometry({3847, -6, 1920, 1010}, screens) ==
              QRect(2560, 0, 1920, 1010),
          "partly inaccessible real-user geometry was not repaired on its monitor");
    const QRect tiny = SafeRestoredWindowGeometry({9000, 9000, 20, 20}, screens);
    check(tiny.width() >= 320 && tiny.height() >= 240 &&
          std::any_of(screens.cbegin(), screens.cend(), [&tiny](const QRect &screen) {
              return screen.contains(tiny.topLeft());
          }), "tiny/off-screen geometry was not repaired");


    const QRect bottomLost = SafeRestoredWindowGeometry({100, 1100, 1100, 760}, screens);
    check(bottomLost.bottom() <= screens[1].bottom(),
          "restored window keeps its bottom controls on screen");

    QMenu *fileMenu = window.menuBar()->addMenu("&File");
    QMenu *editMenu = window.menuBar()->addMenu("&Edit");
    QMenu *viewMenu = window.menuBar()->addMenu("&View");
    viewMenu->setObjectName("WorkbenchViewMenu");
    QMenu *mibMenu = window.menuBar()->addMenu("&MIB");
    QMenu *snmpMenu = window.menuBar()->addMenu("&SNMP");
    QMenu *settingsMenu = window.menuBar()->addMenu("Se&ttings");
    QMenu *helpMenu = window.menuBar()->addMenu("&Help");
    auto *root = new QWidget(&window);
    auto *layout = new QGridLayout(root);
    auto *header = new QWidget(root);
    auto *documents = new QTabWidget(root);
    auto *oldTreeTab = new QWidget(documents); documents->addTab(oldTreeTab, "Tree");
    WorkbenchShell::Documents pages;
    pages.library = new QWidget(documents); documents->addTab(pages.library, "Library");
    pages.editor = new QWidget(documents); documents->addTab(pages.editor, "Editor");
    pages.traps = new QWidget(documents); documents->addTab(pages.traps, "Traps");
    pages.watch = new QWidget;
    pages.macros = new QWidget;
    auto *editorContent = new QLineEdit(pages.editor);
    auto *mibTabs = new QTabWidget(pages.library);
    (new QVBoxLayout(pages.library))->addWidget(mibTabs);
    mibTabs->addTab(new QWidget, "Library");
    mibTabs->addTab(new QWidget, "Profiles");
    mibTabs->addTab(pages.editor, "Editor");
    pages.results = new QWidget;
    auto *resultContent = new QLineEdit(pages.results);
    resultContent->setObjectName("resultContent"); pages.results->setProperty("workbenchFocusTarget", QStringLiteral("resultContent"));
    auto *trapContent = new QLineEdit(pages.traps);
    trapContent->setObjectName("trapContent"); pages.traps->setProperty("workbenchFocusTarget", QStringLiteral("trapContent"));
    auto *watchContent = new QLineEdit(pages.watch);
    watchContent->setObjectName("watchContent"); pages.watch->setProperty("workbenchFocusTarget", QStringLiteral("watchContent"));
    editorContent->setObjectName("editorContent"); pages.editor->setProperty("workbenchFocusTarget", QStringLiteral("editorContent"));
    WorkbenchShell::BottomPages bottom;
    bottom.operations = new QWidget;
    bottom.log = new QWidget;
    bottom.problems = new QWidget;
    bottom.queryProblems = new QWidget;
    auto *logContent = new QLineEdit(bottom.log);
    logContent->setObjectName("logContent"); bottom.log->setProperty("workbenchFocusTarget", QStringLiteral("logContent"));
    pages.search = new QWidget(&window);
    auto *treePane = new QWidget(oldTreeTab);
    auto *tree = new QTreeView(treePane);
    (new QVBoxLayout(treePane))->addWidget(tree);
    layout->addWidget(header, 0, 0);
    layout->addWidget(documents, 1, 0);
    window.setCentralWidget(root);
    auto *inspector = new QWidget;
    auto *inspectorContent = new QLineEdit(inspector); inspectorContent->setObjectName("inspectorContent"); inspector->setProperty("workbenchFocusTarget", "inspectorContent");
    auto *problemContent = new QLineEdit(bottom.problems); problemContent->setObjectName("problemContent"); bottom.problems->setProperty("workbenchFocusTarget", "problemContent");
    auto *target = new QComboBox(header); target->setEditable(true); target->setObjectName("ConnectionTarget");
    WorkbenchShell shell(&window, root, layout, header, treePane, documents, pages, inspector, bottom, &window);
    QObject::connect(&shell, &WorkbenchShell::mibLibraryModeRequested, mibTabs, &QTabWidget::setCurrentIndex);
    shell.restorePresentationState(); window.resize(1200, 850); window.show(); QCoreApplication::processEvents();
    auto *query = window.findChild<QTabWidget *>("WorkbenchQueryDocuments");
    auto *tabs = window.findChild<QTabWidget *>("WorkbenchBottomTabs");
    auto *button = window.findChild<QToolButton *>("WorkbenchPanelToggle");
    check(documents->count() == 3 && documents->tabText(0) == "Query" && documents->indexOf(bottom.log) < 0,
          "Query, MIBs and Traps are the top-level workspaces");
    check(query->count() == 3 && query->widget(0) == pages.results && query->widget(1) == pages.watch && query->widget(2) == pages.macros,
          "Query keeps Results, Watch and Macros");
    check(tabs->count() == 5 && tabs->widget(0) == inspector && tabs->widget(1) == bottom.operations &&
          tabs->widget(2) == bottom.log && tabs->isTabVisible(2) && !tabs->isTabVisible(3) && tabs->isTabVisible(4) &&
          shell.bottomDock()->isHidden() && button->isEnabled() && !window.findChild<QAction *>("ViewBottomOutput"),
          "Inspector and Log are available in the collapsed bottom panel");
    check(shell.header()->isAncestorOf(header) && !shell.header()->isMovable() && !shell.header()->isFloatable() &&
          window.corner(Qt::BottomRightCorner) == Qt::BottomDockWidgetArea, "header and dock placement stay fixed");
    auto *queryRow = new QWidget(header); auto *search = new QLineEdit(queryRow); search->setObjectName("CollectionSearch");
    (new QHBoxLayout(queryRow))->addWidget(search); shell.setQueryControls(queryRow);
    QPointer<QWidget> keptEditor(pages.editor), keptWatch(pages.watch), keptTraps(pages.traps);
    for (int repeat = 0; repeat < 10; ++repeat) {
        shell.openDocument(pages.editor);
        check(documents->currentWidget() == pages.library && mibTabs->currentWidget() == pages.editor &&
              tabs->isTabVisible(0) && !treePane->isVisibleTo(&window), "MIBs hosts its editor and hides Query tools");
        shell.openDocument(pages.traps); shell.openDocument(pages.watch); shell.showResults();
        check(tabs->currentWidget() == inspector && treePane->isVisibleTo(&window) && queryRow->isVisibleTo(&window),
              "returning to Query restores its existing widgets");
    }
    shell.openDocument(pages.search); check(query->count() == 4 && query->currentWidget() == pages.search, "Search opens locally");
    shell.closeDocument(pages.results); check(query->count() == 4, "permanent Results cannot close");
    shell.closeDocument(pages.search); check(query->count() == 3 && keptEditor && keptWatch && keptTraps, "closing Search preserves features");
    auto *problemButton = window.findChild<QToolButton *>("WorkbenchProblemsMenu");
    check(problemButton && problemButton->isHidden(), "the connection bar hides the Problems menu with no issues");
    shell.setActivityCounts(2, 1, 2, 3); shell.setResultsNote("1 warning");
    const auto problemLinks = problemButton->menu()->actions();
    check(!problemButton->isHidden() && problemLinks.at(0)->text() == "Query problems (1)" &&
          problemLinks.at(1)->text() == "MIB profile problems (2)" &&
          problemLinks.at(2)->text() == "Background MIB problems (3)",
          "the connection bar gives each report its own count");
    bool backgroundRequested = false;
    QObject::connect(&shell, &WorkbenchShell::backgroundProblemsRequested, &window,
                     [&] { backgroundRequested = true; });
    problemLinks.at(2)->trigger();
    check(backgroundRequested && documents->currentIndex() == 0 && tabs->currentWidget() == bottom.operations,
          "the Background MIB Problems link selects Operations beside the current workspace");
    shell.showBottomPage(inspector);
    shell.setPanelExpanded(false);
    check(query->tabText(0) == "Results (1 warning)" && window.findChild<QLabel *>("WorkbenchActivityStatus")->text().contains("2 running"),
          "background counts stay visible without opening the panel");
    shell.setBottomPageVisible(bottom.problems, true);
    check(documents->currentIndex() == 0 && shell.bottomDock()->isHidden() && button->isEnabled(),
          "background report cannot navigate or open the panel");
    problemLinks.at(1)->trigger();
    check(documents->currentWidget() == pages.library && !shell.bottomDock()->isHidden() &&
          tabs->currentWidget() == bottom.problems && tabs->isTabVisible(3), "explicit Problems navigation opens its report");
    window.resizeDocks({shell.bottomDock()}, {245}, Qt::Vertical);
    QCoreApplication::processEvents();
    const int height = shell.bottomDock()->height();
    shell.showResults();
    check(!shell.bottomDock()->isHidden() && tabs->currentWidget() == inspector && !tabs->isTabVisible(3),
          "leaving MIBs keeps the panel open and selects Inspector");
    shell.savePresentationState();
    shell.setPanelExpanded(false);
    shell.restorePresentationState();
    QCoreApplication::processEvents();
    check(!shell.bottomDock()->isHidden() && tabs->currentWidget() == inspector &&
          qAbs(shell.bottomDock()->height() - height) <= 2, "restart restores the shared panel height and visibility in Query");
    shell.openDocument(pages.library);
    check(tabs->currentWidget() == bottom.problems, "MIBs remembers the chosen report tab across restart");
    button->click(); shell.savePresentationState(); shell.showResults(); shell.openDocument(pages.library);
    check(shell.bottomDock()->isHidden(), "explicit collapse stays collapsed across workspace changes");
    shell.showBottomPage(bottom.problems); shell.setBottomPageVisible(bottom.problems, false);
    check(!shell.bottomDock()->isHidden() && tabs->currentWidget() == inspector,
          "Inspector remains when the report is no longer available");
    shell.setPanelExpanded(false);
    shell.setBottomPageVisible(bottom.problems, true);
    check(shell.bottomDock()->isHidden(), "a later background report cannot reopen a collapsed panel");
    for (const QString legacy : {QString("output"), QString("results"), QString("log"), QString("operations"), QString("problems"), QString("unknown")}) {
        QSettings().setValue("workbench/panel-tab", legacy); QSettings().setValue("workbench/mib-panel-tab", legacy);
        QSettings().setValue("workbench/panel-visible", true); shell.restorePresentationState();
        QWidget *shared = legacy == "log" ? bottom.log : legacy == "operations" ? bottom.operations : inspector;
        check(QSettings().value("workbench/panel-tab").toString() == legacy && tabs->currentWidget() == shared &&
              !shell.bottomDock()->isHidden(), "restore keeps a valid shared tab and safely falls back for retired tabs");
        shell.openDocument(pages.library);
        check(tabs->currentWidget() == (legacy == "problems" ? bottom.problems : shared),
              "MIBs keeps a valid Problems choice or uses the shared tab");
    }
    shell.setBottomPageVisible(bottom.problems, false);
    QSettings().setValue("workbench/mib-panel-tab", "problems");
    QSettings().setValue("workbench/panel-visible", false);
    shell.restorePresentationState(); shell.savePresentationState();
    shell.setBottomPageVisible(bottom.problems, true);
    check(shell.bottomDock()->isHidden(), "late first report cannot open the collapsed panel");
    shell.openDocument(pages.library);
    check(tabs->currentWidget() == bottom.problems, "late initial report restores the saved MIBs tab");
    const auto focus = [&](const char *name, QWidget *expected) {
        auto *action = window.findChild<QAction *>(name); check(action, "focus action exists");
        if (action) action->trigger(); QCoreApplication::processEvents();
        check(QApplication::focusWidget() == expected, "focus action reaches current content");
    };
    window.activateWindow();
    shell.showResults(); focus("WorkbenchFocusDocument", resultContent);
    shell.openDocument(pages.watch); focus("WorkbenchFocusDocument", watchContent);
    shell.openDocument(pages.editor); focus("WorkbenchFocusDocument", editorContent);
    shell.openDocument(pages.traps); focus("WorkbenchFocusDocument", trapContent);
    focus("WorkbenchFocusInspector", inspectorContent);
    check(documents->currentWidget() == pages.traps, "Inspector focus does not navigate away from the current workspace");
    shell.showBottomPage(bottom.problems); focus("WorkbenchFocusBottom", problemContent);
    focus("WorkbenchFocusTree", tree); focus("WorkbenchGlobalSearch", search); focus("WorkbenchFocusTarget", target);
    auto *viewLog = window.findChild<QAction *>("ViewLog");
    shell.openDocument(pages.traps);
    shell.setPanelExpanded(false);
    check(viewLog, "View menu offers Log");
    if (viewLog) viewLog->trigger();
    check(documents->currentWidget() == pages.traps && !shell.bottomDock()->isHidden() &&
          tabs->currentWidget() == bottom.log, "View Log opens the panel beside the current workspace");
    focus("WorkbenchFocusBottom", logContent);
    shell.openDocument(pages.library);
    check(tabs->currentWidget() == bottom.problems, "MIBs keeps its explicit Problems preference");
    tabs->setCurrentWidget(bottom.log);
    shell.showResults();
    check(tabs->currentWidget() == bottom.log, "Log stays selected when switching workspaces");
    shell.savePresentationState();
    tabs->setCurrentWidget(inspector);
    shell.restorePresentationState();
    check(tabs->currentWidget() == bottom.log && !shell.bottomDock()->isHidden(), "the selected Log tab restores across restart");
    shell.openDocument(pages.traps);
    target->setEditText("192.0.2.1"); QKeyEvent key(QEvent::KeyPress, Qt::Key_L, Qt::ControlModifier);
    QApplication::sendEvent(&window, &key);
    check(QApplication::focusWidget() == target && target->lineEdit()->hasSelectedText() && documents->currentWidget() == pages.traps &&
          tabs->currentWidget() == bottom.log,
          "Ctrl+L focuses Target without navigating workspaces");
    auto *viewQueryProblems = window.findChild<QAction *>("ViewQueryProblems");
    check(viewQueryProblems && !tabs->isTabVisible(tabs->indexOf(bottom.queryProblems)), "Traps hides Query Problems");
    shell.setPanelExpanded(false);
    if (viewQueryProblems) viewQueryProblems->trigger();
    check(documents->currentIndex() == 0 && tabs->currentWidget() == bottom.queryProblems &&
          !shell.bottomDock()->isHidden(), "View Query Problems explicitly opens its pane");
    shell.setPanelExpanded(false);
    shell.savePresentationState();
    shell.openDocument(pages.traps);
    check(tabs->currentWidget() == bottom.log && shell.bottomDock()->isHidden(),
          "Query Problems preserves the shared tab and collapsed preference in Traps");
    shell.restorePresentationState();
    check(tabs->currentWidget() == bottom.queryProblems && shell.bottomDock()->isHidden(),
          "Query Problems selection restores without opening a collapsed panel");
    shell.showResults(); shell.treeSplitter()->setSizes({250,650}); const auto sizes = shell.treeSplitter()->sizes();
    shell.setPanelExpanded(false); shell.savePresentationState();
    shell.treeSplitter()->setSizes({550,350}); shell.setPanelExpanded(true); shell.restorePresentationState();
    check(shell.treeSplitter()->sizes() == sizes && shell.bottomDock()->isHidden(), "splitter and collapsed panel round-trip");
    QSplitter stale(Qt::Vertical); stale.addWidget(new QWidget); stale.addWidget(new QWidget);
    QSettings().setValue("workbench/tree-splitter", stale.saveState()); shell.restorePresentationState();
    check(shell.treeSplitter()->orientation() == Qt::Horizontal && !shell.treeSplitter()->childrenCollapsible(), "stale state cannot rotate the Query layout");
    QSettings().setValue("workbench/tree-splitter", QByteArray("invalid")); shell.restorePresentationState();
    check(shell.treeSplitter()->sizes().first() > 0 && shell.treeSplitter()->sizes().last() > 0, "damaged state leaves usable panes");
    check(window.menuBar()->actions().size() == 7 && fileMenu && editMenu && viewMenu && mibMenu && snmpMenu && settingsMenu && helpMenu,
          "shell reuses the existing menus");
    return failures ? 1 : 0;
}
