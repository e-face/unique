#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include "workertypes.h"
#include "llmtypes.h"
//----------------------------------------------
#include <QByteArray>
#include <QColor>
#include <QHash>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

class QSettings;
class QTimer;
class ProjectContext;

//----------------------------------------------

struct PermissionGrant
{
    QString programKey;
    QString actionText;
};

//----------------------------------------------

/**
 * @brief Model profile: name, API address, model, token, task class, and balance.
 */
struct LlmProfile
{
    LlmProfile()
        : modality(WorkerTaskKindLlm)
        , supportsReasoning(false)
        , maxToolIterations(1000)
        , contextCap(0)
    {
    }

    QString id;
    QString name;
    QString baseUrl;
    QString model;
    QString apiKey;
    /** API task class: llm / image / speech / audio / video / embedding / decisions / other. */
    WorkerTaskKind modality;
    /**
     * @brief Short purpose of the model (so workers know when to pick this profile).
     *        For example: "image generation" versus "object segmentation".
     */
    QString purpose;
    /**
     * @brief Balance URL, or a path relative to baseUrl.
     *        Empty — balance is not requested.
     */
    QString balanceUrl;
    /**
     * @brief Dotted path to a number in JSON (for example balance_infos.0.total_balance).
     *        Empty — typical responses (DeepSeek and others) are parsed automatically.
     */
    QString balanceJsonPath;
    /**
     * @brief Generation request path (relative to baseUrl, or a full URL).
     *        Empty — the standard OpenAI-compatible paths for the task class.
     */
    QString requestPath;
    /**
     * @brief Async task poll template with {id}, for example /tasks/{id}.
     *        Empty — the link from the provider response, or /tasks/{id}.
     */
    QString taskPath;
    /**
     * @brief Model catalog with the parameter schema (relative to baseUrl, or a full URL).
     *        Empty — /models.
     */
    QString catalogUrl;
    /**
     * @brief JSON object: fields added to every generation request
     *        when the caller did not set them. Empty — nothing.
     */
    QString extraBody;
    /**
     * @brief Local model of the catalog (models.ini) this profile runs.
     *        Non-empty: the program starts the bundled llama.cpp server for it
     *        before a request. Empty — an ordinary remote profile.
     */
    QString localModelId;
    /** The profile's API accepts a reasoning depth (thinking level). */
    bool supportsReasoning;
    /** Maximum function calls per worker turn with this profile. */
    int maxToolIterations;
    /**
     * @brief Context ceiling (tokens). 0 — the full model window.
     */
    int contextCap;
};

//----------------------------------------------

/**
 * @brief Token counters for one worker role.
 */
struct RoleUsageStats
{
    RoleUsageStats()
        : requests(0)
        , promptTokens(0)
        , completionTokens(0)
        , cachedPromptTokens(0)
    {
    }

    qint64 requests;
    qint64 promptTokens;
    qint64 completionTokens;
    qint64 cachedPromptTokens;
};

//----------------------------------------------

/**
 * @brief Model usage summary: requests, tokens, and a breakdown by role.
 */
struct UsageStats
{
    UsageStats()
        : promptTokens(0)
        , completionTokens(0)
        , totalTokens(0)
        , cachedPromptTokens(0)
        , requestCount(0)
        , workMs(0)
    {
    }

    void clear();
    void add(int promptTokens, int completionTokens, int totalTokens,
             int cachedPromptTokens, QString role);

    qint64 promptTokens;
    qint64 completionTokens;
    qint64 totalTokens;
    qint64 cachedPromptTokens;
    qint64 requestCount;
    /** Total time of model requests and function calls, in milliseconds. */
    qint64 workMs;
    QMap<QString, RoleUsageStats> byRole;
};

//----------------------------------------------

//----------------------------------------------

/**
 * @brief Worker, API, and permission settings: either program defaults or the project.
 * Full model profiles live only in defaults.
 */
enum SettingsKind
{
    /** Defaults in config/ — a new project is initialized from them. */
    SettingsKindDefaults = 0,
    /** Settings of the open project in ___project___/ — independent of defaults. */
    SettingsKindProject = 1
};

//----------------------------------------------

/**
 * @brief Working settings bundle (profiles only in defaults; the project stores references).
 */
struct WorkspaceSettings
{
    WorkspaceSettings();

