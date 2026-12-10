#include "workbenchshell.h"

#include <QAbstractItemView>
#include <QAction>
#include <QBoxLayout>
#include <QComboBox>
#include <QDockWidget>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <functional>

namespace {
constexpr auto splitterKey = "workbench/tree-splitter";
// New keys leave the previous always-visible panel's saved state untouched. First use of
// this layout is collapsed; an old Watch/Traps selection cannot select another page by index.
constexpr auto panelVisibleKey = "workbench/panel-visible";
constexpr auto panelTabKey = "workbench/panel-tab";
constexpr auto panelHeightKey = "workbench/panel-height";
constexpr auto mibPanelTabKey = "workbench/mib-panel-tab";
constexpr auto queryProblemsKey = "workbench/query-problems-selected";

// Reacquire visible controls when invoked; never retain an index or a hidden page's focus.
void focusContent(QWidget *page)
{
    if (!page) return;
    const QString name = page->property("workbenchFocusTarget").toString();
    if (!name.isEmpty()) {
        if (auto *control = page->findChild<QWidget *>(name); control && control->isVisible() && control->isEnabled()) {
            control->setFocus(Qt::ShortcutFocusReason);
            return;
        }
    }
    if (auto *tabs = qobject_cast<QTabWidget *>(page)) {
        focusContent(tabs->currentWidget());
        return;
    }
    for (auto *tabs : page->findChildren<QTabWidget *>()) {
        if (tabs->isVisible()) { focusContent(tabs->currentWidget()); return; }
    }
    if (auto *previous = page->focusWidget(); previous && previous != page &&
        previous->isVisible() && previous->isEnabled() && (previous->focusPolicy() & Qt::TabFocus)) {
        previous->setFocus(Qt::ShortcutFocusReason);
        return;
    }
    for (auto *child : page->findChildren<QWidget *>()) {
        if (child->isVisible() && child->isEnabled() && (child->focusPolicy() & Qt::TabFocus)) {
            child->setFocus(Qt::ShortcutFocusReason);
            return;
        }
    }
}
}

