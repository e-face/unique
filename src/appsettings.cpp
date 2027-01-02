#include "appsettings.h"
#include "projectcontext.h"
#include "idgen.h"
#include "applocale.h"
#include "secretbox.h"
#include "modelcapabilities.h"
#include "toolcatalog.h"
#include "modelstore.h"
#include "localserver.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QtGlobal>
#include <QUuid>

//----------------------------------------------

static QString plainSecret(const QString &stored, bool *wasPlain, bool *failed)
{
    if (wasPlain)
        *wasPlain = false;
    if (failed)
        *failed = false;
    if (stored.isEmpty())
        return QString();
    if (!SecretBox::isSealed(stored))
    {
        if (wasPlain)
            *wasPlain = true;
        return stored;
    }
    bool ok = true;
    const QString plain = SecretBox::open(stored, &ok);
    if (!ok && failed)
        *failed = true;
    return plain;
}

//----------------------------------------------

static const int kDefaultMaxWorkerDepth       = 4;
static const int kDefaultMaxConcurrentWorkers = 6;
static const int kMinWorkerDepth              = 1;
static const int kMaxWorkerDepth              = 8;
static const int kMinConcurrentWorkers        = 1;
static const int kMaxConcurrentWorkers        = 64;
static const int kDefaultLlmTimeoutSec        = 300;
/** Knowledge item lifetime by user requests: 30 requests without being read. */
static const int kDefaultKnowledgeIdleRequests = 30;
static const int kMinKnowledgeIdleRequests     = 1;
static const int kMaxKnowledgeIdleRequests     = 1000;
static const int kMinLlmTimeoutSec            = 30;
static const int kMaxLlmTimeoutSec            = 3600;
static const int kDefaultRoleToolIterations[4] = { 1000, 1000, 1000, 1000 };
static const int kDefaultRoleContextCap[4]     = { 0, 32000, 16000, 16000 };
static const int kMinRoleToolIterations        = 2;
static const int kMaxRoleToolIterations        = 10000;
static const int kMaxRoleContextCap            = 4000000;
static const int kAppearanceVersion = 3;

//----------------------------------------------

static QString roleBudgetKey(int index)
{
    static const char *names[4] = { "manager", "executor", "tester", "tool" };
    if (index < 0 || index > 3)
        index = 0;
    return QString::fromUtf8(names[index]);
}

//----------------------------------------------

/**
 * @brief Marker line: the ini holds the full settings set, not only statistics.
 */
static QString workspaceSeededKey()
{
    return QString::fromUtf8("workspace/seeded");
}

//----------------------------------------------

WorkspaceSettings::WorkspaceSettings()
    : shellControl(true)
    , outsideFilesControl(true)
    , systemSettingsControl(true)
    , thinkingLevel(ThinkingMedium)
    , maxWorkerDepth(kDefaultMaxWorkerDepth)
    , maxConcurrentWorkers(kDefaultMaxConcurrentWorkers)
    , llmTimeoutSec(kDefaultLlmTimeoutSec)
    , knowledgeIdleRequests(kDefaultKnowledgeIdleRequests)
{
    for (int i = 0; i < 3; ++i)
        workerProfileId[i].clear();
}

//----------------------------------------------

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , _autocompleteMaxTokens(24)
    , _autocompleteDelayMs(600)
    , _fontPointSize(11)
    , _textColor(QString::fromUtf8("#000000"))
    , _windowColor(QString::fromUtf8("#ececed"))
    , _panelColor(QString::fromUtf8("#f3f3f3"))
    , _accentColor(QString::fromUtf8("#86c0ff"))
    , _chatUserColor(QString::fromUtf8("#f3f3f3"))
    , _chatAssistantColor(QString::fromUtf8("#f3f3f3"))
    , _chatOtherColor(QString::fromUtf8("#e8e9eb"))
    , _nextWorkId(0)
    , _statsTimer(0)
    , _persistTimer(0)
    , _limitsSignalTimer(0)
    , _profilesSignalTimer(0)
    , _presetsSignalTimer(0)
    , _persistDefaultsPending(false)
    , _persistProjectPending(false)
    , _showForwardedContext(true)
    , _inspectAutoRequests(false)
    , _inspectAutoResponses(false)
    , _autoApprovePermissions(false)
    , _dropLargeContextFiles(true)
    , _largeContextFileKb(4)
    , _uiLanguage(QString::fromUtf8("en"))
    , _modelLanguage(QString::fromUtf8("en"))
    , _mainWindowGeometry()
    , _mainWindowState()
    , _composerSplitterState()
    , _leftDockWidth(0)
    , _projectDockHeight(0)
    , _graphThumbDockHeight(0)
    , _blitzWorkerPresetId()
{
}

//----------------------------------------------

AppSettings *AppSettings::instance()
{
    static AppSettings *settings = 0;
    if (!settings)
        settings = new AppSettings(QCoreApplication::instance());
    return settings;
}

//----------------------------------------------

QString AppSettings::normalizeKey(QString key)
{
    key = key.trimmed();
    if (key.isEmpty())
        return QString();
#ifdef Q_OS_WIN
    key = key.toLower();
#endif
    if (key.contains(QChar('\n')))
    {
        const QStringList lines = key.split(QChar('\n'));
        for (int i = lines.size() - 1; i >= 0; --i)
        {
            const QString line = lines.at(i).trimmed();
            if (!line.isEmpty())
            {
                key = line;
                break;
            }
        }
    }
    const int space = key.indexOf(QChar(' '));
    if (space > 0)
        key = key.left(space);
    key.replace(QChar('\\'), QChar('/'));
    const int slash = key.lastIndexOf(QChar('/'));
    if (slash >= 0)
        key = key.mid(slash + 1);
#ifdef Q_OS_WIN
    const char *suffixes[] = { ".exe", ".cmd", ".bat", ".com", 0 };
    for (int s = 0; suffixes[s]; ++s)
    {
        const QString suf = QString::fromUtf8(suffixes[s]);
        if (key.endsWith(suf))
        {
            key.chop(suf.size());
            break;
        }
    }
#endif
    return key.trimmed();
}

//----------------------------------------------

void AppSettings::migrateLegacyCommands(WorkspaceSettings *bundle, const QStringList &keys)
{
    if (!bundle)
        return;
    foreach (const QString &item, keys)
    {
        const QString key = normalizeKey(item);
        if (key.isEmpty())
            continue;
        bool found = false;
        foreach (const PermissionGrant &grant, bundle->permissionGrants)
        {
            if (grant.programKey == key)
            {
                found = true;
                break;
            }
        }
        if (found)
            continue;
        PermissionGrant grant;
        grant.programKey = key;
        grant.actionText = key;
        bundle->permissionGrants.append(grant);
        bundle->alwaysCommands.insert(key);
    }
}

//----------------------------------------------

QString AppSettings::projectStoreDir(QString projectRoot)
{
    const QString root = QDir::cleanPath(projectRoot.trimmed());
    if (root.isEmpty())
        return QString();
    return root + QString::fromUtf8("/___project___");
}

//----------------------------------------------

QString AppSettings::bundledConfigDir()
{
    return QDir::cleanPath(QCoreApplication::applicationDirPath()
                           + QString::fromUtf8("/config"));
}

//----------------------------------------------

static void copyConfigFileIfMissing(const QString &fromDir, const QString &toDir,
                                    const QString &name)
{
    const QString from = QDir(fromDir).filePath(name);
    const QString to = QDir(toDir).filePath(name);
    if (!QFileInfo::exists(from) || QFileInfo::exists(to))
        return;
    QDir().mkpath(toDir);
    QFile::copy(from, to);
}

static void migrateWritableConfig(const QString &dest)
{
    static bool done = false;
    if (done)
        return;
    done = true;
    const QString source = AppSettings::bundledConfigDir();
    if (QDir::cleanPath(source) == QDir::cleanPath(dest))
        return;
    QDir().mkpath(dest);
    copyConfigFileIfMissing(source, dest, QString::fromUtf8("settings.ini"));
    copyConfigFileIfMissing(source, dest, QString::fromUtf8("mcp.ini"));
    // Tool limits: the working copy the tools read and the user may edit.
    copyConfigFileIfMissing(source, dest, QString::fromUtf8("tool_limits.ini"));
    const QString aiFrom = QDir(source).filePath(QString::fromUtf8("ai"));
    const QString aiTo = QDir(dest).filePath(QString::fromUtf8("ai"));
    QDir fromDir(aiFrom);
    if (!fromDir.exists())
        return;
    QDir().mkpath(aiTo);
    const QStringList names = fromDir.entryList(QStringList() << QString::fromUtf8("*.ini"),
                                                 QDir::Files);
    foreach (const QString &name, names)
        copyConfigFileIfMissing(aiFrom, aiTo, name);
}

//----------------------------------------------

QString AppSettings::configDir()
{
    // Writable configuration never lives next to the executable: the program
    // directory belongs to the installation and a package must not carry
    // anything the program writes while it runs (settings.ini, ai/, mcp.ini).
#if defined(Q_OS_WIN)
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
    {
        base = QDir::cleanPath(QDir::homePath()
                               + QString::fromUtf8("/AppData/Roaming/Unique/Unique"));
    }
#else
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (base.isEmpty())
    {
        base = QDir::cleanPath(QDir::homePath()
                               + QString::fromUtf8("/.config/Unique/Unique"));
    }
#endif
    const QString dir = QDir::cleanPath(base + QString::fromUtf8("/config"));
    migrateWritableConfig(dir);
    QDir().mkpath(dir);
    return dir;
}

//----------------------------------------------

QString AppSettings::aiProfilesDir()
{
    const QString dir = QDir::cleanPath(configDir() + QString::fromUtf8("/ai"));
    QDir().mkpath(dir);
    return dir;
}

//----------------------------------------------

QString AppSettings::settingsFilePath()
{
    return QDir::cleanPath(configDir() + QString::fromUtf8("/settings.ini"));
}

//----------------------------------------------

QString AppSettings::toolStatisticsPath()
{
    // The counters of the tool calls live with the reports of the program, not
    // in the settings: <app data>/report/toolstatistic.ini. configDir() is
    // <app data>/config, so its parent is the data folder itself.
    const QString data = QDir::cleanPath(configDir() + QString::fromUtf8("/.."));
    const QString dir = QDir::cleanPath(data + QString::fromUtf8("/report"));
    QDir().mkpath(dir);
    return QDir::cleanPath(dir + QString::fromUtf8("/toolstatistic.ini"));
}

//----------------------------------------------

QString AppSettings::sanitizeProfileFileStem(QString id)
{
    QString stem = id.trimmed();
    for (int i = 0; i < stem.size(); ++i)
    {
        const QChar ch = stem.at(i);
        const bool ok = ch.isLetterOrNumber() || ch == QChar('-') || ch == QChar('_');
        if (!ok)
            stem[i] = QChar('_');
    }
    if (stem.isEmpty())
        stem = QString::fromUtf8("profile");
    return stem;
}

//----------------------------------------------

QString AppSettings::profileFilePath(QString id) const
{
    return QDir::cleanPath(aiProfilesDir() + QChar('/')
                           + sanitizeProfileFileStem(id) + QString::fromUtf8(".ini"));
}

//----------------------------------------------

QString AppSettings::projectIniPath() const
{
    ProjectContext *context = ProjectContext::active();
    const QString dir = context ? context->storeDir() : QString();
    if (dir.isEmpty())
        return QString();
    return dir + QString::fromUtf8("/project.ini");
}

//----------------------------------------------

QMap<QString, QString> AppSettings::hotkeyOverrides() const
{
    QMap<QString, QString> out;
    const QString path = settingsFilePath();
    if (path.isEmpty() || !QFileInfo(path).exists())
        return out;
    QSettings settings(path, QSettings::IniFormat);
    settings.beginGroup(QString::fromUtf8("hotkeys"));
    const QStringList keys = settings.childKeys();
    for (int i = 0; i < keys.count(); ++i)
        out.insert(keys.at(i), settings.value(keys.at(i)).toString());
    settings.endGroup();
    return out;
}

//----------------------------------------------

void AppSettings::setHotkeyOverride(const QString &action, const QString &sequence)
{
    if (action.isEmpty())
        return;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("hotkeys/") + action, sequence);
    settings.sync();
}

//----------------------------------------------

void AppSettings::removeHotkeyOverride(const QString &action)
{
    if (action.isEmpty())
        return;
    const QString path = settingsFilePath();
    if (path.isEmpty() || !QFileInfo(path).exists())
        return;
    QSettings settings(path, QSettings::IniFormat);
    settings.remove(QString::fromUtf8("hotkeys/") + action);
    settings.sync();
}

//----------------------------------------------

void AppSettings::clearHotkeyOverrides()
{
    const QString path = settingsFilePath();
    if (path.isEmpty() || !QFileInfo(path).exists())
        return;
    QSettings settings(path, QSettings::IniFormat);
    settings.remove(QString::fromUtf8("hotkeys"));
    settings.sync();
}

//----------------------------------------------

QString AppSettings::projectRoot() const
{
    ProjectContext *context = ProjectContext::active();
    return context ? context->root() : QString();
}

//----------------------------------------------

bool AppSettings::hasProjectSettings() const
{
    ProjectContext *context = ProjectContext::active();
    return context && context->isOpen();
}

//----------------------------------------------

SettingsKind AppSettings::activeKind() const
{
    return hasProjectSettings() ? SettingsKindProject : SettingsKindDefaults;
}

//----------------------------------------------

WorkspaceSettings &AppSettings::projectBundle()
{
    if (ProjectContext *context = ProjectContext::active())
        return context->settings();
    static WorkspaceSettings emptyProject;
    return emptyProject;
}

//----------------------------------------------

const WorkspaceSettings &AppSettings::projectBundle() const
{
    if (ProjectContext *context = ProjectContext::active())
        return context->settings();
    static WorkspaceSettings emptyProject;
    return emptyProject;
}

//----------------------------------------------

UsageStats &AppSettings::projectUsageRef()
{
    if (ProjectContext *context = ProjectContext::active())
        return context->usageStats();
    static UsageStats emptyUsage;
    return emptyUsage;
}

//----------------------------------------------

const UsageStats &AppSettings::projectUsageRef() const
{
    if (ProjectContext *context = ProjectContext::active())
        return context->usageStats();
    static UsageStats emptyUsage;
    return emptyUsage;
}

//----------------------------------------------

WorkspaceSettings &AppSettings::ws(SettingsKind kind)
{
    return (kind == SettingsKindProject) ? projectBundle() : _defaults;
}

//----------------------------------------------

const WorkspaceSettings &AppSettings::ws(SettingsKind kind) const
{
    return (kind == SettingsKindProject) ? projectBundle() : _defaults;
}

//----------------------------------------------

WorkspaceSettings &AppSettings::activeWs()
{
    return ws(activeKind());
}

//----------------------------------------------

const WorkspaceSettings &AppSettings::activeWs() const
{
    return ws(activeKind());
}

//----------------------------------------------

const WorkspaceSettings &AppSettings::workspace(SettingsKind kind) const
{
    return ws(kind);
}

//----------------------------------------------

void AppSettings::emitWorkspaceSignals(SettingsKind kind, bool limits, bool profiles,
                                       bool presets, bool permissions, bool controls)
{
    // Signals that affect running workers apply only to the active set.
    const bool active = (kind == activeKind());
    if (limits && active)
        emit workerLimitsChanged();
    if (profiles && active)
        emit profilesChanged();
    if (presets && active)
        emit workerPresetsChanged();
    if (permissions && active)
        emit alwaysCommandsChanged();
    if (controls && active)
        emit controlFlagsChanged();
}

//----------------------------------------------

void AppSettings::appendGrant(WorkspaceSettings *bundle, PermissionGrant grant)
{
    if (!bundle)
        return;
    grant.programKey = normalizeKey(grant.programKey);
    if (grant.programKey.isEmpty())
        grant.programKey = normalizeKey(grant.actionText);
    if (grant.programKey.isEmpty())
        return;
    if (grant.actionText.trimmed().isEmpty())
        grant.actionText = grant.programKey;
    foreach (const PermissionGrant &existing, bundle->permissionGrants)
    {
        if (existing.programKey == grant.programKey)
            return;
    }
    bundle->permissionGrants.append(grant);
    bundle->alwaysCommands.insert(grant.programKey);
}

//----------------------------------------------

void AppSettings::loadPermissions(QSettings *settings, WorkspaceSettings *bundle)
{
    if (!settings || !bundle)
        return;

    bundle->permissionGrants.clear();
    bundle->alwaysCommands.clear();

    const int count = settings->beginReadArray(QString::fromUtf8("permissionGrants"));
    for (int i = 0; i < count; ++i)
    {
        settings->setArrayIndex(i);
        PermissionGrant grant;
        grant.programKey = settings->value(QString::fromUtf8("programKey")).toString();
        grant.actionText = settings->value(QString::fromUtf8("actionText")).toString();
        appendGrant(bundle, grant);
    }
    settings->endArray();

    if (bundle->permissionGrants.isEmpty())
    {
        QByteArray grantsJson = settings->value(QString::fromUtf8("permissionGrantsJson")).toByteArray();
        if (grantsJson.isEmpty())
            grantsJson = settings->value(QString::fromUtf8("permissionGrantsJson")).toString().toUtf8();
        if (grantsJson.isEmpty())
            grantsJson = settings->value(QString::fromUtf8("permissionGrants")).toByteArray();
        if (grantsJson.isEmpty())
            grantsJson = settings->value(QString::fromUtf8("permissionGrants")).toString().toUtf8();
        if (!grantsJson.isEmpty() && grantsJson.startsWith('['))
        {
            const QJsonDocument doc = QJsonDocument::fromJson(grantsJson);
            if (doc.isArray())
            {
                foreach (const QJsonValue &value, doc.array())
                {
                    if (!value.isObject())
                        continue;
                    const QJsonObject object = value.toObject();
                    PermissionGrant grant;
                    grant.programKey = object.value(QString::fromUtf8("programKey")).toString();
                    grant.actionText = object.value(QString::fromUtf8("actionText")).toString();
                    appendGrant(bundle, grant);
                }
            }
        }
    }

    migrateLegacyCommands(bundle,
                          settings->value(QString::fromUtf8("alwaysCommands")).toStringList());
    if (settings->contains(QString::fromUtf8("control/shell")))
        bundle->shellControl = settings->value(QString::fromUtf8("control/shell"), true).toBool();
    if (settings->contains(QString::fromUtf8("control/outsideFiles")))
        bundle->outsideFilesControl =
            settings->value(QString::fromUtf8("control/outsideFiles"), true).toBool();
    if (settings->contains(QString::fromUtf8("control/systemSettings")))
        bundle->systemSettingsControl =
            settings->value(QString::fromUtf8("control/systemSettings"), true).toBool();
}

