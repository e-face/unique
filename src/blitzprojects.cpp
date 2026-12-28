#include "blitzprojects.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegExp>
#include <QSettings>
#include <QSet>
#include <QStandardPaths>

//----------------------------------------------

static QString cleanPath(const QString &path)
{
    const QString trimmed = path.trimmed();
    return trimmed.isEmpty() ? QString() : QDir::cleanPath(trimmed);
}

static bool samePath(const QString &a, const QString &b)
{
#if defined(Q_OS_WIN)
    return a.compare(b, Qt::CaseInsensitive) == 0;
#else
    return a == b;
#endif
}

static QString storeDirFor(const QString &root)
{
    const QString clean = cleanPath(root);
    return clean.isEmpty() ? QString()
                           : clean + QString::fromUtf8("/___project___");
}

static QString iniFor(const QString &root)
{
    const QString store = storeDirFor(root);
    return store.isEmpty() ? QString()
                           : store + QString::fromUtf8("/project.ini");
}

static QString key(const char *name)
{
    return QString::fromUtf8(name);
}

static int placeholderNumber(const QString &name)
{
    QRegExp re(QString::fromUtf8("^(?:Empty|Пустой|空|空白)\\s+(\\d+)$"));
    if (!re.exactMatch(name.trimmed()))
        return 0;
    return re.cap(1).toInt();
}

static QString placeholderName(int number)
{
    return QCoreApplication::translate("BlitzProjects", "Empty %1").arg(number);
}

//----------------------------------------------

namespace BlitzProjects
{

QString rootDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::cleanPath(QDir::homePath()
                               + QString::fromUtf8("/.local/share/Unique/Unique"));
    return QDir::cleanPath(base + QString::fromUtf8("/blitz"));
}

//----------------------------------------------

bool isInsideRootDir(const QString &root)
{
    const QString clean = cleanPath(root);
    if (clean.isEmpty())
        return false;
    const QString base = rootDir();
    if (clean.size() <= base.size())
        return false;
    QString prefix = base;
    if (!prefix.endsWith(QChar('/')))
        prefix += QChar('/');
#if defined(Q_OS_WIN)
    return clean.startsWith(prefix, Qt::CaseInsensitive);
#else
    return clean.startsWith(prefix);
#endif
}

//----------------------------------------------

bool isBlitzStore(const QString &storeDir)
{
    const QString store = cleanPath(storeDir);
    if (store.isEmpty())
        return false;
    const QString ini = store + QString::fromUtf8("/project.ini");
    if (!QFileInfo(ini).isFile())
        return false;
    QSettings settings(ini, QSettings::IniFormat);
    return settings.value(key("blitz"), false).toBool();
}

//----------------------------------------------

bool isBlitzRoot(const QString &root)
{
    const QString clean = cleanPath(root);
    if (clean.isEmpty())
        return false;
    if (isInsideRootDir(clean))
        return true;
    return isBlitzStore(storeDirFor(clean));
}

//----------------------------------------------

QString nameForRoot(const QString &root)
{
    const QString ini = iniFor(root);
    if (!ini.isEmpty() && QFileInfo(ini).isFile())
    {
        QSettings settings(ini, QSettings::IniFormat);
        const QString stored = settings.value(key("blitzName"))
                                   .toString().trimmed();
        if (!stored.isEmpty())
            return stored;
    }
    const QString clean = cleanPath(root);
    const QString folder = QFileInfo(clean).fileName();
    return folder.isEmpty() ? clean : folder;
}

//----------------------------------------------

bool isNameFixed(const QString &root)
{
    const QString ini = iniFor(root);
    if (ini.isEmpty() || !QFileInfo(ini).isFile())
        return false;
    QSettings settings(ini, QSettings::IniFormat);
    return settings.value(key("blitzNameFixed"), false).toBool();
}

//----------------------------------------------

QString emptyNameFor(int number)
{
    return placeholderName(number > 0 ? number : 1);
}

//----------------------------------------------

int nextEmptyNumber(const QString &excludeRoot)
{
    const QString exclude = cleanPath(excludeRoot);
    QSet<int> used;
    const QList<BlitzProjectInfo> items = list();
    for (int i = 0; i < items.size(); ++i)
    {
        const BlitzProjectInfo &info = items.at(i);
        if (!exclude.isEmpty() && samePath(info.root, exclude))
            continue;
        const QString ini = iniFor(info.root);
        if (ini.isEmpty() || !QFileInfo(ini).isFile())
            continue;
        QSettings settings(ini, QSettings::IniFormat);
        if (settings.value(key("blitzNameFixed"), false).toBool())
            continue;
        if (settings.value(key("blitzNameWorker"), false).toBool())
            continue;
        int number = settings.value(key("blitzEmptyNumber"), 0).toInt();
        if (number <= 0)
            number = placeholderNumber(settings.value(key("blitzName")).toString());
        if (number > 0)
            used.insert(number);
    }
    for (int n = 1; ; ++n)
    {
        if (!used.contains(n))
            return n;
    }
}

