#include "hotkeys.h"

#include <QKeySequence>
#include <QMap>

#include "appsettings.h"

//----------------------------------------------

/**
 * @brief One line of the table of commands.
 *
 * The default combination is written in the portable text form of
 * QKeySequence. The combinations do not collide with each other and do not
 * take what the text fields and the terminal need (Ctrl+C, Ctrl+V, Ctrl+X,
 * Ctrl+A, Ctrl+Z, Ctrl+Shift+C, Ctrl+Shift+V, Enter, Esc, Tab, Backspace,
 * Delete, the arrows, Home, End, PageUp, PageDown).
 */
struct HotkeyDef
{
    const char *id;
    const char *group;
    const char *defaultKey;
};

static const HotkeyDef kHotkeys[] = {
    // File
    { "file.newProjectDirectory", "file",    "Ctrl+Alt+N" },
    { "file.newProjectExisting",  "file",    "Ctrl+Alt+Shift+N" },
    { "file.newBlitzProject",     "file",    "" },
    { "file.openProject",         "file",    "Ctrl+O" },
    { "file.openLastProject",     "file",    "Ctrl+Alt+O" },
    { "file.clearAll",            "file",    "" },
    { "file.balance",             "file",    "Ctrl+Alt+F" },
    { "file.settings",            "file",    "Ctrl+," },
    { "file.quit",                "file",    "Ctrl+Q" },
    // Window
    { "window.chat",              "window",  "Ctrl+Alt+1" },
    { "window.graph",             "window",  "Ctrl+Alt+2" },
    { "window.journal",           "window",  "Ctrl+Alt+3" },
    { "window.shell",             "window",  "Ctrl+Alt+4" },
    { "window.prevConfirm",       "window",  "Ctrl+Alt+H" },
    { "window.nextConfirm",       "window",  "Ctrl+Alt+J" },
    { "window.projectTree",       "window",  "Ctrl+Alt+P" },
    { "window.blitzList",         "window",  "" },
    // Worker
    { "worker.compact",           "worker",  "Ctrl+Alt+K" },
    { "worker.interrupt",         "worker",  "Ctrl+Alt+I" },
    { "worker.report",            "worker",  "Ctrl+Alt+R" },
    // Project
    { "project.closeProject",     "project", "" },
    { "project.schema",           "project", "Ctrl+Alt+G" },
    { "project.mySchema",         "project", "Ctrl+Alt+Shift+G" },
    { "project.settings",         "project", "Ctrl+Alt+S" },
    // Version control
    { "vcs.commit",               "vcs",     "Ctrl+Alt+M" },
    { "vcs.push",                 "vcs",     "Ctrl+Alt+U" },
    { "vcs.pull",                 "vcs",     "Ctrl+Alt+L" },
    { "vcs.newBranch",            "vcs",     "Ctrl+Alt+Shift+B" },
    { "vcs.switchBranch",         "vcs",     "Ctrl+Alt+B" },
    { "vcs.add",                  "vcs",     "Ctrl+Alt+A" },
    // Help
    { "help.guide",               "help",    "F1" },
    { "help.stats",               "help",    "Ctrl+Alt+T" },
    { "help.update",              "help",    "" },
    { "help.license",             "help",    "" },
    { "help.about",               "help",    "" }
};

static const int kHotkeyCount = int(sizeof(kHotkeys) / sizeof(kHotkeys[0]));

//----------------------------------------------

/**
 * @brief Name of the action as it reads in the menus of the main window.
 *
 * The English lines repeat the names of the menu items (src/mainwindow.cpp,
 * setupMenus), so the translations of the two contexts say the same thing.
 */