//----------------------------------------------

void AppSettings::savePermissions(QSettings *settings, const WorkspaceSettings &bundle) const
{
    if (!settings)
        return;
    settings->remove(QString::fromUtf8("permissionGrants"));
    settings->remove(QString::fromUtf8("permissionGrantsJson"));
    settings->beginWriteArray(QString::fromUtf8("permissionGrants"));
    for (int i = 0; i < bundle.permissionGrants.size(); ++i)
    {
        settings->setArrayIndex(i);
        settings->setValue(QString::fromUtf8("programKey"), bundle.permissionGrants.at(i).programKey);
        settings->setValue(QString::fromUtf8("actionText"), bundle.permissionGrants.at(i).actionText);
    }
    settings->endArray();
    settings->setValue(QString::fromUtf8("alwaysCommands"),
                       QStringList(bundle.alwaysCommands.toList()));
    settings->setValue(QString::fromUtf8("control/shell"), bundle.shellControl);
    settings->setValue(QString::fromUtf8("control/outsideFiles"), bundle.outsideFilesControl);
    settings->setValue(QString::fromUtf8("control/systemSettings"), bundle.systemSettingsControl);
}

//----------------------------------------------

void AppSettings::loadWorkspaceIni(QSettings *settings, WorkspaceSettings *bundle)
{
    if (!settings || !bundle)
        return;

    loadPermissions(settings, bundle);

    bundle->maxWorkerDepth = qBound(kMinWorkerDepth,
                                    settings->value(QString::fromUtf8("workers/maxDepth"),
                                                    kDefaultMaxWorkerDepth).toInt(),
                                    kMaxWorkerDepth);
    bundle->maxConcurrentWorkers = qBound(kMinConcurrentWorkers,
                                          settings->value(QString::fromUtf8("workers/maxConcurrent"),
                                                          kDefaultMaxConcurrentWorkers).toInt(),
                                          kMaxConcurrentWorkers);
    bundle->llmTimeoutSec = qBound(kMinLlmTimeoutSec,
                                   settings->value(QString::fromUtf8("llm/requestTimeoutSec"),
                                                   kDefaultLlmTimeoutSec).toInt(),
                                   kMaxLlmTimeoutSec);
    bundle->knowledgeIdleRequests =
        qBound(kMinKnowledgeIdleRequests,
               settings->value(QString::fromUtf8("knowledge/maxIdleRequests"),
                               kDefaultKnowledgeIdleRequests).toInt(),
               kMaxKnowledgeIdleRequests);
    if (settings->contains(QString::fromUtf8("ui/thinkingLevel")))
        bundle->thinkingLevel = thinkingLevelFromString(
            settings->value(QString::fromUtf8("ui/thinkingLevel")).toString());
    else if (settings->contains(QString::fromUtf8("ui/reasoningEnabled")))
        bundle->thinkingLevel = settings->value(QString::fromUtf8("ui/reasoningEnabled"))
                                    .toBool() ? ThinkingMedium : ThinkingOff;
    else
        bundle->thinkingLevel = ThinkingMedium;

    const char *keys[] = { "manager", "executor", "tester" };
    for (int i = 0; i < 3; ++i)
    {
        QString id = settings->value(QString::fromUtf8("workerProfile/")
                                     + QString::fromUtf8(keys[i])).toString();
        if (id.isEmpty())
            id = settings->value(QString::fromUtf8("workerProvider/")
                                 + QString::fromUtf8(keys[i])).toString();
        if (!id.isEmpty())
            bundle->workerProfileId[i] = id;
    }
    ensureWorkerProfileIds(bundle);
    loadWorkerPresets(settings, bundle);
    bundle->rootWorkerPresetId =
        settings->value(QString::fromUtf8("workers/rootPresetId")).toString().trimmed();
    bundle->hiddenWorkerPresetIds.clear();
    const QStringList hidden =
        settings->value(QString::fromUtf8("workers/hiddenPresetIds")).toStringList();
    foreach (const QString &id, hidden)
    {
        const QString clean = id.trimmed();
        if (!clean.isEmpty())
            bundle->hiddenWorkerPresetIds.insert(clean);
    }
    ensureRootWorkerPresetId(bundle);
}

//----------------------------------------------

void AppSettings::saveWorkspaceIni(QSettings *settings, const WorkspaceSettings &bundle) const
{
    if (!settings)
        return;
    settings->setValue(workspaceSeededKey(), true);
    settings->setValue(QString::fromUtf8("workers/maxDepth"), bundle.maxWorkerDepth);
    settings->setValue(QString::fromUtf8("workers/maxConcurrent"), bundle.maxConcurrentWorkers);
    settings->setValue(QString::fromUtf8("llm/requestTimeoutSec"), bundle.llmTimeoutSec);
    settings->setValue(QString::fromUtf8("knowledge/maxIdleRequests"),
                       bundle.knowledgeIdleRequests);
    settings->setValue(QString::fromUtf8("ui/thinkingLevel"),
                       thinkingLevelToString(bundle.thinkingLevel));
    settings->remove(QString::fromUtf8("ui/reasoningEnabled"));
    settings->remove(QString::fromUtf8("workers/roleBudget"));
    const char *keys[] = { "manager", "executor", "tester" };
    for (int i = 0; i < 3; ++i)
    {
        settings->setValue(QString::fromUtf8("workerProfile/") + QString::fromUtf8(keys[i]),
                           bundle.workerProfileId[i]);
    }
    settings->remove(QString::fromUtf8("llmProfiles"));
    saveWorkerPresets(settings, bundle);
    settings->setValue(QString::fromUtf8("workers/rootPresetId"), bundle.rootWorkerPresetId);
    settings->setValue(QString::fromUtf8("workers/hiddenPresetIds"),
                       QStringList(bundle.hiddenWorkerPresetIds.toList()));
    savePermissions(settings, bundle);
}

//----------------------------------------------

bool AppSettings::projectWorkspaceSeeded() const
{
    const QString path = projectIniPath();
    if (path.isEmpty() || !QFileInfo(path).exists())
        return false;
    QSettings project(path, QSettings::IniFormat);
    return project.value(workspaceSeededKey(), false).toBool();
}

//----------------------------------------------

void AppSettings::seedProjectFromDefaults()
{
    WorkspaceSettings &project = projectBundle();
    project = _defaults;
    // Profile bodies are not copied: the project stores only id references into config/ai.
    project.profiles.clear();
    ensureWorkerProfileIds(&project);
    ensureWorkerPresetsSeeded(&project);
    ensureRootWorkerPresetId(&project);
    saveProjectWorkspace();
}

//----------------------------------------------

void AppSettings::loadProjectWorkspace()
{
    const QString path = projectIniPath();
    if (path.isEmpty())
    {
        seedProjectFromDefaults();
        return;
    }
    WorkspaceSettings &project = projectBundle();
    project = WorkspaceSettings();
    migrateProjectLocalProfiles();
    QSettings settings(path, QSettings::IniFormat);
    const bool hasThinking = settings.contains(QString::fromUtf8("ui/thinkingLevel"))
        || settings.contains(QString::fromUtf8("ui/reasoningEnabled"));
    loadWorkspaceIni(&settings, &project);
    // An old project has no level: the global default of new projects applies.
    if (!hasThinking)
        project.thinkingLevel = _defaults.thinkingLevel;
    project.profiles.clear();
    ensureWorkerPresetsSeeded(&project);
    ensureRootWorkerPresetId(&project);
    if (copyMissingDefaultPresets(&project))
        saveProjectWorkspace();
}

//----------------------------------------------

void AppSettings::saveProjectWorkspace() const
{
    if (!hasProjectSettings())
        return;
    const QString dir = projectStoreDir(projectRoot());
    if (dir.isEmpty() || !QDir(dir).exists())
        return;
    QSettings project(projectIniPath(), QSettings::IniFormat);
    saveWorkspaceIni(&project, ws(SettingsKindProject));
    project.sync();
}

//----------------------------------------------

void AppSettings::saveDefaultsWorkspace() const
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    saveWorkspaceIni(&settings, _defaults);
    settings.setValue(QString::fromUtf8("blitz/workerPresetId"), _blitzWorkerPresetId);
    settings.sync();
    saveProfiles();
}

//----------------------------------------------

void AppSettings::setProjectRoot(QString root)
{
    const QString trimmed = root.trimmed();
    const QString clean = trimmed.isEmpty() ? QString() : QDir::cleanPath(trimmed);
    ProjectContext *context = ProjectContext::active();

    if (clean.isEmpty() && !(context && context->isOpen()))
        return;

    const bool freshContext = context && context->isOpen()
            && context->root() == clean && !context->isStateLoaded();
    if (!freshContext)
    {
        flushPersist();
        if (context && context->isOpen() && context->root() == clean
            && context->isStateLoaded())
        {
            // Same root, but ___project___ was recreated: project statistics and settings
            // are taken from defaults again.
            if (!QFileInfo(projectIniPath()).exists())
            {
                projectUsageRef().clear();
                seedProjectFromDefaults();
                emit projectSettingsChanged();
                emitWorkspaceSignals(SettingsKindProject, true, true, true, true, true);
                emit usageChanged();
            }
            return;
        }

        save();
        if (_statsTimer)
            _statsTimer->stop();
    }

    if (clean.isEmpty())
    {
        if (context && context->isOpen())
            ProjectContext::closeActive();
        emit projectSettingsChanged();
        emitWorkspaceSignals(activeKind(), true, true, true, true, true);
        emit usageChanged();
        return;
    }

    context = ProjectContext::active();
    if (!context || !context->isOpen() || context->root() != clean)
    {
        context = new ProjectContext(clean, 0, false);
    }
    if (!context)
        return;

    // Read seeded before seedProjectFromDefaults, otherwise a fresh ini
    // is treated as old and foreign or empty keys can be pulled in wrongly.
    const bool seeded = projectWorkspaceSeeded();
    if (seeded)
    {
        loadProjectWorkspace();
        if (QFileInfo(projectIniPath()).exists())
        {
            QSettings project(projectIniPath(), QSettings::IniFormat);
            loadUsage(&project, &context->usageStats());
        }
        else
            context->usageStats().clear();
    }
    else
    {
        seedProjectFromDefaults();
        context->usageStats().clear();
    }
    maybeSeedGlobalUsage();
    context->setStateLoaded(true);
    emit projectSettingsChanged();
    emitWorkspaceSignals(activeKind(), true, true, true, true, true);
    emit usageChanged();
}

//----------------------------------------------

void AppSettings::load()
{
    migrateFromNativeRegistry();

    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    _defaults = WorkspaceSettings();
    loadProfiles();
    loadWorkspaceIni(&settings, &_defaults);
    if (!settings.contains(QString::fromUtf8("ui/thinkingLevel"))
        && settings.contains(QString::fromUtf8("ui/reasoningEnabled")))
    {
        settings.setValue(QString::fromUtf8("ui/thinkingLevel"),
                          thinkingLevelToString(_defaults.thinkingLevel));
        settings.remove(QString::fromUtf8("ui/reasoningEnabled"));
        settings.sync();
    }
    migrateRoleBudgetsIntoProfiles();
    ensureWorkerPresetsSeeded(&_defaults);
    ensureRootWorkerPresetId(&_defaults);

    _fontPointSize = settings.value(QString::fromUtf8("ui/fontPointSize"), 11).toInt();
    if (_fontPointSize < 8)
        _fontPointSize = 8;
    if (_fontPointSize > 24)
        _fontPointSize = 24;
    const int appearanceVersion = settings.value(
                                      QString::fromUtf8("ui/appearanceVersion"), 0).toInt();
    if (appearanceVersion < kAppearanceVersion)
        applyLightDefaults();
    else
    {
        _textColor = QColor(settings.value(QString::fromUtf8("ui/textColor"),
                                           QString::fromUtf8("#000000")).toString());
        _windowColor = QColor(settings.value(QString::fromUtf8("ui/windowColor"),
                                             QString::fromUtf8("#ececed")).toString());
        _panelColor = QColor(settings.value(QString::fromUtf8("ui/panelColor"),
                                            QString::fromUtf8("#f3f3f3")).toString());
        _accentColor = QColor(settings.value(QString::fromUtf8("ui/accentColor"),
                                             QString::fromUtf8("#86c0ff")).toString());
        _chatUserColor = QColor(settings.value(QString::fromUtf8("ui/chatUserColor"),
                                               QString::fromUtf8("#f3f3f3")).toString());
        _chatAssistantColor = QColor(settings.value(QString::fromUtf8("ui/chatAssistantColor"),
                                                    QString::fromUtf8("#f3f3f3")).toString());
        _chatOtherColor = QColor(settings.value(QString::fromUtf8("ui/chatOtherColor"),
                                                QString::fromUtf8("#e8e9eb")).toString());
        if (!_textColor.isValid())
            _textColor = QColor(QString::fromUtf8("#000000"));
        if (!_windowColor.isValid())
            _windowColor = QColor(QString::fromUtf8("#ececed"));
        if (!_panelColor.isValid())
            _panelColor = QColor(QString::fromUtf8("#f3f3f3"));
        if (!_accentColor.isValid())
            _accentColor = QColor(QString::fromUtf8("#86c0ff"));
        if (!_chatUserColor.isValid())
            _chatUserColor = QColor(QString::fromUtf8("#f3f3f3"));
        if (!_chatAssistantColor.isValid())
            _chatAssistantColor = QColor(QString::fromUtf8("#f3f3f3"));
        if (!_chatOtherColor.isValid())
            _chatOtherColor = QColor(QString::fromUtf8("#e8e9eb"));
    }
    _themeName = settings.value(QString::fromUtf8("ui/theme")).toString().trimmed();
    if (!_themeName.isEmpty() && !applyTheme(_themeName))
        _themeName.clear();
    // The old light-theme default was #1a1a1a. A saved default value is
    // migrated to pure black; custom colors and the dark theme stay untouched.
    if (isLightTheme() && _textColor == QColor(QString::fromUtf8("#1a1a1a")))
        _textColor = QColor(QString::fromUtf8("#000000"));
    migrateLightBackgrounds();
    loadUsage(&settings, &_globalUsage);
    loadToolCalls();
    projectUsageRef().clear();
    _showForwardedContext = settings.value(QString::fromUtf8("ui/showForwardedContext"),
                                           true).toBool();
    _inspectAutoRequests = settings.value(QString::fromUtf8("inspectAutoRequests"),
                                          false).toBool();
    _inspectAutoResponses = settings.value(QString::fromUtf8("inspectAutoResponses"),
                                           false).toBool();
    _autoApprovePermissions = settings.value(QString::fromUtf8("ui/autoApprovePermissions"),
                                             false).toBool();
    _dropLargeContextFiles = settings.value(QString::fromUtf8("ui/dropLargeContextFiles"),
                                            true).toBool();
    _largeContextFileKb = settings.value(QString::fromUtf8("ui/largeContextFileKb"), 4).toInt();
    if (_largeContextFileKb < 1)
        _largeContextFileKb = 1;
    if (_largeContextFileKb > 4096)
        _largeContextFileKb = 4096;
    _uiLanguage = settings.value(QString::fromUtf8("ui/language"),
                                 QString::fromUtf8("en")).toString().trimmed().toLower();
    if (_uiLanguage.isEmpty())
        _uiLanguage = QString::fromUtf8("en");
    // Autocomplete of the request: empty profile means the feature is off.
    _autocompleteProfileId = settings.value(QString::fromUtf8("autocomplete/profileId"),
                                            QString()).toString().trimmed();
    _autocompleteMaxTokens = settings.value(QString::fromUtf8("autocomplete/maxTokens"), 24).toInt();
    if (_autocompleteMaxTokens < 4)
        _autocompleteMaxTokens = 4;
    if (_autocompleteMaxTokens > 200)
        _autocompleteMaxTokens = 200;
    _autocompleteDelayMs = settings.value(QString::fromUtf8("autocomplete/delayMs"), 600).toInt();
    if (_autocompleteDelayMs < 100)
        _autocompleteDelayMs = 100;
    if (_autocompleteDelayMs > 10000)
        _autocompleteDelayMs = 10000;
    // How much of the main conversation goes into the request as a fragment.
    _autocompleteContextChars = settings.value(QString::fromUtf8("autocomplete/contextChars"),
                                               1500).toInt();
    if (_autocompleteContextChars < 0)
        _autocompleteContextChars = 0;
    if (_autocompleteContextChars > 20000)
        _autocompleteContextChars = 20000;
    _localLaunchMode = settings.value(QString::fromUtf8("localModels/launchMode"),
                                      QString::fromUtf8("auto")).toString().trimmed().toLower();
    if (_localLaunchMode != QString::fromUtf8("cpu")
        && _localLaunchMode != QString::fromUtf8("gpu"))
        _localLaunchMode = QString::fromUtf8("auto");
    _blitzWorkerPresetId = settings.value(QString::fromUtf8("blitz/workerPresetId"),
                                          QString()).toString().trimmed();
    _modelLanguage = settings.value(QString::fromUtf8("ui/modelLanguage"),
                                    QString::fromUtf8("en")).toString().trimmed().toLower();
    if (modelLanguageEnglishName(_modelLanguage).isEmpty())
        _modelLanguage = QString::fromUtf8("en");
    _mainWindowGeometry = QByteArray::fromBase64(
        settings.value(QString::fromUtf8("ui/mainWindowGeometry")).toString().toLatin1());
    _mainWindowState = QByteArray::fromBase64(
        settings.value(QString::fromUtf8("ui/mainWindowState")).toString().toLatin1());
    _composerSplitterState = QByteArray::fromBase64(
        settings.value(QString::fromUtf8("ui/composerSplitterState")).toString().toLatin1());
    _leftDockWidth = settings.value(QString::fromUtf8("ui/leftDockWidth"), 0).toInt();
    _projectDockHeight = settings.value(QString::fromUtf8("ui/projectDockHeight"), 0).toInt();
    _graphThumbDockHeight = settings.value(QString::fromUtf8("ui/graphThumbDockHeight"), 0).toInt();

    // No project is open yet: defaults stay active.
}

//----------------------------------------------