    QList<PermissionGrant> permissionGrants;
    QSet<QString>          alwaysCommands;
    bool                   shellControl;
    bool                   outsideFilesControl;
    bool                   systemSettingsControl;
    /** Filled only for SettingsKindDefaults (config/ai). */
    QList<LlmProfile>      profiles;
    QList<WorkerPreset>    workerPresets;
    /** Root worker preset when a project or an empty session is created. */
    QString                rootWorkerPresetId;
    /**
     * Preset ids from the program settings that were removed in this project
     * and must not be copied in again.
     */
    QSet<QString>          hiddenWorkerPresetIds;
    QString                workerProfileId[3];
    /** Reasoning depth of requests in this workspace (project or defaults). */
    ThinkingLevel          thinkingLevel;
    int                    maxWorkerDepth;
    int                    maxConcurrentWorkers;
    int                    llmTimeoutSec;
    /**
     * How many user requests a knowledge item may stay unread before it is
     * dropped: the counter in knowledge.json minus the item's last read value.
     */
    int                    knowledgeIdleRequests;
};

//----------------------------------------------

/**
 * @brief Application settings: defaults (config/) and the project (___project___/).
 *
 * UI appearance and full model profiles live only in defaults (config/ai).
 * The project stores profile references (workerProfileId, preset.profileId)
 * plus presets, limits, and action control. Creating a project copies presets
 * from defaults. A new preset in the program settings is also added to the
 * open project; one deleted in the project is not copied back.
 */
class AppSettings : public QObject
{
    Q_OBJECT
public:
    static AppSettings *instance();

    /**
     * @brief Shipped config next to the executable. Strings and update.ini stay here.
     */
    static QString bundledConfigDir();
    /**
     * @brief Writable config. On Windows this is AppData, not the install folder.
     */
    static QString configDir();
    /**
     * @brief config/ai directory with the program's profile text files.
     */
    static QString aiProfilesDir();
    /**
     * @brief Path to config/settings.ini (defaults and appearance).
     */
    static QString settingsFilePath();
    /**
     * @brief Path to the tool call counters:
     *        <app data>/report/toolstatistic.ini, the report directory is created.
     */
    static QString toolStatisticsPath();

    void load();
    void save() const;
    void save(SettingsKind kind) const;
    /** Flush deferred settings to disk (before switching projects, and similar). */
    void flushPersist();
    void setProjectRoot(QString root);
    QString projectRoot() const;
    bool hasProjectSettings() const;
    static QString projectStoreDir(QString projectRoot);

    /**
     * @brief Key combinations that differ from the program defaults.
     *
     * These are general program settings: they live in config/settings.ini in
     * the group hotkeys and are in force with or without an open project. The
     * map holds the action id (src/hotkeys.h) and the combination in portable
     * text; an empty combination means the action has none. An action without
     * a line here keeps the default combination of the program.
     */
    QMap<QString, QString> hotkeyOverrides() const;
    /** Store one change; empty — the action has no keys at all. */
    void setHotkeyOverride(const QString &action, const QString &sequence);
    /** Drop the change of one action: it is back to the default. */
    void removeHotkeyOverride(const QString &action);
    /** Drop every change: all actions are back to the program defaults. */
    void clearHotkeyOverrides();

    SettingsKind activeKind() const;
    const WorkspaceSettings &workspace(SettingsKind kind) const;

    bool isCommandAlwaysAllowed(QString programKey) const;
    bool isCommandAlwaysAllowed(SettingsKind kind, QString programKey) const;
    void addAlwaysAllowedCommand(QString programKey, QString actionText = QString());
    void addAlwaysAllowedCommand(SettingsKind kind, QString programKey,
                                 QString actionText = QString());
    void addAlwaysAllowedCommands(const QStringList &keys);
    void addAlwaysAllowedCommands(SettingsKind kind, const QStringList &keys);
    void removeAlwaysAllowedCommand(QString programKey);
    void removeAlwaysAllowedCommand(SettingsKind kind, QString programKey);
    QStringList alwaysAllowedCommands() const;
    QStringList alwaysAllowedCommands(SettingsKind kind) const;
    QList<PermissionGrant> permissionGrants() const;
    QList<PermissionGrant> permissionGrants(SettingsKind kind) const;

