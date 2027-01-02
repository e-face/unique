#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "appsettings.h"
#include "workertypes.h"
//----------------------------------------------
#include <QIcon>
#include <QJsonArray>
#include <QList>
#include <QMap>
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QtGlobal>

class ChatSession;
struct ProjectUiState;
struct OpenProject;
class ComposerInput;
class ConversationWidget;
class GraphThumb;
class QDockWidget;
class QTabBar;
class DockTitleBar;
class QListWidget;
class JournalWidget;
class ProjectTreeDock;
class ProjectContext;
class ProjectWorkspace;
class QAction;
class QCheckBox;
class DebugWindow;
class HelpWindow;
class QCloseEvent;
class QEvent;
class QMenu;
class QMenuBar;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QShowEvent;
class QTabWidget;
class QThread;
class QTimer;
class QToolButton;
class SessionTabBar;
class SessionTabWidget;
class SettingsPage;
class TeamSchemaDialog;
class UpdateChecker;
class Worker;
class WorkerGraphWidget;
class WorkerManager;

//----------------------------------------------

/**
 * @brief Main window: chats and the worker schema of the current project.
 *
 * Work happens only inside an opened or created project.
 * Chats are saved in that directory's ___project___. At startup
 * no project is opened; it is chosen from the File menu.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = 0);
    virtual ~MainWindow();

    void beginStatusProgress(QString title, int total);
    void updateStatusProgress(int current, int total, QString detail = QString(),
                              bool showCounts = true);
    void endStatusProgress(QString readyMessage = QString());

protected:
    virtual void closeEvent(QCloseEvent *event);
    virtual void showEvent(QShowEvent *event);
    virtual void changeEvent(QEvent *event);
    virtual bool eventFilter(QObject *watched, QEvent *event);
#ifdef Q_OS_WIN
    virtual bool nativeEvent(const QByteArray &eventType, void *message, long *result);
#endif

private slots:
    void sltActiveProjectContextChanged(ProjectContext *context);
    void sltClear();
    void sltResetWorkspace();
    void sltOpenProject();
    void sltOpenProjectFromMenu();
    void sltCloseProject();
    void sltNewProjectDirectory();
    void sltNewProjectExisting();
    void sltNewBlitzProject();
    void sltOpenLastProject();
    void sltOpenRecentProject();
    void sltRebuildRecentMenu();
    void sltSendRequested(const QString &text);
    void sltCompactRequested();
    void sltSessionContextUsage(int usedTokens, int limitTokens);
    void sltBusyChanged(bool busy);
    void sltUsageUpdated(int promptTokens, int completionTokens, int totalTokens,
                         int cachedPromptTokens);
    void sltResetStatistics();
    void sltResetGlobalStatistics();
    void sltUsageChanged();
    void sltRefreshProjectMeters();
    void sltRefreshGraphThumb();
    void sltSaveSettings();
    void sltShowChat();
    void sltNewChat();
    void sltChatUserMessage(const QString &text);
    void sltInspectToggled(bool enabled);
    void sltInspectRequested(const QString &title, const QString &text, bool isResponse);
    void sltAutoInspectRequest(const QString &text);
    void sltAutoInspectResponse(const QString &text);
    void sltForwardedContext(const QString &title, const QString &text);
    void sltWorkerCreated(Worker *worker);
    void sltWorkerFinished();
    void sltWorkerAboutToBeRemoved(Worker *worker);
    void sltWorkerTreeChanged();
    void sltWorkerActivated(const QString &id);
    void sltToolRemoveRequested(const QString &id);
    void sltWorkerRemoveRequested(const QString &id);
    void sltWorkerForceStop();
    void sltWorkerForceReport();
    void sltWorkerForceStopById(const QString &id);
    void sltWorkerForceReportById(const QString &id);
    void sltWorkerProfileChangeRequested(const QString &workerId, const QString &profileId);
    void sltPermissionRequested(const QString &action);
    void sltPermissionAnswered(bool approved, bool always, const QString &comment);
    void sltConsoleInputRequested(const QString &transcript);
    void sltConsoleInputAnswered(const QString &line, bool sent);
    void sltSubtreeBudgetRequested(const QString &text);
    void sltSubtreeBudgetAnswered(bool granted);
    void sltToolBudgetExhausted(int chunk);
    void sltContinuationRequested(const QString &error);
    void sltLocalServerNotice(const QString &text);
    void sltModelDownloadStarted(const QString &id);
    void sltModelDownloadProgress(const QString &id, int percent);
    void sltModelDownloadFinished(const QString &id, bool ok, const QString &error);
    void sltHideModelDownloadStatus();
    void sltContinuationAnswered(bool retry);
    void sltInterruptionAnswered(bool continueWork);
    void sltInterruptionRaised(const QString &reason);
    void sltShowGraph();
    void sltShowJournal();
    void sltOpenShell();
    void sltJournalWorkerChatRequested(const QString &workerId);
    void sltComposerLiveStatus(const QString &text);
    void sltComposerLiveFade(int alpha);
    void sltShowSettings();
    void sltShowProjectSettings();
    void sltCreateTeamSchema();
    void sltShowMySchema();
    void sltShowStatistics();
    void sltShowAbout();
    void sltShowLicense();
    /** Open the built-in help, optionally on one page. */
    void sltShowHelp();
    /** unique://page/<id> from the help window. */
    void sltHelpOpenPage(const QString &target);
    /** unique://dialog/<id>[/<arg>] from the help window. */
    void sltHelpOpenDialog(const QString &dialog, const QString &arg);
    /** unique://menu/<menu>[/<item>] from the help window. */
    void sltHelpOpenMenu(const QString &menu, const QString &item);
    void sltCheckUpdates();
    void sltShowBalance();
    void sltAppearanceApplied();
    void sltProfilesChanged();
    /** The key combinations of the project were changed in the settings. */
    void sltHotkeysChanged();
    /** Show or hide the project tree panel from its key combination. */
    void sltToggleProjectTree();
    void sltDefaultProfilesChanged();
    void sltApplyClientsFromProfiles();
    void sltRemoveWorkersForProfile(const QString &profileId);
    void sltPrevConfirmation();
    void sltNextConfirmation();
    void sltComposerSend();
    void sltComposerStop();
    void sltComposerAttachPlus();
    void sltComposerAttachImage();
    void sltComposerAttachAudio();
    void sltComposerAttachVideo();
    void sltComposerAttachFile();
    void sltComposerClearAttachments();
    void sltComposerRemoveAttachment(int index);
    void sltComposerOpenAttachment(QString relativePath);
    /** A request was taken from the history: its files replace the attached ones. */
    void sltComposerHistoryAttachments(QStringList relativePaths);
    void sltComposerFilesDropped(const QStringList &absolutePaths);
    void sltComposerPasteHint(QString text, bool force);
    void sltStopAll();
    void sltFlushSaveChats();
    void sltChatSaveFinished();
    void sltFileChangeLoadProgress(int current, int total, const QString &path);
    void sltAdvanceConfirmation();
    void sltTabBlink();
    void sltTabCloseRequested(int index);
    void sltCurrentTabChanged(int index);
    void updateBusyTabs();
    void sltRefreshWorkerUi();
    void sltResumeProjectSwitch();
    void sltLocaleChanged(const QString &code);
    void sltModelLanguageChanged(const QString &code);
    void sltComposerVcsAction(QString actionId);
    void sltVcsCommit();
    void sltVcsPush();
    void sltVcsPull();
    void sltVcsNewBranch();
    void sltVcsSwitchBranch();
    void sltVcsAdd();
    void sltCaptionMin();
    void sltCaptionMax();
    void sltCaptionClose();
    void sltCaptionIcon();