//----------------------------------------------

QString syncName(const QString &root, const QString &rootWorkerTitle, bool *changed)
{
    if (changed)
        *changed = false;
    const QString clean = cleanPath(root);
    if (clean.isEmpty())
        return QString();
    const QString ini = iniFor(clean);
    if (!QFileInfo(ini).isFile())
        return nameForRoot(clean);

    QSettings settings(ini, QSettings::IniFormat);
    const bool fixed = settings.value(key("blitzNameFixed"), false).toBool();
    const bool fromWorker = settings.value(key("blitzNameWorker"), false).toBool();
    QString stored = settings.value(key("blitzName")).toString().trimmed();

    // 1. The user's fixed name has the highest priority and is never touched.
    if (fixed && !stored.isEmpty())
        return stored;

    // 2. The root worker title wins while the name is not fixed.
    const QString workerTitle = rootWorkerTitle.simplified();
    if (!workerTitle.isEmpty())
    {
        const bool hasNumber = settings.contains(key("blitzEmptyNumber"));
        if (stored != workerTitle || !fromWorker || fixed || hasNumber
            || settings.contains(key("blitzNameFixed")))
        {
            settings.setValue(key("blitzName"), workerTitle);
            settings.setValue(key("blitzNameWorker"), 1);
            settings.remove(key("blitzNameFixed"));
            settings.remove(key("blitzEmptyNumber"));
            settings.sync();
            if (changed)
                *changed = true;
        }
        return workerTitle;
    }

    // 3. A title from the worker already saved stays when the worker is not loaded yet.
    if (fromWorker && !stored.isEmpty())
        return stored;

    // 4. The auto name is allocated once and then kept.
    int number = settings.value(key("blitzEmptyNumber"), 0).toInt();
    if (number <= 0)
        number = placeholderNumber(stored);
    if (number > 0 && !stored.isEmpty())
    {
        if (settings.value(key("blitzEmptyNumber"), 0).toInt() != number
            || fixed || settings.contains(key("blitzNameFixed"))
            || settings.contains(key("blitzNameWorker")))
        {
            settings.setValue(key("blitzName"), stored);
            settings.setValue(key("blitzEmptyNumber"), number);
            settings.remove(key("blitzNameFixed"));
            settings.remove(key("blitzNameWorker"));
            settings.sync();
            if (changed)
                *changed = true;
        }
        return stored;
    }

    number = nextEmptyNumber(clean);
    const QString autoName = placeholderName(number);
    settings.setValue(key("blitzName"), autoName);
    settings.setValue(key("blitzEmptyNumber"), number);
    settings.remove(key("blitzNameFixed"));
    settings.remove(key("blitzNameWorker"));
    settings.sync();
    if (changed)
        *changed = true;
    return autoName;
}

//----------------------------------------------

bool setFixedName(const QString &root, const QString &name, QString *error)
{
    const QString clean = cleanPath(root);
    const QString fixedName = name.simplified();
    if (clean.isEmpty() || !isBlitzRoot(clean))
    {
        if (error)
            *error = QString::fromUtf8("Not a blitz project root: %1").arg(clean);
        return false;
    }
    if (fixedName.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The blitz project name cannot be empty.");
        return false;
    }
    const QString ini = iniFor(clean);
    if (ini.isEmpty() || !QDir(storeDirFor(clean)).exists())
    {
        if (error)
            *error = QString::fromUtf8("The blitz project store is missing.");
        return false;
    }
    QSettings settings(ini, QSettings::IniFormat);
    const bool sameName = settings.value(key("blitzName")).toString().trimmed() == fixedName;
    const bool alreadyFixed = settings.value(key("blitzNameFixed"), false).toBool()
            && !settings.contains(key("blitzNameWorker"))
            && !settings.contains(key("blitzEmptyNumber"));
    if (sameName && alreadyFixed)
        return true;

    settings.setValue(key("blitz"), 1);
    settings.setValue(key("blitzName"), fixedName);
    settings.setValue(key("blitzNameFixed"), 1);
    settings.remove(key("blitzNameWorker"));
    settings.remove(key("blitzEmptyNumber"));
    settings.sync();
    if (settings.status() != QSettings::NoError || !isBlitzStore(storeDirFor(clean)))
    {
        if (error)
            *error = QString::fromUtf8("Could not write %1.").arg(ini);
        return false;
    }
    return true;
}