void AppSettings::save() const
{
    const_cast<AppSettings *>(this)->flushPersist();
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/fontPointSize"), _fontPointSize);
    settings.setValue(QString::fromUtf8("ui/appearanceVersion"), kAppearanceVersion);
    settings.setValue(QString::fromUtf8("ui/textColor"), _textColor.name());
    settings.setValue(QString::fromUtf8("ui/windowColor"), _windowColor.name());
    settings.setValue(QString::fromUtf8("ui/panelColor"), _panelColor.name());
    settings.setValue(QString::fromUtf8("ui/accentColor"), _accentColor.name());
    settings.setValue(QString::fromUtf8("ui/chatUserColor"), _chatUserColor.name());
    settings.setValue(QString::fromUtf8("ui/chatAssistantColor"), _chatAssistantColor.name());
    settings.setValue(QString::fromUtf8("ui/chatOtherColor"), _chatOtherColor.name());
    settings.setValue(QString::fromUtf8("ui/theme"), _themeName);
    settings.setValue(QString::fromUtf8("ui/showForwardedContext"), _showForwardedContext);
    settings.setValue(QString::fromUtf8("inspectAutoRequests"), _inspectAutoRequests);
    settings.setValue(QString::fromUtf8("inspectAutoResponses"), _inspectAutoResponses);
    settings.setValue(QString::fromUtf8("ui/autoApprovePermissions"), _autoApprovePermissions);
    settings.setValue(QString::fromUtf8("ui/thinkingLevel"),
                      thinkingLevelToString(_defaults.thinkingLevel));
    settings.remove(QString::fromUtf8("ui/reasoningEnabled"));
    settings.setValue(QString::fromUtf8("ui/dropLargeContextFiles"), _dropLargeContextFiles);
    settings.setValue(QString::fromUtf8("ui/largeContextFileKb"), _largeContextFileKb);
    settings.setValue(QString::fromUtf8("ui/language"), _uiLanguage);
    settings.setValue(QString::fromUtf8("ui/modelLanguage"), _modelLanguage);
    settings.setValue(QString::fromUtf8("blitz/workerPresetId"), _blitzWorkerPresetId);
    if (!_mainWindowGeometry.isEmpty())
        settings.setValue(QString::fromUtf8("ui/mainWindowGeometry"),
                          QString::fromLatin1(_mainWindowGeometry.toBase64()));
    if (!_mainWindowState.isEmpty())
        settings.setValue(QString::fromUtf8("ui/mainWindowState"),
                          QString::fromLatin1(_mainWindowState.toBase64()));
    if (!_composerSplitterState.isEmpty())
        settings.setValue(QString::fromUtf8("ui/composerSplitterState"),
                          QString::fromLatin1(_composerSplitterState.toBase64()));
    if (_leftDockWidth > 0)
        settings.setValue(QString::fromUtf8("ui/leftDockWidth"), _leftDockWidth);
    if (_projectDockHeight > 0)
        settings.setValue(QString::fromUtf8("ui/projectDockHeight"), _projectDockHeight);
    if (_graphThumbDockHeight > 0)
        settings.setValue(QString::fromUtf8("ui/graphThumbDockHeight"), _graphThumbDockHeight);
    saveUsage(&settings, _globalUsage);
    settings.sync();

    saveDefaultsWorkspace();

    if (hasProjectSettings())
    {
        const QString dir = projectStoreDir(projectRoot());
        if (!dir.isEmpty() && QDir(dir).exists())
        {
            QSettings project(projectIniPath(), QSettings::IniFormat);
            saveUsage(&project, projectUsageRef());
            project.sync();
            saveProjectWorkspace();
        }
    }
}

//----------------------------------------------

void AppSettings::save(SettingsKind kind) const
{
    if (kind == SettingsKindProject)
    {
        saveProjectWorkspace();
        return;
    }
    saveDefaultsWorkspace();
}

//----------------------------------------------

bool AppSettings::isCommandAlwaysAllowed(QString programKey) const
{
    return isCommandAlwaysAllowed(activeKind(), programKey);
}

//----------------------------------------------

bool AppSettings::isCommandAlwaysAllowed(SettingsKind kind, QString programKey) const
{
    const QString key = normalizeKey(programKey);
    if (key.isEmpty())
        return false;
    const WorkspaceSettings &bundle = ws(kind);
    if (bundle.alwaysCommands.contains(key))
        return true;
    foreach (const PermissionGrant &grant, bundle.permissionGrants)
    {
        if (normalizeKey(grant.programKey) == key)
            return true;
        if (normalizeKey(grant.actionText) == key)
            return true;
    }
    return false;
}

//----------------------------------------------

void AppSettings::addAlwaysAllowedCommand(QString programKey, QString actionText)
{
    addAlwaysAllowedCommand(activeKind(), programKey, actionText);
}

//----------------------------------------------

void AppSettings::addAlwaysAllowedCommand(SettingsKind kind, QString programKey,
                                          QString actionText)
{
    const QString key = normalizeKey(programKey);
    if (key.isEmpty())
        return;
    WorkspaceSettings &bundle = ws(kind);
    if (!actionText.trimmed().isEmpty())
    {
        for (int i = 0; i < bundle.permissionGrants.size(); ++i)
        {
            if (bundle.permissionGrants.at(i).programKey == key)
            {
                bundle.permissionGrants[i].actionText = actionText.trimmed();
                bundle.alwaysCommands.insert(key);
                schedulePersist(kind);
                emit alwaysCommandsChanged();
                return;
            }
        }
        PermissionGrant grant;
        grant.programKey = key;
        grant.actionText = actionText.trimmed();
        bundle.permissionGrants.append(grant);
    }
    else if (bundle.alwaysCommands.contains(key))
    {
        return;
    }
    else
    {
        PermissionGrant grant;
        grant.programKey = key;
        grant.actionText = key;
        bundle.permissionGrants.append(grant);
    }
    bundle.alwaysCommands.insert(key);
    schedulePersist(kind);
    emit alwaysCommandsChanged();
}

//----------------------------------------------

void AppSettings::addAlwaysAllowedCommands(const QStringList &keys)
{
    addAlwaysAllowedCommands(activeKind(), keys);
}

//----------------------------------------------

void AppSettings::addAlwaysAllowedCommands(SettingsKind kind, const QStringList &keys)
{
    WorkspaceSettings &bundle = ws(kind);
    bool changed = false;
    foreach (const QString &item, keys)
    {
        const QString key = normalizeKey(item);
        if (key.isEmpty() || bundle.alwaysCommands.contains(key))
            continue;
        PermissionGrant grant;
        grant.programKey = key;
        grant.actionText = key;
        bundle.permissionGrants.append(grant);
        bundle.alwaysCommands.insert(key);
        changed = true;
    }
    if (!changed)
        return;
    schedulePersist(kind);
    emit alwaysCommandsChanged();
}

//----------------------------------------------

void AppSettings::removeAlwaysAllowedCommand(QString programKey)
{
    removeAlwaysAllowedCommand(activeKind(), programKey);
}

//----------------------------------------------

void AppSettings::removeAlwaysAllowedCommand(SettingsKind kind, QString programKey)
{
    const QString key = normalizeKey(programKey);
    if (key.isEmpty())
        return;
    WorkspaceSettings &bundle = ws(kind);
    for (int i = bundle.permissionGrants.size() - 1; i >= 0; --i)
    {
        if (bundle.permissionGrants.at(i).programKey == key)
            bundle.permissionGrants.removeAt(i);
    }
    if (!bundle.alwaysCommands.contains(key))
        return;
    bundle.alwaysCommands.remove(key);
    schedulePersist(kind);
    emit alwaysCommandsChanged();
}

//----------------------------------------------

QStringList AppSettings::alwaysAllowedCommands() const
{
    return alwaysAllowedCommands(activeKind());
}

//----------------------------------------------

QStringList AppSettings::alwaysAllowedCommands(SettingsKind kind) const
{
    return ws(kind).alwaysCommands.toList();
}

//----------------------------------------------

QList<PermissionGrant> AppSettings::permissionGrants() const
{
    return permissionGrants(activeKind());
}

//----------------------------------------------

QList<PermissionGrant> AppSettings::permissionGrants(SettingsKind kind) const
{
    return ws(kind).permissionGrants;
}

//----------------------------------------------

bool AppSettings::shellControlEnabled() const
{
    return shellControlEnabled(activeKind());
}

//----------------------------------------------

bool AppSettings::shellControlEnabled(SettingsKind kind) const
{
    return ws(kind).shellControl;
}

//----------------------------------------------

void AppSettings::setShellControlEnabled(bool enabled)
{
    setShellControlEnabled(activeKind(), enabled);
}

//----------------------------------------------

void AppSettings::setShellControlEnabled(SettingsKind kind, bool enabled)
{
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.shellControl == enabled)
        return;
    bundle.shellControl = enabled;
    schedulePersist(kind);
    emit controlFlagsChanged();
}

//----------------------------------------------

bool AppSettings::outsideFilesControlEnabled() const
{
    return outsideFilesControlEnabled(activeKind());
}

//----------------------------------------------

bool AppSettings::outsideFilesControlEnabled(SettingsKind kind) const
{
    return ws(kind).outsideFilesControl;
}

//----------------------------------------------

void AppSettings::setOutsideFilesControlEnabled(bool enabled)
{
    setOutsideFilesControlEnabled(activeKind(), enabled);
}

//----------------------------------------------

void AppSettings::setOutsideFilesControlEnabled(SettingsKind kind, bool enabled)
{
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.outsideFilesControl == enabled)
        return;
    bundle.outsideFilesControl = enabled;
    schedulePersist(kind);
    emit controlFlagsChanged();
}

//----------------------------------------------

bool AppSettings::systemSettingsControlEnabled() const
{
    return systemSettingsControlEnabled(activeKind());
}

//----------------------------------------------

bool AppSettings::systemSettingsControlEnabled(SettingsKind kind) const
{
    return ws(kind).systemSettingsControl;
}

//----------------------------------------------

void AppSettings::setSystemSettingsControlEnabled(bool enabled)
{
    setSystemSettingsControlEnabled(activeKind(), enabled);
}

//----------------------------------------------

void AppSettings::setSystemSettingsControlEnabled(SettingsKind kind, bool enabled)
{
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.systemSettingsControl == enabled)
        return;
    bundle.systemSettingsControl = enabled;
    schedulePersist(kind);
    emit controlFlagsChanged();
}

//----------------------------------------------

int AppSettings::fontPointSize() const
{
    return _fontPointSize;
}

//----------------------------------------------

void AppSettings::setFontPointSize(int size)
{
    _fontPointSize = qBound(8, size, 24);
}

//----------------------------------------------

QColor AppSettings::textColor() const
{
    return _textColor;
}

//----------------------------------------------

void AppSettings::setTextColor(QColor color)
{
    if (color.isValid())
        _textColor = color;
}

//----------------------------------------------

QColor AppSettings::windowColor() const
{
    return _windowColor;
}

//----------------------------------------------

void AppSettings::setWindowColor(QColor color)
{
    if (color.isValid())
        _windowColor = color;
}

//----------------------------------------------

QColor AppSettings::panelColor() const
{
    return _panelColor;
}

//----------------------------------------------

void AppSettings::setPanelColor(QColor color)
{
    if (color.isValid())
        _panelColor = color;
}

//----------------------------------------------

QColor AppSettings::accentColor() const
{
    return _accentColor;
}

//----------------------------------------------

void AppSettings::setAccentColor(QColor color)
{
    if (color.isValid())
        _accentColor = color;
}

//----------------------------------------------

QColor AppSettings::chatUserColor() const
{
    return _chatUserColor;
}

//----------------------------------------------

void AppSettings::setChatUserColor(QColor color)
{
    if (color.isValid())
        _chatUserColor = color;
}

//----------------------------------------------

QColor AppSettings::chatAssistantColor() const
{
    return _chatAssistantColor;
}

//----------------------------------------------

void AppSettings::setChatAssistantColor(QColor color)
{
    if (color.isValid())
        _chatAssistantColor = color;
}

//----------------------------------------------

QColor AppSettings::chatOtherColor() const
{
    return _chatOtherColor;
}

//----------------------------------------------

void AppSettings::setChatOtherColor(QColor color)
{
    if (color.isValid())
        _chatOtherColor = color;
}

//----------------------------------------------

QColor AppSettings::inputColor() const
{
    if (isLightTheme())
        return QColor(QString::fromUtf8("#f3f3f3"));
    QColor c = _panelColor.lighter(118);
    if (!c.isValid())
        c = QColor(QString::fromUtf8("#454545"));
    return c;
}

//----------------------------------------------

QColor AppSettings::toolbarColor() const
{
    // Flat background matching the window, with no band of a different brightness.
    if (isLightTheme())
        return _windowColor.isValid() ? _windowColor
                                      : QColor(QString::fromUtf8("#ececed"));
    QColor c = _windowColor.lighter(185);
    if (!c.isValid())
        c = QColor(QString::fromUtf8("#4f4f4f"));
    return c;
}

//----------------------------------------------

QColor AppSettings::borderColor() const
{
    return isLightTheme() ? QColor(QString::fromUtf8("#e5e5e5"))
                          : QColor(QString::fromUtf8("#555555"));
}

//----------------------------------------------

QColor AppSettings::workerCardColor(WorkerType type, bool root) const
{
    const bool light = isLightTheme();
    switch (type)
    {
    case WorkerTypeExecutor:
        return QColor(QString::fromUtf8(light ? "#d9e7df" : "#26332c"));
    case WorkerTypeTester:
        return QColor(QString::fromUtf8(light ? "#ece6d9" : "#34302a"));
    case WorkerTypeTool:
        return QColor(QString::fromUtf8(light ? "#e4ddeb" : "#2f2a37"));
    case WorkerTypeManager:
    default:
        if (root)
            return QColor(QString::fromUtf8(light ? "#cbd9e9" : "#28313d"));
        return QColor(QString::fromUtf8(light ? "#dce5ed" : "#262f39"));
    }
}

//----------------------------------------------

QColor AppSettings::workerCardTextColor() const
{
    return QColor(QString::fromUtf8(isLightTheme() ? "#243044" : "#e3e8ef"));
}

//----------------------------------------------

QColor AppSettings::workerCardMutedColor() const
{
    return QColor(QString::fromUtf8(isLightTheme() ? "#5d6d7e" : "#9aa5b1"));
}

//----------------------------------------------

QColor AppSettings::mutedTextColor() const
{
    return isLightTheme() ? QColor(QString::fromUtf8("#737373"))
                          : QColor(QString::fromUtf8("#8a8a8a"));
}

//----------------------------------------------

QColor AppSettings::selectionColor() const
{
    // Selection and focus use the accent of the theme in both themes, so light
    // and dark show the same blue on selected rows, menus and fields.
    return _accentColor;
}

//----------------------------------------------

QColor AppSettings::selectionTextColor() const
{
    // Contrasting text on the selection background: a light accent (or a
    // custom light colour) takes dark text, a dark one white text.
    if (_accentColor.lightness() >= 128)
        return QColor(QString::fromUtf8("#101418"));
    return QColor(QString::fromUtf8("#ffffff"));
}

//----------------------------------------------

QColor AppSettings::scrollbarColor() const
{
    return isLightTheme() ? QColor(QString::fromUtf8("#d4d4d4"))
                          : QColor(QString::fromUtf8("#6a6a6a"));
}

//----------------------------------------------

bool AppSettings::isLightTheme() const
{
    return _windowColor.lightness() >= 140;
}

//----------------------------------------------

QColor AppSettings::chatBackgroundColor() const
{
    if (isLightTheme())
        return _windowColor;
    return QColor(_panelColor).darker(108);
}

//----------------------------------------------

bool AppSettings::showForwardedContext() const
{
    return _showForwardedContext;
}

//----------------------------------------------

void AppSettings::setShowForwardedContext(bool enabled)
{
    if (_showForwardedContext == enabled)
        return;
    _showForwardedContext = enabled;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/showForwardedContext"), _showForwardedContext);
    settings.sync();
    emit displayOptionsChanged();
}

//----------------------------------------------

bool AppSettings::inspectAutoRequests() const
{
    return _inspectAutoRequests;
}

//----------------------------------------------

void AppSettings::setInspectAutoRequests(bool enabled)
{
    if (_inspectAutoRequests == enabled)
        return;
    _inspectAutoRequests = enabled;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("inspectAutoRequests"), _inspectAutoRequests);
    settings.sync();
}

//----------------------------------------------

bool AppSettings::inspectAutoResponses() const
{
    return _inspectAutoResponses;
}

//----------------------------------------------

void AppSettings::setInspectAutoResponses(bool enabled)
{
    if (_inspectAutoResponses == enabled)
        return;
    _inspectAutoResponses = enabled;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("inspectAutoResponses"), _inspectAutoResponses);
    settings.sync();
}

//----------------------------------------------

bool AppSettings::autoApprovePermissions() const
{
    return _autoApprovePermissions;
}

//----------------------------------------------

void AppSettings::setAutoApprovePermissions(bool enabled)
{
    if (_autoApprovePermissions == enabled)
        return;
    _autoApprovePermissions = enabled;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/autoApprovePermissions"), _autoApprovePermissions);
    settings.sync();
    emit displayOptionsChanged();
}

//----------------------------------------------

ThinkingLevel AppSettings::thinkingLevel() const
{
    return activeWs().thinkingLevel;
}

//----------------------------------------------

ThinkingLevel AppSettings::thinkingLevel(SettingsKind kind) const
{
    return ws(kind).thinkingLevel;
}

//----------------------------------------------

ThinkingLevel AppSettings::thinkingLevelFor(ProjectContext *context) const
{
    if (context && context->isOpen())
        return context->settings().thinkingLevel;
    return thinkingLevel();
}

//----------------------------------------------

void AppSettings::setThinkingLevel(ThinkingLevel level)
{
    setThinkingLevel(activeKind(), level);
}

//----------------------------------------------

void AppSettings::setThinkingLevel(SettingsKind kind, ThinkingLevel level)
{
    if (ws(kind).thinkingLevel == level)
        return;
    ws(kind).thinkingLevel = level;
    if (kind == SettingsKindProject && hasProjectSettings())
    {
        saveProjectWorkspace();
    }
    else
    {
        QSettings settings(settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QString::fromUtf8("ui/thinkingLevel"),
                          thinkingLevelToString(_defaults.thinkingLevel));
        settings.remove(QString::fromUtf8("ui/reasoningEnabled"));
        settings.sync();
    }
    emit displayOptionsChanged();
}

//----------------------------------------------

bool AppSettings::profileSupportsThinking(const LlmProfile &profile)
{
    if (profile.supportsReasoning)
        return true;
    if (thinkingEndpointSupports(profile.baseUrl, profile.model))
        return true;
    const QString extra = profile.extraBody.toLower();
    return extra.contains(QString::fromUtf8("enable_thinking"))
           || extra.contains(QString::fromUtf8("\"thinking\""))
           || extra.contains(QString::fromUtf8("reasoning_effort"));
}

//----------------------------------------------

bool AppSettings::dropLargeContextFiles() const
{
    return _dropLargeContextFiles;
}

//----------------------------------------------

