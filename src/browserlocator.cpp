#include "browserlocator.h"
//----------------------------------------------
#include "appsettings.h"
//----------------------------------------------
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>

//----------------------------------------------

namespace
{

struct Candidate
{
    const char *family;
    const char *relative;
};

// The list is ordered by preference: the most common browser first.
const Candidate kCandidates[] = {
    { "chrome",   "%ProgramFiles%/Google/Chrome/Application/chrome.exe" },
    { "chrome",   "%ProgramFiles(x86)%/Google/Chrome/Application/chrome.exe" },
    { "chrome",   "%LocalAppData%/Google/Chrome/Application/chrome.exe" },
    { "edge",     "%ProgramFiles(x86)%/Microsoft/Edge/Application/msedge.exe" },
    { "edge",     "%ProgramFiles%/Microsoft/Edge/Application/msedge.exe" },
    { "edge",     "%LocalAppData%/Microsoft/Edge/Application/msedge.exe" },
    { "chromium", "%LocalAppData%/Chromium/Application/chrome.exe" },
    { "chromium", "%ProgramFiles%/Chromium/Application/chrome.exe" },
    { "brave",    "%ProgramFiles%/BraveSoftware/Brave-Browser/Application/brave.exe" },
    { "brave",    "%ProgramFiles(x86)%/BraveSoftware/Brave-Browser/Application/brave.exe" },
    { "brave",    "%LocalAppData%/BraveSoftware/Brave-Browser/Application/brave.exe" },
    { "vivaldi",  "%LocalAppData%/Vivaldi/Application/vivaldi.exe" },
    { "vivaldi",  "%ProgramFiles%/Vivaldi/Application/vivaldi.exe" },
    { "opera",    "%LocalAppData%/Programs/Opera/launcher.exe" },
    { "opera",    "%ProgramFiles%/Opera/launcher.exe" },
    { "opera",    "%ProgramFiles(x86)%/Opera/launcher.exe" },
    { "yandex",   "%LocalAppData%/Yandex/YandexBrowser/Application/browser.exe" },
    { "yandex",   "%ProgramFiles%/Yandex/YandexBrowser/Application/browser.exe" },
    { "yandex",   "%ProgramFiles(x86)%/Yandex/YandexBrowser/Application/browser.exe" },
};

QString expandPath(QString pattern)
{
    // %Variable% or %Variable(x86)% in front of the relative part.
    while (pattern.startsWith(QChar('%')))
    {
        const int end = pattern.indexOf(QChar('%'), 1);
        if (end < 0)
            break;
        const QString name = pattern.mid(1, end - 1);
        const QString value = QString::fromLocal8Bit(qgetenv(name.toLocal8Bit().constData()));
        if (value.isEmpty())
            return QString();
        pattern = value + pattern.mid(end + 1);
    }
    return QDir::cleanPath(pattern);
}

QStringList standardPaths()
{
    QStringList paths;
    const int count = int(sizeof(kCandidates) / sizeof(kCandidates[0]));
    for (int i = 0; i < count; ++i)
    {
        const QString path = expandPath(QString::fromUtf8(kCandidates[i].relative));
        if (!path.isEmpty() && !paths.contains(path))
            paths.append(path);
    }
    return paths;
}

QString settingPath()
{
    const QString file = AppSettings::settingsFilePath();
    if (file.isEmpty())
        return QString();
    QSettings settings(file, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    return settings.value(QString::fromUtf8("browser/path")).toString().trimmed();
}

} // namespace

//----------------------------------------------

QString BrowserLocator::familyOf(const QString &executable)
{
    const QString name = QFileInfo(executable).fileName().toLower();
    const QString lower = executable.toLower();
    if (name == QString::fromUtf8("msedge.exe"))
        return QString::fromUtf8("edge");
    if (name == QString::fromUtf8("brave.exe"))
        return QString::fromUtf8("brave");
    if (name == QString::fromUtf8("vivaldi.exe"))
        return QString::fromUtf8("vivaldi");
    if (name == QString::fromUtf8("opera.exe") || name == QString::fromUtf8("launcher.exe"))
        return QString::fromUtf8("opera");
    if (name == QString::fromUtf8("browser.exe"))
        return QString::fromUtf8("yandex");
    if (lower.contains(QString::fromUtf8("chromium")))
        return QString::fromUtf8("chromium");
    if (name == QString::fromUtf8("chrome.exe"))
        return QString::fromUtf8("chrome");
    return QString::fromUtf8("unknown");
}

//----------------------------------------------

QStringList BrowserLocator::candidates()
{
    return standardPaths();
}

//----------------------------------------------

BrowserLocator::Found BrowserLocator::locate()
{
    Found found;

    // 1. The setting wins: a user who names a browser knows better.
    const QString fromSettings = settingPath();
    if (!fromSettings.isEmpty())
    {
        found.settingsPath = fromSettings;
        const QFileInfo info(fromSettings);
        found.checked.append(fromSettings);
        if (info.exists() && info.isFile())
        {
            found.path = info.absoluteFilePath();
            found.family = familyOf(found.path);
            return found;
        }
    }

    // 2. The environment variable: handy for tests and for a portable exe.
    const QString fromEnv =
        QString::fromLocal8Bit(qgetenv("UNIQUE_BROWSER")).trimmed();
    if (!fromEnv.isEmpty())
    {
        const QFileInfo info(fromEnv);
        if (!found.checked.contains(fromEnv))
            found.checked.append(fromEnv);
        if (info.exists() && info.isFile())
        {
            found.path = info.absoluteFilePath();
            found.family = familyOf(found.path);
            return found;
        }
    }

    // 3. The standard install folders, most common browser first.
    const QStringList paths = standardPaths();
    for (int i = 0; i < paths.size(); ++i)
    {
        const QString path = paths.at(i);
        if (!found.checked.contains(path))
            found.checked.append(path);
        const QFileInfo info(path);
        if (info.exists() && info.isFile())
        {
            found.path = info.absoluteFilePath();
            found.family = familyOf(found.path);
            return found;
        }
    }
    return found;
}

//----------------------------------------------

QString BrowserLocator::Found::errorText() const
{
    QString text =
        QString::fromUtf8("No Chromium-based browser was found. Set browser/path in the "
                          "settings, the UNIQUE_BROWSER environment variable, or install "
                          "Chrome, Edge, Chromium, Brave, Vivaldi, Opera or Yandex Browser.\n"
                          "Checked:");
    if (checked.isEmpty())
        return text + QString::fromUtf8(" no paths");
    for (int i = 0; i < checked.size(); ++i)
        text += QString::fromUtf8("\n- ") + checked.at(i);
    return text;
}