    bool shellControlEnabled() const;
    bool shellControlEnabled(SettingsKind kind) const;
    void setShellControlEnabled(bool enabled);
    void setShellControlEnabled(SettingsKind kind, bool enabled);
    bool outsideFilesControlEnabled() const;
    bool outsideFilesControlEnabled(SettingsKind kind) const;
    void setOutsideFilesControlEnabled(bool enabled);
    void setOutsideFilesControlEnabled(SettingsKind kind, bool enabled);
    bool systemSettingsControlEnabled() const;
    bool systemSettingsControlEnabled(SettingsKind kind) const;
    void setSystemSettingsControlEnabled(bool enabled);
    void setSystemSettingsControlEnabled(SettingsKind kind, bool enabled);

    int     fontPointSize() const;
    void    setFontPointSize(int size);
    QColor  textColor() const;
    void    setTextColor(QColor color);
    QColor  windowColor() const;
    void    setWindowColor(QColor color);
    QColor  panelColor() const;
    void    setPanelColor(QColor color);
    QColor  accentColor() const;
    void    setAccentColor(QColor color);
    QColor  chatUserColor() const;
    void    setChatUserColor(QColor color);
    QColor  chatAssistantColor() const;
    void    setChatAssistantColor(QColor color);
    QColor  chatOtherColor() const;
    void    setChatOtherColor(QColor color);
    QColor  inputColor() const;
    QColor  toolbarColor() const;
    QColor  borderColor() const;
    QColor  mutedTextColor() const;
    /** Soft light fill of a worker card. */
    QColor  workerCardColor(WorkerType type, bool root = false) const;
    QColor  workerCardTextColor() const;
    QColor  workerCardMutedColor() const;
    QColor  selectionColor() const;
    QColor  selectionTextColor() const;
    QColor  scrollbarColor() const;
    bool    isLightTheme() const;
    /** Worker chat feed background: the window in a light theme, a slightly darker panel in a dark one. */
    QColor  chatBackgroundColor() const;

    /** Folder with one ini file per appearance theme. */
    static QString themesDirectory();
    /** Display names of all themes found in that folder. */
    QStringList themeNames() const;
    QString     themeFileFor(const QString &displayName) const;
    QString     currentTheme() const { return _themeName; }
    /** Load colors from the theme file and remember it as current. */
    bool        applyTheme(const QString &displayName);

    /**
     * @brief Show context forwarded between workers in chats and the journal.
     */
    bool showForwardedContext() const;

    /**
     * @brief The debug window shows the requests of the autocomplete too.
     */
    bool inspectAutoRequests() const;
    /**
     * @brief The debug window shows the answers of the autocomplete too.
     */
    bool inspectAutoResponses() const;

public slots:
    /** Switches of the debug window: slots, the checkboxes are connected to them. */
    void setShowForwardedContext(bool enabled);
    void setInspectAutoRequests(bool enabled);
    void setInspectAutoResponses(bool enabled);

public:

    /**
     * @brief Approve model confirmation requests without a dialog.
     */
    bool autoApprovePermissions() const;
    void setAutoApprovePermissions(bool enabled);

    /**
     * @brief Reasoning depth of the active project; with no open project,
     *        the global default for new projects.
     */
    ThinkingLevel thinkingLevel() const;
    ThinkingLevel thinkingLevel(SettingsKind kind) const;
    /** Level of the project that owns @p context (active or inactive open project). */
    ThinkingLevel thinkingLevelFor(ProjectContext *context) const;
    void setThinkingLevel(ThinkingLevel level);
    void setThinkingLevel(SettingsKind kind, ThinkingLevel level);
    /** True when the profile's endpoint/model accepts a thinking level. */
    static bool profileSupportsThinking(const LlmProfile &profile);

    /**
     * @brief Drop only large file bodies from context,
     *        and only when the model asks for FILE_DROP.
     */
    bool dropLargeContextFiles() const;
    void setDropLargeContextFiles(bool enabled);
    /** Threshold in kilobytes for a file body that sits in context. */
    int largeContextFileKb() const;
    void setLargeContextFileKb(int kb);
    int largeContextFileBytes() const;