void AppSettings::setDropLargeContextFiles(bool enabled)
{
    if (_dropLargeContextFiles == enabled)
        return;
    _dropLargeContextFiles = enabled;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/dropLargeContextFiles"), _dropLargeContextFiles);
    settings.sync();
}

//----------------------------------------------

int AppSettings::largeContextFileKb() const
{
    return _largeContextFileKb;
}

//----------------------------------------------

void AppSettings::setLargeContextFileKb(int kb)
{
    if (kb < 1)
        kb = 1;
    if (kb > 4096)
        kb = 4096;
    if (_largeContextFileKb == kb)
        return;
    _largeContextFileKb = kb;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/largeContextFileKb"), _largeContextFileKb);
    settings.sync();
}

//----------------------------------------------

int AppSettings::largeContextFileBytes() const
{
    return _largeContextFileKb * 1024;
}

//----------------------------------------------

QString AppSettings::uiLanguage() const
{
    return _uiLanguage;
}

//----------------------------------------------

void AppSettings::persistUiLanguage(QString code)
{
    code = code.trimmed().toLower();
    if (code.isEmpty())
        code = QString::fromUtf8("en");
    _uiLanguage = code;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/language"), _uiLanguage);
    settings.sync();
}

//----------------------------------------------

void AppSettings::setUiLanguage(QString code)
{
    AppLocale::instance()->setLanguage(code);
}

//----------------------------------------------

QString AppSettings::autocompleteProfileId() const
{
    return _autocompleteProfileId;
}

int AppSettings::autocompleteMaxTokens() const
{
    return _autocompleteMaxTokens;
}

int AppSettings::autocompleteDelayMs() const
{
    return _autocompleteDelayMs;
}

int AppSettings::autocompleteContextChars() const
{
    return _autocompleteContextChars;
}

void AppSettings::setAutocompleteContextChars(int chars)
{
    if (chars < 0)
        chars = 0;
    if (chars > 20000)
        chars = 20000;
    _autocompleteContextChars = chars;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("autocomplete/contextChars"),
                      _autocompleteContextChars);
    settings.sync();
    emit autocompleteSettingsChanged();
}

QString AppSettings::localLaunchMode() const
{
    return _localLaunchMode.isEmpty() ? QString::fromUtf8("auto") : _localLaunchMode;
}

void AppSettings::setLocalLaunchMode(QString mode)
{
    mode = mode.trimmed().toLower();
    if (mode != QString::fromUtf8("cpu") && mode != QString::fromUtf8("gpu"))
        mode = QString::fromUtf8("auto");
    if (_localLaunchMode == mode)
        return;
    _localLaunchMode = mode;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("localModels/launchMode"), _localLaunchMode);
    settings.sync();
    emit localModelSettingsChanged();
}

void AppSettings::setAutocompleteProfileId(QString profileId)
{
    _autocompleteProfileId = profileId.trimmed();
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("autocomplete/profileId"), _autocompleteProfileId);
    settings.sync();
    emit autocompleteSettingsChanged();
}

void AppSettings::setAutocompleteMaxTokens(int tokens)
{
    if (tokens < 4)
        tokens = 4;
    if (tokens > 200)
        tokens = 200;
    _autocompleteMaxTokens = tokens;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("autocomplete/maxTokens"), _autocompleteMaxTokens);
    settings.sync();
    emit autocompleteSettingsChanged();
}

void AppSettings::setAutocompleteDelayMs(int delayMs)
{
    if (delayMs < 100)
        delayMs = 100;
    if (delayMs > 10000)
        delayMs = 10000;
    _autocompleteDelayMs = delayMs;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("autocomplete/delayMs"), _autocompleteDelayMs);
    settings.sync();
    emit autocompleteSettingsChanged();
}

//----------------------------------------------

QList<AppSettings::ModelLanguage> AppSettings::modelLanguages()
{
    // The interface offers its own three languages plus the most widely used ones.
    // The English name is what goes into the prompt: the model understands it
    // regardless of the catalogue.
    QList<ModelLanguage> list;
    list << ModelLanguage("en", "English",            "English");
    list << ModelLanguage("ru", "Русский",            "Russian");
    list << ModelLanguage("zh", "中文",               "Chinese");
    list << ModelLanguage("es", "Español",            "Spanish");
    list << ModelLanguage("pt", "Português",          "Portuguese");
    list << ModelLanguage("de", "Deutsch",            "German");
    list << ModelLanguage("fr", "Français",           "French");
    list << ModelLanguage("it", "Italiano",           "Italian");
    list << ModelLanguage("ja", "日本語",             "Japanese");
    list << ModelLanguage("ko", "한국어",             "Korean");
    list << ModelLanguage("ar", "العربية",            "Arabic");
    list << ModelLanguage("tr", "Türkçe",             "Turkish");
    list << ModelLanguage("pl", "Polski",             "Polish");
    list << ModelLanguage("uk", "Українська",         "Ukrainian");
    list << ModelLanguage("hi", "हिन्दी",              "Hindi");
    list << ModelLanguage("id", "Bahasa Indonesia",   "Indonesian");
    list << ModelLanguage("vi", "Tiếng Việt",         "Vietnamese");
    list << ModelLanguage("nl", "Nederlands",         "Dutch");
    list << ModelLanguage("cs", "Čeština",            "Czech");
    list << ModelLanguage("sv", "Svenska",            "Swedish");
    list << ModelLanguage("fa", "فارسی",              "Persian");
    list << ModelLanguage("he", "עברית",              "Hebrew");
    list << ModelLanguage("th", "ไทย",                "Thai");
    list << ModelLanguage("el", "Ελληνικά",           "Greek");
    return list;
}

//----------------------------------------------

QString AppSettings::modelLanguageEnglishName(const QString &code)
{
    const QString key = code.trimmed().toLower();
    if (key.isEmpty())
        return QString();
    const QList<ModelLanguage> list = modelLanguages();
    foreach (const ModelLanguage &entry, list)
    {
        if (entry.code == key)
            return entry.englishName;
    }
    return QString();
}

//----------------------------------------------

QString AppSettings::modelLanguage() const
{
    return _modelLanguage;
}

//----------------------------------------------

void AppSettings::setModelLanguage(const QString &code)
{
    const QString key = code.trimmed().toLower();
    if (modelLanguageEnglishName(key).isEmpty())
        return;
    if (key == _modelLanguage)
        return;
    _modelLanguage = key;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("ui/modelLanguage"), _modelLanguage);
    settings.sync();
    emit modelLanguageChanged(_modelLanguage);
}

//----------------------------------------------

QByteArray AppSettings::mainWindowGeometry() const
{
    return _mainWindowGeometry;
}

//----------------------------------------------

QByteArray AppSettings::mainWindowState() const
{
    return _mainWindowState;
}

//----------------------------------------------

void AppSettings::setMainWindowLayout(const QByteArray &geometry, const QByteArray &state)
{
    _mainWindowGeometry = geometry;
    _mainWindowState = state;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    if (!geometry.isEmpty())
        settings.setValue(QString::fromUtf8("ui/mainWindowGeometry"),
                          QString::fromLatin1(geometry.toBase64()));
    if (!state.isEmpty())
        settings.setValue(QString::fromUtf8("ui/mainWindowState"),
                          QString::fromLatin1(state.toBase64()));
    settings.sync();
}

//----------------------------------------------

QByteArray AppSettings::composerSplitterState() const
{
    return splitterState(QString::fromUtf8("composerSplitter"));
}

//----------------------------------------------

void AppSettings::setComposerSplitterState(const QByteArray &state)
{
    setSplitterState(QString::fromUtf8("composerSplitter"), state);
}

//----------------------------------------------

QByteArray AppSettings::splitterState(const QString &name) const
{
    if (name.isEmpty())
        return QByteArray();
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    const QString key = QString::fromUtf8("ui/") + name + QString::fromUtf8("State");
    return QByteArray::fromBase64(settings.value(key).toString().toLatin1());
}

//----------------------------------------------

void AppSettings::setSplitterState(const QString &name, const QByteArray &state)
{
    if (name.isEmpty() || state.isEmpty())
        return;
    if (name == QString::fromUtf8("composerSplitter"))
        _composerSplitterState = state;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    const QString key = QString::fromUtf8("ui/") + name + QString::fromUtf8("State");
    settings.setValue(key, QString::fromLatin1(state.toBase64()));
    settings.sync();
}

//----------------------------------------------

int AppSettings::leftDockWidth() const
{
    return _leftDockWidth;
}

//----------------------------------------------

int AppSettings::projectDockHeight() const
{
    return _projectDockHeight;
}

//----------------------------------------------

int AppSettings::graphThumbDockHeight() const
{
    return _graphThumbDockHeight;
}

//----------------------------------------------

void AppSettings::setMainWindowDockSplit(int leftWidth, int projectHeight, int graphHeight)
{
    _leftDockWidth = qMax(0, leftWidth);
    _projectDockHeight = qMax(0, projectHeight);
    _graphThumbDockHeight = qMax(0, graphHeight);
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    if (_leftDockWidth > 0)
        settings.setValue(QString::fromUtf8("ui/leftDockWidth"), _leftDockWidth);
    if (_projectDockHeight > 0)
        settings.setValue(QString::fromUtf8("ui/projectDockHeight"), _projectDockHeight);
    if (_graphThumbDockHeight > 0)
        settings.setValue(QString::fromUtf8("ui/graphThumbDockHeight"), _graphThumbDockHeight);
    settings.sync();
}

//----------------------------------------------

void AppSettings::applyLightDefaults()
{
    _textColor = QColor(QString::fromUtf8("#000000"));
    _windowColor = QColor(QString::fromUtf8("#ececed"));
    _panelColor = QColor(QString::fromUtf8("#f3f3f3"));
    _accentColor = QColor(QString::fromUtf8("#86c0ff"));
    _chatUserColor = QColor(QString::fromUtf8("#f3f3f3"));
    _chatAssistantColor = QColor(QString::fromUtf8("#f3f3f3"));
    _chatOtherColor = QColor(QString::fromUtf8("#e8e9eb"));
}

//----------------------------------------------

void AppSettings::migrateLightBackgrounds()
{
    // The old light-theme backgrounds were 5% lighter. Only exact old defaults
    // are migrated; custom user colours and the dark theme stay untouched.
    if (!isLightTheme())
        return;
    if (_windowColor == QColor(QString::fromUtf8("#f7f7f8")))
        _windowColor = QColor(QString::fromUtf8("#ececed"));
    if (_panelColor == QColor(QString::fromUtf8("#ffffff")))
        _panelColor = QColor(QString::fromUtf8("#f3f3f3"));
    if (_chatUserColor == QColor(QString::fromUtf8("#ffffff")))
        _chatUserColor = QColor(QString::fromUtf8("#f3f3f3"));
    if (_chatAssistantColor == QColor(QString::fromUtf8("#ffffff")))
        _chatAssistantColor = QColor(QString::fromUtf8("#f3f3f3"));
    if (_chatOtherColor == QColor(QString::fromUtf8("#f3f4f6")))
        _chatOtherColor = QColor(QString::fromUtf8("#e8e9eb"));
    // The light theme accent used to be #1565c0; the saved old default follows
    // the dark theme accent so every accent indicator is the same blue.
    if (_accentColor == QColor(QString::fromUtf8("#1565c0")))
        _accentColor = QColor(QString::fromUtf8("#86c0ff"));
}

//----------------------------------------------

QString AppSettings::themesDirectory()
{
    return QDir(QCoreApplication::applicationDirPath())
        .filePath(QString::fromUtf8("config/themes"));
}

//----------------------------------------------

static QString themeDisplayName(const QString &path)
{
    QSettings file(path, QSettings::IniFormat);
    file.setIniCodec("UTF-8");
    QString name = file.value(QString::fromUtf8("theme/name")).toString().trimmed();
    if (name.isEmpty())
        name = QFileInfo(path).completeBaseName();
    return name;
}

//----------------------------------------------

QStringList AppSettings::themeNames() const
{
    QStringList names;
    QDir dir(themesDirectory());
    const QStringList files = dir.entryList(QStringList() << QString::fromUtf8("*.ini"),
                                            QDir::Files, QDir::Name);
    for (int i = 0; i < files.size(); ++i)
    {
        const QString name = themeDisplayName(dir.filePath(files.at(i)));
        if (!name.isEmpty() && !names.contains(name))
            names.append(name);
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

//----------------------------------------------

QString AppSettings::themeFileFor(const QString &displayName) const
{
    QDir dir(themesDirectory());
    const QStringList files = dir.entryList(QStringList() << QString::fromUtf8("*.ini"),
                                            QDir::Files, QDir::Name);
    for (int i = 0; i < files.size(); ++i)
    {
        const QString path = dir.filePath(files.at(i));
        if (themeDisplayName(path).compare(displayName, Qt::CaseInsensitive) == 0)
            return path;
    }
    return QString();
}

//----------------------------------------------

bool AppSettings::applyTheme(const QString &displayName)
{
    const QString path = themeFileFor(displayName);
    if (path.isEmpty())
        return false;

    // A theme file names only the colors it changes; the rest stays light.
    applyLightDefaults();

    QSettings file(path, QSettings::IniFormat);
    file.setIniCodec("UTF-8");
    file.beginGroup(QString::fromUtf8("theme"));
    struct Entry { const char *key; QColor *value; };
    Entry entries[] = {
        { "text",          &_textColor },
        { "window",        &_windowColor },
        { "panel",         &_panelColor },
        { "accent",        &_accentColor },
        { "chatUser",      &_chatUserColor },
        { "chatAssistant", &_chatAssistantColor },
        { "chatOther",     &_chatOtherColor }
    };
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i)
    {
        const QColor color(file.value(QString::fromLatin1(entries[i].key)).toString().trimmed());
        if (color.isValid())
            *entries[i].value = color;
    }
    file.endGroup();

    if (isLightTheme() && _textColor == QColor(QString::fromUtf8("#1a1a1a")))
        _textColor = QColor(QString::fromUtf8("#000000"));
    migrateLightBackgrounds();
    _themeName = displayName;
    return true;
}

//----------------------------------------------

void UsageStats::clear()
{
    promptTokens = 0;
    completionTokens = 0;
    totalTokens = 0;
    cachedPromptTokens = 0;
    requestCount = 0;
    workMs = 0;
    byRole.clear();
}

//----------------------------------------------

void UsageStats::add(int prompt, int completion, int total, int cached, QString role)
{
    if (prompt > 0)
        promptTokens += prompt;
    if (completion > 0)
        completionTokens += completion;
    if (total > 0)
        totalTokens += total;
    else if (prompt > 0 || completion > 0)
        totalTokens += qMax(0, prompt) + qMax(0, completion);
    if (cached > 0)
        cachedPromptTokens += cached;
    ++requestCount;

    const QString key = role.trimmed().isEmpty() ? QString::fromUtf8("other") : role.trimmed();
    RoleUsageStats &usage = byRole[key];
    ++usage.requests;
    usage.promptTokens += qMax(0, prompt);
    usage.completionTokens += qMax(0, completion);
    usage.cachedPromptTokens += qMax(0, cached);
}

//----------------------------------------------

void AppSettings::addUsage(int promptTokens, int completionTokens, int totalTokens,
                           int cachedPromptTokens, QString role)
{
    addUsageFor(hasProjectSettings() ? ProjectContext::active() : 0,
                promptTokens, completionTokens, totalTokens, cachedPromptTokens, role);
}

//----------------------------------------------

void AppSettings::addUsageFor(ProjectContext *context, int promptTokens, int completionTokens,
                              int totalTokens, int cachedPromptTokens, QString role)
{
    _globalUsage.add(promptTokens, completionTokens, totalTokens, cachedPromptTokens, role);
    if (context && context->isOpen())
        context->usageStats().add(promptTokens, completionTokens, totalTokens,
                                  cachedPromptTokens, role);
    scheduleStatsSave();
}

//----------------------------------------------

int AppSettings::beginWork()
{
    return beginWork(hasProjectSettings() ? ProjectContext::active() : 0);
}

//----------------------------------------------

int AppSettings::beginWork(ProjectContext *context)
{
    const int id = ++_nextWorkId;
    if (id <= 0)
        _nextWorkId = 1;
    const int stored = _nextWorkId;
    _openWork.insert(stored, QDateTime::currentMSecsSinceEpoch());
    if (context)
        _openWorkContext.insert(stored, context);
    return stored;
}

//----------------------------------------------

void AppSettings::endWork(int id)
{
    if (id <= 0 || !_openWork.contains(id))
        return;
    const qint64 started = _openWork.take(id);
    ProjectContext *context = _openWorkContext.take(id);
    const qint64 ms = QDateTime::currentMSecsSinceEpoch() - started;
    if (ms <= 0)
        return;
    _globalUsage.workMs += ms;
    if (context && context->isOpen())
        context->usageStats().workMs += ms;
    else if (hasProjectSettings())
        projectUsageRef().workMs += ms;
    scheduleStatsSave();
}

//----------------------------------------------

void AppSettings::notifyProjectActivated()
{
    emit projectSettingsChanged();
    emitWorkspaceSignals(activeKind(), true, true, true, true, true);
    emit usageChanged();
}

//----------------------------------------------

qint64 AppSettings::liveWorkMs(bool project) const
{
    if (project && !hasProjectSettings())
        return 0;
    qint64 total = project ? projectUsageRef().workMs : _globalUsage.workMs;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (QMap<int, qint64>::const_iterator it = _openWork.constBegin();
         it != _openWork.constEnd(); ++it)
        total += qMax(qint64(0), now - it.value());
    return total;
}

//----------------------------------------------

UsageStats AppSettings::globalUsage() const
{
    return _globalUsage;
}

//----------------------------------------------

UsageStats AppSettings::projectUsage() const
{
    return projectUsageRef();
}

//----------------------------------------------

qint64 AppSettings::cachedPromptTokens() const
{
    return _globalUsage.cachedPromptTokens;
}

//----------------------------------------------

QStringList AppSettings::usageRoles() const
{
    return _globalUsage.byRole.keys();
}

//----------------------------------------------

qint64 AppSettings::roleRequestCount(QString role) const
{
    return _globalUsage.byRole.value(role).requests;
}

//----------------------------------------------

qint64 AppSettings::rolePromptTokens(QString role) const
{
    return _globalUsage.byRole.value(role).promptTokens;
}

//----------------------------------------------

qint64 AppSettings::roleCompletionTokens(QString role) const
{
    return _globalUsage.byRole.value(role).completionTokens;
}

//----------------------------------------------

qint64 AppSettings::roleCachedPromptTokens(QString role) const
{
    return _globalUsage.byRole.value(role).cachedPromptTokens;
}

//----------------------------------------------

void AppSettings::loadUsage(QSettings *settings, UsageStats *stats)
{
    if (!stats)
        return;
    stats->clear();
    if (!settings)
        return;
    stats->promptTokens = settings->value(QString::fromUtf8("stats/promptTokens"), 0).toLongLong();
    stats->completionTokens = settings->value(QString::fromUtf8("stats/completionTokens"), 0).toLongLong();
    stats->totalTokens = settings->value(QString::fromUtf8("stats/totalTokens"), 0).toLongLong();
    stats->requestCount = settings->value(QString::fromUtf8("stats/requestCount"), 0).toLongLong();
    stats->cachedPromptTokens = settings->value(QString::fromUtf8("stats/cachedPromptTokens"), 0).toLongLong();
    stats->workMs = settings->value(QString::fromUtf8("stats/workMs"), 0).toLongLong();
    settings->beginGroup(QString::fromUtf8("statsByRole"));
    foreach (const QString &role, settings->childGroups())
    {
        settings->beginGroup(role);
        RoleUsageStats usage;
        usage.requests = settings->value(QString::fromUtf8("requests"), 0).toLongLong();
        usage.promptTokens = settings->value(QString::fromUtf8("promptTokens"), 0).toLongLong();
        usage.completionTokens = settings->value(QString::fromUtf8("completionTokens"), 0).toLongLong();
        usage.cachedPromptTokens = settings->value(QString::fromUtf8("cachedPromptTokens"), 0).toLongLong();
        settings->endGroup();
        stats->byRole.insert(role, usage);
    }
    settings->endGroup();
}

//----------------------------------------------

void AppSettings::saveUsage(QSettings *settings, const UsageStats &stats) const
{
    if (!settings)
        return;
    settings->setValue(QString::fromUtf8("stats/promptTokens"), stats.promptTokens);
    settings->setValue(QString::fromUtf8("stats/completionTokens"), stats.completionTokens);
    settings->setValue(QString::fromUtf8("stats/totalTokens"), stats.totalTokens);
    settings->setValue(QString::fromUtf8("stats/requestCount"), stats.requestCount);
    settings->setValue(QString::fromUtf8("stats/cachedPromptTokens"), stats.cachedPromptTokens);
    settings->setValue(QString::fromUtf8("stats/workMs"), stats.workMs);
    settings->remove(QString::fromUtf8("statsByRole"));
    saveRoleStats(settings, stats);
}

//----------------------------------------------

void AppSettings::resetUsage()
{
    projectUsageRef().clear();
    if (_statsTimer)
        _statsTimer->stop();
    saveStats();
    emit usageChanged();
}

//----------------------------------------------

void AppSettings::reseedOpenProject()
{
    if (!hasProjectSettings())
        return;
    projectUsageRef().clear();
    if (_statsTimer)
        _statsTimer->stop();
    seedProjectFromDefaults();
    saveStats();
    emit projectSettingsChanged();
    emitWorkspaceSignals(SettingsKindProject, true, true, true, true, true);
    emit usageChanged();
}

//----------------------------------------------

void AppSettings::resetGlobalUsage()
{
    _globalUsage.clear();
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("stats/initialized"), true);
    saveUsage(&settings, _globalUsage);
    saveStats();
    emit usageChanged();
}