private:
    /**
     * @brief Switch projects when no tool is running
     *        inside a nested event loop: deleting sessions from under
     *        a live invoke() stack crashes the program.
     */
    void requestProjectSwitch(QString root, bool loadExisting, QString retireStore);
    void beginNewProject(QString workspace);
    bool anyAgentInsideToolCall() const;
    void performProjectSwitch();
    void scheduleUiRefresh();
    void refreshBusyTabs();
    void rebuildGraphIfVisible();
    void updateGraphThumb();
    void setupUi();
    void setupMenus();
    void setupCaption();
    void updateCaptionButtons();
    void retranslateUi();
    ChatSession *createSession(QString id, QString title);
    void attachSessionUi(ChatSession *session);
    void createGraphWindow();
    void createJournalWindow();
    QString workerWindowTitle(Worker *worker) const;
    void applyWorkerUi(Worker *worker);
    void applyClientToSession(ChatSession *session);
    void applyClientToAllSessions();
    void applyProjectToAllSessions();
    ChatSession *currentSession() const;
    ChatSession *rootSession() const;
    /** True while the chief really works: the agent is busy or the worker is not idle. */
    bool rootWorkInProgress() const;
    ChatSession *sessionByWidget(ConversationWidget *widget) const;
    /** Never drop an answer to a prompt silently: say what happened in the journal. */
    void notePromptAnswerLost(const QString &text);
    /**
     * Session for an answer that came from a chat widget. The widget of the main
     * chat is not always listed in _sessions, so the current session is the fallback.
     */
    ChatSession *sessionForPromptWidget(ConversationWidget *widget) const;
    ChatSession *sessionByAgent(QObject *agent) const;
    ChatSession *sessionByTabWidget(QWidget *widget) const;
    void loadOpenChats();
    void resumeWorkers();
    void saveOpenChats(bool wait = false);
    void scheduleSaveOpenChats();
    bool collectProjectUiState(ProjectUiState *ui);
    void waitForChatLoad();
    void waitForChatSave();
    void saveAppWindowLayout();
    void restoreAppWindowLayout();
    void saveDockLayoutState();
    void restoreDockLayoutState();
    void applySavedDockSizes();
    void saveProjectUiState();
    void restoreProjectUiState(bool preferJournalIfEmpty);
    QString tabKeyForWidget(QWidget *widget) const;
    void openTabByKey(const QString &key, bool makeCurrent);
    void pumpUi(bool force = false);
    void sltUiBeat();
    void uiMarkStep(const QString &step);
    void uiLogLine(const QString &line);
    void updateWindowTitle();
    void applySessionGeometries();
    void rememberChatNumber(QString title);
    QString nextChatTitle();
    void loadSettings();
    void applyProjectDirectory(bool loadFileChanges = true, bool bindTree = true);
    bool retireProjectStore(QString storeDir);
    void ensureProjectStore();
    void persistAndStopCurrentProject();
    void discardSessionUi();
    void switchToProject(QString workspaceRoot, bool loadExisting);
    void connectWorkerManager(WorkerManager *manager);
    OpenProject *bundleForContext(ProjectContext *context) const;
    OpenProject *bundleForRoot(const QString &root) const;
    OpenProject *bundleForManager(WorkerManager *manager) const;
    OpenProject *bundleForWorker(Worker *worker) const;
    OpenProject *bundleForAgent(QObject *agent) const;
    SessionTabWidget *createSessionTabs(QWidget *parent);
    WorkerGraphWidget *createGraphWidget();
    JournalWidget *createJournalWidget(const QString &storeDir);
    OpenProject *createProjectBundle(const QString &root);
    void destroyProjectBundle(OpenProject *bundle, bool stopWorkers);
    void closeProjectBundle(OpenProject *bundle);
    void shutdownOpenProjects();
    void persistActiveProjectForSwitch();
    void persistBundleForClose(OpenProject *bundle);
    void saveBundleChats(OpenProject *bundle, bool wait);
    void storeActiveBundleState();
    void applyBundleToWindow(OpenProject *bundle);
    void activateOpenProject(OpenProject *bundle);
    void activateEmptyProjectState();
    void updateBundleUiAfterActivation();
    void rebuildOpenProjectsMenu();
    ChatSession *createSessionForBundle(OpenProject *bundle, QString id, QString title);
    bool activateSessionTab(ChatSession *session, bool makeCurrent);
    /** Confirm the end of a project load in the status bar and keep it visible. */
    void announceProjectLoaded();
    /** Show the non-modal debug window (hidden request #7.DEBUG.window). */
    void showDebugWindow();