WorkbenchShell::WorkbenchShell(QMainWindow *window, QWidget *,
    QGridLayout *centralLayout, QWidget *header, QWidget *treePane, QTabWidget *workspaces,
    const Documents &pages, QWidget *inspector, const BottomPages &bottom, QObject *parent,
    QBoxLayout *connectionRow)
    : QObject(parent), mainWindow(window), workspaceTabs(workspaces), workbenchPages(pages)
{
    workspaceTabs->setObjectName(QStringLiteral("WorkbenchDocuments"));
    workspaceTabs->setDocumentMode(true);
    workspaceTabs->tabBar()->setObjectName(QStringLiteral("WorkspaceNavigation"));
    workspaceTabs->setTabsClosable(false);
    workspaceTabs->setMovable(false);
    while (workspaceTabs->count()) workspaceTabs->removeTab(0);

    queryPage = new QWidget(workspaceTabs);
    queryPage->setObjectName(QStringLiteral("WorkbenchQueryWorkspace"));
    auto *queryLayout = new QVBoxLayout(queryPage);
    queryLayout->setContentsMargins(0, 0, 0, 0);
    contentSplitter = new QSplitter(Qt::Horizontal, queryPage);
    contentSplitter->setObjectName(QStringLiteral("WorkbenchTreeSplitter"));
    contentSplitter->setChildrenCollapsible(false);
    treePane->setMinimumWidth(180);
    contentSplitter->addWidget(treePane);
    queryTabs = new QTabWidget(contentSplitter);
    queryTabs->setObjectName(QStringLiteral("WorkbenchQueryDocuments"));
    queryTabs->setDocumentMode(true);
    queryTabs->setTabsClosable(true);
    if (pages.results) {
        const int i = queryTabs->addTab(pages.results, tr("Results"));
        const auto side = static_cast<QTabBar::ButtonPosition>(queryTabs->style()->styleHint(
            QStyle::SH_TabBar_CloseButtonPosition, nullptr, queryTabs->tabBar()));
        queryTabs->tabBar()->setTabButton(i, side, nullptr);
    }
    if (pages.search) { pages.search->setParent(queryTabs); pages.search->hide(); }
    if (pages.watch) {
        const int i = queryTabs->addTab(pages.watch, tr("Watch"));
        const auto side = static_cast<QTabBar::ButtonPosition>(queryTabs->style()->styleHint(
            QStyle::SH_TabBar_CloseButtonPosition, nullptr, queryTabs->tabBar()));
        queryTabs->tabBar()->setTabButton(i, side, nullptr);
    }
    if (pages.macros) {
        const int i = queryTabs->addTab(pages.macros, tr("Macros"));
        const auto side = static_cast<QTabBar::ButtonPosition>(queryTabs->style()->styleHint(
            QStyle::SH_TabBar_CloseButtonPosition, nullptr, queryTabs->tabBar()));
        queryTabs->tabBar()->setTabButton(i, side, nullptr);
    }
    queryTabs->tabBar()->setVisible(queryTabs->count() > 1);
    connect(queryTabs, &QTabWidget::tabCloseRequested, this,
            [this](int i) { closeDocument(queryTabs->widget(i)); });
    contentSplitter->addWidget(queryTabs);
    contentSplitter->setStretchFactor(0, 0);
    contentSplitter->setStretchFactor(1, 1);
    contentSplitter->setSizes({300, 900});
    queryLayout->addWidget(contentSplitter, 1);

    const QList<std::pair<QWidget *, QString>> top{{queryPage, tr("Query")},
        {pages.library, tr("MIBs")}, {pages.traps, tr("Traps")}};
    for (const auto &[page, title] : top) {
        if (!page) continue;
        workspaceTabs->addTab(page, title);
        workspaceTitles.insert(page, title);
    }
    workspaceTabs->tabBar()->show();

    centralLayout->removeWidget(header);
    headerBar = new QToolBar(tr("Connection"), window);
    headerBar->setObjectName(QStringLiteral("WorkbenchHeaderBar"));
    headerBar->setMovable(false);
    headerBar->setFloatable(false);
    headerBar->toggleViewAction()->setVisible(false);
    headerBar->setContentsMargins(0, 0, 0, 0);
    headerBar->layout()->setContentsMargins(0, 0, 0, 0);
    headerBar->addWidget(header);
    window->addToolBar(Qt::TopToolBarArea, headerBar);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->removeWidget(workspaceTabs);
    centralLayout->addWidget(workspaceTabs, 1, 0);
    centralLayout->setRowStretch(1, 1);
    window->setCorner(Qt::BottomRightCorner, Qt::BottomDockWidgetArea);

    inspectorPage = inspector;
    problemPage = bottom.problems;
    queryProblemPage = bottom.queryProblems;
    bottomTabs = new QTabWidget(window);
    bottomTabs->setObjectName(QStringLiteral("WorkbenchBottomTabs"));
    bottomTabs->setDocumentMode(true);
    const QList<std::pair<QWidget *, QString>> lower{{inspectorPage, tr("Inspector")},
        {bottom.operations, tr("Operations")}, {bottom.log, tr("Log")}, {bottom.problems, tr("Problems")},
        {bottom.queryProblems, tr("Problems")}};
    const QStringList ids{QStringLiteral("inspector"), QStringLiteral("operations"),
        QStringLiteral("log"), QStringLiteral("problems"), QStringLiteral("query-problems")};
    for (qsizetype i = 0; i < lower.size(); ++i) {
        const auto &[page, title] = lower[i];
        if (!page) continue;
        bottomTabs->addTab(page, title);
        bottomTitles.insert(page, title);
        bottomIds.insert(page, ids[i]);
    }
    bottomPanel = new QDockWidget(tr("Panel"), window);
    bottomPanel->setObjectName(QStringLiteral("WorkbenchBottomDock"));
    bottomPanel->setAllowedAreas(Qt::BottomDockWidgetArea);
    bottomPanel->setFeatures(QDockWidget::NoDockWidgetFeatures);
    bottomPanel->setWidget(bottomTabs);
    bottomPanel->setTitleBarWidget(new QWidget(bottomPanel));
    bottomPanel->setMinimumHeight(130);
    window->addDockWidget(Qt::BottomDockWidgetArea, bottomPanel);

    auto *controls = new QWidget(header);
    controls->setObjectName(QStringLiteral("WorkbenchPanelControls"));
    auto *controlsLayout = new QHBoxLayout(controls);
    controlsLayout->setContentsMargins(4, 0, 4, 0);
    controlsLayout->setSpacing(8);
    activityStatus = new QLabel(controls);
    activityStatus->setObjectName(QStringLiteral("WorkbenchActivityStatus"));
    activityStatus->setAccessibleName(tr("Activity status"));
    controlsLayout->addWidget(activityStatus);
    problemButton = new QToolButton(controls);
    problemButton->setObjectName(QStringLiteral("WorkbenchProblemsMenu"));
    problemButton->setText(tr("Problems"));
    problemButton->setToolTip(tr("Open a problem report"));
    problemButton->setPopupMode(QToolButton::InstantPopup);
    auto *problemMenu = new QMenu(problemButton);
    problemButton->setMenu(problemMenu);
    queryProblemsLink = problemMenu->addAction(QString());
    mibProblemsLink = problemMenu->addAction(QString());
    backgroundProblemsLink = problemMenu->addAction(QString());
    connect(queryProblemsLink, &QAction::triggered, this, [this] { showBottomPage(queryProblemPage); });
    connect(mibProblemsLink, &QAction::triggered, this, [this] { showBottomPage(problemPage); });
    connect(backgroundProblemsLink, &QAction::triggered, this, &WorkbenchShell::showBackgroundProblems);
    controlsLayout->addWidget(problemButton);
    panelButton = new QToolButton(controls);
    panelButton->setObjectName(QStringLiteral("WorkbenchPanelToggle"));
    panelButton->setCheckable(true);
    controlsLayout->addWidget(panelButton);
    if (connectionRow) connectionRow->addWidget(controls);
    else headerBar->addWidget(controls);
    connect(panelButton, &QToolButton::toggled, this, &WorkbenchShell::setPanelExpanded);
    connect(bottomPanel, &QDockWidget::visibilityChanged, this, &WorkbenchShell::updatePanelControls);

    QList<QAction *> navigationActions;
    const auto focusAction = [this, window, &navigationActions](const QString &name, const QString &title,
        const QString &shortcut, const std::function<void()> &run) {
        auto *action = new QAction(title, window);
        action->setObjectName(name);
        action->setShortcut(QKeySequence(shortcut));
        window->addAction(action);
        navigationActions.append(action);
        connect(action, &QAction::triggered, this, run);
    };
    focusAction("WorkbenchFocusTree", tr("Focus MIB Tree"), "Ctrl+0", [this, treePane]() {
        workspaceTabs->setCurrentWidget(queryPage);
        if (auto *tree = treePane->findChild<QAbstractItemView *>()) tree->setFocus(Qt::ShortcutFocusReason);
    });
    focusAction("WorkbenchFocusDocument", tr("Focus Work Area"), "Ctrl+1", [this]() {
        focusContent(workspaceTabs->currentWidget() == queryPage ? queryTabs->currentWidget()
                                                                 : workspaceTabs->currentWidget());
    });
    focusAction("WorkbenchFocusInspector", tr("Focus Inspector"), "Ctrl+Alt+2", [this]() {
        showBottomPage(inspectorPage);
        focusContent(inspectorPage);
    });
    focusAction("WorkbenchFocusBottom", tr("Focus Panel"), "Ctrl+`", [this]() {
        setPanelExpanded(true);
        focusContent(bottomTabs->currentWidget());
    });
    focusAction("WorkbenchGlobalSearch", tr("Search MIBs / Go to OID"), "Ctrl+Shift+F", [this]() {
        workspaceTabs->setCurrentWidget(queryPage);
        if (auto *filter = mainWindow->findChild<QLineEdit *>(QStringLiteral("CollectionSearch"))) {
            filter->setFocus(Qt::ShortcutFocusReason); filter->selectAll();
        }
    });
    connect(bottomTabs, &QTabWidget::currentChanged, this, [this]() {
        rememberBottomPage(bottomTabs->currentWidget());
    });
    focusAction("WorkbenchFocusTarget", tr("Focus Target"), "Ctrl+L", [this]() {
        if (auto *target = mainWindow->findChild<QComboBox *>("ConnectionTarget")) {
            target->setFocus(Qt::ShortcutFocusReason);
            if (target->lineEdit()) target->lineEdit()->selectAll();
        }
    });
    buildViewMenu(window);
    view->addSeparator();
    auto *navigation = view->addMenu(tr("Keyboard Navigation"));
    navigation->setObjectName("WorkbenchKeyboardNavigation");
    navigation->addActions(navigationActions);
    connect(workspaceTabs, &QTabWidget::currentChanged, this, &WorkbenchShell::updateBottomPages);
    if (bottom.problems) setBottomPageVisible(bottom.problems, false);
    setActivityCounts(0, 0, 0, 0);
    setPanelExpanded(false);
}