    QString uiLanguage() const;
    void setUiLanguage(QString code);
    /** Profile used to complete the typed request; empty — autocomplete is off. */
    QString autocompleteProfileId() const;
    int     autocompleteMaxTokens() const;
    int     autocompleteDelayMs() const;
    /** How many last characters of the main conversation go into the prompt of
        the autocomplete as a fragment. 0 — no fragment at all. */
    int     autocompleteContextChars() const;
    void    setAutocompleteContextChars(int chars);
    void    setAutocompleteProfileId(QString profileId);
    void    setAutocompleteMaxTokens(int tokens);
    void    setAutocompleteDelayMs(int delayMs);
    /** How the bundled llama.cpp server of the local models is started: "auto"
        (GPU when the Vulkan build and a video card are found), "cpu" or "gpu". */
    QString localLaunchMode() const;
    void    setLocalLaunchMode(QString mode);
    void persistUiLanguage(QString code);

    /**
     * @brief One entry of the model language list: code, name in that language,
     *        and the English name that goes into the model prompt.
     */
    struct ModelLanguage
    {
        ModelLanguage(const char *codeValue, const char *nativeValue, const char *englishValue)
            : code(QString::fromUtf8(codeValue))
            , nativeName(QString::fromUtf8(nativeValue))
            , englishName(QString::fromUtf8(englishValue))
        {}
        QString code;
        QString nativeName;
        QString englishName;
    };
    /** Languages offered for the model answer, independent of the interface. */
    static QList<ModelLanguage> modelLanguages();
    /** English name of a language code; empty when the code is unknown. */
    static QString modelLanguageEnglishName(const QString &code);
    /** Language the model must answer in. Default is English. */
    QString modelLanguage() const;
    void setModelLanguage(const QString &code);

    /**
     * @brief Main window and dock geometry and state — program settings,
     *        not tied to a project.
     */
    QByteArray mainWindowGeometry() const;
    QByteArray mainWindowState() const;
    void setMainWindowLayout(const QByteArray &geometry, const QByteArray &state);
    /** The vertical composer splitter state (tabs above, input below). */
    QByteArray composerSplitterState() const;
    void setComposerSplitterState(const QByteArray &state);
    /**
     * @brief Saved state of a QSplitter by its stable name; empty when absent.
     *        Stored in settings.ini under ui/<name>State as base64.
     */
    QByteArray splitterState(const QString &name) const;
    void setSplitterState(const QString &name, const QByteArray &state);
    /**
     * @brief Splitter sizes of the left dock column (width / heights).
     *        Zero means no saved sizes.
     */
    int leftDockWidth() const;
    int projectDockHeight() const;
    int graphThumbDockHeight() const;
    void setMainWindowDockSplit(int leftWidth, int projectHeight, int graphHeight);

    /**
     * @brief Account tokens of one model reply.
     * @param role  worker role key (manager/executor/tester/tool/root) for the breakdown.
     *
     * Always added to the application totals. If a project is open,
     * the same numbers are also added to that project's statistics.
     */
    void addUsage(int promptTokens, int completionTokens, int totalTokens,
                  int cachedPromptTokens = 0, QString role = QString());
    /** The same, but the project totals go to the given context (an inactive open project). */
    void addUsageFor(ProjectContext *context, int promptTokens, int completionTokens,
                     int totalTokens, int cachedPromptTokens = 0, QString role = QString());
    /**
     * @brief Start a work span (a model request or a function call).
     *        The time is added to statistics in endWork.
     */
    int beginWork();
    int beginWork(ProjectContext *context);
    void endWork(int id);
    /** Announce the newly active project without reloading its settings from disk. */
    void notifyProjectActivated();
    /**
     * @brief Accumulated time plus spans that are still running.
     *        @p project — the open project's counter, otherwise the global one.
     */
    qint64 liveWorkMs(bool project) const;
    UsageStats globalUsage() const;
    UsageStats projectUsage() const;
    qint64 promptTokens() const;
    qint64 completionTokens() const;
    qint64 totalTokens() const;
    qint64 cachedPromptTokens() const;
    qint64 requestCount() const;
    QStringList usageRoles() const;
    qint64 roleRequestCount(QString role) const;
    qint64 rolePromptTokens(QString role) const;
    qint64 roleCompletionTokens(QString role) const;
    qint64 roleCachedPromptTokens(QString role) const;
    void resetUsage();
    void resetGlobalUsage();
    /**
     * @brief Reset the open project's settings and statistics as if it were just created.
     */
    void reseedOpenProject();