//----------------------------------------------

bool writeFlag(const QString &root, const QString &displayName, QString *error)
{
    const QString clean = cleanPath(root);
    if (clean.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Empty blitz project root.");
        return false;
    }
    const QString store = storeDirFor(clean);
    if (!QDir().mkpath(store))
    {
        if (error)
            *error = QString::fromUtf8("Could not create the project store.");
        return false;
    }
    const QString ini = iniFor(clean);
    {
        QSettings settings(ini, QSettings::IniFormat);
        settings.setValue(key("blitz"), 1);
        if (!displayName.simplified().isEmpty())
            settings.setValue(key("blitzName"), displayName.simplified());
        settings.sync();
        if (settings.status() != QSettings::NoError)
        {
            if (error)
                *error = QString::fromUtf8("Could not write %1.").arg(ini);
            return false;
        }
    }
    if (!QFileInfo(ini).isFile() || !isBlitzStore(store))
    {
        if (error)
            *error = QString::fromUtf8("The blitz flag was not saved to %1.").arg(ini);
        return false;
    }
    return true;
}

//----------------------------------------------

QString createRoot(QString *error)
{
    const QString base = rootDir();
    if (!QDir().mkpath(base))
    {
        if (error)
            *error = QString::fromUtf8("Could not create the blitz folder %1.").arg(base);
        return QString();
    }
    const QString stamp = QDateTime::currentDateTime()
                              .toString(QString::fromUtf8("yyyyMMdd-HHmmss"));
    QString id = stamp;
    QString root = cleanPath(base + QString::fromUtf8("/") + id);
    for (int n = 2; QDir(root).exists() || QFileInfo(root).exists(); ++n)
    {
        id = stamp + QString::fromUtf8("-%1").arg(n);
        root = cleanPath(base + QString::fromUtf8("/") + id);
    }
    if (!QDir().mkpath(root + QString::fromUtf8("/___project___")))
    {
        if (error)
            *error = QString::fromUtf8("Could not create the blitz project folder %1.").arg(root);
        return QString();
    }
    const int number = nextEmptyNumber();
    const QString name = placeholderName(number);
    if (!writeFlag(root, name, error))
    {
        QDir(root).removeRecursively();
        return QString();
    }
    {
        QSettings settings(iniFor(root), QSettings::IniFormat);
        settings.setValue(key("blitzEmptyNumber"), number);
        settings.remove(key("blitzNameFixed"));
        settings.remove(key("blitzNameWorker"));
        settings.sync();
        if (settings.status() != QSettings::NoError)
        {
            if (error)
                *error = QString::fromUtf8("Could not write the blitz name to project.ini.");
            QDir(root).removeRecursively();
            return QString();
        }
    }
    return root;
}

//----------------------------------------------

QList<BlitzProjectInfo> list()
{
    QList<BlitzProjectInfo> out;
    const QString base = rootDir();
    QDir dir(base);
    if (!dir.exists())
        return out;
    const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                              QDir::Name);
    for (int i = 0; i < entries.size(); ++i)
    {
        const QString id = entries.at(i);
        const QString root = cleanPath(base + QString::fromUtf8("/") + id);
        if (!QDir(storeDirFor(root)).exists())
            continue;
        BlitzProjectInfo info;
        info.id = id;
        info.root = root;
        info.name = nameForRoot(root);
        out.append(info);
    }
    // Newest first: folder ids start with a sortable timestamp.
    for (int i = 1; i < out.size(); ++i)
    {
        BlitzProjectInfo item = out.at(i);
        int j = i - 1;
        while (j >= 0 && out.at(j).id < item.id)
        {
            out[j + 1] = out.at(j);
            --j;
        }
        out[j + 1] = item;
    }
    return out;
}

//----------------------------------------------

bool removeRoot(const QString &root, QString *error)
{
    const QString clean = cleanPath(root);
    if (clean.isEmpty() || !isInsideRootDir(clean))
    {
        if (error)
            *error = QString::fromUtf8("Refusing to remove a folder outside the blitz directory: %1")
                         .arg(clean);
        return false;
    }
    const QString base = rootDir();
    if (samePath(clean, base))
    {
        if (error)
            *error = QString::fromUtf8("Refusing to remove the blitz directory itself.");
        return false;
    }
    if (!QDir(clean).exists())
        return true;
    if (QDir(clean).removeRecursively())
        return true;
    if (error)
        *error = QString::fromUtf8("Could not remove %1.").arg(clean);
    return false;
}

//----------------------------------------------

} // namespace BlitzProjects