void WorkbenchShell::buildViewMenu(QMainWindow *window)
{
    auto *bar = window->menuBar();
    // The main UI owns menu order; populate its View menu without creating a duplicate.
    view = bar->findChild<QMenu *>(QStringLiteral("WorkbenchViewMenu"));
    if (!view) {
        view = new QMenu(tr("&View"), bar);
        view->setObjectName(QStringLiteral("WorkbenchViewMenu"));
        const auto top = bar->actions();
        bar->insertMenu(top.size() > 1 ? top[1] : nullptr, view);
    }
    const auto add = [this](const QString &name, const QString &title, const std::function<void()> &run) {
        auto *action = view->addAction(title);
        action->setObjectName(name);
        connect(action, &QAction::triggered, this, run);
        return action;
    };
    add("ViewResults", tr("Results"), [this]() { showResults(); });
    add("ViewMibLibrary", tr("MIB Library"), [this]() { showMibLibrary(0); });
    add("ViewMibProfiles", tr("MIB Profiles"), [this]() { showMibLibrary(1); });
    add("ViewMibEditor", tr("MIB Editor"), [this]() { openDocument(workbenchPages.editor); });
    if (workbenchPages.traps)
        add("ViewTraps", tr("Traps"), [this]() { openDocument(workbenchPages.traps); });
    if (QWidget *operations = bottomIds.key(QStringLiteral("operations"))) {
        add("ViewOperations", tr("Operations"), [this, operations]() { showBottomPage(operations); });
        add("ViewBackgroundMibProblems", tr("Background MIB Problems"), [this]() { showBackgroundProblems(); });
    }
    if (QWidget *log = bottomIds.key(QStringLiteral("log")))
        add("ViewLog", tr("Log"), [this, log]() { showBottomPage(log); });
    if (queryProblemPage)
        add("ViewQueryProblems", tr("Query Problems"), [this]() { showBottomPage(queryProblemPage); });
    if (workbenchPages.watch)
        add("ViewWatch", tr("Watch"), [this]() { openDocument(workbenchPages.watch); });
    if (workbenchPages.macros)
        add("ViewMacros", tr("Query Macros"), [this]() { openDocument(workbenchPages.macros); });
    view->addSeparator();
    auto *inspectorAction = add("WorkbenchShowInspector", tr("Inspector"), [this]() {
        showBottomPage(inspectorPage);
    });
    inspectorAction->setShortcut(QKeySequence("Ctrl+Alt+I"));
    auto *panelAction = add("WorkbenchToggleBottom", tr("Show bottom panel"), [this]() {
        setPanelExpanded(bottomPanel->isHidden());
    });
    panelAction->setShortcut(QKeySequence("Ctrl+J"));
    if (problemPage) {
        auto *open = new QAction(tr("MIB Problems"), window);
        open->setObjectName(QStringLiteral("ViewBottomProblems"));
        connect(open, &QAction::triggered, this, [this]() { showBottomPage(problemPage); });
    }
}