    int  maxWorkerDepth() const;
    int  maxWorkerDepth(SettingsKind kind) const;
    void setMaxWorkerDepth(int depth);
    void setMaxWorkerDepth(SettingsKind kind, int depth);
    int  maxConcurrentWorkers() const;
    int  maxConcurrentWorkers(SettingsKind kind) const;
    void setMaxConcurrentWorkers(int count);
    void setMaxConcurrentWorkers(SettingsKind kind, int count);
    int  llmTimeoutSec() const;
    int  llmTimeoutSec(SettingsKind kind) const;
    void setLlmTimeoutSec(int seconds);
    void setLlmTimeoutSec(SettingsKind kind, int seconds);
    int  knowledgeIdleRequests() const;
    void setKnowledgeIdleRequests(int requests);
    /** Full profiles always come from the program settings (config/ai). */
    QList<LlmProfile> profiles() const;
    /** Profile keys whose sealed value this computer could not open. */
    int unreadableSealedKeyCount() const;
    LlmProfile profileById(QString id) const;
    LlmProfile profileForWorkerType(WorkerType type) const;
    LlmProfile profileForWorkerType(SettingsKind kind, WorkerType type) const;
    /** Worker profile: an explicit llmProfileId, or the role's default profile. */
    LlmProfile profileForWorker(WorkerType type, QString llmProfileId) const;
    QString workerProfileId(WorkerType type) const;
    QString workerProfileId(SettingsKind kind, WorkerType type) const;
    void setWorkerProfileId(WorkerType type, QString profileId);
    void setWorkerProfileId(SettingsKind kind, WorkerType type, QString profileId);
    QString addProfile(LlmProfile profile);
    void updateProfile(const LlmProfile &profile);
    void removeProfile(QString id);
    /** Profiles of local models the user deleted by hand: they are not created
        again behind the user's back until the model is downloaded once more. */
    QStringList localRemovedProfiles() const;
    /**
     * One call of a model tool: the counter of @p id grows by one and is saved
     * to <app data>/report/toolstatistic.ini (kept over restarts).
     */
    void noteToolCall(const QString &id);
    /** Calls of every tool over all time, by tool id. */
    QMap<QString, qint64> toolCallCounts() const;
    /**
     * Text of the bubble shown by #7.DEBUG.tool.statistic: one line per tool
     * from @p knownIds (a tool never called is listed with 0), sorted by the
     * count descending and then by the name, with the total sum at the end.
     */
    QString toolStatisticsText(const QStringList &knownIds) const;
    /** Writes the tool counters at once (they are also flushed by the timer). */
    void flushToolStats();
    /** Allows the profile of @p profileId again (a fresh download of the model). */
    void forgetLocalRemovedProfile(const QString &profileId);
    /**
     * Built-in MCP server ids the user deleted in the MCP settings: Unique does
     * not add such a server to mcp.ini again behind the user's back.
     */
    QStringList mcpRemovedServers() const;
    /** Remember that the server @p serverId was deleted by the user. */
    void noteMcpRemovedServer(const QString &serverId);
    /** Allows the server @p serverId again (the user added it back). */
    void forgetMcpRemovedServer(const QString &serverId);
    /**
     * Gives every downloaded local model its profile local-<id>: a missing one
     * is created from the catalog, an existing one follows the catalog (address,
     * alias, extra request fields, model id) without ever being duplicated, and
     * a profile deleted by the user is left alone. Returns the number of the
     * profiles created here.
     */
    int ensureLocalModelProfiles();
    static int normalizeProfileContextCap(int tokens);

    QList<WorkerPreset> workerPresets() const;
    QList<WorkerPreset> workerPresets(SettingsKind kind) const;
    WorkerPreset workerPresetById(QString id) const;
    WorkerPreset workerPresetById(SettingsKind kind, QString id) const;
    /** Preset that matches a live worker's type and model profile. */
    WorkerPreset presetForWorker(WorkerType type, QString profileId) const;
    QString addWorkerPreset(WorkerPreset preset, QString *error = 0);
    QString addWorkerPreset(SettingsKind kind, WorkerPreset preset, QString *error = 0);
    void updateWorkerPreset(const WorkerPreset &preset, QString *error = 0);
    void updateWorkerPreset(SettingsKind kind, const WorkerPreset &preset, QString *error = 0);
    void removeWorkerPreset(QString id);
    void removeWorkerPreset(SettingsKind kind, QString id);
    /** Presets that reference a profile (both settings sets). */
    QList<WorkerPreset> presetsUsingProfile(QString profileId) const;
    QList<WorkerPreset> presetsUsingProfile(SettingsKind kind, QString profileId) const;
    /** Project presets whose profileId is missing from the profile list. */
    QList<WorkerPreset> orphanProjectPresets() const;
    /** Remove presets with this profileId from defaults and/or the project. */
    int removePresetsUsingProfile(QString profileId);
    /** Remove project presets with an unknown profileId. */
    int removeOrphanProjectPresets();
    QString workerPresetsSummary() const;
    QString workerPresetsSummary(SettingsKind kind) const;