public:
    /** True for the exact text of the hidden requests the window answers itself. */
    static bool isHiddenRequest(const QString &text);
private:
    /**
     * @brief Hidden request #7.DEBUG.tool.statistic: a bubble with the call
     *        counters of the tools in the chat feed of @p session. Never sent
     *        to the worker.
     */
    void showToolStatistics(ChatSession *session);
    /**
     * @brief One table of the targets help links may point at.
     *
     * kind is "page" (unique://page/<id>) or "dialog" (unique://dialog/<id>[/<arg>]).
     * An unknown id is not fatal: false comes back and the caller says so.
     */
    bool openHelpTarget(const QString &kind, const QString &id, const QString &arg, QString *reason);
    /** Create the help window once and show it on a page. */
    void showHelpPage(const QString &pageId);
    /** Raise the main window and confirm the wanted tab is the current one. */
    bool focusMainWindow(QWidget *expected);
    /** unique://menu/<menu>[/<item>]: pop the menu up under its menu bar button. */
    bool openHelpMenu(const QString &menuCode, const QString &itemCode, QString *reason);
    /** Put the project tree dock back into the layout and make it visible. */
    void showProjectTreeDock();
    /** Rebuild the Blitz list dock from the blitz folder on disk. */
    void refreshBlitzList();
    void sltToggleBlitzDock();
    void updateWindowDockActions();
    QMenu *createPopupMenu() override;
    /** Recalculate the blitz name from the root worker title and refresh list/menu. */
    void syncBlitzNameForBundle(OpenProject *bundle);
    /** Start the in-place rename of one blitz row (F2 or context menu). */
    void startBlitzRename(const QString &root);
    /** Schedule hiding Qt's tab bars of tabified docks and updating list buttons. */
    void scheduleDockTabBars();
    void configureDockTabBars();
    void configureDockTabBar(QTabBar *bar);
    QList<QDockWidget *> stackedDocksInOrder(QDockWidget *dock) const;
    void showDockPanelsMenu(DockTitleBar *bar, QDockWidget *dock);
    /** Open an existing blitz project or activate its open instance. */
    void openBlitzProject(const QString &root);
    /** Close (if open), confirm and delete a blitz project folder. */
    void deleteBlitzProject(const QString &root);
    /** Apply the key combinations of the registry to the actions of the window. */
    void applyHotkeys();
    /** The actions that answer to one command of the registry. */
    QList<QAction *> hotkeyTargets(const QString &id) const;
    /** Repaint the whole team dock subtree: a project load can leave a stale frame. */