void WorkbenchShell::openDocument(QWidget *document)
{
    if (!document) return;
    if (document == workbenchPages.editor) { showMibLibrary(2); return; }
    if (document == workbenchPages.results) { showResults(); return; }
    if (document == workbenchPages.watch || document == workbenchPages.macros) {
        workspaceTabs->setCurrentWidget(queryPage);
        queryTabs->setCurrentWidget(document);
        return;
    }
    if (document == workbenchPages.search) {
        if (queryTabs->indexOf(document) < 0) queryTabs->addTab(document, tr("Search"));
        queryTabs->tabBar()->show();
        workspaceTabs->setCurrentWidget(queryPage);
        queryTabs->setCurrentWidget(document);
    } else if (workspaceTitles.contains(document)) workspaceTabs->setCurrentWidget(document);
}

void WorkbenchShell::closeDocument(QWidget *document)
{
    if (!document || document != workbenchPages.search) return;
    const int i = queryTabs->indexOf(document);
    if (i >= 0) queryTabs->removeTab(i);
    queryTabs->tabBar()->setVisible(queryTabs->count() > 1);
}

void WorkbenchShell::showResults()
{
    workspaceTabs->setCurrentWidget(queryPage);
    if (workbenchPages.results) queryTabs->setCurrentWidget(workbenchPages.results);
}