//----------------------------------------------

void AppSettings::saveRoleStats(QSettings *settings, const UsageStats &stats) const
{
    if (!settings)
        return;
    settings->beginGroup(QString::fromUtf8("statsByRole"));
    for (QMap<QString, RoleUsageStats>::const_iterator it = stats.byRole.constBegin();
         it != stats.byRole.constEnd(); ++it)
    {
        settings->beginGroup(it.key());
        settings->setValue(QString::fromUtf8("requests"), it.value().requests);
        settings->setValue(QString::fromUtf8("promptTokens"), it.value().promptTokens);
        settings->setValue(QString::fromUtf8("completionTokens"), it.value().completionTokens);
        settings->setValue(QString::fromUtf8("cachedPromptTokens"), it.value().cachedPromptTokens);
        settings->endGroup();
    }
    settings->endGroup();
}

//----------------------------------------------

void AppSettings::saveStats() const
{
    QSettings global(settingsFilePath(), QSettings::IniFormat);
    global.setValue(QString::fromUtf8("stats/initialized"), true);
    saveUsage(&global, _globalUsage);
    saveToolCalls();
    if (!hasProjectSettings())
        return;
    const QString dir = projectStoreDir(projectRoot());
    if (dir.isEmpty() || !QDir(dir).exists())
        return;
    QSettings project(projectIniPath(), QSettings::IniFormat);
    saveUsage(&project, projectUsageRef());
}

//----------------------------------------------
// Calls of the model tools: one counter per tool id for the whole time the
// program is used. The counters have their own file, report/toolstatistic.ini
// in the application data folder; settings.ini never holds them any more.
// Older builds kept them in settings.ini under toolStats/<id>: such keys are
// moved once on load (summed into the file) and removed from settings.ini.

QString AppSettings::encodeToolKey(QString id)
{
    // QSettings reads a slash as a group separator: keep the id in one key of
    // the tools group.
    id.replace(QString::fromUtf8("%"), QString::fromUtf8("%25"));
    id.replace(QString::fromUtf8("/"), QString::fromUtf8("%2F"));
    return id;
}

QString AppSettings::decodeToolKey(QString key)
{
    key.replace(QString::fromUtf8("%2F"), QString::fromUtf8("/"));
    key.replace(QString::fromUtf8("%25"), QString::fromUtf8("%"));
    return key;
}

void AppSettings::loadToolCalls()
{
    _toolCalls.clear();
    QSettings file(toolStatisticsPath(), QSettings::IniFormat);
    file.setIniCodec("UTF-8");
    file.beginGroup(QString::fromUtf8("tools"));
    const QStringList keys = file.childKeys();
    for (int i = 0; i < keys.size(); ++i)
    {
        const QString id = decodeToolKey(keys.at(i));
        bool ok = false;
        const qint64 count = file.value(keys.at(i)).toLongLong(&ok);
        if (!id.isEmpty() && ok && count > 0)
            _toolCalls.insert(id, _toolCalls.value(id, 0) + count);
    }
    file.endGroup();
    migrateLegacyToolCalls();
}

void AppSettings::saveToolCalls() const
{
    const QString path = toolStatisticsPath();
    QSettings file(path, QSettings::IniFormat);
    file.setIniCodec("UTF-8");
    file.beginGroup(QString::fromUtf8("tools"));
    file.remove(QString());
    for (QMap<QString, qint64>::const_iterator it = _toolCalls.constBegin();
         it != _toolCalls.constEnd(); ++it)
    {
        if (it.value() > 0)
            file.setValue(encodeToolKey(it.key()), it.value());
    }
    file.endGroup();
    file.sync();
}

//----------------------------------------------
// One-time move of the counters of the older builds: settings.ini kept them
// under toolStats/<id>. They are summed into the report file, then the whole
// toolStats group leaves settings.ini; every other key there stays as it was.

void AppSettings::migrateLegacyToolCalls()
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.beginGroup(QString::fromUtf8("toolStats"));
    const QStringList keys = settings.childKeys();
    if (keys.isEmpty())
    {
        settings.endGroup();
        return;
    }
    QMap<QString, qint64> legacy;
    for (int i = 0; i < keys.size(); ++i)
    {
        const QString id = decodeToolKey(keys.at(i));
        bool ok = false;
        const qint64 count = settings.value(keys.at(i)).toLongLong(&ok);
        if (!id.isEmpty() && ok && count > 0)
            legacy.insert(id, legacy.value(id, 0) + count);
    }
    settings.endGroup();
    settings.remove(QString::fromUtf8("toolStats"));
    settings.sync();

    if (legacy.isEmpty())
        return;
    for (QMap<QString, qint64>::const_iterator it = legacy.constBegin();
         it != legacy.constEnd(); ++it)
    {
        _toolCalls.insert(it.key(), _toolCalls.value(it.key(), 0) + it.value());
    }
    saveToolCalls();
    qWarning("Unique: %d tool counter(s) moved from settings.ini to %s",
             legacy.size(), qPrintable(toolStatisticsPath()));
}

void AppSettings::noteToolCall(const QString &id)
{
    const QString name = id.trimmed();
    if (name.isEmpty())
        return;
    _toolCalls.insert(name, _toolCalls.value(name, 0) + 1);
    scheduleStatsSave();
}

QMap<QString, qint64> AppSettings::toolCallCounts() const
{
    return _toolCalls;
}

void AppSettings::flushToolStats()
{
    saveStats();
}

QString AppSettings::toolStatisticsText(const QStringList &knownIds) const
{
    // Every tool the model can call is listed, a tool never called with 0.
    QStringList ids;
    for (int i = 0; i < knownIds.size(); ++i)
    {
        const QString id = knownIds.at(i).trimmed();
        if (!id.isEmpty() && !ids.contains(id))
            ids.append(id);
    }
    for (QMap<QString, qint64>::const_iterator it = _toolCalls.constBegin();
         it != _toolCalls.constEnd(); ++it)
    {
        if (!ids.contains(it.key()))
            ids.append(it.key());
    }
    struct Row
    {
        QString id;
        qint64 count;
    };
    QList<Row> rows;
    qint64 total = 0;
    for (int i = 0; i < ids.size(); ++i)
    {
        Row row;
        row.id = ids.at(i);
        row.count = _toolCalls.value(row.id, 0);
        total += row.count;
        rows.append(row);
    }
    for (int i = 1; i < rows.size(); ++i)
    {
        const Row key = rows.at(i);
        int j = i - 1;
        while (j >= 0 && (rows.at(j).count < key.count
                          || (rows.at(j).count == key.count && rows.at(j).id > key.id)))
        {
            rows.replace(j + 1, rows.at(j));
            --j;
        }
        rows.replace(j + 1, key);
    }
    QStringList lines;
    lines << tr("Tool call statistics");
    for (int i = 0; i < rows.size(); ++i)
        lines << QString::fromUtf8("%1 — %2").arg(rows.at(i).id).arg(rows.at(i).count);
    lines << tr("Total calls: %1").arg(total);
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

void AppSettings::maybeSeedGlobalUsage()
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    if (settings.contains(QString::fromUtf8("stats/initialized")))
        return;
    if (_globalUsage.requestCount <= 0 && projectUsageRef().requestCount > 0)
        _globalUsage = projectUsageRef();
    settings.setValue(QString::fromUtf8("stats/initialized"), true);
    saveUsage(&settings, _globalUsage);
}

//----------------------------------------------

void AppSettings::scheduleStatsSave()
{
    if (!_statsTimer)
    {
        _statsTimer = new QTimer(this);
        _statsTimer->setSingleShot(true);
        connect(_statsTimer, SIGNAL(timeout()), this, SLOT(sltFlushStats()));
    }
    if (!_statsTimer->isActive())
        _statsTimer->start(5000);
}

//----------------------------------------------

void AppSettings::schedulePersist(SettingsKind kind)
{
    if (kind == SettingsKindProject)
        _persistProjectPending = true;
    else
        _persistDefaultsPending = true;
    if (!_persistTimer)
    {
        _persistTimer = new QTimer(this);
        _persistTimer->setSingleShot(true);
        connect(_persistTimer, SIGNAL(timeout()), this, SLOT(sltFlushPersist()));
    }
    _persistTimer->start(400);
}

//----------------------------------------------

void AppSettings::flushPersist()
{
    if (_persistTimer)
        _persistTimer->stop();
    sltFlushPersist();
}

//----------------------------------------------

void AppSettings::sltFlushPersist()
{
    if (_persistDefaultsPending)
    {
        _persistDefaultsPending = false;
        saveDefaultsWorkspace();
    }
    if (_persistProjectPending)
    {
        _persistProjectPending = false;
        saveProjectWorkspace();
    }
}

//----------------------------------------------

void AppSettings::scheduleWorkerLimitsSignal()
{
    if (!_limitsSignalTimer)
    {
        _limitsSignalTimer = new QTimer(this);
        _limitsSignalTimer->setSingleShot(true);
        connect(_limitsSignalTimer, SIGNAL(timeout()),
                this, SLOT(sltEmitWorkerLimitsChanged()));
    }
    _limitsSignalTimer->start(300);
}

//----------------------------------------------

void AppSettings::sltEmitWorkerLimitsChanged()
{
    emit workerLimitsChanged();
}

//----------------------------------------------

void AppSettings::scheduleProfilesSignal()
{
    if (!_profilesSignalTimer)
    {
        _profilesSignalTimer = new QTimer(this);
        _profilesSignalTimer->setSingleShot(true);
        connect(_profilesSignalTimer, SIGNAL(timeout()),
                this, SLOT(sltEmitProfilesChanged()));
    }
    _profilesSignalTimer->start(300);
}

//----------------------------------------------

void AppSettings::sltEmitProfilesChanged()
{
    emit profilesChanged();
}

//----------------------------------------------

void AppSettings::scheduleWorkerPresetsSignal()
{
    if (!_presetsSignalTimer)
    {
        _presetsSignalTimer = new QTimer(this);
        _presetsSignalTimer->setSingleShot(true);
        connect(_presetsSignalTimer, SIGNAL(timeout()),
                this, SLOT(sltEmitWorkerPresetsChanged()));
    }
    _presetsSignalTimer->start(300);
}

//----------------------------------------------

void AppSettings::sltEmitWorkerPresetsChanged()
{
    emit workerPresetsChanged();
}

//----------------------------------------------

bool AppSettings::profilesEqual(const LlmProfile &a, const LlmProfile &b)
{
    return a.id == b.id
           && a.name == b.name
           && a.baseUrl == b.baseUrl
           && a.model == b.model
           && a.apiKey == b.apiKey
           && a.modality == b.modality
           && a.purpose == b.purpose
           && a.balanceUrl == b.balanceUrl
           && a.balanceJsonPath == b.balanceJsonPath
           && a.requestPath == b.requestPath
           && a.taskPath == b.taskPath
           && a.catalogUrl == b.catalogUrl
           && a.extraBody == b.extraBody
           && a.supportsReasoning == b.supportsReasoning
           && a.maxToolIterations == b.maxToolIterations
           && a.contextCap == b.contextCap;
}

//----------------------------------------------

bool AppSettings::presetsEqual(const WorkerPreset &a, const WorkerPreset &b)
{
    return a.id == b.id
           && a.type == b.type
           && a.profileId == b.profileId
           && a.taskKind == b.taskKind
           && a.specialization == b.specialization
           && a.toolIdsSet == b.toolIdsSet
           && a.toolIds == b.toolIds;
}

//----------------------------------------------

void AppSettings::sltFlushStats()
{
    saveStats();
}

//----------------------------------------------

int AppSettings::maxWorkerDepth() const
{
    return maxWorkerDepth(activeKind());
}

//----------------------------------------------

int AppSettings::maxWorkerDepth(SettingsKind kind) const
{
    return ws(kind).maxWorkerDepth;
}

//----------------------------------------------

void AppSettings::setMaxWorkerDepth(int depth)
{
    setMaxWorkerDepth(activeKind(), depth);
}

//----------------------------------------------

void AppSettings::setMaxWorkerDepth(SettingsKind kind, int depth)
{
    const int value = qBound(kMinWorkerDepth, depth, kMaxWorkerDepth);
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.maxWorkerDepth == value)
        return;
    bundle.maxWorkerDepth = value;
    schedulePersist(kind);
    if (kind == activeKind())
        scheduleWorkerLimitsSignal();
}

//----------------------------------------------

int AppSettings::maxConcurrentWorkers() const
{
    return maxConcurrentWorkers(activeKind());
}

//----------------------------------------------

int AppSettings::maxConcurrentWorkers(SettingsKind kind) const
{
    return ws(kind).maxConcurrentWorkers;
}

//----------------------------------------------

void AppSettings::setMaxConcurrentWorkers(int count)
{
    setMaxConcurrentWorkers(activeKind(), count);
}

//----------------------------------------------

void AppSettings::setMaxConcurrentWorkers(SettingsKind kind, int count)
{
    const int value = qBound(kMinConcurrentWorkers, count, kMaxConcurrentWorkers);
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.maxConcurrentWorkers == value)
        return;
    bundle.maxConcurrentWorkers = value;
    schedulePersist(kind);
    if (kind == activeKind())
        scheduleWorkerLimitsSignal();
}

//----------------------------------------------

int AppSettings::llmTimeoutSec() const
{
    return llmTimeoutSec(activeKind());
}

//----------------------------------------------

int AppSettings::llmTimeoutSec(SettingsKind kind) const
{
    return ws(kind).llmTimeoutSec;
}

//----------------------------------------------

void AppSettings::setLlmTimeoutSec(int seconds)
{
    setLlmTimeoutSec(activeKind(), seconds);
}

//----------------------------------------------

void AppSettings::setLlmTimeoutSec(SettingsKind kind, int seconds)
{
    const int value = qBound(kMinLlmTimeoutSec, seconds, kMaxLlmTimeoutSec);
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.llmTimeoutSec == value)
        return;
    bundle.llmTimeoutSec = value;
    schedulePersist(kind);
    if (kind == activeKind())
        scheduleWorkerLimitsSignal();
}

//----------------------------------------------

int AppSettings::knowledgeIdleRequests() const
{
    return ws(activeKind()).knowledgeIdleRequests;
}

//----------------------------------------------

void AppSettings::setKnowledgeIdleRequests(int requests)
{
    const int value = qBound(kMinKnowledgeIdleRequests, requests, kMaxKnowledgeIdleRequests);
    WorkspaceSettings &bundle = ws(activeKind());
    if (bundle.knowledgeIdleRequests == value)
        return;
    bundle.knowledgeIdleRequests = value;
    schedulePersist(activeKind());
}

//----------------------------------------------

int AppSettings::normalizeProfileContextCap(int tokens)
{
    int value = tokens;
    if (value < 0)
        value = 0;
    if (value > 0 && value < 4096)
        value = 4096;
    if (value > kMaxRoleContextCap)
        value = kMaxRoleContextCap;
    if (value == 128000)
        value = 0;
    return value;
}

//----------------------------------------------