private slots:
    void forceTeamDockRepaint();
private:
    void openProjectAt(QString workspace);
    void rememberRecentProject(QString root);
    void forgetRecentProject(QString root);
    void pruneRecentProjects();
    void rebuildRecentProjectsMenu();
    void updateProjectActions();
    bool activeProjectIsBlitz() const;
    bool projectAwaitingFirstQuery() const;
    QString teamSchemaPath() const;
    QString teamSchemaRelativePath() const;
    bool hasSavedTeamSchema() const;
    void storeTeamSchema(TeamSchemaDialog &dialog, bool insertIntoQuery);
    void writeTeamSchemaText(const QString &text);
    void attachSavedTeamSchema();
    QString modelDisplayName(const QString &id) const;
    void renderModelDownloadStatus();
    bool hasOpenProject() const;
    QString projectDialogStartPath() const;
    /** Remembered start folder of ordinary (non-blitz) project dialogs. */
    QString lastOrdinaryProjectDir() const;
    void rememberOrdinaryProjectDir(const QString &root);
    QString workspaceRootFromSelection(QString selected) const;
    int askStyledQuestion(QString title, QString text, QString yesText, QString noText);
    void ensureTabVisible(QWidget *widget, QString title, QIcon icon = QIcon());
    void ensureSessionVisible(ChatSession *session);
    void focusWorkerSession(Worker *worker);
    void restoreSessionContent(ChatSession *session);
    void updateSessionTabTitle(ChatSession *session);
    QIcon iconForSession(ChatSession *session) const;
    void applyAppStyle();
    void syncComposerSplitterToHint();
    void styleStatusPills();
    void refreshLiveStatusBar();
    void updateComposerState();
    void refreshVersionControl();
    void showVcsResult(bool ok, QString text, bool canceled);
    QString projectRootPath() const;
    bool askVcsText(QString title, QString label, QString okText, bool multiline,
                    QString *value);
    bool askVcsChoice(QString title, QString label, QString okText,
                      const QStringList &options, QString *value);
    void updateComposerAttachmentsUi();
    int addComposerAbsoluteFiles(const QStringList &absolutePaths);
    QStringList pickComposerAttachments(QString filter, QString title);
    QString importAttachmentIntoProject(QString absolutePath, QString *error);
    QPixmap composerThumbForPath(QString relativePath) const;
    QString encodeProjectImageDataUrl(QString relativePath, QString *error) const;
    QString encodeProjectFileDataUrl(QString relativePath, QString *error) const;
    QString encodeProjectAudioBase64(QString relativePath, QString *formatOut,
                                     QString *error) const;
    QString readProjectTextAttachment(QString relativePath, int maxBytes,
                                     QString *error) const;
    static bool isImageAttachmentPath(QString path);
    static bool isAudioAttachmentPath(QString path);
    static bool isPdfAttachmentPath(QString path);
    static bool isTextLikeAttachmentPath(QString path);
    static QString audioFormatForPath(QString path);
    void sendRootComposerMessage(QString text, QJsonArray contentParts = QJsonArray());
    LlmProfile profileForComposerTarget() const;
    void stopAllWork();
    bool anyWorkActive() const;
    void setAllStopEnabled(bool enabled);
    bool anySessionBusy() const;
    void applyInspectToAllSessions();
    QList<Worker *> pendingConfirmationWorkers() const;
    void cycleConfirmation(int delta);
    void updatePermissionHighlights();
    void updateWorkerMenu();
    void refreshContextMeter();
    /** Feeds the autocomplete with the talk of the main worker. */
    void updateAutocompleteContext();

    ProjectWorkspace *projectWorkspace() const;
    ProjectContext      *_boundContext;
    OpenProject         *_activeProject;
    QList<OpenProject *> _openProjects;
    WorkerManager       *_emptyWorkers;
    QTabWidget          *_emptyTabs;
    JournalWidget       *_emptyJournal;
    WorkerGraphWidget   *_emptyGraph;
    SettingsPage        *_emptyProjectSettingsPage;
    QStackedWidget      *_projectStack;
    QList<QAction *>     _openProjectActions;
    QAction             *_projectListSeparator;
    QAction             *_closeProjectAction;
    WorkerManager       *_workers;
    QList<ChatSession *> _sessions;
    QTabWidget          *_tabs;
    SessionTabBar       *_tabBar;
    QTimer              *_tabBlinkTimer;
    QTimer              *_saveChatsTimer;
    QTimer              *_uiRefreshTimer;
    QTimer              *_profilesApplyTimer;
    bool                 _uiRefreshTree;
    bool                 _graphDirty;
    bool                 _tabBlinkOn;
    WorkerGraphWidget   *_graph;
    JournalWidget       *_journal;
    SettingsPage        *_settingsPage;
    SettingsPage        *_projectSettingsPage;
    ProjectTreeDock     *_projectDock;
    QDockWidget         *_graphThumbDock;
    QDockWidget         *_blitzDock;
    QListWidget         *_blitzList;
    QLabel              *_blitzEmptyLabel;
    bool                 _dockTabsPending;
    QMenu               *_fileMenu;
    QMenu               *_windowMenu;
    QMenu               *_workerMenu;
    QMenu               *_projectMenu;
    QMenu               *_vcsMenu;
    QMenu               *_helpMenu;
    QMenu               *_recentMenu;
    QAction             *_balanceAction;
    QAction             *_quitAction;
    QAction             *_windowChatAction;
    QAction             *_windowShellAction;
    QAction             *_projectTreeAction;
    QAction             *_windowGraphAction;
    QAction             *_windowJournalAction;
    QAction             *_windowBlitzAction;
    QAction             *_windowSettingsAction;
    QAction             *_workerCompactAction;
    QAction             *_workerInterruptAction;
    QAction             *_workerReportAction;
    QAction             *_helpStatsAction;
    QAction             *_helpGuideAction;
    QAction             *_helpUpdateAction;
    QAction             *_helpAboutAction;
    QAction             *_helpLicenseAction;
    QAction             *_openProjectAction;
    QMenu               *_newProjectMenu;
    QAction             *_newProjectDirectoryAction;
    QAction             *_newProjectExistingAction;
    QAction             *_newBlitzProjectAction;
    QAction             *_openLastAction;
    QAction             *_fileClearAction;
    QAction             *_clearAction;
    QAction             *_showChatAction;
    QAction             *_showGraphAction;
    QAction             *_showJournalAction;
    QAction             *_prevConfirmAction;
    QAction             *_nextConfirmAction;
    QAction             *_projectSettingsAction;
    QAction             *_projectSchemaAction;
    QAction             *_projectMySchemaAction;
    QAction             *_vcsCommitAction;
    QAction             *_vcsPushAction;
    QAction             *_vcsPullAction;
    QAction             *_vcsNewBranchAction;
    QAction             *_vcsSwitchBranchAction;
    QAction             *_vcsAddAction;
    QCheckBox           *_inspectRequestsCheck;
    QCheckBox           *_inspectResponsesCheck;
    DebugWindow         *_debugWindow;
    HelpWindow          *_helpWindow;
    ComposerInput       *_composerBar;
    QSplitter           *_composerSplitter;
    QTimer              *_composerSplitterSaveTimer;
    bool                 _composerSplitterUserMoved;
    bool                 _composerSplitterAdjusting;
    GraphThumb          *_graphThumb;
    QPlainTextEdit      *_composer;
    QStringList          _composerAttachments;
    QString              _composerLiveStatus;
    int                  _composerLiveAlpha;
    QLabel              *_liveStatusLabel;
    QWidget             *_activityMark = 0;
    /** Worker thread that reads the chat store while the window is being built. */
    QThread             *_chatLoadThread = 0;
    QProgressBar        *_progressBar;
    QLabel              *_modelDownloadLabel;
    QProgressBar        *_modelDownloadBar;
    QTimer              *_modelDownloadHideTimer;
    QMap<QString, int>   _modelDownloads;
    bool                 _modelDownloadNoticeActive;
    bool                 _modelDownloadNoticeOk;
    QString              _modelDownloadNoticeId;
    QString              _modelDownloadNoticeError;
    QLabel              *_workTimeLabel;
    QLabel              *_changedFilesLabel;
    QLabel              *_addedLinesLabel;
    QLabel              *_removedLinesLabel;
    QTimer              *_projectMeterTimer;
    bool                 _thumbRefreshPending;
    QThread             *_chatSaveThread;
    QString              _pendingActiveId;
    QString              _progressTitle;
    qint64               _lastPumpMs;
    QTimer              *_uiBeatTimer;
    QString              _uiStep;
    qint64               _uiLastBeatMs;
    qint64               _uiStepStartMs;
    qint64               _uiEvtLastMs;
    int                  _uiEvtPrevType;
    qint64               _uiEvtCount;
    qint64               _uiEvtGapMs;
    QString              _uiEvtPrevClass;
    QString              _uiLogPath;
    int                  _progressDepth;
    int                  _nextChatNumber;
    bool                 _chatsShown;
    bool                 _closing;
    bool                 _resetting;
    bool                 _loadingProject;
    bool                 _projectStoreEnabled;
    bool                 _appWindowLayoutRestored;
    bool                 _chatSavePending;
    QStringList          _recentProjects;
    QString              _pendingSwitchRoot;
    QString              _pendingRetireStore;
    bool                 _pendingSwitchLoad;
    int                  _pendingSwitchTries;
    bool                 _pendingBlitzFocus;
    UpdateChecker       *_updateChecker;
    bool                 _updateCheckScheduled;
    bool                 _vcsBusy;
    QWidget             *_captionBar;
    QMenuBar            *_menuBar;
    QToolButton         *_captionMin;
    QToolButton         *_captionMax;
    QToolButton         *_captionClose;
    QToolButton         *_captionIcon;
    int                  _resizeEdge;
    int                  _hoverEdge;
    bool                 _edgeCursorOn;
    bool                 _linuxMaximized;
    bool                 _winFrameReady;
    QPoint               _edgeAnchor;
    QRect                _edgeGeom;
    QRect                _linuxRestore;

#ifndef Q_OS_WIN
    int frameEdgeAt(const QPoint &global) const;
    void updateEdgeCursor(int edge);
    void applyEdgeResize(const QPoint &global);
    bool handleLinuxFrameEvent(QObject *watched, QEvent *event);
#endif
#ifdef Q_OS_WIN
    void polishWindowsFrame();
    int captionHitTest(int x, int y) const;
#endif
};

#endif // MAINWINDOW_H