void WorkbenchShell::setResultsNote(const QString &note)
{
    const int i = queryTabs->indexOf(workbenchPages.results);
    if (i >= 0) queryTabs->setTabText(i, note.isEmpty() ? tr("Results")
        : tr("Results (%1)").arg(note));
}

void WorkbenchShell::showMibLibrary(int mode)
{
    if (!workbenchPages.library) return;
    workspaceTabs->setCurrentWidget(workbenchPages.library);
    emit mibLibraryModeRequested(mode);
}

void WorkbenchShell::rememberBottomPage(QWidget *page)
{
    const QString id = bottomIds.value(page);
    if (id.isEmpty()) return;
    if (workspaceTabs->currentWidget() == workbenchPages.library) {
        pendingPanelId.clear();
        preferProblemsInMibs = page == problemPage;
    }
    if (workspaceTabs->currentWidget() == queryPage)
        preferProblemsInQuery = page == queryProblemPage;
    if (page != problemPage && page != queryProblemPage) sharedPanelId = id;
}

void WorkbenchShell::showBottomPage(QWidget *page)
{
    if (!bottomTitles.contains(page)) return;
    if (page == problemPage) {
        if (!workbenchPages.library) return;
        problemsAvailable = true; // explicit navigation also permits inspecting an empty report
        pendingPanelId.clear();
        preferProblemsInMibs = true;
        workspaceTabs->setCurrentWidget(workbenchPages.library);
    } else if (page == queryProblemPage) {
        workspaceTabs->setCurrentWidget(queryPage);
        preferProblemsInQuery = true;
    } else {
        rememberBottomPage(page);
    }
    setPanelExpanded(true);
}