void AppSettings::migrateRoleBudgetsIntoProfiles()
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    if (settings.value(QString::fromUtf8("ui/roleBudgetMigratedToProfiles"), false).toBool())
        return;

    int roleToolIterations[4];
    int roleContextCap[4];
    for (int i = 0; i < 4; ++i)
    {
        roleToolIterations[i] = kDefaultRoleToolIterations[i];
        roleContextCap[i] = kDefaultRoleContextCap[i];
    }
    settings.beginGroup(QString::fromUtf8("workers/roleBudget"));
    for (int i = 0; i < 4; ++i)
    {
        const QString key = roleBudgetKey(i);
        roleToolIterations[i] =
            qBound(kMinRoleToolIterations,
                   settings.value(key + QString::fromUtf8("/toolIterations"),
                                   kDefaultRoleToolIterations[i]).toInt(),
                   kMaxRoleToolIterations);
        roleContextCap[i] =
            normalizeProfileContextCap(
                settings.value(key + QString::fromUtf8("/contextCap"),
                               kDefaultRoleContextCap[i]).toInt());
    }
    settings.endGroup();

    static const WorkerType roles[4] = {
        WorkerTypeManager, WorkerTypeExecutor, WorkerTypeTester, WorkerTypeTool
    };
    bool changed = false;
    for (int i = 0; i < 4; ++i)
    {
        const LlmProfile mapped = profileForWorkerType(SettingsKindDefaults, roles[i]);
        const int idx = profileIndexById(mapped.id);
        if (idx < 0)
            continue;
        LlmProfile &p = _defaults.profiles[idx];
        if (p.maxToolIterations != roleToolIterations[i]
            || p.contextCap != roleContextCap[i])
        {
            p.maxToolIterations = roleToolIterations[i];
            p.contextCap = roleContextCap[i];
            changed = true;
        }
    }
    if (changed)
        saveProfiles();
    settings.setValue(QString::fromUtf8("ui/roleBudgetMigratedToProfiles"), true);
    settings.sync();
}

//----------------------------------------------

qint64 AppSettings::promptTokens() const
{
    return _globalUsage.promptTokens;
}

//----------------------------------------------

qint64 AppSettings::completionTokens() const
{
    return _globalUsage.completionTokens;
}

//----------------------------------------------

qint64 AppSettings::totalTokens() const
{
    return _globalUsage.totalTokens;
}

//----------------------------------------------

qint64 AppSettings::requestCount() const
{
    return _globalUsage.requestCount;
}

//----------------------------------------------

QString AppSettings::newProfileId()
{
    // A member function now: the existing profiles are visible, so the id cannot repeat.
    QStringList takenProfileIds;
    foreach (const LlmProfile &existingProfile, _defaults.profiles)
        takenProfileIds.append(existingProfile.id);
    QString id = uniqueNewId(takenProfileIds);
    if (id.startsWith(QChar('{')))
        id.remove(0, 1);
    if (id.endsWith(QChar('}')))
        id.chop(1);
    return id;
}

//----------------------------------------------

int AppSettings::profileIndexById(QString id) const
{
    const QString trimmed = id.trimmed();
    if (trimmed.isEmpty())
        return -1;
    for (int i = 0; i < _defaults.profiles.size(); ++i)
    {
        if (_defaults.profiles.at(i).id == trimmed)
            return i;
    }
    return -1;
}

//----------------------------------------------

void AppSettings::ensureWorkerProfileIds(WorkspaceSettings *bundle)
{
    if (!bundle)
        return;
    QString fallback;
    if (!_defaults.profiles.isEmpty())
        fallback = _defaults.profiles.first().id;
    for (int i = 0; i < 3; ++i)
    {
        if (profileIndexById(bundle->workerProfileId[i]) < 0)
            bundle->workerProfileId[i] = fallback;
    }
}

//----------------------------------------------

void AppSettings::migrateLegacyProviders(QSettings *settings, WorkspaceSettings *bundle)
{
    if (!settings || !bundle)
        return;

    LlmProfile deepseek;
    deepseek.id = QString::fromUtf8("deepseek");
    deepseek.name = QString::fromUtf8("DeepSeek");
    deepseek.baseUrl = QString::fromUtf8("https://api.deepseek.com");
    deepseek.model = settings->value(QString::fromUtf8("model/deepseek")).toString();
    if (deepseek.model.isEmpty())
        deepseek.model = settings->value(QString::fromUtf8("model"),
                                         QString::fromUtf8("deepseek-v4-flash")).toString();
    deepseek.apiKey = plainSecret(settings->value(QString::fromUtf8("apiKey/deepseek")).toString(),
                                  0, 0);
    if (deepseek.apiKey.isEmpty())
        deepseek.apiKey = plainSecret(settings->value(QString::fromUtf8("apiKey")).toString(),
                                      0, 0);
    if (deepseek.apiKey.isEmpty())
        deepseek.apiKey = QString::fromLocal8Bit(qgetenv("DEEPSEEK_API_KEY"));
    deepseek.balanceUrl = QString::fromUtf8("/user/balance");
    deepseek.purpose = QString::fromUtf8(
        "General LLM: coding, reasoning, agent tool use");

    LlmProfile groq;
    groq.id = QString::fromUtf8("groq");
    groq.name = QString::fromUtf8("Groq");
    groq.baseUrl = QString::fromUtf8("https://api.groq.com/openai/v1");
    groq.model = settings->value(QString::fromUtf8("model/groq"),
                                 QString::fromUtf8("llama-3.3-70b-versatile")).toString();
    groq.apiKey = plainSecret(settings->value(QString::fromUtf8("apiKey/groq")).toString(),
                              0, 0);
    if (groq.apiKey.isEmpty())
        groq.apiKey = QString::fromLocal8Bit(qgetenv("GROQ_API_KEY"));
    groq.purpose = QString::fromUtf8(
        "Fast general LLM for routine coding and checks");

    LlmProfile qwen;
    qwen.id = QString::fromUtf8("qwencloud");
    qwen.name = QString::fromUtf8("Qwen Cloud");
    qwen.baseUrl = QString::fromUtf8(
        "https://dashscope-intl.aliyuncs.com/compatible-mode/v1");
    qwen.model = settings->value(QString::fromUtf8("model/qwencloud"),
                                 QString::fromUtf8("qwen3.7-plus")).toString();
    qwen.apiKey = plainSecret(settings->value(QString::fromUtf8("apiKey/qwencloud")).toString(),
                              0, 0);
    if (qwen.apiKey.isEmpty())
        qwen.apiKey = QString::fromLocal8Bit(qgetenv("DASHSCOPE_API_KEY"));
    if (qwen.apiKey.isEmpty())
        qwen.apiKey = QString::fromLocal8Bit(qgetenv("QWENCLOUD_API_KEY"));
    qwen.balanceUrl = QString::fromUtf8("/api/v1/quotas");
    qwen.balanceJsonPath = QString::fromUtf8("data.credits");
    qwen.purpose = QString::fromUtf8(
        "General LLM: coding, reasoning, agent tool use");

    bundle->profiles.clear();
    bundle->profiles << deepseek << groq << qwen;

    const QString fallbackProvider = settings->value(QString::fromUtf8("provider"),
                                                     QString::fromUtf8("deepseek")).toString();
    const char *keys[] = { "manager", "executor", "tester" };
    for (int i = 0; i < 3; ++i)
    {
        QString id = settings->value(QString::fromUtf8("workerProfile/")
                                     + QString::fromUtf8(keys[i])).toString();
        if (id.isEmpty())
            id = settings->value(QString::fromUtf8("workerProvider/")
                                 + QString::fromUtf8(keys[i])).toString();
        if (id.isEmpty())
            id = fallbackProvider;
        bundle->workerProfileId[i] = id;
    }
}

//----------------------------------------------

void AppSettings::writeProfileFile(const LlmProfile &profile) const
{
    const QString path = profileFilePath(profile.id);
    if (path.isEmpty())
        return;
    // An old build named the file after the raw id: drop that stray copy.
    const QString raw = QDir::cleanPath(aiProfilesDir() + QChar('/') + profile.id.trimmed()
                                        + QString::fromUtf8(".ini"));
    if (raw != path)
        QFile::remove(raw);
    QSettings file(path, QSettings::IniFormat);
    file.setIniCodec("UTF-8");
    file.setValue(QString::fromUtf8("id"), profile.id);
    file.setValue(QString::fromUtf8("name"), profile.name);
    file.setValue(QString::fromUtf8("baseUrl"), profile.baseUrl);
    file.setValue(QString::fromUtf8("model"), profile.model);
    QString storedKey;
    if (profile.apiKey.isEmpty() && _keptSealedApiKeys.contains(profile.id))
        storedKey = _keptSealedApiKeys.value(profile.id);
    else
    {
        storedKey = SecretBox::seal(profile.apiKey);
        _keptSealedApiKeys.remove(profile.id);
    }
    file.setValue(QString::fromUtf8("apiKey"), storedKey);
    file.setValue(QString::fromUtf8("modality"), workerTaskKindToString(profile.modality));
    file.setValue(QString::fromUtf8("purpose"), profile.purpose);
    file.setValue(QString::fromUtf8("balanceUrl"), profile.balanceUrl);
    file.setValue(QString::fromUtf8("balanceJsonPath"), profile.balanceJsonPath);
    file.setValue(QString::fromUtf8("requestPath"), profile.requestPath);
    file.setValue(QString::fromUtf8("taskPath"), profile.taskPath);
    file.setValue(QString::fromUtf8("catalogUrl"), profile.catalogUrl);
    file.setValue(QString::fromUtf8("extraBody"), profile.extraBody);
    file.setValue(QString::fromUtf8("supportsReasoning"), profile.supportsReasoning);
    file.setValue(QString::fromUtf8("localModelId"), profile.localModelId);
    file.setValue(QString::fromUtf8("maxToolIterations"), profile.maxToolIterations);
    file.setValue(QString::fromUtf8("contextCap"), profile.contextCap);
    file.sync();
}

//----------------------------------------------

void AppSettings::removeProfileFile(QString id) const
{
    if (id.trimmed().isEmpty())
        return;
    const QString path = profileFilePath(id);
    if (path.isEmpty())
        return;
    QFile::remove(path);
    // An old build named the file after the raw id: remove that copy as well,
    // otherwise the profile comes back on the next start.
    const QString raw = QDir::cleanPath(aiProfilesDir() + QChar('/') + id.trimmed()
                                        + QString::fromUtf8(".ini"));
    if (raw != path)
        QFile::remove(raw);
}

//----------------------------------------------

void AppSettings::migrateFromNativeRegistry()
{
    if (QFileInfo::exists(settingsFilePath()))
        return;

    // Older installs wrote to the registry or ~/.config; copy them here once.
    QSettings native;
    const QStringList keys = native.allKeys();
    if (keys.isEmpty())
        return;

    QSettings dest(settingsFilePath(), QSettings::IniFormat);
    foreach (const QString &key, keys)
    {
        if (key.startsWith(QString::fromUtf8("llmProfiles")))
            continue;
        dest.setValue(key, native.value(key));
    }
    dest.sync();

    const int count = native.beginReadArray(QString::fromUtf8("llmProfiles"));
    for (int i = 0; i < count; ++i)
    {
        native.setArrayIndex(i);
        LlmProfile profile;
        profile.id = native.value(QString::fromUtf8("id")).toString().trimmed();
        profile.name = native.value(QString::fromUtf8("name")).toString();
        profile.baseUrl = native.value(QString::fromUtf8("baseUrl")).toString();
        profile.model = native.value(QString::fromUtf8("model")).toString();
        profile.apiKey = plainSecret(native.value(QString::fromUtf8("apiKey")).toString(), 0, 0);
        profile.balanceUrl = native.value(QString::fromUtf8("balanceUrl")).toString();
        profile.balanceJsonPath = native.value(QString::fromUtf8("balanceJsonPath")).toString();
        if (profile.id.isEmpty())
            profile.id = newProfileId();
        if (profile.balanceUrl.isEmpty()
            && (profile.id == QString::fromUtf8("deepseek")
                || profile.baseUrl.contains(QString::fromUtf8("deepseek"), Qt::CaseInsensitive)))
            profile.balanceUrl = QString::fromUtf8("/user/balance");
        writeProfileFile(profile);
    }
    native.endArray();
}

//----------------------------------------------

void AppSettings::migrateProjectLocalProfiles()
{
    // Old projects stored full profiles in ___project___/ai. Move
    // missing ids into config/ai and delete the local copy.
    const QString store = projectStoreDir(projectRoot());
    if (store.isEmpty())
        return;
    const QString dirPath = QDir::cleanPath(store + QString::fromUtf8("/ai"));
    if (!QDir(dirPath).exists())
        return;

    bool added = false;
    const QDir dir(dirPath);
    const QStringList files = dir.entryList(QStringList() << QString::fromUtf8("*.ini"),
                                            QDir::Files, QDir::Name);
    foreach (const QString &fileName, files)
    {
        QSettings file(dir.filePath(fileName), QSettings::IniFormat);
        file.setIniCodec("UTF-8");
        LlmProfile profile;
        profile.id = file.value(QString::fromUtf8("id")).toString().trimmed();
        profile.name = file.value(QString::fromUtf8("name")).toString();
        profile.baseUrl = file.value(QString::fromUtf8("baseUrl")).toString();
        profile.model = file.value(QString::fromUtf8("model")).toString();
        profile.apiKey = plainSecret(file.value(QString::fromUtf8("apiKey")).toString(), 0, 0);
        profile.modality = workerTaskKindFromString(
            file.value(QString::fromUtf8("modality")).toString());
        profile.purpose = file.value(QString::fromUtf8("purpose")).toString();
        profile.balanceUrl = file.value(QString::fromUtf8("balanceUrl")).toString();
        profile.balanceJsonPath = file.value(QString::fromUtf8("balanceJsonPath")).toString();
        if (profile.id.isEmpty())
            profile.id = QFileInfo(fileName).completeBaseName();
        if (profile.name.trimmed().isEmpty())
            profile.name = profile.id;
        if (profileIndexById(profile.id) < 0)
        {
            _defaults.profiles.append(profile);
            writeProfileFile(profile);
            added = true;
        }
        QFile::remove(dir.filePath(fileName));
    }
    dir.rmdir(dirPath);
    if (added)
    {
        ensureWorkerProfileIds(&_defaults);
        QSettings settings(settingsFilePath(), QSettings::IniFormat);
        saveWorkspaceIni(&settings, _defaults);
        settings.sync();
        emit profilesChanged();
    }
}

//----------------------------------------------

void AppSettings::loadProfiles()
{
    _defaults.profiles.clear();

    const QString dirPath = aiProfilesDir();
    {
        const QDir dir(dirPath);
        const QStringList files = dir.entryList(QStringList() << QString::fromUtf8("*.ini"),
                                                QDir::Files, QDir::Name);
        QStringList resealIds;
        foreach (const QString &fileName, files)
        {
            QSettings file(dir.filePath(fileName), QSettings::IniFormat);
            file.setIniCodec("UTF-8");
            LlmProfile profile;
            profile.id = file.value(QString::fromUtf8("id")).toString().trimmed();
            profile.name = file.value(QString::fromUtf8("name")).toString();
            profile.baseUrl = file.value(QString::fromUtf8("baseUrl")).toString();
            profile.model = file.value(QString::fromUtf8("model")).toString();
            const QString storedKey = file.value(QString::fromUtf8("apiKey")).toString();
            bool wasPlain = false;
            bool failed = false;
            profile.apiKey = plainSecret(storedKey, &wasPlain, &failed);
            profile.modality = workerTaskKindFromString(
                file.value(QString::fromUtf8("modality")).toString());
            profile.purpose = file.value(QString::fromUtf8("purpose")).toString();
            profile.balanceUrl = file.value(QString::fromUtf8("balanceUrl")).toString();
            profile.balanceJsonPath = file.value(QString::fromUtf8("balanceJsonPath")).toString();
            profile.requestPath = file.value(QString::fromUtf8("requestPath")).toString();
            profile.taskPath = file.value(QString::fromUtf8("taskPath")).toString();
            profile.catalogUrl = file.value(QString::fromUtf8("catalogUrl")).toString();
            profile.extraBody = file.value(QString::fromUtf8("extraBody")).toString();
            profile.supportsReasoning =
                file.value(QString::fromUtf8("supportsReasoning"), false).toBool();
            profile.localModelId = file.value(QString::fromUtf8("localModelId")).toString();
            profile.maxToolIterations =
                qBound(kMinRoleToolIterations,
                       file.value(QString::fromUtf8("maxToolIterations"),
                                  kDefaultRoleToolIterations[0]).toInt(),
                       kMaxRoleToolIterations);
            profile.contextCap = normalizeProfileContextCap(
                file.value(QString::fromUtf8("contextCap"), 0).toInt());
            if (profile.id.isEmpty())
                profile.id = QFileInfo(fileName).completeBaseName();
            if (profile.name.trimmed().isEmpty())
                profile.name = profile.id;
            if (failed && !storedKey.isEmpty())
                _keptSealedApiKeys.insert(profile.id, storedKey);
            else
                _keptSealedApiKeys.remove(profile.id);
            if (wasPlain && !profile.apiKey.isEmpty())
                resealIds.append(profile.id);
            _defaults.profiles.append(profile);
        }
        // One profile must be listed once. An old build wrote the file under the
        // raw id (the dots stayed dots) next to the canonical file (the dots
        // become underscores), so the same profile was read from two files: the
        // canonical file wins and the stray copy is deleted from the disk.
        QHash<QString, int> keepIndex;
        for (int i = 0; i < _defaults.profiles.size(); ++i)
        {
            const QString id = _defaults.profiles.at(i).id;
            const bool canonical = (files.value(i)
                                    == sanitizeProfileFileStem(id) + QString::fromUtf8(".ini"));
            if (!keepIndex.contains(id))
            {
                keepIndex.insert(id, i);
                continue;
            }
            const int previous = keepIndex.value(id);
            const bool previousCanonical =
                (files.at(previous) == sanitizeProfileFileStem(id) + QString::fromUtf8(".ini"));
            if (canonical && !previousCanonical)
                keepIndex.insert(id, i);
        }
        for (int i = _defaults.profiles.size() - 1; i >= 0; --i)
        {
            const QString id = _defaults.profiles.at(i).id;
            if (keepIndex.value(id) == i)
                continue;
            const QString stray = dir.filePath(files.value(i));
            qWarning("Unique: duplicate profile file removed: %s", qPrintable(stray));
            QFile::remove(stray);
            _defaults.profiles.removeAt(i);
        }
        for (int i = 0; i < resealIds.size(); ++i)
        {
            const int index = profileIndexById(resealIds.at(i));
            if (index >= 0)
                writeProfileFile(_defaults.profiles.at(index));
        }
    }

    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    if (_defaults.profiles.isEmpty())
    {
        // The old profile array in settings.ini, if the ini migration already moved it.
        const int count = settings.beginReadArray(QString::fromUtf8("llmProfiles"));
        for (int i = 0; i < count; ++i)
        {
            settings.setArrayIndex(i);
            LlmProfile profile;
            profile.id = settings.value(QString::fromUtf8("id")).toString().trimmed();
            profile.name = settings.value(QString::fromUtf8("name")).toString();
            profile.baseUrl = settings.value(QString::fromUtf8("baseUrl")).toString();
            profile.model = settings.value(QString::fromUtf8("model")).toString();
            profile.apiKey = plainSecret(settings.value(QString::fromUtf8("apiKey")).toString(),
                                         0, 0);
            profile.modality = workerTaskKindFromString(
                settings.value(QString::fromUtf8("modality")).toString());
            profile.purpose = settings.value(QString::fromUtf8("purpose")).toString();
            profile.balanceUrl = settings.value(QString::fromUtf8("balanceUrl")).toString();
            profile.balanceJsonPath =
                settings.value(QString::fromUtf8("balanceJsonPath")).toString();
            if (profile.id.isEmpty())
                profile.id = newProfileId();
            if (profile.balanceUrl.isEmpty()
                && (profile.id == QString::fromUtf8("deepseek")
                    || profile.baseUrl.contains(QString::fromUtf8("deepseek"),
                                                Qt::CaseInsensitive)))
                profile.balanceUrl = QString::fromUtf8("/user/balance");
            _defaults.profiles.append(profile);
        }
        settings.endArray();
        if (!_defaults.profiles.isEmpty())
        {
            settings.remove(QString::fromUtf8("llmProfiles"));
            saveProfiles();
        }
    }

    if (_defaults.profiles.isEmpty())
    {
        migrateLegacyProviders(&settings, &_defaults);
        saveProfiles();
    }

    const char *keys[] = { "manager", "executor", "tester" };
    for (int i = 0; i < 3; ++i)
    {
        QString id = settings.value(QString::fromUtf8("workerProfile/")
                                    + QString::fromUtf8(keys[i])).toString();
        if (id.isEmpty())
            id = settings.value(QString::fromUtf8("workerProvider/")
                                + QString::fromUtf8(keys[i])).toString();
        if (!id.isEmpty())
            _defaults.workerProfileId[i] = id;
    }
    ensureWorkerProfileIds(&_defaults);

    // Legacy copies of tokens stay in settings.ini as plain text after
    // the profiles have been written. Drop them.
    settings.remove(QString::fromUtf8("apiKey"));
    settings.remove(QString::fromUtf8("apiKey/deepseek"));
    settings.remove(QString::fromUtf8("apiKey/groq"));
    settings.remove(QString::fromUtf8("apiKey/qwencloud"));
    settings.sync();
}