    QString workerPresetsSummary(SettingsKind kind, bool withDictionary) const;

    /** Functions of one preset as tool ids: the only source of a function list. */
    static QStringList presetFunctionNames(const WorkerPreset &preset);
    /**
     * Dictionary "1:name,2:name,..." over the functions of every preset and the
     * functions really installed on workers (@p extraNames). One numbering for
     * the whole prefix: presets first, then new names in the order they appear.
     */
    QString functionIdDictionary(const QStringList &extraNames,
                                 QHash<QString, int> *numbers) const;
    QString functionIdDictionary(SettingsKind kind, const QStringList &extraNames,
                                 QHash<QString, int> *numbers) const;
    QString functionIdDictionary(QHash<QString, int> *numbers) const;
    QString functionIdDictionary(SettingsKind kind, QHash<QString, int> *numbers) const;
    /** Numbers of these ids in the shared dictionary, comma separated, complete. */
    static QString functionNumbersLine(const QStringList &names,
                                       const QHash<QString, int> &numbers);

    /**
     * @brief Top-level worker preset (chat root when a project is created).
     */
    QString rootWorkerPresetId() const;
    QString rootWorkerPresetId(SettingsKind kind) const;
    void setRootWorkerPresetId(QString presetId);
    void setRootWorkerPresetId(SettingsKind kind, QString presetId);
    WorkerPreset rootWorkerPreset() const;
    WorkerPreset rootWorkerPreset(SettingsKind kind) const;
    /**
     * @brief Preset chosen for the root worker of a blitz project.
     *        Empty id keeps the ordinary root preset (old behaviour).
     */
    QString blitzWorkerPresetId() const;
    void setBlitzWorkerPresetId(QString presetId);
    /** Chosen blitz preset from the active settings; empty when unset or missing. */
    WorkerPreset blitzWorkerPreset() const;

signals:
    void appearanceChanged();
    /** The answer language of the model changed: prompts must be refreshed. */
    void modelLanguageChanged(const QString &code);
    void alwaysCommandsChanged();
    /** A profile, the length or the delay of the autocomplete was changed. */
    void autocompleteSettingsChanged();
    /** Launch mode of the local models (cpu/gpu/auto) was changed. */
    void localModelSettingsChanged();
    void controlFlagsChanged();
    void profilesChanged();
    void workerPresetsChanged();
    void workerLimitsChanged();
    void usageChanged();
    void projectSettingsChanged();
    void displayOptionsChanged();

private slots:
    void sltFlushStats();
    void sltFlushPersist();
    void sltEmitWorkerLimitsChanged();
    void sltEmitProfilesChanged();
    void sltEmitWorkerPresetsChanged();

private:
    explicit AppSettings(QObject *parent = 0);
    void saveStats() const;
    void scheduleStatsSave();
    void schedulePersist(SettingsKind kind);
    void scheduleWorkerLimitsSignal();
    void scheduleProfilesSignal();
    void scheduleWorkerPresetsSignal();
    static bool profilesEqual(const LlmProfile &a, const LlmProfile &b);
    static bool presetsEqual(const WorkerPreset &a, const WorkerPreset &b);
    void maybeSeedGlobalUsage();
    void loadUsage(QSettings *settings, UsageStats *stats);
    void saveUsage(QSettings *settings, const UsageStats &stats) const;
    void loadToolCalls();
    void saveToolCalls() const;
    void migrateLegacyToolCalls();
    static QString encodeToolKey(QString id);
    static QString decodeToolKey(QString key);
    void saveRoleStats(QSettings *settings, const UsageStats &stats) const;
    static QString normalizeKey(QString key);
    void migrateLegacyCommands(WorkspaceSettings *ws, const QStringList &keys);