void WorkbenchShell::setBottomPageVisible(QWidget *page, bool visible)
{
    const int i = bottomTabs->indexOf(page);
    if (i < 0) return;
    if (page != problemPage) { bottomTabs->setTabVisible(i, visible); return; }
    problemsAvailable = visible;
    if (!visible) preferProblemsInMibs = false;
    // Consume the initial report once, including an empty report. Later background
    // reports never select Problems or change the current workspace/panel visibility.
    if (pendingPanelId == QStringLiteral("problems")) {
        pendingPanelId.clear();
        preferProblemsInMibs = visible;
    }
    updateBottomPages();
}

void WorkbenchShell::updateBottomPages()
{
    const bool inMibs = workspaceTabs->currentWidget() == workbenchPages.library;
    // Qt selects a different tab when hiding the current one. That is presentation,
    // not user navigation, and must not overwrite the shared selection.
    const QSignalBlocker blocked(bottomTabs);
    const int problemsIndex = bottomTabs->indexOf(problemPage);
    if (problemsIndex >= 0) bottomTabs->setTabVisible(problemsIndex, inMibs && problemsAvailable);
    const bool inQuery = workspaceTabs->currentWidget() == queryPage;
    const int queryProblemsIndex = bottomTabs->indexOf(queryProblemPage);
    if (queryProblemsIndex >= 0) bottomTabs->setTabVisible(queryProblemsIndex, inQuery);
    QString wanted = sharedPanelId;
    if (inMibs && preferProblemsInMibs && problemsAvailable) wanted = QStringLiteral("problems");
    if (inQuery && preferProblemsInQuery && queryProblemsIndex >= 0) wanted = QStringLiteral("query-problems");
    int fallback = -1;
    for (int i = 0; i < bottomTabs->count(); ++i) {
        if (!bottomTabs->isTabVisible(i)) continue;
        if (fallback < 0) fallback = i;
        if (bottomIds.value(bottomTabs->widget(i)) == wanted) {
            bottomTabs->setCurrentIndex(i);
            fallback = i; break;
        }
    }
    if (fallback >= 0) bottomTabs->setCurrentIndex(fallback);
    const bool available = fallback >= 0;
    if (!available && !bottomPanel->isHidden()) panelHeight = bottomPanel->height();
    bottomPanel->setVisible(available && panelExpanded);
    updatePanelControls();
}

void WorkbenchShell::setBottomPageNote(QWidget *page, const QString &note)
{
    const int i = bottomTabs->indexOf(page);
    if (i < 0) return;
    const QString title = note.isEmpty() ? bottomTitles.value(page)
        : QStringLiteral("%1 (%2)").arg(bottomTitles.value(page), note);
    if (bottomTabs->tabText(i) != title) bottomTabs->setTabText(i, title);
}

void WorkbenchShell::setQueryControls(QWidget *controls)
{
    if (!controls) return;
    controls->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    qobject_cast<QVBoxLayout *>(queryPage->layout())->insertWidget(0, controls);
    controls->show(); // Reparenting a previously hidden child must not leave Query controls hidden.
}

bool WorkbenchShell::isFullPage() const
{
    return workspaceTabs->currentWidget() != queryPage;
}

void WorkbenchShell::setPanelExpanded(bool expanded)
{
    if (!bottomPanel->isHidden()) panelHeight = bottomPanel->height();
    panelExpanded = expanded;
    updateBottomPages();
    if (expanded) mainWindow->resizeDocks({bottomPanel},
        {qBound(130, panelHeight, qMax(130, mainWindow->height() - 200))}, Qt::Vertical);
    updatePanelControls();
}

void WorkbenchShell::updatePanelControls()
{
    const bool expanded = !bottomPanel->isHidden();
    bool available = false;
    for (int i = 0; i < bottomTabs->count(); ++i) available |= bottomTabs->isTabVisible(i);
    const QSignalBlocker blocked(panelButton);
    panelButton->setEnabled(available);
    panelButton->setChecked(expanded);
    const QString text = expanded ? tr("Hide bottom panel") : tr("Show bottom panel");
    panelButton->setText(tr("Panel"));
    panelButton->setAccessibleName(tr("Bottom panel"));
    panelButton->setToolTip(text);
    if (auto *action = mainWindow->findChild<QAction *>("WorkbenchToggleBottom")) { action->setText(text); action->setEnabled(available); }
    if (auto *action = mainWindow->findChild<QAction *>("WorkbenchFocusBottom")) action->setEnabled(available);
}