//----------------------------------------------

int AppSettings::unreadableSealedKeyCount() const
{
    return _keptSealedApiKeys.size();
}

void AppSettings::saveProfiles() const
{
    const QString dirPath = aiProfilesDir();
    if (dirPath.isEmpty() || !QDir(dirPath).exists())
        return;

    QSet<QString> keep;
    foreach (const LlmProfile &profile, _defaults.profiles)
    {
        writeProfileFile(profile);
        keep.insert(sanitizeProfileFileStem(profile.id) + QString::fromUtf8(".ini"));
    }

    const QDir dir(dirPath);
    foreach (const QString &fileName,
             dir.entryList(QStringList() << QString::fromUtf8("*.ini"), QDir::Files))
    {
        if (!keep.contains(fileName))
            QFile::remove(dir.filePath(fileName));
    }
}

//----------------------------------------------

QString AppSettings::addProfile(LlmProfile profile)
{
    if (profile.id.trimmed().isEmpty())
        profile.id = newProfileId();
    if (profile.name.trimmed().isEmpty())
        profile.name = QString::fromUtf8("Profile %1").arg(_defaults.profiles.size() + 1);
    _defaults.profiles.append(profile);
    ensureWorkerProfileIds(&_defaults);
    if (hasProjectSettings())
        ensureWorkerProfileIds(&projectBundle());
    saveDefaultsWorkspace();
    emit profilesChanged();
    return profile.id;
}

//----------------------------------------------

void AppSettings::updateProfile(const LlmProfile &profile)
{
    const int index = profileIndexById(profile.id);
    if (index < 0)
        return;
    const LlmProfile old = _defaults.profiles.at(index);
    LlmProfile next = profile;
    next.contextCap = normalizeProfileContextCap(next.contextCap);
    next.maxToolIterations =
        qBound(kMinRoleToolIterations, next.maxToolIterations, kMaxRoleToolIterations);
    if (next.name.trimmed().isEmpty())
        next.name = QString::fromUtf8("Profile %1").arg(index + 1);
    if (profilesEqual(old, next))
        return;

    const WorkerTaskKind oldModality = old.modality;
    const QString oldStem = sanitizeProfileFileStem(old.id);
    _defaults.profiles[index] = next;
    const QString newStem = sanitizeProfileFileStem(_defaults.profiles.at(index).id);
    if (oldStem != newStem)
        QFile::remove(aiProfilesDir() + QChar('/') + oldStem + QString::fromUtf8(".ini"));

    // Only this profile's file: do not rewrite all of config/ai and settings.ini.
    writeProfileFile(_defaults.profiles.at(index));

    const bool modalityChanged = (oldModality != next.modality);
    const bool limitsChanged = (old.maxToolIterations != next.maxToolIterations
                                || old.contextCap != next.contextCap);
    if (modalityChanged)
    {
        syncBundlePresetTaskKinds(&_defaults);
        schedulePersist(SettingsKindDefaults);
        if (hasProjectSettings())
        {
            syncBundlePresetTaskKinds(&projectBundle());
            schedulePersist(SettingsKindProject);
        }
        scheduleWorkerPresetsSignal();
    }
    scheduleProfilesSignal();
    if (limitsChanged)
        scheduleWorkerLimitsSignal();
}

//----------------------------------------------

void AppSettings::removeProfile(QString id)
{
    const int index = profileIndexById(id);
    if (index < 0 || _defaults.profiles.size() <= 1)
        return;
    removeProfileFile(id);
    _defaults.profiles.removeAt(index);
    // A local profile the user deleted by hand is remembered: it is not created
    // again behind the user's back, only a new download of the model brings it
    // back (SettingsPage::ensureLocalProfile calls forgetLocalRemovedProfile).
    if (id.startsWith(QString::fromUtf8("local-")))
    {
        QStringList removed = localRemovedProfiles();
        if (!removed.contains(id))
        {
            removed.append(id);
            QSettings settings(settingsFilePath(), QSettings::IniFormat);
            settings.setIniCodec("UTF-8");
            settings.setValue(QString::fromUtf8("localModels/removedProfiles"), removed);
            settings.sync();
        }
    }
    ensureWorkerProfileIds(&_defaults);
    if (hasProjectSettings())
        ensureWorkerProfileIds(&projectBundle());
    saveDefaultsWorkspace();
    if (hasProjectSettings())
        saveProjectWorkspace();
    emit profilesChanged();
}

//----------------------------------------------

QStringList AppSettings::localRemovedProfiles() const
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    return settings.value(QString::fromUtf8("localModels/removedProfiles")).toStringList();
}

//----------------------------------------------

void AppSettings::forgetLocalRemovedProfile(const QString &profileId)
{
    QStringList removed = localRemovedProfiles();
    if (!removed.contains(profileId))
        return;
    removed.removeAll(profileId);
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.setValue(QString::fromUtf8("localModels/removedProfiles"), removed);
    settings.sync();
}

//----------------------------------------------

QStringList AppSettings::mcpRemovedServers() const
{
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    return settings.value(QString::fromUtf8("mcp/removedServers")).toStringList();
}

void AppSettings::noteMcpRemovedServer(const QString &serverId)
{
    const QString id = serverId.trimmed();
    if (id.isEmpty())
        return;
    QStringList removed = mcpRemovedServers();
    if (removed.contains(id))
        return;
    removed.append(id);
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.setValue(QString::fromUtf8("mcp/removedServers"), removed);
    settings.sync();
}

void AppSettings::forgetMcpRemovedServer(const QString &serverId)
{
    const QString id = serverId.trimmed();
    QStringList removed = mcpRemovedServers();
    if (!removed.contains(id))
        return;
    removed.removeAll(id);
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.setValue(QString::fromUtf8("mcp/removedServers"), removed);
    settings.sync();
}

//----------------------------------------------

int AppSettings::ensureLocalModelProfiles()
{
    // The profile creation ends in addProfile/updateProfile, which save the
    // settings; the guard keeps that from calling back into this function.
    static bool busy = false;
    if (busy)
        return 0;
    busy = true;
    int created = 0;
    const QStringList removed = localRemovedProfiles();
    const QList<LocalModel> models = ModelStore::instance()->models();
    for (int i = 0; i < models.size(); ++i)
    {
        const LocalModel &entry = models.at(i);
        if (!ModelStore::instance()->installed(entry.id))
            continue;
        const QString profileId = QString::fromUtf8("local-") + entry.id;
        if (removed.contains(profileId))
            continue;
        LlmProfile profile = profileById(profileId);
        const QString baseUrl = LocalServer::instance()->baseUrl(entry.id);
        if (profile.id.isEmpty())
        {
            LlmProfile fresh;
            fresh.id = profileId;
            fresh.name = entry.name;
            fresh.baseUrl = baseUrl;
            fresh.model = entry.alias;
            fresh.apiKey = QString::fromUtf8("local");
            fresh.modality = WorkerTaskKindLlm;
            fresh.purpose = QCoreApplication::translate(
                "SettingsPage", "Local model on this computer");
            fresh.extraBody = entry.extraBody;
            fresh.localModelId = entry.id;
            fresh.contextCap = entry.ctx > 0 ? entry.ctx : 0;
            if (fresh.maxToolIterations <= 0)
                fresh.maxToolIterations = 25;
            addProfile(fresh);
            ++created;
            qWarning("Unique: profile %s created for the downloaded local model %s",
                     qPrintable(profileId), qPrintable(entry.id));
            continue;
        }
        // The profile follows the catalog: the address, the alias, the extra
        // request fields (a profile saved before the catalog was read correctly
        // carries broken JSON there), the model id and the context window of the
        // model. The name stays as it is.
        LlmProfile next = profile;
        next.baseUrl = baseUrl;
        next.model = entry.alias;
        next.localModelId = entry.id;
        if (entry.ctx > 0)
            next.contextCap = entry.ctx;
        if (!QJsonDocument::fromJson(profile.extraBody.trimmed().toUtf8()).isObject())
            next.extraBody = entry.extraBody;
        updateProfile(next);
    }
    busy = false;
    return created;
}

//----------------------------------------------

QList<LlmProfile> AppSettings::profiles() const
{
    return _defaults.profiles;
}

//----------------------------------------------

LlmProfile AppSettings::profileById(QString id) const
{
    const int index = profileIndexById(id);
    if (index < 0)
        return LlmProfile();
    return _defaults.profiles.at(index);
}

//----------------------------------------------

LlmProfile AppSettings::profileForWorker(WorkerType type, QString llmProfileId) const
{
    const QString id = llmProfileId.trimmed();
    if (!id.isEmpty())
    {
        const LlmProfile explicitProfile = profileById(id);
        if (!explicitProfile.id.isEmpty())
            return explicitProfile;
    }
    return profileForWorkerType(type);
}

//----------------------------------------------

LlmProfile AppSettings::profileForWorkerType(WorkerType type) const
{
    return profileForWorkerType(activeKind(), type);
}

//----------------------------------------------

LlmProfile AppSettings::profileForWorkerType(SettingsKind kind, WorkerType type) const
{
    const WorkerType lookup = (type == WorkerTypeManager || type == WorkerTypeTester)
                              ? WorkerTypeExecutor
                              : type;
    const WorkspaceSettings &bundle = ws(kind);
    // The role profile is taken from the first preset of that type.
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        if (preset.type != lookup)
            continue;
        const LlmProfile fromPreset = profileById(preset.profileId);
        if (!fromPreset.id.isEmpty())
            return fromPreset;
    }
    // Compatibility with old settings that have no presets.
    LlmProfile profile = profileById(workerProfileId(kind, type));
    if (!profile.id.isEmpty())
        return profile;
    if (!_defaults.profiles.isEmpty())
        return _defaults.profiles.first();
    return LlmProfile();
}

//----------------------------------------------

QString AppSettings::workerProfileId(WorkerType type) const
{
    return workerProfileId(activeKind(), type);
}

//----------------------------------------------

QString AppSettings::workerProfileId(SettingsKind kind, WorkerType type) const
{
    // A tool is the same executor and uses that executor's model profile.
    int row = 0;
    if (type == WorkerTypeExecutor || type == WorkerTypeTool)
        row = 1;
    else if (type == WorkerTypeTester)
        row = 2;
    return ws(kind).workerProfileId[row];
}

//----------------------------------------------

void AppSettings::setWorkerProfileId(WorkerType type, QString profileId)
{
    setWorkerProfileId(activeKind(), type, profileId);
}

//----------------------------------------------

void AppSettings::setWorkerProfileId(SettingsKind kind, WorkerType type, QString profileId)
{
    int row = 0;
    if (type == WorkerTypeExecutor || type == WorkerTypeTool)
        row = 1;
    else if (type == WorkerTypeTester)
        row = 2;
    const QString id = profileId.trimmed();
    WorkspaceSettings &bundle = ws(kind);
    if (bundle.workerProfileId[row] == id)
        return;
    bundle.workerProfileId[row] = id;
    ensureWorkerProfileIds(&bundle);
    schedulePersist(kind);
    scheduleProfilesSignal();
}

//----------------------------------------------

QList<WorkerPreset> AppSettings::workerPresets() const
{
    return workerPresets(activeKind());
}

//----------------------------------------------

QList<WorkerPreset> AppSettings::workerPresets(SettingsKind kind) const
{
    return ws(kind).workerPresets;
}

//----------------------------------------------

WorkerPreset AppSettings::workerPresetById(QString id) const
{
    return workerPresetById(activeKind(), id);
}

//----------------------------------------------

WorkerPreset AppSettings::workerPresetById(SettingsKind kind, QString id) const
{
    const QString clean = id.trimmed();
    foreach (const WorkerPreset &preset, ws(kind).workerPresets)
    {
        if (preset.id == clean)
            return preset;
    }
    return WorkerPreset();
}

//----------------------------------------------

WorkerPreset AppSettings::presetForWorker(WorkerType type, QString profileId) const
{
    const WorkerType lookup = (type == WorkerTypeManager || type == WorkerTypeTester)
                              ? WorkerTypeExecutor
                              : type;
    const QString id = profileId.trimmed();
    foreach (const WorkerPreset &preset, ws(activeKind()).workerPresets)
    {
        if (preset.type == lookup && preset.profileId == id)
            return preset;
    }
    return WorkerPreset();
}

//----------------------------------------------

void AppSettings::ensureWorkerPresetsSeeded(WorkspaceSettings *bundle)
{
    if (!bundle || !bundle->workerPresets.isEmpty())
        return;
    static const WorkerType types[2] = {
        WorkerTypeExecutor, WorkerTypeTool
    };
    for (int i = 0; i < 2; ++i)
    {
        const int row = 1;

        WorkerPreset preset;
        QStringList takenPresetIds;
        foreach (const WorkerPreset &existingPreset, bundle->workerPresets)
            takenPresetIds.append(existingPreset.id);
        preset.id = uniqueNewId(takenPresetIds).remove(QChar('{')).remove(QChar('}'));
        preset.type = types[i];
        preset.profileId = bundle->workerProfileId[row];
        if (preset.profileId.isEmpty() && !_defaults.profiles.isEmpty())
            preset.profileId = _defaults.profiles.first().id;
        if (preset.profileId.isEmpty())
            continue;
        syncPresetTaskKind(&preset);
        bool clash = false;
        foreach (const WorkerPreset &existing, bundle->workerPresets)
        {
            if (existing.type == preset.type
                && existing.profileId == preset.profileId)
            {
                clash = true;
                break;
            }
        }
        if (!clash)
            bundle->workerPresets.append(preset);
    }
    ensureRootWorkerPresetId(bundle);
}

//----------------------------------------------

void AppSettings::ensureRootWorkerPresetId(WorkspaceSettings *bundle)
{
    if (!bundle)
        return;
    // The root is an executor preset.
    if (!bundle->rootWorkerPresetId.trimmed().isEmpty())
    {
        foreach (const WorkerPreset &preset, bundle->workerPresets)
        {
            if (preset.id == bundle->rootWorkerPresetId
                && preset.type == WorkerTypeExecutor)
                return;
        }
    }
    foreach (const WorkerPreset &preset, bundle->workerPresets)
    {
        if (preset.type == WorkerTypeExecutor)
        {
            bundle->rootWorkerPresetId = preset.id;
            return;
        }
    }
    bundle->rootWorkerPresetId.clear();
}

//----------------------------------------------

bool AppSettings::copyMissingDefaultPresets(WorkspaceSettings *bundle)
{
    if (!bundle)
        return false;
    bool changed = false;
    foreach (const WorkerPreset &src, _defaults.workerPresets)
    {
        if (src.id.trimmed().isEmpty())
            continue;
        if (bundle->hiddenWorkerPresetIds.contains(src.id))
            continue;
        bool have = false;
        foreach (const WorkerPreset &existing, bundle->workerPresets)
        {
            if (existing.id == src.id
                || (existing.type == src.type && existing.profileId == src.profileId))
            {
                have = true;
                break;
            }
        }
        if (have)
            continue;
        bundle->workerPresets.append(src);
        changed = true;
    }
    if (changed)
        ensureRootWorkerPresetId(bundle);
    return changed;
}

//----------------------------------------------

void AppSettings::loadWorkerPresets(QSettings *settings, WorkspaceSettings *bundle)
{
    if (!bundle)
        return;
    bundle->workerPresets.clear();
    if (!settings)
        return;
    const int count = settings->beginReadArray(QString::fromUtf8("workerPresets"));
    for (int i = 0; i < count; ++i)
    {
        settings->setArrayIndex(i);
        WorkerPreset preset;
        preset.id = settings->value(QString::fromUtf8("id")).toString().trimmed();
        preset.type = workerTypeFromString(
            settings->value(QString::fromUtf8("type")).toString());
        preset.profileId = settings->value(QString::fromUtf8("profileId")).toString().trimmed();
        preset.taskKind = workerTaskKindFromString(
            settings->value(QString::fromUtf8("taskKind"),
                            QString::fromUtf8("llm")).toString());
        preset.specialization = settings->value(QString::fromUtf8("specialization")).toString();
        preset.toolIdsSet = settings->value(QString::fromUtf8("toolsSet"), false).toBool();
        preset.toolIds = settings->value(QString::fromUtf8("tools")).toStringList();
        if (preset.id.isEmpty())
        {
            QStringList takenPresetIds;
            foreach (const WorkerPreset &existingPreset, bundle->workerPresets)
                takenPresetIds.append(existingPreset.id);
            preset.id = uniqueNewId(takenPresetIds).remove(QChar('{')).remove(QChar('}'));
        }
        // A preset whose model profile is missing (deleted or renamed) is kept:
        // dropping it here would erase the user's preset on the next save.
        syncPresetTaskKind(&preset);
        bundle->workerPresets.append(preset);
    }
    settings->endArray();
    ensureWorkerPresetsSeeded(bundle);
}