static QString hotkeyLabel(const QString &id)
{
    if (id == QLatin1String("file.newProjectDirectory"))
        return Hotkeys::tr("New directory");
    if (id == QLatin1String("file.newProjectExisting"))
        return Hotkeys::tr("Existing directory");
    if (id == QLatin1String("file.newBlitzProject"))
        return Hotkeys::tr("New blitz project");
    if (id == QLatin1String("file.openProject"))
        return Hotkeys::tr("Open…");
    if (id == QLatin1String("file.openLastProject"))
        return Hotkeys::tr("Open last project");
    if (id == QLatin1String("file.clearAll"))
        return Hotkeys::tr("Clear all");
    if (id == QLatin1String("file.balance"))
        return Hotkeys::tr("Balance…");
    if (id == QLatin1String("file.settings"))
        return Hotkeys::tr("Settings");
    if (id == QLatin1String("file.quit"))
        return Hotkeys::tr("Exit");
    if (id == QLatin1String("window.chat"))
        return Hotkeys::tr("Main chat");
    if (id == QLatin1String("window.graph"))
        return Hotkeys::tr("Team");
    if (id == QLatin1String("window.journal"))
        return Hotkeys::tr("Journal");
    if (id == QLatin1String("window.shell"))
        return Hotkeys::tr("Terminal");
    if (id == QLatin1String("window.prevConfirm"))
        return Hotkeys::tr("Previous confirmation");
    if (id == QLatin1String("window.nextConfirm"))
        return Hotkeys::tr("Next confirmation");
    if (id == QLatin1String("window.projectTree"))
        return Hotkeys::tr("Project tree");
    if (id == QLatin1String("window.blitzList"))
        return Hotkeys::tr("Blitz list");
    if (id == QLatin1String("worker.compact"))
        return Hotkeys::tr("Compress context");
    if (id == QLatin1String("worker.interrupt"))
        return Hotkeys::tr("Abort");
    if (id == QLatin1String("worker.report"))
        return Hotkeys::tr("Report to parent");
    if (id == QLatin1String("project.closeProject"))
        return Hotkeys::tr("Close project");
    if (id == QLatin1String("project.schema"))
        return Hotkeys::tr("Create diagram");
    if (id == QLatin1String("project.mySchema"))
        return Hotkeys::tr("My diagram");
    if (id == QLatin1String("project.settings"))
        return Hotkeys::tr("Project settings…");
    if (id == QLatin1String("vcs.commit"))
        return Hotkeys::tr("Commit…");
    if (id == QLatin1String("vcs.push"))
        return Hotkeys::tr("Push");
    if (id == QLatin1String("vcs.pull"))
        return Hotkeys::tr("Pull");
    if (id == QLatin1String("vcs.newBranch"))
        return Hotkeys::tr("Create branch…");
    if (id == QLatin1String("vcs.switchBranch"))
        return Hotkeys::tr("Switch branch…");
    if (id == QLatin1String("vcs.add"))
        return Hotkeys::tr("Add");
    if (id == QLatin1String("help.guide"))
        return Hotkeys::tr("User guide");
    if (id == QLatin1String("help.stats"))
        return Hotkeys::tr("Statistics");
    if (id == QLatin1String("help.update"))
        return Hotkeys::tr("Check for updates");
    if (id == QLatin1String("help.license"))
        return Hotkeys::tr("License…");
    if (id == QLatin1String("help.about"))
        return Hotkeys::tr("About…");
    return id;
}

//----------------------------------------------

Hotkeys::Hotkeys(QObject *parent)
    : QObject(parent)
{
    reload();
}

//----------------------------------------------

Hotkeys *Hotkeys::instance()
{
    static Hotkeys *registry = new Hotkeys();
    return registry;
}

//----------------------------------------------

QString Hotkeys::normalizeKey(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return QString();
    const QKeySequence sequence(trimmed, QKeySequence::PortableText);
    return sequence.toString(QKeySequence::PortableText);
}

//----------------------------------------------

void Hotkeys::reload()
{
    const QMap<QString, QString> changes = AppSettings::instance()->hotkeyOverrides();
    _actions.clear();
    for (int i = 0; i < kHotkeyCount; ++i)
    {
        const HotkeyDef &def = kHotkeys[i];
        HotkeyAction action;
        action.id = QString::fromLatin1(def.id);
        action.group = QString::fromLatin1(def.group);
        action.label = hotkeyLabel(action.id);
        action.defaultKey = normalizeKey(QString::fromLatin1(def.defaultKey));
        action.key = changes.contains(action.id)
                         ? normalizeKey(changes.value(action.id))
                         : action.defaultKey;
        _actions.append(action);
    }
}