    QString projectIniPath() const;
    WorkspaceSettings &ws(SettingsKind kind);
    const WorkspaceSettings &ws(SettingsKind kind) const;
    WorkspaceSettings &activeWs();
    const WorkspaceSettings &activeWs() const;
    void appendGrant(WorkspaceSettings *bundle, PermissionGrant grant);
    void loadPermissions(QSettings *settings, WorkspaceSettings *bundle);
    void savePermissions(QSettings *settings, const WorkspaceSettings &bundle) const;
    void loadWorkspaceIni(QSettings *settings, WorkspaceSettings *bundle);
    void saveWorkspaceIni(QSettings *settings, const WorkspaceSettings &bundle) const;
    void loadProfiles();
    void saveProfiles() const;
    void loadWorkerPresets(QSettings *settings, WorkspaceSettings *bundle);
    void saveWorkerPresets(QSettings *settings, const WorkspaceSettings &bundle) const;
    void ensureWorkerPresetsSeeded(WorkspaceSettings *bundle);
    void ensureRootWorkerPresetId(WorkspaceSettings *bundle);
    bool copyMissingDefaultPresets(WorkspaceSettings *bundle);
    void syncPresetTaskKind(WorkerPreset *preset) const;
    void syncBundlePresetTaskKinds(WorkspaceSettings *bundle) const;
    int removePresetsUsingProfile(SettingsKind kind, QString profileId);
    void migrateLegacyProviders(QSettings *settings, WorkspaceSettings *bundle);
    void migrateFromNativeRegistry();
    void migrateProjectLocalProfiles();
    void migrateRoleBudgetsIntoProfiles();
    void writeProfileFile(const LlmProfile &profile) const;
    void removeProfileFile(QString id) const;
    QString profileFilePath(QString id) const;
    static QString sanitizeProfileFileStem(QString id);
    int profileIndexById(QString id) const;
    void ensureWorkerProfileIds(WorkspaceSettings *bundle);
    QString newProfileId();
    void applyLightDefaults();
    void migrateLightBackgrounds();
    bool projectWorkspaceSeeded() const;
    void seedProjectFromDefaults();
    void loadProjectWorkspace();
    void saveProjectWorkspace() const;
    void saveDefaultsWorkspace() const;
    WorkspaceSettings &projectBundle();
    const WorkspaceSettings &projectBundle() const;
    UsageStats &projectUsageRef();
    const UsageStats &projectUsageRef() const;
    void emitWorkspaceSignals(SettingsKind kind, bool limits, bool profiles,
                              bool presets, bool permissions, bool controls);

    WorkspaceSettings      _defaults;
    int                    _fontPointSize;
    QColor                 _textColor;
    QColor                 _windowColor;
    QColor                 _panelColor;
    QColor                 _accentColor;
    QColor                 _chatUserColor;
    QColor                 _chatAssistantColor;
    QColor                 _chatOtherColor;
    QString                _themeName;
    UsageStats             _globalUsage;
    /** Model tool calls over all time, by tool id (report/toolstatistic.ini). */
    QMap<QString, qint64>  _toolCalls;
    QMap<int, qint64>      _openWork;
    QMap<int, ProjectContext *> _openWorkContext;
    int                    _nextWorkId;
    QTimer                *_statsTimer;
    QTimer                *_persistTimer;
    QTimer                *_limitsSignalTimer;
    QTimer                *_profilesSignalTimer;
    QTimer                *_presetsSignalTimer;
    bool                   _persistDefaultsPending;
    bool                   _persistProjectPending;
    bool                   _showForwardedContext;
    bool                   _inspectAutoRequests;
    bool                   _inspectAutoResponses;
    bool                   _autoApprovePermissions;
    bool                   _dropLargeContextFiles;
    int                    _largeContextFileKb;
    QString                _uiLanguage;
    QString                _autocompleteProfileId;
    int                    _autocompleteMaxTokens;
    int                    _autocompleteDelayMs;
    int                    _autocompleteContextChars;
    QString                _localLaunchMode;
    QString                _modelLanguage;
    QByteArray             _mainWindowGeometry;
    QByteArray             _mainWindowState;
    QByteArray             _composerSplitterState;
    int                    _leftDockWidth;
    int                    _projectDockHeight;
    int                    _graphThumbDockHeight;
    QString                _blitzWorkerPresetId;
    /**
     * Sealed apiKey kept when this computer could not open it,
     * so a later save does not wipe the stored secret.
     */
    mutable QHash<QString, QString> _keptSealedApiKeys;
};

#endif // APPSETTINGS_H