//----------------------------------------------

void AppSettings::saveWorkerPresets(QSettings *settings, const WorkspaceSettings &bundle) const
{
    if (!settings)
        return;
    settings->remove(QString::fromUtf8("workerPresets"));
    settings->beginWriteArray(QString::fromUtf8("workerPresets"));
    for (int i = 0; i < bundle.workerPresets.size(); ++i)
    {
        settings->setArrayIndex(i);
        const WorkerPreset &preset = bundle.workerPresets.at(i);
        settings->setValue(QString::fromUtf8("id"), preset.id);
        settings->setValue(QString::fromUtf8("type"), workerTypeToString(preset.type));
        settings->setValue(QString::fromUtf8("profileId"), preset.profileId);
        settings->setValue(QString::fromUtf8("taskKind"),
                           workerTaskKindToString(preset.taskKind));
        settings->setValue(QString::fromUtf8("specialization"), preset.specialization);
        settings->setValue(QString::fromUtf8("toolsSet"), preset.toolIdsSet);
        settings->setValue(QString::fromUtf8("tools"), preset.toolIds);
    }
    settings->endArray();
}

//----------------------------------------------

QString AppSettings::addWorkerPreset(WorkerPreset preset, QString *error)
{
    return addWorkerPreset(activeKind(), preset, error);
}

//----------------------------------------------

QString AppSettings::addWorkerPreset(SettingsKind kind, WorkerPreset preset, QString *error)
{
    WorkspaceSettings &bundle = ws(kind);
    if (preset.profileId.trimmed().isEmpty())
    {
        if (error)
            *error = tr("No model profile selected.");
        return QString();
    }
    syncPresetTaskKind(&preset);
    if (preset.id.trimmed().isEmpty())
    {
        QStringList takenPresetIds;
        foreach (const WorkerPreset &existingPreset, bundle.workerPresets)
            takenPresetIds.append(existingPreset.id);
        preset.id = uniqueNewId(takenPresetIds).remove(QChar('{')).remove(QChar('}'));
    }
    bundle.workerPresets.append(preset);
    ensureRootWorkerPresetId(&bundle);
    if (kind == SettingsKindDefaults && hasProjectSettings()
        && copyMissingDefaultPresets(&projectBundle()))
        schedulePersist(SettingsKindProject);
    schedulePersist(kind);
    scheduleWorkerPresetsSignal();
    return preset.id;
}

//----------------------------------------------

void AppSettings::updateWorkerPreset(const WorkerPreset &preset, QString *error)
{
    updateWorkerPreset(activeKind(), preset, error);
}

//----------------------------------------------

void AppSettings::updateWorkerPreset(SettingsKind kind, const WorkerPreset &preset, QString *error)
{
    WorkspaceSettings &bundle = ws(kind);
    int index = -1;
    for (int i = 0; i < bundle.workerPresets.size(); ++i)
    {
        if (bundle.workerPresets.at(i).id == preset.id)
        {
            index = i;
            break;
        }
    }
    if (index < 0)
    {
        if (error)
            *error = tr("Preset not found.");
        return;
    }
    WorkerPreset next = preset;
    syncPresetTaskKind(&next);
    if (presetsEqual(bundle.workerPresets.at(index), next))
        return;
    bundle.workerPresets[index] = next;
    ensureRootWorkerPresetId(&bundle);
    schedulePersist(kind);
    scheduleWorkerPresetsSignal();
}

//----------------------------------------------

void AppSettings::syncPresetTaskKind(WorkerPreset *preset) const
{
    if (!preset)
        return;
    const LlmProfile profile = profileById(preset->profileId);
    if (!profile.id.isEmpty())
        preset->taskKind = profile.modality;
}

//----------------------------------------------

void AppSettings::syncBundlePresetTaskKinds(WorkspaceSettings *bundle) const
{
    if (!bundle)
        return;
    for (int i = 0; i < bundle->workerPresets.size(); ++i)
        syncPresetTaskKind(&bundle->workerPresets[i]);
}

//----------------------------------------------

QList<WorkerPreset> AppSettings::presetsUsingProfile(QString profileId) const
{
    QList<WorkerPreset> out = presetsUsingProfile(SettingsKindDefaults, profileId);
    if (hasProjectSettings())
        out += presetsUsingProfile(SettingsKindProject, profileId);
    return out;
}

//----------------------------------------------

QList<WorkerPreset> AppSettings::presetsUsingProfile(SettingsKind kind,
                                                      QString profileId) const
{
    QList<WorkerPreset> out;
    const QString clean = profileId.trimmed();
    if (clean.isEmpty())
        return out;
    foreach (const WorkerPreset &preset, ws(kind).workerPresets)
    {
        if (preset.profileId == clean)
            out.append(preset);
    }
    return out;
}

//----------------------------------------------

QList<WorkerPreset> AppSettings::orphanProjectPresets() const
{
    QList<WorkerPreset> out;
    if (!hasProjectSettings())
        return out;
    foreach (const WorkerPreset &preset, projectBundle().workerPresets)
    {
        if (preset.profileId.trimmed().isEmpty())
            continue;
        if (profileById(preset.profileId).id.isEmpty())
            out.append(preset);
    }
    return out;
}

//----------------------------------------------

int AppSettings::removePresetsUsingProfile(SettingsKind kind, QString profileId)
{
    const QString clean = profileId.trimmed();
    if (clean.isEmpty())
        return 0;
    WorkspaceSettings &bundle = ws(kind);
    int removed = 0;
    for (int i = bundle.workerPresets.size() - 1; i >= 0; --i)
    {
        if (bundle.workerPresets.at(i).profileId == clean)
        {
            bundle.workerPresets.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0)
    {
        ensureRootWorkerPresetId(&bundle);
        save(kind);
    }
    return removed;
}

//----------------------------------------------

int AppSettings::removePresetsUsingProfile(QString profileId)
{
    int removed = removePresetsUsingProfile(SettingsKindDefaults, profileId);
    if (hasProjectSettings())
        removed += removePresetsUsingProfile(SettingsKindProject, profileId);
    if (removed > 0)
        emit workerPresetsChanged();
    return removed;
}

//----------------------------------------------

int AppSettings::removeOrphanProjectPresets()
{
    if (!hasProjectSettings())
        return 0;
    WorkspaceSettings &project = projectBundle();
    int removed = 0;
    for (int i = project.workerPresets.size() - 1; i >= 0; --i)
    {
        const QString pid = project.workerPresets.at(i).profileId.trimmed();
        if (pid.isEmpty() || profileById(pid).id.isEmpty())
        {
            project.workerPresets.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0)
    {
        ensureRootWorkerPresetId(&project);
        saveProjectWorkspace();
        emit workerPresetsChanged();
    }
    return removed;
}

//----------------------------------------------

void AppSettings::removeWorkerPreset(QString id)
{
    removeWorkerPreset(activeKind(), id);
}

//----------------------------------------------

void AppSettings::removeWorkerPreset(SettingsKind kind, QString id)
{
    WorkspaceSettings &bundle = ws(kind);
    for (int i = 0; i < bundle.workerPresets.size(); ++i)
    {
        if (bundle.workerPresets.at(i).id == id)
        {
            if (kind == SettingsKindProject)
            {
                foreach (const WorkerPreset &src, _defaults.workerPresets)
                {
                    if (src.id == id)
                    {
                        bundle.hiddenWorkerPresetIds.insert(id);
                        break;
                    }
                }
            }
            bundle.workerPresets.removeAt(i);
            ensureRootWorkerPresetId(&bundle);
            schedulePersist(kind);
            scheduleWorkerPresetsSignal();
            return;
        }
    }
}

//----------------------------------------------

QString AppSettings::rootWorkerPresetId() const
{
    return rootWorkerPresetId(activeKind());
}

//----------------------------------------------

QString AppSettings::rootWorkerPresetId(SettingsKind kind) const
{
    return ws(kind).rootWorkerPresetId;
}

//----------------------------------------------

void AppSettings::setRootWorkerPresetId(QString presetId)
{
    setRootWorkerPresetId(activeKind(), presetId);
}

//----------------------------------------------

void AppSettings::setRootWorkerPresetId(SettingsKind kind, QString presetId)
{
    WorkspaceSettings &bundle = ws(kind);
    const QString id = presetId.trimmed();
    if (bundle.rootWorkerPresetId == id)
        return;
    bool found = false;
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        if (preset.id == id && preset.type == WorkerTypeExecutor)
        {
            found = true;
            break;
        }
    }
    if (!found && !id.isEmpty())
        return;
    bundle.rootWorkerPresetId = id;
    ensureRootWorkerPresetId(&bundle);
    schedulePersist(kind);
    scheduleWorkerPresetsSignal();
}

//----------------------------------------------

WorkerPreset AppSettings::rootWorkerPreset() const
{
    return rootWorkerPreset(activeKind());
}

//----------------------------------------------

WorkerPreset AppSettings::rootWorkerPreset(SettingsKind kind) const
{
    const WorkspaceSettings &bundle = ws(kind);
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        if (preset.id == bundle.rootWorkerPresetId && preset.type == WorkerTypeExecutor)
            return preset;
    }
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        if (preset.type == WorkerTypeExecutor)
            return preset;
    }
    return WorkerPreset();
}

//----------------------------------------------

QString AppSettings::blitzWorkerPresetId() const
{
    return _blitzWorkerPresetId;
}

//----------------------------------------------

void AppSettings::setBlitzWorkerPresetId(QString presetId)
{
    const QString id = presetId.trimmed();
    if (_blitzWorkerPresetId == id)
        return;
    _blitzWorkerPresetId = id;
    QSettings settings(settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("blitz/workerPresetId"), _blitzWorkerPresetId);
    settings.sync();
    schedulePersist(SettingsKindDefaults);
}

//----------------------------------------------

WorkerPreset AppSettings::blitzWorkerPreset() const
{
    const QString id = _blitzWorkerPresetId.trimmed();
    if (id.isEmpty())
        return WorkerPreset();
    const WorkspaceSettings &bundle = ws(activeKind());
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        if (preset.id == id && preset.type == WorkerTypeExecutor)
            return preset;
    }
    return WorkerPreset();
}

//----------------------------------------------

/** Functions of one preset as tool ids: the only source of every function list. */
QStringList AppSettings::presetFunctionNames(const WorkerPreset &preset)
{
    QStringList ids;
    if (preset.toolIdsSet)
    {
        foreach (const QString &id, preset.toolIds)
        {
            const QString clean = id.trimmed();
            if (clean.isEmpty()
                || clean == QString::fromUtf8("list_tools")
                || clean == QString::fromUtf8("list_worker_presets"))
                continue;
            ids.append(clean);
        }
    }
    else
    {
        // A preset without an explicit tool list keeps every built-in tool.
        ids = ToolCatalog::instance()->builtinIds();
    }
    return ids;
}

/** Numbers of these ids in the shared dictionary: the list is never cut. */
QString AppSettings::functionNumbersLine(const QStringList &names,
                                         const QHash<QString, int> &numbers)
{
    if (names.isEmpty())
        return QString::fromUtf8("(none)");
    QStringList nums;
    foreach (const QString &name, names)
        nums.append(QString::number(numbers.value(name, 0)));
    return nums.join(QString::fromUtf8(","));
}

/** The functions of one preset as numbers of the shared dictionary. */
static QString presetFunctionList(const WorkerPreset &preset,
                                  const QHash<QString, int> &numbers)
{
    return AppSettings::functionNumbersLine(
        AppSettings::presetFunctionNames(preset), numbers);
}

/** Every function of every preset gets one number; no list is cut short. */
QString AppSettings::functionIdDictionary(SettingsKind kind, const QStringList &extraNames,
                                          QHash<QString, int> *numbers) const
{
    const WorkspaceSettings &bundle = ws(kind);
    QHash<QString, int> map;
    QStringList dictionary;
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        const QStringList all = presetFunctionNames(preset);
        foreach (const QString &name, all)
        {
            if (map.contains(name))
                continue;
            map.insert(name, dictionary.size() + 1);
            dictionary.append(
                QString::fromUtf8("%1:%2").arg(dictionary.size() + 1).arg(name));
        }
    }
    // Functions that are not in any preset (attach_image, notes, plugin and MCP
    // tools) come after the preset ones, in the order the workers have them.
    foreach (const QString &name, extraNames)
    {
        const QString clean = name.trimmed();
        if (clean.isEmpty() || map.contains(clean))
            continue;
        map.insert(clean, dictionary.size() + 1);
        dictionary.append(
            QString::fromUtf8("%1:%2").arg(dictionary.size() + 1).arg(clean));
    }
    if (numbers)
        *numbers = map;
    return dictionary.join(QString::fromUtf8(","));
}

QString AppSettings::functionIdDictionary(const QStringList &extraNames,
                                          QHash<QString, int> *numbers) const
{
    return functionIdDictionary(activeKind(), extraNames, numbers);
}

QString AppSettings::functionIdDictionary(SettingsKind kind, QHash<QString, int> *numbers) const
{
    return functionIdDictionary(kind, QStringList(), numbers);
}

QString AppSettings::functionIdDictionary(QHash<QString, int> *numbers) const
{
    return functionIdDictionary(activeKind(), QStringList(), numbers);
}

//----------------------------------------------

QString AppSettings::workerPresetsSummary() const
{
    return workerPresetsSummary(activeKind());
}

//----------------------------------------------

QString AppSettings::workerPresetsSummary(SettingsKind kind) const
{
    return workerPresetsSummary(kind, true);
}


//----------------------------------------------

QString AppSettings::workerPresetsSummary(SettingsKind kind, bool withDictionary) const
{
    const WorkspaceSettings &bundle = ws(kind);
    if (bundle.workerPresets.isEmpty())
    {
        return AppLocale::instance()->model(
            QString::fromUtf8("no_presets"),
            QString::fromUtf8("No worker presets configured."));
    }
    QStringList lines;
    lines << AppLocale::instance()->model(
        QString::fromUtf8("presets_header"),
        QString::fromUtf8(
            "Available worker presets (executor preset_id goes to delegate_task / "
            "add_group_member; type=tool goes to create_tool / run_tool, not to delegate_task):\n"
            "modality / task_kind: inherited from the linked model profile "
            "(llm | image_generation | speech | audio_generation | video_generation | "
            "embedding | decisions | other) — pick a preset whose modality matches the "
            "subtask (image → image_generation, ASR/TTS → speech, music/SFX → "
            "audio_generation, video → video_generation, vectors → embedding, "
            "structured choices → decisions, coding/agents → llm).\n"
            "purpose: short human note on WHAT this model is for (e.g. text-to-image generation "
            "vs object segmentation on an image). Prefer the preset whose purpose best matches "
            "the subtask — do not treat all image_generation models as interchangeable.\n"
            "specialization: what a text executor is for. If a specialized worker "
            "or a specialized tool exists for a part, you must use it. Do not do "
            "that part yourself. A specialized tool has priority over doing that "
            "part yourself and over a worker that does not have the tool's "
            "functions. Reuse an already created worker with worker_id "
            "in delegate_task, or run the existing tool with run_tool. Create a "
            "new child with that preset_id and why=specialization only when no "
            "such worker exists yet. If your own specialization matches, do the "
            "part here. Before create_tool and before the task you give the "
            "tool, read functions= on that preset. Write the purpose and the "
            "task only from those functions. The same model answers as a worker "
            "and does not answer as a tool when the task needs a function the "
            "tool does not have. Do not "
            "tell the tool or the child to implement that operation itself, in any language.\n"
            "MODEL FIT: cheapest/fastest adequate model for routine edits and simple checks; "
            "stronger models for architecture, hard bugs, ambiguous design, group deep-dives. "
            "Prefer a fitting preset over the default type profile."));
    // Every function of the list gets one number; the preset lines below use the numbers.
    QHash<QString, int> functionNumbers;
    const QString functionDictionary = functionIdDictionary(kind, &functionNumbers);
    if (withDictionary && !functionDictionary.isEmpty())
        lines << QString::fromUtf8("functions_id=%1").arg(functionDictionary);
    bool anyMedia = false;
    foreach (const WorkerPreset &preset, bundle.workerPresets)
    {
        const LlmProfile profile = profileById(preset.profileId);
        QString profileName = profile.name.trimmed();
        if (profileName.isEmpty())
            profileName = preset.profileId;
        QString model = profile.model.trimmed();
        if (model.isEmpty())
            model = QString::fromUtf8("?");
        QString purpose = profile.purpose.trimmed().simplified();
        if (purpose.isEmpty())
            purpose = QString::fromUtf8("(no purpose set)");
        else if (purpose.size() > 200)
            purpose = purpose.left(197) + QString::fromUtf8("...");
        const WorkerTaskKind modality = profile.id.isEmpty()
                                        ? preset.taskKind
                                        : profile.modality;
        LlmProfile probe = profile;
        if (probe.id.isEmpty())
            probe.modality = modality;
        const QString params = mediaParamsLine(
            modality,
            ModelCapabilityService::instance()->cachedOrHeuristic(probe));
        if (!params.isEmpty())
            anyMedia = true;
        QString specialization = preset.specialization.trimmed().simplified();
        specialization.replace(QChar('"'), QChar('\''));
        if (specialization.size() > 200)
            specialization = specialization.left(197) + QString::fromUtf8("...");
        lines << QString::fromUtf8(
                     "- preset_id=%1 type=%2 modality=%3 profile=\"%4\" "
                     "model=%5 purpose=\"%6\" specialization=\"%7\"%8 functions=%9")
                     .arg(preset.id, workerTypeToString(preset.type),
                          workerTaskKindToString(modality), profileName, model,
                          purpose, specialization,
                          params.isEmpty()
                              ? QString()
                              : QString::fromUtf8(" params: %1").arg(params),
                          presetFunctionList(preset, functionNumbers));
    }
    if (anyMedia)
    {
        lines << QString::fromUtf8(
            "A media preset is not a chat model. Its task is one JSON object "
            "using that preset's params. Values in parentheses come from the "
            "provider catalog. Set every required key. Set an optional key only "
            "when the task asks for it, and only with a listed value. "
            "prompt/text is the content, not an instruction to save a file. "
            "output_path is the new file and is not sent to the provider. "
            "reference_image, reference_audio and reference_video are existing "
            "project files of that kind. Pass one only when params list that "
            "category. reference_path means reference_image.");
    }
    return lines.join(QChar('\n'));
}