void WorkbenchShell::showBackgroundProblems()
{
    emit backgroundProblemsRequested();
    showBottomPage(bottomIds.key(QStringLiteral("operations")));
}

void WorkbenchShell::setActivityCounts(int running, int queryProblems, int mibProblems, int backgroundProblems)
{
    const auto setLink = [](QAction *link, const QString &title, int count, bool available) {
        link->setText(title.arg(count));
        link->setEnabled(available && count > 0);
    };
    setLink(queryProblemsLink, tr("Query problems (%1)"), queryProblems, queryProblemPage != nullptr);
    setLink(mibProblemsLink, tr("MIB profile problems (%1)"), mibProblems, problemPage != nullptr);
    setLink(backgroundProblemsLink, tr("Background MIB problems (%1)"), backgroundProblems,
            bottomIds.key(QStringLiteral("operations")) != nullptr);
    const bool hasProblems = queryProblemsLink->isEnabled() || mibProblemsLink->isEnabled() ||
        backgroundProblemsLink->isEnabled();
    problemButton->setVisible(hasProblems);
    activityStatus->setVisible(running > 0 || !hasProblems);
    activityStatus->setText(running > 0 ? tr("%1 running").arg(running) : tr("Idle"));
    activityStatus->setToolTip(tr("Running queries and background MIB work"));
}

void WorkbenchShell::restorePresentationState()
{
    QSettings settings;
    showResults();
    headerBar->show();
    mainWindow->setCorner(Qt::BottomRightCorner, Qt::BottomDockWidgetArea);
    const auto state = settings.value(splitterKey).toByteArray();
    if (!state.isEmpty() && !contentSplitter->restoreState(state)) contentSplitter->setSizes({300, 900});
    // Old or damaged state must not turn the horizontal Query layout vertical.
    contentSplitter->setOrientation(Qt::Horizontal);
    contentSplitter->setChildrenCollapsible(false);
    // Temporarily collapse so an already visible dock cannot override the saved height.
    setPanelExpanded(false);
    panelHeight = qBound(130, settings.value(panelHeightKey, 300).toInt(), 10000);
    pendingPanelId.clear();
    const QString legacy = settings.value(panelTabKey).toString();
    const QString wanted = settings.value(mibPanelTabKey, legacy).toString();
    sharedPanelId = legacy != QStringLiteral("problems") && legacy != QStringLiteral("query-problems") && bottomIds.key(legacy)
        ? legacy : QStringLiteral("inspector");
    preferProblemsInQuery = queryProblemPage && settings.value(queryProblemsKey, false).toBool();
    preferProblemsInMibs = wanted == QStringLiteral("problems") && problemsAvailable;
    if (problemPage && wanted == QStringLiteral("problems") && !problemsAvailable)
        pendingPanelId = wanted;
    setPanelExpanded(settings.value(panelVisibleKey, false).toBool());
}

void WorkbenchShell::savePresentationState() const
{
    QSettings settings;
    settings.setValue(splitterKey, contentSplitter->saveState());
    settings.setValue(panelVisibleKey, panelExpanded);
    settings.setValue(panelHeightKey, bottomPanel->isHidden() ? panelHeight : bottomPanel->height());
    settings.setValue(panelTabKey, sharedPanelId);
    settings.setValue(queryProblemsKey, preferProblemsInQuery);
    settings.setValue(mibPanelTabKey, preferProblemsInMibs || !pendingPanelId.isEmpty()
        ? QStringLiteral("problems") : sharedPanelId);
}