//----------------------------------------------

QList<HotkeyAction> Hotkeys::actions() const
{
    return _actions;
}

//----------------------------------------------

QStringList Hotkeys::groups() const
{
    QStringList list;
    for (int i = 0; i < _actions.count(); ++i)
    {
        if (!list.contains(_actions.at(i).group))
            list.append(_actions.at(i).group);
    }
    return list;
}

//----------------------------------------------

QString Hotkeys::groupTitle(const QString &group) const
{
    if (group == QLatin1String("file"))
        return tr("File");
    if (group == QLatin1String("window"))
        return tr("Window");
    if (group == QLatin1String("worker"))
        return tr("Worker");
    if (group == QLatin1String("project"))
        return tr("Project");
    if (group == QLatin1String("vcs"))
        return tr("Version control");
    if (group == QLatin1String("help"))
        return tr("Help");
    return group;
}

//----------------------------------------------

QString Hotkeys::labelOf(const QString &id) const
{
    for (int i = 0; i < _actions.count(); ++i)
    {
        if (_actions.at(i).id == id)
            return _actions.at(i).label;
    }
    return id;
}

//----------------------------------------------

QString Hotkeys::defaultKeyOf(const QString &id) const
{
    for (int i = 0; i < _actions.count(); ++i)
    {
        if (_actions.at(i).id == id)
            return _actions.at(i).defaultKey;
    }
    return QString();
}

//----------------------------------------------

QString Hotkeys::keyOf(const QString &id) const
{
    for (int i = 0; i < _actions.count(); ++i)
    {
        if (_actions.at(i).id == id)
            return _actions.at(i).key;
    }
    return QString();
}

//----------------------------------------------

QString Hotkeys::holderOf(const QString &key, const QString &exceptId) const
{
    const QString wanted = normalizeKey(key);
    if (wanted.isEmpty())
        return QString();
    for (int i = 0; i < _actions.count(); ++i)
    {
        const HotkeyAction &action = _actions.at(i);
        if (action.id == exceptId)
            continue;
        if (action.key == wanted)
            return action.id;
    }
    return QString();
}

//----------------------------------------------

bool Hotkeys::isChanged(const QString &id) const
{
    for (int i = 0; i < _actions.count(); ++i)
    {
        if (_actions.at(i).id == id)
            return _actions.at(i).key != _actions.at(i).defaultKey;
    }
    return false;
}

//----------------------------------------------

void Hotkeys::assign(const QString &id, const QString &key)
{
    AppSettings *settings = AppSettings::instance();
    const QString text = normalizeKey(key);
    // A combination belongs to one action only: the previous holder loses it.
    const QString holder = holderOf(text, id);
    if (!holder.isEmpty())
        settings->setHotkeyOverride(holder, QString());
    // The value equal to the default is not a change of the settings.
    if (text == defaultKeyOf(id))
        settings->removeHotkeyOverride(id);
    else
        settings->setHotkeyOverride(id, text);
    reload();
}

//----------------------------------------------

void Hotkeys::clearKey(const QString &id)
{
    if (defaultKeyOf(id).isEmpty())
        AppSettings::instance()->removeHotkeyOverride(id);
    else
        AppSettings::instance()->setHotkeyOverride(id, QString());
    reload();
}

//----------------------------------------------

void Hotkeys::resetKey(const QString &id)
{
    AppSettings *settings = AppSettings::instance();
    // The default combination may be in use by another action: it goes back to
    // this one, otherwise the two would share it.
    const QString def = defaultKeyOf(id);
    const QString holder = def.isEmpty() ? QString() : holderOf(def, id);
    if (!holder.isEmpty())
        settings->setHotkeyOverride(holder, QString());
    settings->removeHotkeyOverride(id);
    reload();
}

//----------------------------------------------

void Hotkeys::resetAll()
{
    AppSettings::instance()->clearHotkeyOverrides();
    reload();
}
