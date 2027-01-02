#include "workertools.h"
//----------------------------------------------
#include "agent.h"
#include "appsettings.h"
#include "projectcontext.h"
#include "chatsession.h"
#include "knowledgestore.h"
#include "projectworkspace.h"
#include "runcommandutil.h"
#include "toollimits.h"
#include "toolrunner.h"
#include "worker.h"
#include "workermanager.h"
//----------------------------------------------
#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSharedPointer>
#include <QThread>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QEventLoop>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegExp>
#include <QRegularExpression>
#include <QStringList>
#include <QTimer>
#include <QtGlobal>
#include "shellwindow.h"

//----------------------------------------------

static bool parseObject(QString argumentsJson, QJsonObject *object, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(argumentsJson.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        if (error)
            *error = QString::fromUtf8("Invalid JSON arguments.");
        return false;
    }
    if (object)
        *object = document.object();
    return true;
}

//----------------------------------------------

static QString expandEnvVars(QString text, bool *unknown)
{
    if (unknown)
        *unknown = false;
#ifdef Q_OS_WIN
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QRegExp re(QString::fromUtf8("%([^%]+)%"));
    QString result;
    int last = 0;
    int pos = 0;
    while ((pos = re.indexIn(text, last)) != -1)
    {
        result += text.mid(last, pos - last);
        const QString name = re.cap(1);
        if (env.contains(name))
            result += env.value(name);
        else if (unknown)
            *unknown = true;
        last = pos + re.matchedLength();
    }
    result += text.mid(last);
    return result;
#else
    return text;
#endif
}

//----------------------------------------------

static QStringList splitCommandTokens(QString command)
{
    QStringList tokens;
    QString cur;
    bool inQuotes = false;
    for (int i = 0; i < command.size(); ++i)
    {
        const QChar c = command.at(i);
        if (c == QChar('"'))
        {
            inQuotes = !inQuotes;
            continue;
        }
        if (!inQuotes && c.isSpace())
        {
            if (!cur.isEmpty())
            {
                tokens.append(cur);
                cur.clear();
            }
            continue;
        }
        cur += c;
    }
    if (!cur.isEmpty())
        tokens.append(cur);
    return tokens;
}

//----------------------------------------------

static bool isIdentChar(QChar c)
{
    return c.isLetterOrNumber() || c == QChar('_');
}

static bool hasToken(const QString &text, const QString &token)
{
    int from = 0;
    while (from < text.size())
    {
        const int at = text.indexOf(token, from, Qt::CaseInsensitive);
        if (at < 0)
            return false;
        const bool left = at == 0 || !isIdentChar(text.at(at - 1));
        const int end = at + token.size();
        const bool right = end >= text.size() || !isIdentChar(text.at(end));
        if (left && right)
            return true;
        from = end;
    }
    return false;
}

static bool namesWorkerFunction(const QString &task, const QStringList &functions)
{
    foreach (const QString &name, functions)
    {
        if (hasToken(task, name))
            return true;
    }
    return false;
}

static bool ordersOwnImplementation(const QString &task)
{
    const QString text = task.toLower();
    if (text.contains(QString::fromUtf8("напиши программ"))
        || text.contains(QString::fromUtf8("писать программ"))
        || text.contains(QString::fromUtf8("свою программ"))
        || text.contains(QString::fromUtf8("своей программ"))
        || text.contains(QString::fromUtf8("write a program"))
        || text.contains(QString::fromUtf8("скомпили"))
        || text.contains(QString::fromUtf8("своим кодом"))
        || text.contains(QString::fromUtf8("свой код"))
        || text.contains(QString::fromUtf8("напиши код"))
        || text.contains(QString::fromUtf8("писать код"))
        || text.contains(QString::fromUtf8("write code"))
        || text.contains(QString::fromUtf8("own code")))
        return true;
    if (hasToken(text, QString::fromUtf8("скрипт")))
        return true;
    if (hasToken(text, QString::fromUtf8("script")))
        return true;
    if (hasToken(text, QString::fromUtf8("compile")))
        return true;
    return false;
}

// A worker has exactly the functions its preset lists in the project settings
// (WorkerPreset::toolIds). Only the service pseudo-tools, which never reach the
// worker, are dropped here - the same way presetFunctionNames() and
// liveToolFunctions() do it. The checked list and the shown list are one set.
static QStringList workerFunctionsFrom(const QStringList &names)
{
    QStringList out;
    foreach (const QString &name, names)
    {
        const QString clean = name.trimmed();
        if (clean.isEmpty()
            || clean == QString::fromUtf8("list_tools")
            || clean == QString::fromUtf8("list_worker_presets"))
            continue;
        if (!out.contains(clean))
            out.append(clean);
    }
    return out;
}

static QStringList workerFunctionsOfWorker(const Worker *worker)
{
    if (!worker)
        return QStringList();
    // The function list comes from the worker's preset template and is fixed at
    // creation. The live tool list changes with the worker state (a completed
    // worker keeps only inter-worker functions) and must not be used here. A
    // default preset without an explicit list keeps every built-in function, so
    // there is nothing to check the task against.
    const WorkerPreset preset = AppSettings::instance()->workerPresetById(worker->presetId());
    if (!preset.toolIdsSet)
        return QStringList();
    return workerFunctionsFrom(preset.toolIds);
}

static QStringList workerFunctionsOfPreset(const WorkerPreset &preset)
{
    if (!preset.toolIdsSet)
        return QStringList();
    return workerFunctionsFrom(preset.toolIds);
}

// One list only: the functions the worker really has (marked in its preset in
// the project settings). The limit keeps the line readable.
static QString functionListText(const QStringList &names, int limit)
{
    QStringList shown = names;
    const bool cut = shown.size() > limit;
    if (cut)
        shown = shown.mid(0, limit);
    QString text = shown.join(QString::fromUtf8(", "));
    if (cut)
        text += QString::fromUtf8(", ...");
    return text;
}

static QString blockProgramTask(const QString &task, const QStringList &functions)
{
    if (functions.isEmpty())
        return QString();
    const QString list = functionListText(functions, 40);
    if (!namesWorkerFunction(task, functions))
    {
        return QString::fromUtf8(
                   "This task does not name a function of this worker. "
                   "Functions: %1. "
                   "Rewrite the task so it calls those functions. "
                   "Do not tell the worker to implement the operation itself, in any language.")
            .arg(list);
    }
    if (ordersOwnImplementation(task))
    {
        return QString::fromUtf8(
                   "This task tells the worker to implement the operation itself. "
                   "Functions: %1. "
                   "Do not add an implementation in any language.")
            .arg(list);
    }
    return QString();
}

//----------------------------------------------

static QStringList commandSegments(QString command)
{
    QStringList parts;
    QString cur;
    bool inQuotes = false;
    const int n = command.size();
    for (int i = 0; i < n; ++i)
    {
        const QChar c = command.at(i);
        if (c == QChar('"'))
        {
            inQuotes = !inQuotes;
            cur += c;
            continue;
        }
        if (!inQuotes)
        {
            if (c == QChar('&') && cur.endsWith(QChar('>')))
            {
                cur += c;
                continue;
            }
            bool split = false;
            int skip = 0;
            if (c == QChar(';'))
            {
                split = true;
            }
            else if (c == QChar('&') || c == QChar('|'))
            {
                split = true;
                if (i + 1 < n && command.at(i + 1) == c)
                    skip = 1;
            }
            if (split)
            {
                if (!cur.trimmed().isEmpty())
                    parts.append(cur.trimmed());
                cur.clear();
                i += skip;
                continue;
            }
        }
        cur += c;
    }
    if (!cur.trimmed().isEmpty())
        parts.append(cur.trimmed());
    return parts;
}

//----------------------------------------------

static QString commandProgramKey(QString command)
{
    const QStringList tokens = splitCommandTokens(command);
    if (tokens.isEmpty())
        return QString();
    QString first = tokens.first().trimmed();
    first.replace(QChar('\\'), QChar('/'));
    const int slash = first.lastIndexOf(QChar('/'));
    if (slash >= 0)
        first = first.mid(slash + 1);
    if (first.isEmpty())
        return QString();
#ifdef Q_OS_WIN
    first = first.toLower();
    const char *suffixes[] = { ".exe", ".cmd", ".bat", ".com", 0 };
    for (int s = 0; suffixes[s]; ++s)
    {
        const QString suf = QString::fromUtf8(suffixes[s]);
        if (first.endsWith(suf))
        {
            first.chop(suf.size());
            break;
        }
    }
    if (tokens.size() >= 3
        && (first == QString::fromUtf8("cmd")))
    {
        for (int i = 1; i < tokens.size(); ++i)
        {
            const QString a = tokens.at(i).toLower();
            if (a == QString::fromUtf8("/c") || a == QString::fromUtf8("/k"))
            {
                QString rest;
                for (int j = i + 1; j < tokens.size(); ++j)
                {
                    if (!rest.isEmpty())
                        rest += QChar(' ');
                    rest += tokens.at(j);
                }
                if (!rest.isEmpty())
                    return commandProgramKey(rest);
                break;
            }
        }
    }
    if (tokens.size() >= 3
        && (first == QString::fromUtf8("powershell") || first == QString::fromUtf8("pwsh")))
    {
        for (int i = 1; i < tokens.size(); ++i)
        {
            const QString a = tokens.at(i).toLower();
            if (a == QString::fromUtf8("-command") || a == QString::fromUtf8("-c")
                || a == QString::fromUtf8("-file"))
            {
                QString rest;
                for (int j = i + 1; j < tokens.size(); ++j)
                {
                    if (!rest.isEmpty())
                        rest += QChar(' ');
                    rest += tokens.at(j);
                }
                if (!rest.isEmpty())
                    return commandProgramKey(rest);
                break;
            }
        }
    }
#endif
    return first;
}

//----------------------------------------------

static bool looksLikePath(QString token)
{
    const QString t = token.trimmed();
    if (t.isEmpty())
        return false;
    const QString lower = t.toLower();
    if (lower.startsWith(QString::fromUtf8("http://"))
        || lower.startsWith(QString::fromUtf8("https://"))
        || lower.startsWith(QString::fromUtf8("git@")))
        return false;
    if (lower == QString::fromUtf8("nul") || lower == QString::fromUtf8("con")
        || lower == QString::fromUtf8("prn") || lower == QString::fromUtf8("aux")
        || lower == QString::fromUtf8("nul:") || lower.startsWith(QString::fromUtf8("/dev/")))
        return false;
    if (t.startsWith(QString::fromUtf8("\\\\")) || t.startsWith(QString::fromUtf8("//")))
        return true;
    if (t.size() >= 2 && t.at(0).isLetter() && t.at(1) == QChar(':'))
        return true;
    if (t.contains(QChar('\\')) || t.contains(QChar('/')))
        return true;
    if (t == QString::fromUtf8(".") || t == QString::fromUtf8("..")
        || t.startsWith(QString::fromUtf8("./")) || t.startsWith(QString::fromUtf8(".\\"))
        || t.startsWith(QString::fromUtf8("../")) || t.startsWith(QString::fromUtf8("..\\")))
        return true;
    if (t.startsWith(QChar('~')) || t.contains(QChar('%')))
        return true;
    return false;
}

//----------------------------------------------

static QStringList pathCandidatesFromToken(QString token)
{
    QStringList out;
    QString t = token.trimmed();
    if (t.isEmpty())
        return out;

    if (t.startsWith(QChar('>')) || t.startsWith(QChar('<')))
        t.remove(0, t.startsWith(QString::fromUtf8(">>")) ? 2 : 1);
    else if (t.size() >= 2 && t.at(0).isDigit()
             && (t.at(1) == QChar('>') || t.at(1) == QChar('<')))
        t.remove(0, t.contains(QString::fromUtf8(">>")) ? 3 : 2);

    const int eq = t.indexOf(QChar('='));
    if (eq > 0 && !t.startsWith(QChar('-')))
        t = t.mid(eq + 1);

    if (t.startsWith(QString::fromUtf8("--")))
    {
        const int flagEq = t.indexOf(QChar('='));
        if (flagEq > 0)
            t = t.mid(flagEq + 1);
        else
            return out;
    }
    else if (t.startsWith(QChar('-')) && t.size() >= 3
             && t.at(1).isLetter())
    {
        QString rest = t.mid(2);
        if (rest.startsWith(QChar('=')))
            rest = rest.mid(1);
        if (looksLikePath(rest))
            t = rest;
    }
    else if (t.startsWith(QChar('/')) && t.size() >= 3
             && t.at(1).isLetter())
    {
        QString rest = t.mid(2);
        if (rest.startsWith(QChar(':')) || rest.startsWith(QChar('=')))
            rest = rest.mid(1);
        if (looksLikePath(rest))
            t = rest;
    }

    if (looksLikePath(t))
        out.append(t);
    return out;
}

//----------------------------------------------

static QStringList redirectTargets(QString segment)
{
    QStringList out;
    bool inQuotes = false;
    QString cur;
    bool capture = false;
    for (int i = 0; i < segment.size(); ++i)
    {
        const QChar c = segment.at(i);
        if (c == QChar('"'))
        {
            inQuotes = !inQuotes;
            if (capture && !inQuotes && !cur.isEmpty())
            {
                out.append(cur);
                cur.clear();
                capture = false;
            }
            continue;
        }
        if (capture)
        {
            if (!inQuotes && c.isSpace())
            {
                if (!cur.isEmpty())
                    out.append(cur);
                cur.clear();
                capture = false;
            }
            else
                cur += c;
            continue;
        }
        if (inQuotes)
            continue;
        if (c == QChar('>') || c == QChar('<'))
        {
            if (c == QChar('>') && i + 1 < segment.size()
                && segment.at(i + 1) == QChar('>'))
                ++i;
            if (i + 1 < segment.size() && segment.at(i + 1) == QChar('&'))
                continue;
            capture = true;
            cur.clear();
        }
    }
    if (capture && !cur.isEmpty())
        out.append(cur);
    return out;
}

//----------------------------------------------

static bool isSystemWideProgram(QString programKey)
{
    const QString key = programKey.toLower();
    static const char *names[] = {
        "reg", "regedit", "regedt32",
        "setx",
        "net", "netsh",
        "sc",
        "schtasks",
        "bcdedit", "bcdboot", "bootrec",
        "diskpart", "format",
        "shutdown", "logoff",
        "wmic",
        "assoc", "ftype",
        "rundll32", "regsvr32",
        "msiexec",
        "powercfg",
        "gpupdate", "secedit",
        "takeown", "icacls", "cipher",
        "wscript", "cscript", "mshta",
        "bitsadmin", "certutil", "wevtutil",
        "wbadmin", "vssadmin",
        "pnputil",
        "winget", "choco", "chocolatey", "scoop",
        0
    };
    for (int i = 0; names[i]; ++i)
    {
        if (key == QString::fromUtf8(names[i]))
            return true;
    }
    return false;
}

//----------------------------------------------

static bool argsMayAffectOutside(QString programKey, const QStringList &tokens)
{
    const QString key = programKey.toLower();
    QStringList args;
    for (int i = 1; i < tokens.size(); ++i)
        args.append(tokens.at(i).toLower());

    foreach (const QString &arg, args)
    {
        if (arg == QString::fromUtf8("--global") || arg == QString::fromUtf8("--system")
            || arg == QString::fromUtf8("--user"))
            return true;
    }

    if (key == QString::fromUtf8("npm") || key == QString::fromUtf8("npx")
        || key == QString::fromUtf8("yarn") || key == QString::fromUtf8("pnpm")
        || key == QString::fromUtf8("composer"))
    {
        foreach (const QString &arg, args)
        {
            if (arg == QString::fromUtf8("-g"))
                return true;
        }
    }
    if (key == QString::fromUtf8("cargo") || key == QString::fromUtf8("go"))
    {
        if (!args.isEmpty() && args.first() == QString::fromUtf8("install"))
            return true;
    }
    if (key == QString::fromUtf8("git"))
    {
        for (int i = 0; i < args.size(); ++i)
        {
            if (args.at(i) == QString::fromUtf8("config") && i + 1 < args.size())
            {
                const QString next = args.at(i + 1);
                if (next == QString::fromUtf8("--global") || next == QString::fromUtf8("--system"))
                    return true;
            }
        }
    }
    return false;
}

//----------------------------------------------

static bool tokenRefersOutside(QString token, QString workDir, ProjectWorkspace *workspace)
{
    bool unknownEnv = false;
    const QString expanded = expandEnvVars(token, &unknownEnv);
    if (unknownEnv)
        return true;
    if (expanded.trimmed().startsWith(QChar('~')))
        return true;
    return workspace->refersOutside(expanded, workDir);
}

//----------------------------------------------

static bool commandMayAffectOutside(QString command, QString workDir,
                                    ProjectWorkspace *workspace)
{
    if (!workspace)
        return true;
    if (!workspace->contains(workDir))
        return true;

    const QStringList segments = commandSegments(command);
    QString programKey;
    foreach (const QString &segment, segments)
    {
        const QString key = commandProgramKey(segment);
        if (key.isEmpty())
            continue;
        if (programKey.isEmpty())
            programKey = key;
        else if (programKey.compare(key, Qt::CaseInsensitive) != 0)
            return true;
        if (isSystemWideProgram(key))
            continue;

        const QStringList tokens = splitCommandTokens(segment);
        if (argsMayAffectOutside(key, tokens))
            return true;

        for (int i = 1; i < tokens.size(); ++i)
        {
            foreach (const QString &path, pathCandidatesFromToken(tokens.at(i)))
            {
                if (tokenRefersOutside(path, workDir, workspace))
                    return true;
            }
        }
        foreach (const QString &target, redirectTargets(segment))
        {
            if (tokenRefersOutside(target, workDir, workspace))
                return true;
        }
    }
    return false;
}

//----------------------------------------------

static bool isWebLookupProgram(QString key)
{
    key = key.toLower();
    static const char *names[] = {
        "curl", "wget", "w3m", "lynx", "links", "elinks",
        "aria2c", "httpie", "xh",
        "iwr", "irm", "invoke-webrequest", "invoke-restmethod",
        0
    };
    for (int i = 0; names[i]; ++i)
    {
        if (key == QString::fromUtf8(names[i]))
            return true;
    }
    return false;
}

//----------------------------------------------

static bool isNonSearchNetProgram(QString key)
{
    key = key.toLower();
    static const char *names[] = {
        "git", "svn", "hg",
        "npm", "npx", "yarn", "pnpm", "composer", "bundle", "gem",
        "pip", "pip3", "conda",
        "cargo", "go", "dotnet", "nuget", "mvn", "gradle",
        "docker", "podman",
        "winget", "choco", "chocolatey", "scoop",
        "cmake", "msbuild", "vcpkg",
        0
    };
    for (int i = 0; names[i]; ++i)
    {
        if (key == QString::fromUtf8(names[i]))
            return true;
    }
    return false;
}

//----------------------------------------------

static QString httpUrlHost(QString token)
{
    const QString lower = token.toLower();
    int at = lower.indexOf(QString::fromUtf8("https://"));
    int skip = 8;
    const int httpAt = lower.indexOf(QString::fromUtf8("http://"));
    if (at < 0 || (httpAt >= 0 && httpAt < at))
    {
        at = httpAt;
        skip = 7;
    }
    if (at < 0)
        return QString();
    QString host = lower.mid(at + skip);
    for (int i = 0; i < host.size(); ++i)
    {
        const QChar c = host.at(i);
        if (c == QChar('/') || c == QChar('\\') || c == QChar('?')
            || c == QChar('#') || c == QChar(':'))
        {
            host = host.left(i);
            break;
        }
    }
    if (host.startsWith(QChar('[')))
    {
        const int end = host.indexOf(QChar(']'));
        if (end > 0)
            host = host.mid(1, end - 1);
    }
    return host;
}

//----------------------------------------------

static bool isLocalWebHost(QString host)
{
    host = host.trimmed().toLower();
    if (host.isEmpty())
        return true;
    if (host == QString::fromUtf8("localhost")
        || host == QString::fromUtf8("127.0.0.1")
        || host == QString::fromUtf8("::1")
        || host == QString::fromUtf8("0.0.0.0"))
        return true;
    if (host.startsWith(QString::fromUtf8("127.")))
        return true;
    if (host.endsWith(QString::fromUtf8(".localhost")))
        return true;
    return false;
}

//----------------------------------------------

static bool tokenHasHttpUrl(QString token)
{
    const QString lower = token.toLower();
    return lower.contains(QString::fromUtf8("https://"))
        || lower.contains(QString::fromUtf8("http://"));
}

//----------------------------------------------

static bool tokenHasRemoteHttpUrl(QString token)
{
    const QString host = httpUrlHost(token);
    if (host.isEmpty())
        return false;
    return !isLocalWebHost(host);
}

//----------------------------------------------

static bool commandSearchesInternet(QString command)
{
    const QStringList segments = commandSegments(command);
    foreach (const QString &segment, segments)
    {
        const QString key = commandProgramKey(segment).toLower();
        if (isNonSearchNetProgram(key))
            continue;
        const QStringList tokens = splitCommandTokens(segment);
        bool remote = false;
        bool anyUrl = false;
        foreach (const QString &token, tokens)
        {
            if (!tokenHasHttpUrl(token))
                continue;
            anyUrl = true;
            if (tokenHasRemoteHttpUrl(token))
                remote = true;
        }
        if (isWebLookupProgram(key))
        {
            if (anyUrl && !remote)
                continue;
            return true;
        }
        if (remote)
            return true;
    }
    return false;
}

//----------------------------------------------

static bool commandAffectsSystemSettings(QString command)
{
    const QStringList segments = commandSegments(command);
    foreach (const QString &segment, segments)
    {
        const QString key = commandProgramKey(segment);
        if (key.isEmpty())
            continue;
        if (isSystemWideProgram(key))
            return true;
        const QStringList tokens = splitCommandTokens(segment);
        if (argsMayAffectOutside(key, tokens))
            return true;
    }
    return false;
}

//----------------------------------------------
// Blitz root run_command classifier: confirmation only for a working directory
// outside the project or for commands that can change files or OS settings.

static QString blitzProgramKeyFromToken(const QString &token)
{
    QString first = token.trimmed();
    first.replace(QChar('\\'), QChar('/'));
    const int slash = first.lastIndexOf(QChar('/'));
    if (slash >= 0)
        first = first.mid(slash + 1);
    first = first.toLower();
    const char *suffixes[] = { ".exe", ".cmd", ".bat", ".com", 0 };
    for (int s = 0; suffixes[s]; ++s)
    {
        const QString suffix = QString::fromUtf8(suffixes[s]);
        if (first.endsWith(suffix))
        {
            first.chop(suffix.size());
            break;
        }
    }
    return first;
}

static QStringList blitzEffectiveTokens(const QString &segment)
{
    QStringList tokens = splitCommandTokens(segment);
    if (tokens.isEmpty())
        return tokens;
    const QString first = blitzProgramKeyFromToken(tokens.first());
    if (first == QString::fromUtf8("cmd"))
    {
        for (int i = 1; i < tokens.size(); ++i)
        {
            const QString a = tokens.at(i).toLower();
            if (a == QString::fromUtf8("/c") || a == QString::fromUtf8("/k"))
            {
                QString rest;
                for (int j = i + 1; j < tokens.size(); ++j)
                {
                    if (!rest.isEmpty())
                        rest += QChar(' ');
                    rest += tokens.at(j);
                }
                if (!rest.trimmed().isEmpty())
                    return splitCommandTokens(rest);
                break;
            }
        }
    }
    if (first == QString::fromUtf8("powershell") || first == QString::fromUtf8("pwsh"))
    {
        for (int i = 1; i < tokens.size(); ++i)
        {
            const QString a = tokens.at(i).toLower();
            if (a == QString::fromUtf8("-command") || a == QString::fromUtf8("-c"))
            {
                QString rest;
                for (int j = i + 1; j < tokens.size(); ++j)
                {
                    if (!rest.isEmpty())
                        rest += QChar(' ');
                    rest += tokens.at(j);
                }
                if (!rest.trimmed().isEmpty())
                    return splitCommandTokens(rest);
                break;
            }
        }
    }
    return tokens;
}

static bool blitzHasOutputRedirect(const QString &segment)
{
    bool inQuotes = false;
    for (int i = 0; i < segment.size(); ++i)
    {
        const QChar c = segment.at(i);
        if (c == QChar('"'))
        {
            inQuotes = !inQuotes;
            continue;
        }
        if (inQuotes)
            continue;
        if (c == QChar('>'))
        {
            if (i + 1 < segment.size() && segment.at(i + 1) == QChar('&'))
                continue;
            return true;
        }
    }
    return false;
}

static bool blitzTokensHaveHelpOrVersion(const QStringList &tokens)
{
    for (int i = 1; i < tokens.size(); ++i)
    {
        const QString a = tokens.at(i).trimmed().toLower();
        if (a == QString::fromUtf8("--version") || a == QString::fromUtf8("-version")
            || a == QString::fromUtf8("--help") || a == QString::fromUtf8("-help")
            || a == QString::fromUtf8("-h") || a == QString::fromUtf8("-?")
            || a == QString::fromUtf8("/?"))
            return true;
    }
    return false;
}

static QString blitzSubcommand(const QStringList &tokens)
{
    for (int i = 1; i < tokens.size(); ++i)
    {
        const QString a = tokens.at(i).trimmed();
        if (a.isEmpty())
            continue;
        if (a == QString::fromUtf8("-c") || a == QString::fromUtf8("-C")
            || a == QString::fromUtf8("-f"))
        {
            if (i + 1 < tokens.size())
                ++i;
            continue;
        }
        if (a.startsWith(QChar('-')))
            continue;
        return a.toLower();
    }
    return QString();
}

static bool blitzGitIsReadOnly(const QStringList &tokens, QString workDir,
                               ProjectWorkspace *workspace)
{
    for (int i = 1; i < tokens.size(); ++i)
    {
        const QString a = tokens.at(i).trimmed();
        if (a == QString::fromUtf8("-C") && i + 1 < tokens.size())
        {
            if (tokenRefersOutside(tokens.at(i + 1), workDir, workspace))
                return false;
            ++i;
        }
    }
    if (blitzTokensHaveHelpOrVersion(tokens))
        return true;
    const QString sub = blitzSubcommand(tokens);
    if (sub.isEmpty())
        return true;
    static const char *const readSubs[] = {
        "status", "diff", "log", "show", "blame", "rev-parse", "rev-list",
        "ls-files", "shortlog", "describe", "grep", "cat-file", "show-ref",
        "ls-remote", "help", "version"
    };
    for (size_t i = 0; i < sizeof(readSubs) / sizeof(readSubs[0]); ++i)
    {
        if (sub == QString::fromUtf8(readSubs[i]))
            return true;
    }
    int subIndex = -1;
    for (int i = 1; i < tokens.size(); ++i)
    {
        if (tokens.at(i).trimmed().toLower() == sub)
        {
            subIndex = i;
            break;
        }
    }
    QStringList rest;
    if (subIndex >= 0)
    {
        for (int i = subIndex + 1; i < tokens.size(); ++i)
            rest.append(tokens.at(i).trimmed().toLower());
    }
    if (sub == QString::fromUtf8("branch"))
    {
        foreach (const QString &a, rest)
        {
            if (!a.startsWith(QChar('-')))
                return false;
        }
        return true;
    }
    if (sub == QString::fromUtf8("tag"))
    {
        foreach (const QString &a, rest)
        {
            if (!a.startsWith(QChar('-')))
                return false;
        }
        return true;
    }
    if (sub == QString::fromUtf8("remote"))
    {
        foreach (const QString &a, rest)
        {
            if (a == QString::fromUtf8("-v") || a == QString::fromUtf8("--verbose")
                || a == QString::fromUtf8("show") || a == QString::fromUtf8("get-url"))
                continue;
            if (a.startsWith(QChar('-')))
                continue;
            return false;
        }
        return true;
    }
    if (sub == QString::fromUtf8("config"))
    {
        foreach (const QString &a, rest)
        {
            if (a == QString::fromUtf8("--get") || a == QString::fromUtf8("--get-all")
                || a == QString::fromUtf8("--get-regexp") || a == QString::fromUtf8("--list")
                || a == QString::fromUtf8("-l") || a == QString::fromUtf8("--show-origin")
                || a == QString::fromUtf8("--show-scope"))
                return true;
        }
        return false;
    }
    if (sub == QString::fromUtf8("stash"))
        return rest.contains(QString::fromUtf8("list"))
                || rest.contains(QString::fromUtf8("show"));
    return false;
}

static bool blitzProgramIsReadOnly(const QString &key, const QStringList &tokens)
{
    if (key.startsWith(QString::fromUtf8("get-")))
        return true;
    static const char *const names[] = {
        "dir", "ls", "ll", "la", "type", "cat", "more", "less", "head", "tail",
        "findstr", "grep", "egrep", "fgrep", "rg", "ack", "ag", "where", "which",
        "pwd", "echo", "printf", "wc", "sort", "uniq", "cut", "tr", "diff", "cmp",
        "stat", "file", "du", "df", "free", "uname", "hostname", "whoami", "date",
        "tree", "basename", "dirname", "realpath", "readlink", "md5sum", "sha1sum",
        "sha256sum", "sha512sum", "fc", "comp", "tasklist", "systeminfo", "ver",
        "set", "export", "unset", "alias", "sleep", "start-sleep", "write-output",
        "write-host", "select-object", "select-string", "where-object", "sort-object",
        "group-object", "measure-object", "format-table", "format-list", "format-wide",
        "out-string", "convertto-json", "convertfrom-json", "convertto-csv",
        "convertfrom-csv", "resolve-path", "join-path", "split-path", "test-path",
        "compare-object", "get-item", "get-childitem", "get-content", "get-location"
    };
    bool listed = false;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (key == QString::fromUtf8(names[i]))
        {
            listed = true;
            break;
        }
    }
    if (key == QString::fromUtf8("find"))
    {
        foreach (const QString &raw, tokens)
        {
            const QString a = raw.trimmed().toLower();
            if (a == QString::fromUtf8("-delete") || a == QString::fromUtf8("-exec")
                || a == QString::fromUtf8("-execdir") || a == QString::fromUtf8("-ok")
                || a == QString::fromUtf8("-fprint") || a == QString::fromUtf8("-fprintf")
                || a == QString::fromUtf8("-fls"))
                return false;
        }
        return true;
    }
    if (key == QString::fromUtf8("sed"))
    {
        foreach (const QString &raw, tokens)
        {
            const QString a = raw.trimmed().toLower();
            if (a == QString::fromUtf8("-i") || a.startsWith(QString::fromUtf8("-i."))
                || a == QString::fromUtf8("--in-place"))
                return false;
        }
        return true;
    }
    if (listed)
        return true;
    const bool help = blitzTokensHaveHelpOrVersion(tokens);
    static const char *const buildTools[] = {
        "make", "mingw32-make", "nmake", "cmake", "msbuild", "devenv",
        "qmake", "g++", "gcc", "clang", "clang++", "windres", "ar", "ld",
        "objcopy", "strip"
    };
    for (size_t i = 0; i < sizeof(buildTools) / sizeof(buildTools[0]); ++i)
    {
        if (key == QString::fromUtf8(buildTools[i]))
        {
            if (help)
                return true;
            if (key == QString::fromUtf8("qmake"))
            {
                foreach (const QString &raw, tokens)
                {
                    const QString a = raw.trimmed().toLower();
                    if (a == QString::fromUtf8("-v") || a == QString::fromUtf8("-query"))
                        return true;
                }
            }
            return false;
        }
    }
    if (key == QString::fromUtf8("dotnet"))
    {
        if (help)
            return true;
        foreach (const QString &raw, tokens)
        {
            const QString a = raw.trimmed().toLower();
            if (a == QString::fromUtf8("--info") || a == QString::fromUtf8("--version")
                || a == QString::fromUtf8("--list-sdks") || a == QString::fromUtf8("--list-runtimes"))
                return true;
        }
        return false;
    }
    if (key == QString::fromUtf8("cargo") || key == QString::fromUtf8("go"))
    {
        if (help)
            return true;
        const QString sub = blitzSubcommand(tokens);
        if (key == QString::fromUtf8("cargo"))
            return sub == QString::fromUtf8("metadata") || sub == QString::fromUtf8("tree");
        return sub == QString::fromUtf8("version") || sub == QString::fromUtf8("env")
                || sub == QString::fromUtf8("list");
    }
    if (key == QString::fromUtf8("pip") || key == QString::fromUtf8("pip3"))
    {
        if (help)
            return true;
        const QString sub = blitzSubcommand(tokens);
        return sub == QString::fromUtf8("list") || sub == QString::fromUtf8("show")
                || sub == QString::fromUtf8("freeze") || sub == QString::fromUtf8("check");
    }
    if (key == QString::fromUtf8("npm") || key == QString::fromUtf8("yarn")
        || key == QString::fromUtf8("pnpm"))
    {
        if (help)
            return true;
        const QString sub = blitzSubcommand(tokens);
        return sub == QString::fromUtf8("list") || sub == QString::fromUtf8("ls")
                || sub == QString::fromUtf8("view") || sub == QString::fromUtf8("info")
                || sub == QString::fromUtf8("outdated") || sub == QString::fromUtf8("root")
                || sub == QString::fromUtf8("bin") || sub == QString::fromUtf8("prefix")
                || sub == QString::fromUtf8("help");
    }
    if (key == QString::fromUtf8("npx") || key == QString::fromUtf8("python")
        || key == QString::fromUtf8("python3") || key == QString::fromUtf8("py")
        || key == QString::fromUtf8("node") || key == QString::fromUtf8("perl")
        || key == QString::fromUtf8("ruby") || key == QString::fromUtf8("php"))
        return help;
    return false;
}

static bool blitzCommandNeedsPermission(QString command, QString workDir,
                                        ProjectWorkspace *workspace)
{
    if (!workspace || !workspace->contains(workDir))
        return true;
    const QStringList segments = commandSegments(command);
    foreach (const QString &segment, segments)
    {
        if (blitzHasOutputRedirect(segment))
            return true;
        const QStringList tokens = blitzEffectiveTokens(segment);
        if (tokens.isEmpty())
            continue;
        const QString key = blitzProgramKeyFromToken(tokens.first());
        if (key.isEmpty())
            continue;
        const bool help = blitzTokensHaveHelpOrVersion(tokens);
        if (key == QString::fromUtf8("cd") || key == QString::fromUtf8("chdir")
            || key == QString::fromUtf8("set-location") || key == QString::fromUtf8("sl")
            || key == QString::fromUtf8("pushd") || key == QString::fromUtf8("push-location"))
        {
            for (int i = 1; i < tokens.size(); ++i)
            {
                const QString a = tokens.at(i).trimmed();
                if (a.isEmpty() || a.startsWith(QChar('-')) || a.startsWith(QChar('/')))
                    continue;
                if (tokenRefersOutside(a, workDir, workspace))
                    return true;
            }
            continue;
        }
        if (key == QString::fromUtf8("popd") || key == QString::fromUtf8("pop-location")
            || key == QString::fromUtf8("pwd") || key == QString::fromUtf8("get-location")
            || key == QString::fromUtf8("gl") || key == QString::fromUtf8("echo")
            || key == QString::fromUtf8("printf"))
            continue;
        if (help)
            continue;
        if (key == QString::fromUtf8("git"))
        {
            if (!blitzGitIsReadOnly(tokens, workDir, workspace))
                return true;
            continue;
        }
        if (key == QString::fromUtf8("reg"))
        {
            if (blitzSubcommand(tokens) == QString::fromUtf8("query"))
                continue;
            return true;
        }
        if (key == QString::fromUtf8("sc"))
        {
            if (blitzSubcommand(tokens) == QString::fromUtf8("query"))
                continue;
            return true;
        }
        if (isSystemWideProgram(key))
            return true;
        if (blitzProgramIsReadOnly(key, tokens))
            continue;
        return true;
    }
    return false;
}

static bool blitzRunCommandNeedsPermission(const QJsonObject &args, const QString &command,
                                           ProjectWorkspace *workspace)
{
    if (!workspace)
        return true;
    QString workDir;
    QString error;
    const QString requestedDir = args.value(QString::fromUtf8("working_directory")).toString();
    if (!workspace->resolveDirectory(requestedDir, &workDir, &error, true))
        return true;
    return blitzCommandNeedsPermission(command, workDir, workspace);
}

//----------------------------------------------

//----------------------------------------------

PlanWorkTool::PlanWorkTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString PlanWorkTool::name() const
{
    return QString::fromUtf8("plan_work");
}

//----------------------------------------------

QString PlanWorkTool::description() const
{
    return QString::fromUtf8(
        "Record YOUR plan, then carry it out. The tool list and the worker presets "
        "are already in this chat's system prefix. "
        "If a needed detail is not in the assignment, the project files, or the settings, "
        "call ask_user and wait; do not put a guess into the plan. "
        "If a model profile or a program setting is wrong, call read_settings and "
        "edit_settings and wait for confirmation before planning around it. "
        "Save tokens and time. Default every part to how=self and do it yourself. "
        "how=delegate or how=tool only for a complex task where you judge that a child "
        "or a tool will cost less than doing the work here. "
        "If a specialized worker or a specialized tool exists for a part, you "
        "must use it. Do not do that part yourself. A specialized tool has "
        "priority over doing that part yourself and over a worker that does "
        "not have the tool's functions. Reuse an already created "
        "worker, or run the existing tool with run_tool. Create a new child "
        "only when no such worker exists. "
        "If your own specialization matches, how=self. "
        "A tool marked stopped was interrupted. That part is how=tool: resume it "
        "with run_tool. Do not do that tool's work yourself. "
        "You decide; a short or ordinary task with no matching specialization "
        "is one how=self subtask. After the plan is accepted, do the work "
        "in this same turn.");
}

//----------------------------------------------

QJsonObject PlanWorkTool::parametersSchema() const
{
    QJsonObject architecture;
    architecture.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    architecture.insert(QString::fromUtf8("description"),
                        QString::fromUtf8(
                            "Overall design: components, boundaries, data flow, file ownership."));

    QJsonObject name;
    name.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    name.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Short specific name of the subtask, 2-6 words in the user's "
                                    "language; it becomes the child worker's name in the UI."));
    QJsonObject task;
    task.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    QJsonObject how;
    how.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    how.insert(QString::fromUtf8("description"),
               QString::fromUtf8(
                   "self — you do this part (default; saves tokens and time). "
                   "delegate — required when a specialized worker matches this part. "
                   "Reuse one that is already created. "
                   "tool — required when a specialized tool for this part already "
                   "exists (run_tool). Also a repeated utilitarian step when a new "
                   "tool is cheaper than doing it inline."));
    QJsonObject reason;
    reason.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    reason.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Why this is simple/atomic or still complex."));

    QJsonObject subtaskProps;
    subtaskProps.insert(QString::fromUtf8("name"), name);
    subtaskProps.insert(QString::fromUtf8("task"), task);
    subtaskProps.insert(QString::fromUtf8("how"), how);
    subtaskProps.insert(QString::fromUtf8("reason"), reason);
    QJsonArray subtaskRequired;
    subtaskRequired.append(QString::fromUtf8("name"));
    subtaskRequired.append(QString::fromUtf8("task"));
    subtaskRequired.append(QString::fromUtf8("how"));
    QJsonObject subtaskItem;
    subtaskItem.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    subtaskItem.insert(QString::fromUtf8("properties"), subtaskProps);
    subtaskItem.insert(QString::fromUtf8("required"), subtaskRequired);

    QJsonObject subtasks;
    subtasks.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    subtasks.insert(QString::fromUtf8("items"), subtaskItem);

    QJsonObject title;
    title.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    title.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Short name of your whole assignment, 2-6 words in the "
                                     "user's language. Becomes the chat/worker title in the UI."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("title"), title);
    properties.insert(QString::fromUtf8("architecture"), architecture);
    properties.insert(QString::fromUtf8("subtasks"), subtasks);
    QJsonArray required;
    required.append(QString::fromUtf8("title"));
    required.append(QString::fromUtf8("architecture"));
    required.append(QString::fromUtf8("subtasks"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString PlanWorkTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    const QJsonArray raw = args.value(QString::fromUtf8("subtasks")).toArray();
    QList<WorkSubtask> items;
    for (int i = 0; i < raw.size(); ++i)
    {
        const QJsonObject obj = raw.at(i).toObject();
        WorkSubtask item;
        item.name = obj.value(QString::fromUtf8("name")).toString();
        item.task = obj.value(QString::fromUtf8("task")).toString();
        item.how = obj.value(QString::fromUtf8("how")).toString();
        item.reason = obj.value(QString::fromUtf8("reason")).toString();
        items.append(item);
    }

    error = _owner->applyWorkPlan(
        args.value(QString::fromUtf8("architecture")).toString(), items);
    if (!error.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString title = args.value(QString::fromUtf8("title")).toString().simplified();
    if (!title.isEmpty())
        _owner->setTitle(title);

    WorkerManager *manager = qobject_cast<WorkerManager *>(_owner->parent());
    QString report = QString::fromUtf8(
        "Plan accepted. Carry it out now, in this turn. "
        "Children and tools only where you marked them; do the rest yourself. "
        "Do not stop with a status message.\n");
    if (manager)
        report += manager->loadSummary() + QString::fromUtf8("\n");
    foreach (const WorkSubtask &item, _owner->workPlan())
    {
        report += QString::fromUtf8("- %1 -> %2\n")
                      .arg(item.name.trimmed(), item.how);
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

AskUserTool::AskUserTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString AskUserTool::name() const
{
    return QString::fromUtf8("ask_user");
}

//----------------------------------------------

QString AskUserTool::description() const
{
    return QString::fromUtf8(
        "Ask the user one question and wait for the answer. Call this before plan_work "
        "or any other work when a detail is not in the assignment, the project files, "
        "or the settings. Do not invent, guess, or pick a plausible default. "
        "Put several unknowns in one question as a list. An empty answer or a cancel "
        "means the detail is still unknown: stop that part, do not fill it in yourself. "
        "A child uses this for missing facts too; the report still goes to the parent "
        "with complete_task.");
}

//----------------------------------------------

QJsonObject AskUserTool::parametersSchema() const
{
    QJsonObject question;
    question.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    question.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("One concrete question in the user's language. "
                                      "List every unknown detail in this single question."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("question"), question);
    QJsonArray required;
    required.append(QString::fromUtf8("question"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString AskUserTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    const QString question = args.value(QString::fromUtf8("question")).toString().trimmed();
    if (question.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("question is empty.");
    }
    QString answer;
    if (!_owner->askUserQuestion(question, &answer))
    {
        if (ok)
            *ok = true;
        return QString::fromUtf8(
            "The user did not answer. The missing detail is still unknown. "
            "Do not invent it. Stop this part or ask again with ask_user.");
    }
    if (ok)
        *ok = true;
    return answer;
}

//----------------------------------------------

RememberNoteTool::RememberNoteTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString RememberNoteTool::name() const
{
    return QString::fromUtf8("remember_note");
}

//----------------------------------------------

QString RememberNoteTool::description() const
{
    return QString::fromUtf8(
        "Keep one project rule that the user stated in a request. Notes are only for rules "
        "the user introduced: a convention, a ban, a required order of work. Never write a "
        "note from your own findings, a plan or a retold task — that belongs in the lessons "
        "of complete_task. When the user asks to correct, add to or drop an earlier rule, "
        "update the note with the same id or delete it with forget_note instead of adding a "
        "second one. A note stores a short label (description, a few words, for example "
        "\"сборка под windows64\") and the rule itself as a file in ___project___/knowledge/. "
        "Every chat of the project reads the whole index on start, so the label must say "
        "when the rule applies. The reply returns the note id.");
}

//----------------------------------------------

QJsonObject RememberNoteTool::parametersSchema() const
{
    QJsonObject description;
    description.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    description.insert(QString::fromUtf8("description"),
                        QString::fromUtf8("Short label of the rule in a few words, for "
                                          "example \"сборка под windows64\". This is what every "
                                          "chat sees in the index."));
    QJsonObject text;
    text.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    text.insert(QString::fromUtf8("description"),
                QString::fromUtf8("The rule itself, as the user stated it. Stored as a file, "
                                  "so it may be a few lines."));
    QJsonObject tags;
    tags.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    tags.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Optional few words to find the note later."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("description"), description);
    properties.insert(QString::fromUtf8("text"), text);
    properties.insert(QString::fromUtf8("tags"), tags);
    QJsonArray required;
    required.append(QString::fromUtf8("text"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString RememberNoteTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString text = args.value(QString::fromUtf8("text")).toString();
    const QString description = args.value(QString::fromUtf8("description")).toString();
    const QString tags = args.value(QString::fromUtf8("tags")).toString();
    WorkerManager *manager = qobject_cast<WorkerManager *>(_owner ? _owner->parent() : 0);
    if (manager && manager->isBlitzProject())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Project map and knowledge are unavailable in a blitz project.");
    }
    KnowledgeStore *knowledge = KnowledgeStore::instance();
    if (manager)
        knowledge = manager->knowledgeStore();
    const QString id = knowledge->rememberNote(text, description, tags);
    if (id.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "The note is empty or shorter than 4 characters; nothing was stored.");
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8("Stored note %1. Notes in this project: %2.")
        .arg(id)
        .arg(knowledge->noteCount());
}

//----------------------------------------------

ForgetNoteTool::ForgetNoteTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString ForgetNoteTool::name() const
{
    return QString::fromUtf8("forget_note");
}

//----------------------------------------------

QString ForgetNoteTool::description() const
{
    return QString::fromUtf8(
        "Drop a project note that is wrong, stale, or replaced by a better one. Pass the "
        "note id from remember_note, or a phrase from the note text. Only this project "
        "is touched: ___project___/knowledge.json.");
}

//----------------------------------------------

QJsonObject ForgetNoteTool::parametersSchema() const
{
    QJsonObject id;
    id.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    id.insert(QString::fromUtf8("description"),
              QString::fromUtf8("The note id, or a phrase from the note text."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("id"), id);
    QJsonArray required;
    required.append(QString::fromUtf8("id"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString ForgetNoteTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString target = args.value(QString::fromUtf8("id")).toString();
    if (target.trimmed().isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("id is empty: pass the note id or a phrase from the note.");
    }
    WorkerManager *manager = qobject_cast<WorkerManager *>(_owner ? _owner->parent() : 0);
    if (manager && manager->isBlitzProject())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Project map and knowledge are unavailable in a blitz project.");
    }
    KnowledgeStore *knowledge = KnowledgeStore::instance();
    if (manager)
        knowledge = manager->knowledgeStore();
    const int removed = knowledge->forgetNote(target);
    if (ok)
        *ok = true;
    if (removed == 0)
        return QString::fromUtf8("No note matched. Notes in this project: %1.")
            .arg(knowledge->noteCount());
    return QString::fromUtf8("Removed notes: %1. Left: %2.")
        .arg(removed)
        .arg(knowledge->noteCount());
}

//----------------------------------------------

DelegateTaskTool::DelegateTaskTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString DelegateTaskTool::name() const
{
    return QString::fromUtf8("delegate_task");
}

//----------------------------------------------

QString DelegateTaskTool::description() const
{
    return QString::fromUtf8(
        "Optional. You decide whether a child is worth the tokens and time. "
        "Use it only for a complex part that is cheaper as its own chat: "
        "why=independent (large piece that does not need the other parts' text; "
        "because says what it owns and returns), why=context (this part does not "
        "fit one chat; pass because), why=other_modality (another model API; pass "
        "preset_id), why=specialization (required when a preset's specialization "
        "matches this part; if that worker is already created, reuse its "
        "worker_id; pass preset_id only to create a new child when none exists; "
        "do not do the part yourself), "
        "A lookup, a list, or one piece stays here "
        "when no preset specialization matches it. "
        "If a specialized worker or tool exists for the part, you must use it. "
        "Reuse an already created worker with worker_id, including a COMPLETED "
        "child. An existing tool is run_tool. A repeated command is create_tool/run_tool, not "
        "another executor. Pass preset_id to match modality AND purpose. Several calls "
        "run in parallel; you continue after ALL children of the batch answer.");
}

//----------------------------------------------

QJsonObject DelegateTaskTool::parametersSchema() const
{
    QJsonObject type;
    type.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    type.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Must be executor."));

    QJsonObject task;
    task.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    task.insert(QString::fromUtf8("description"),
                QString::fromUtf8(
                    "Self-contained task, or follow-up instructions for an existing child. "
                    "Do not tell it to implement "
                    "that operation itself, in any language."));

    QJsonObject workerId;
    workerId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    workerId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                        "Id of an existing direct child. If this worker is the specialist "
                        "for the part, you must reuse it."));

    QJsonObject subtask;
    subtask.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    subtask.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Optional label. Not required."));

    QJsonObject why;
    why.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    why.insert(QString::fromUtf8("description"),
               QString::fromUtf8(
                   "Required for a new child: other_modality, context, independent, "
                   "specialization. "
                   "why=specialization needs preset_id only when creating a new child. "
                   "Reuse worker_id when that worker already exists."));

    QJsonObject because;
    because.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    because.insert(QString::fromUtf8("description"),
                   QString::fromUtf8(
                       "For context or independent: what this part owns, what it must return, "
                       "and why it does not fit this chat or does not need the other parts."));

    QJsonObject title;
    title.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    title.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Short human-readable name of THIS child's job, 2-6 words in "
                                     "the user's language (e.g. 'Парсер конфигурации'). Shown as "
                                     "the worker's name in the UI, so make it specific, not the "
                                     "project name."));

    QJsonObject presetId;
    presetId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    presetId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                        "Worker preset_id from the system prefix. Required for "
                        "why=specialization: the preset whose specialization matches "
                        "the part, only when creating a new child. Also selects "
                        "modality and purpose. Omit when reusing worker_id."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("type"), type);
    properties.insert(QString::fromUtf8("title"), title);
    properties.insert(QString::fromUtf8("task"), task);
    properties.insert(QString::fromUtf8("worker_id"), workerId);
    properties.insert(QString::fromUtf8("subtask"), subtask);
    properties.insert(QString::fromUtf8("preset_id"), presetId);
    properties.insert(QString::fromUtf8("why"), why);
    properties.insert(QString::fromUtf8("because"), because);

    QJsonArray required;
    required.append(QString::fromUtf8("type"));
    required.append(QString::fromUtf8("title"));
    required.append(QString::fromUtf8("task"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString DelegateTaskTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_manager || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker manager is not available.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }

    const QString typeName = args.value(QString::fromUtf8("type")).toString().trimmed().toLower();
    if (typeName == QString::fromUtf8("tool"))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "Tools are not children. Use create_tool and run_tool.");
    }
    if (!typeName.isEmpty() && !isKnownWorkerTypeName(typeName))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Invalid worker type. Use executor.");
    }
    const WorkerType type = WorkerTypeExecutor;
    const QString task = args.value(QString::fromUtf8("task")).toString();
    const QString workerId = args.value(QString::fromUtf8("worker_id")).toString();
    const QString subtaskName = args.value(QString::fromUtf8("subtask")).toString();
    const QString presetId = args.value(QString::fromUtf8("preset_id")).toString().trimmed();
    // Worker name: an explicit title, otherwise the subtask name from the plan, otherwise the gist of the text.
    QString title = args.value(QString::fromUtf8("title")).toString().simplified();
    if (title.isEmpty())
        title = subtaskName.simplified();
    if (task.trimmed().isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Task text is empty.");
    }

    QString llmProfileId;
    if (!presetId.isEmpty())
    {
        const WorkerPreset preset = AppSettings::instance()->workerPresetById(presetId);
        if (preset.id.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "Unknown preset_id=%1.\n%2")
                .arg(presetId, AppSettings::instance()->workerPresetsSummary());
        }
        if (preset.type == WorkerTypeTool)
        {
            if (ok)
                *ok = false;
            QString spec = preset.specialization.trimmed().simplified();
            if (spec.isEmpty())
                spec = QString::fromUtf8("-");
            return QString::fromUtf8(
                "preset_id=%1 is a tool preset (specialization=\"%2\"), not an executor. "
                "Call create_tool with this preset_id, then run_tool. "
                "Do not spawn an executor for this part: it would not have this preset's functions.")
                .arg(presetId, spec);
        }
        if (normalizeWorkerType(preset.type) != type)
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "preset_id=%1 is type=%2, but delegate_task needs an executor.")
                .arg(presetId, workerTypeToString(preset.type));
        }
        llmProfileId = preset.profileId.trimmed();
        if (llmProfileId.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Preset %1 has an empty profileId.").arg(presetId);
        }
        if (AppSettings::instance()->profileById(llmProfileId).id.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "preset_id=%1 points to unknown profileId=%2.")
                .arg(presetId, llmProfileId);
        }
    }

    Worker *child = _owner->findChildForAssignment(type, workerId, task);
    if (!workerId.trimmed().isEmpty() && !child)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "No direct child with worker_id=%1.\n%2")
            .arg(workerId.trimmed(), _owner->childrenSummary());
    }
    if (child)
    {
        if (child->type() != type)
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "Child id=%1 is type %2, not %3. Use the matching child or omit worker_id.")
                .arg(child->id(),
                     workerTypeToString(child->type()),
                     workerTypeToString(type));
        }
        _owner->registerDelegated(child);
        _owner->noteWorkAction();
        _owner->markSubtaskDelegated(subtaskName);
        _owner->markSubtaskDelegated(title);
        const QString programBlock = blockProgramTask(task, workerFunctionsOfWorker(child));
        if (!programBlock.isEmpty())
        {
            if (ok)
                *ok = false;
            return programBlock;
        }
        if (!title.isEmpty() && child->title().isEmpty())
            child->setTitle(title);
        child->markUsed();
        const QString previousState = workerStateToString(child->state());
        // A finished child takes the task again, and the parent waits for a new report.
        child->beginFollowUp(task);
        if (ok)
            *ok = true;
        QString note;
        if (!llmProfileId.isEmpty() && child->llmProfileId() != llmProfileId)
        {
            note = QString::fromUtf8(
                " (preset_id ignored: child's model is already fixed)");
        }
        return QString::fromUtf8(
            "Reused existing child worker id=%1 type=%2 previous_state=%3%4. "
            "Completed workers MAY be restarted many times with new instructions. "
            "Further instructions were sent. It will answer after ALL children "
            "of this batch have finished.")
            .arg(child->id(),
                 workerTypeToString(child->type()),
                 previousState,
                 note);
    }

    QString why = args.value(QString::fromUtf8("why")).toString().trimmed().toLower();
    const QString because = args.value(QString::fromUtf8("because")).toString().trimmed();
    if (why != QString::fromUtf8("other_modality")
        && why != QString::fromUtf8("context")
        && why != QString::fromUtf8("independent")
        && why != QString::fromUtf8("specialization")
)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "A new child needs why=other_modality, context, independent, "
            "specialization. "
            "why=specialization is the preset whose specialization matches the part. "
            "Do the work yourself when none of these apply. "
            "If a specialized worker already exists, you must reuse it: pass its worker_id.");
    }
    if (why == QString::fromUtf8("specialization"))
    {
        if (presetId.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "why=specialization needs preset_id of the executor whose "
                "specialization matches this part.");
        }
        const WorkerPreset chosen = AppSettings::instance()->workerPresetById(presetId);
        if (chosen.specialization.trimmed().isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "preset_id=%1 has no specialization. "
                "Use why=context or why=independent, or do the part yourself.")
                .arg(presetId);
        }
        if (!_owner->presetId().trimmed().isEmpty()
            && chosen.id == _owner->presetId().trimmed())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "preset_id=%1 is your own preset. Do this part yourself.")
                .arg(presetId);
        }
    }
    if ((why == QString::fromUtf8("context") || why == QString::fromUtf8("independent"))
        && because.size() < 20)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "why=%1 needs because: what this part owns, what it must return, "
            "and why it does not fit this chat or does not need the other parts.")
            .arg(why);
    }
    if (why == QString::fromUtf8("other_modality"))
    {
        if (presetId.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "other_modality needs preset_id of the other model "
                "(image, audio, speech, video, embeddings, decisions, ...).");
        }
        const LlmProfile childProfile = AppSettings::instance()->profileById(llmProfileId);
        const WorkerTaskKind childKind = childProfile.id.isEmpty()
                                         ? WorkerTaskKindLlm
                                         : childProfile.modality;
        if (childKind == _manager->modalityOf(_owner))
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "That preset has the same modality as you. "
                "Use why=context or why=independent, or pick a preset of another modality.");
        }
    }
    // A new executor does not inherit a tool preset's functions. If a tool
    // preset already matches this part, spawning a plain child drops them.
    {
        const QString hay = task + QString::fromUtf8("\n") + title;
        QStringList toolHits;
        foreach (const WorkerPreset &preset, AppSettings::instance()->workerPresets())
        {
            if (normalizeWorkerType(preset.type) != WorkerTypeTool)
                continue;
            if (!Worker::specializationHits(preset.specialization, hay))
                continue;
            QString spec = preset.specialization.trimmed().simplified();
            if (spec.size() > 80)
                spec = spec.left(77) + QString::fromUtf8("...");
            QString live;
            foreach (Worker *tool, _manager->tools())
            {
                if (!tool || tool->presetId() != preset.id)
                    continue;
                live = QString::fromUtf8(" existing tool_id=%1 name=\"%2\"")
                           .arg(tool->id(), tool->toolName());
                break;
            }
            toolHits << QString::fromUtf8("preset_id=%1 specialization=\"%2\"%3")
                           .arg(preset.id, spec, live);
        }
        if (!toolHits.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8(
                "This part matches a tool preset: %1. "
                "Do not create an executor for it. An executor does not get that "
                "preset's functions. If the tool already exists, call run_tool. "
                "Otherwise call create_tool with that preset_id, then run_tool.")
                .arg(toolHits.join(QString::fromUtf8("; ")));
        }
    }

    if (!presetId.isEmpty())
    {
        const WorkerPreset taskPreset =
            AppSettings::instance()->workerPresetById(presetId);
        const QString programBlock = blockProgramTask(
            task, workerFunctionsOfPreset(taskPreset));
        if (!programBlock.isEmpty())
        {
            if (ok)
                *ok = false;
            return programBlock;
        }
    }

    Worker *spawned = _manager->spawn(_owner, type, task, &error, llmProfileId, presetId);
    if (!spawned)
    {
        if (ok)
            *ok = false;
        return error;
    }
    spawned->setTitle(title);

    _owner->registerDelegated(spawned);
    _owner->noteWorkAction();
    _owner->markSubtaskDelegated(subtaskName);
    _owner->markSubtaskDelegated(title);
    _manager->requestStart(spawned);
    if (ok)
        *ok = true;
    const bool queued = spawned->state() == WorkerStateQueued;
    const int usedBatches = _owner->subtreeToolBatches();
    const int usedMin = int(_owner->subtreeElapsedMs() / 60000);
    QString profileNote;
    if (!llmProfileId.isEmpty())
    {
        const LlmProfile profile = AppSettings::instance()->profileById(llmProfileId);
        const QString pname = profile.name.trimmed().isEmpty() ? llmProfileId
                                                               : profile.name.trimmed();
        const QString model = profile.model.trimmed().isEmpty()
            ? QString::fromUtf8("?")
            : profile.model.trimmed();
        profileNote = QString::fromUtf8(
                          " Model: profile=\"%1\" model=%2 purpose=\"%3\" (preset_id=%4).")
                          .arg(pname, model,
                               profile.purpose.trimmed().isEmpty()
                                   ? QString::fromUtf8("-")
                                   : profile.purpose.trimmed().simplified(),
                               presetId);
    }
    return QString::fromUtf8(
        "%1 NEW child worker id=%2 type=%3 (depth %4 of max %5).%6 "
        "Subtree usage: tool-batches=%7, wall≈%8 min. %9 "
        "Reuse this id for later instructions on the same assignment. "
        "It will answer you after ALL children in this batch have finished. "
        "Do not assume success yet.")
        .arg(queued ? QString::fromUtf8("Queued") : QString::fromUtf8("Started"))
        .arg(spawned->id(), workerTypeToString(spawned->type()))
        .arg(spawned->depth())
        .arg(_manager->maxDepth())
        .arg(profileNote)
        .arg(usedBatches)
        .arg(usedMin)
        .arg(_manager->loadSummary());
}

//----------------------------------------------

CompleteTaskTool::CompleteTaskTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString CompleteTaskTool::name() const
{
    return QString::fromUtf8("complete_task");
}

//----------------------------------------------

QString CompleteTaskTool::description() const
{
    return QString::fromUtf8(
        "Report YOUR finished part to the parent. Only a child has this tool. "
        "The top executor answers the user and does not call it. "
        "Call it when your part is done, not to ask the parent to finish it. "
        "lessons format: lines CMD:/ERR:/FIX:/PATH:/TAGS:. Pass description: a label of a few words for the knowledge index, written by you.");
}

//----------------------------------------------

QJsonObject CompleteTaskTool::parametersSchema() const
{
    QJsonObject result;
    result.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    result.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Result text for the parent worker."));
    QJsonObject lessons;
    lessons.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    lessons.insert(QString::fromUtf8("description"),
                   QString::fromUtf8(
                       "Structured reusable knowledge, prefer lines:\n"
                       "CMD: <exact command>\nERR: <error text>\nFIX: <what fixed it>\n"
                       "PATH: <file paths>\nTAGS: build,lint,project-token\n"
                       "Plus any short quirks. No generic advice."));
    QJsonObject verified;
    verified.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    verified.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                        "true if the checks you ran passed; false if they failed. Required "
                        "for testers. Optional for executors."));
    QJsonObject command;
    command.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    command.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Exact verification command that was run."));
    QJsonObject output;
    output.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    output.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Raw/key stdout+stderr (errors with file:line)."));
    QJsonObject artifact;
    artifact.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    artifact.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Optional path to produced artifact (exe, log, report)."));
    QJsonObject digest;
    digest.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    digest.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Optional short hash/size/fingerprint of the artifact."));
    QJsonObject evidenceProps;
    evidenceProps.insert(QString::fromUtf8("command"), command);
    evidenceProps.insert(QString::fromUtf8("output"), output);
    evidenceProps.insert(QString::fromUtf8("artifact"), artifact);
    evidenceProps.insert(QString::fromUtf8("digest"), digest);
    QJsonArray evidenceRequired;
    evidenceRequired.append(QString::fromUtf8("command"));
    evidenceRequired.append(QString::fromUtf8("output"));
    QJsonObject evidence;
    evidence.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    evidence.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                        "Structured proof. Required with verified for testers. Optional "
                        "for an executor smoke check."));
    evidence.insert(QString::fromUtf8("properties"), evidenceProps);
    evidence.insert(QString::fromUtf8("required"), evidenceRequired);

    QJsonObject shortDescription;
    shortDescription.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    shortDescription.insert(QString::fromUtf8("description"),
                            QString::fromUtf8(
                                "Label of this lesson in a few words for the knowledge index, "
                                "for example \"сборка под windows64\". Every chat reads the "
                                "whole index, so the label must say when the lesson applies. "
                                "Never a truncated sentence: you write the label yourself."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("result"), result);
    properties.insert(QString::fromUtf8("lessons"), lessons);
    properties.insert(QString::fromUtf8("description"), shortDescription);
    properties.insert(QString::fromUtf8("verified"), verified);
    properties.insert(QString::fromUtf8("evidence"), evidence);

    QJsonArray required;
    required.append(QString::fromUtf8("result"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

static bool reportHandsWorkUpward(const QString &result)
{
    const QString text = result.toLower();
    const QStringList needles = QStringList()
        << QString::fromUtf8("рекомендую родител")
        << QString::fromUtf8("рекомендую пользовател")
        << QString::fromUtf8("recommend the parent")
        << QString::fromUtf8("recommend the user")
        << QString::fromUtf8("ask the parent")
        << QString::fromUtf8("ask the user to")
        << QString::fromUtf8("the parent should")
        << QString::fromUtf8("the user should")
        << QString::fromUtf8("родитель должен")
        << QString::fromUtf8("пользователь должен");
    foreach (const QString &needle, needles)
    {
        if (text.contains(needle))
            return true;
    }
    return false;
}

//----------------------------------------------

QString CompleteTaskTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }

    if (_owner->hasUnfinishedChildren())
    {
        if (ok)
            *ok = false;
        QString waiting = QString::fromUtf8(
            "Cannot complete yet. Still waiting for child workers:");
        foreach (Worker *child, _owner->unfinishedChildren())
        {
            waiting += QString::fromUtf8("\n- id=%1 type=%2 state=%3")
                           .arg(child->id(),
                                workerTypeToString(child->type()),
                                workerStateToString(child->state()));
        }
        waiting += QString::fromUtf8(
            "\nYou will receive their results automatically, then call complete_task.");
        return waiting;
    }

    QString result = args.value(QString::fromUtf8("result")).toString();
    const QString lessons = args.value(QString::fromUtf8("lessons")).toString().trimmed();
    const QString shortDescription = args.value(QString::fromUtf8("description")).toString().trimmed();
    const bool hasVerified = args.contains(QString::fromUtf8("verified"));
    const bool verified = args.value(QString::fromUtf8("verified")).toBool();

    QString evCommand;
    QString evOutput;
    QString evArtifact;
    QString evDigest;
    const QJsonValue evidenceVal = args.value(QString::fromUtf8("evidence"));
    if (evidenceVal.isObject())
    {
        const QJsonObject ev = evidenceVal.toObject();
        evCommand = ev.value(QString::fromUtf8("command")).toString().trimmed();
        evOutput = ev.value(QString::fromUtf8("output")).toString().trimmed();
        evArtifact = ev.value(QString::fromUtf8("artifact")).toString().trimmed();
        evDigest = ev.value(QString::fromUtf8("digest")).toString().trimmed();
    }
    else if (evidenceVal.isString())
    {
        // Compatibility: free text becomes output, and command is marked legacy.
        evOutput = evidenceVal.toString().trimmed();
        if (!evOutput.isEmpty())
            evCommand = QString::fromUtf8("(unstructured evidence)");
    }
    const bool evidenceOk = (evCommand.size() >= 3 && evOutput.size() >= 20);

    // Handing in your own part is not a request for the parent or the user to finish it.
    if (reportHandsWorkUpward(result))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "REFUSED: your part is not finished. Report the outcome of the part "
            "you were given. Do not tell the parent or the user to do the rest. "
            "The top executor answers the user; a child only reports its own "
            "finished part.");
    }

    bool success = true;
    if (hasVerified)
        success = verified;

    if (hasVerified || evidenceOk)
        _owner->setVerification(true, verified && evidenceOk, evCommand, evOutput,
                                evArtifact, evDigest);

    if (evidenceOk)
    {
        result += QString::fromUtf8(
                      "\n\n[verification] verified=%1\ncommand: %2\noutput:\n%3")
                      .arg(verified ? QString::fromUtf8("true")
                                    : QString::fromUtf8("false"),
                           evCommand, evOutput);
        if (!evArtifact.isEmpty())
            result += QString::fromUtf8("\nartifact: ") + evArtifact;
        if (!evDigest.isEmpty())
            result += QString::fromUtf8("\ndigest: ") + evDigest;
    }

    WorkerManager *manager = qobject_cast<WorkerManager *>(_owner->parent());
    if (!lessons.isEmpty() && !(manager && manager->isBlitzProject()))
    {
        KnowledgeStore *knowledge = manager ? manager->knowledgeStore()
                                           : KnowledgeStore::instance();
        if (knowledge)
            knowledge->remember(_owner->type(), _owner->task(), shortDescription, lessons, success);
    }
    if (manager)
    {
        manager->releaseFilePaths(_owner);
        manager->noteTaskCompleted();
    }
    _owner->complete(result, success);
    _owner->setTaskReport(result);
    if (_owner->session() && _owner->session()->agent())
    {
        // The report of a child worker is the visible result: the complete_task
        // call leaves no card, and the report is stored as an assistant message.
        _owner->session()->agent()->deliverTaskReport(result);
        _owner->session()->agent()->requestStopAfterTools();
    }
    if (ok)
        *ok = true;
    if (success)
        return QString::fromUtf8("Task completed and returned to the parent worker.");
    return QString::fromUtf8(
        "Task finished as FAILED (verified=false). Report returned to the parent.");
}

//----------------------------------------------

RequestPermissionTool::RequestPermissionTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString RequestPermissionTool::name() const
{
    return QString::fromUtf8("request_permission");
}

//----------------------------------------------

QString RequestPermissionTool::description() const
{
    return QString::fromUtf8(
        "Ask the user to approve an action before doing it. "
        "Required before any internet search when you will not run that search "
        "yourself. The dialog offers Always, same as a shell command: if the user "
        "grants it, later searches with that program are not asked again. "
        "Also use for delete, rename, overwrite, or other destructive file changes. "
        "The function returns approved or rejected.");
}

//----------------------------------------------

QJsonObject RequestPermissionTool::parametersSchema() const
{
    QJsonObject action;
    action.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    action.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("What you want to do, in clear language for the user."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("action"), action);

    QJsonArray required;
    required.append(QString::fromUtf8("action"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString RequestPermissionTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }

    const QString action = args.value(QString::fromUtf8("action")).toString();
    const QString decision = _owner->askPermission(action, true);
    if (ok)
        *ok = true;
    return decision;
}

//----------------------------------------------

ListChildWorkersTool::ListChildWorkersTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString ListChildWorkersTool::name() const
{
    return QString::fromUtf8("list_child_workers");
}

//----------------------------------------------

QString ListChildWorkersTool::description() const
{
    return QString::fromUtf8(
        "List direct children (id, type, state, task). Use worker_id in delegate_task to "
        "reuse — completed children can be restarted with new instructions repeatedly.");
}

//----------------------------------------------

QJsonObject ListChildWorkersTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

//----------------------------------------------

QString ListChildWorkersTool::invoke(QString, bool *ok)
{
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    if (ok)
        *ok = true;
    return _owner->childrenSummary();
}

//----------------------------------------------

GetChildResultTool::GetChildResultTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString GetChildResultTool::name() const
{
    return QString::fromUtf8("get_child_result");
}

//----------------------------------------------

QString GetChildResultTool::description() const
{
    return QString::fromUtf8(
        "Full report of one direct child. Auto-delivered reports are clipped; call only if needed.");
}

//----------------------------------------------

QJsonObject GetChildResultTool::parametersSchema() const
{
    QJsonObject workerId;
    workerId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    workerId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Id of the direct child (from the report or list_child_workers)."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("worker_id"), workerId);

    QJsonArray required;
    required.append(QString::fromUtf8("worker_id"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString GetChildResultTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    const QString childId = args.value(QString::fromUtf8("worker_id")).toString().trimmed();
    Worker *child = _owner->childById(childId);
    if (!child)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("No direct child with worker_id=%1.\n%2")
            .arg(childId, _owner->childrenSummary());
    }
    if (!child->hasAnswered())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Child %1 has not answered yet (state=%2).")
            .arg(childId, workerStateToString(child->state()));
    }
    if (ok)
        *ok = true;
    QString result = child->result().trimmed();
    if (result.isEmpty())
        result = QString::fromUtf8("(empty)");
    return QString::fromUtf8("Full report of %1 (%2):\n%3")
        .arg(childId, workerTypeToString(child->type()), result);
}

//----------------------------------------------

DismissChildWorkerTool::DismissChildWorkerTool(WorkerManager *manager, Worker *owner,
                                               QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString DismissChildWorkerTool::name() const
{
    return QString::fromUtf8("dismiss_child_worker");
}

//----------------------------------------------

QString DismissChildWorkerTool::description() const
{
    return QString::fromUtf8(
        "Remove a finished/temporary direct child and its descendants. Do not dismiss an active assignment.");
}

//----------------------------------------------

CreateToolTool::CreateToolTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString CreateToolTool::name() const
{
    return QString::fromUtf8("create_tool");
}

//----------------------------------------------

QString CreateToolTool::description() const
{
    return QString::fromUtf8(
        "Optional. You decide whether a tool is worth the tokens and time. "
        "Create one only for a narrow utilitarian job that will repeat enough to be "
        "cheaper than doing it inline (fetch, parse, build, lint, generate, convert, "
        "batch edits). Do not create a tool for a one-off step and do not spawn an "
        "executor for a repetition. Pass preset_id to bind the model: match "
        "modality AND purpose from the "
        "presets list (e.g. text-to-image vs object segmentation). Without preset_id the "
        "default Tool LLM profile is used (cannot generate images). "
        "The presets and the tools are in this chat's system prefix. "
        "Before you create the tool and before you "
        "give it a task, read functions= and write the purpose and the task only "
        "from those functions. The same model answers as a worker and does not "
        "answer as a tool when the task needs a function the tool does not have. "
        "Do not tell it to implement that operation itself, in any language. "
        "The task you pass to run_tool is formed by you and must be exhaustive: "
        "state step by step what to do and what result to return. "
        "Workers can delete a tool with delete_tool.");
}

//----------------------------------------------

QJsonObject CreateToolTool::parametersSchema() const
{
    QJsonObject name;
    name.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    name.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Short unique name, e.g. 'build', 'gen-cover', 'unit-tests'."));

    QJsonObject purpose;
    purpose.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    purpose.insert(QString::fromUtf8("description"),
                   QString::fromUtf8(
                       "What the tool does on every run and what it must report. "
                       "The worker forms the tool task: it must state step by step "
                       "what to do and what result to return."));

    QJsonObject presetId;
    presetId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    presetId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                        "Worker preset_id from the available presets list. REQUIRED for "
                        "non-LLM work. Binds the tool to that profile's modality and "
                        "purpose — pick the purpose that fits the job. Prefer a Tool-type "
                        "preset; executor/manager presets are accepted for their profile."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("name"), name);
    properties.insert(QString::fromUtf8("purpose"), purpose);
    properties.insert(QString::fromUtf8("preset_id"), presetId);

    QJsonArray required;
    required.append(QString::fromUtf8("name"));
    required.append(QString::fromUtf8("purpose"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString CreateToolTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_manager || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker manager is missing.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }
    const QString name = args.value(QString::fromUtf8("name")).toString();
    const QString purpose = args.value(QString::fromUtf8("purpose")).toString();
    const QString presetId = args.value(QString::fromUtf8("preset_id")).toString().trimmed();

    QString llmProfileId;
    QString modalityNote;
    if (!presetId.isEmpty())
    {
        const WorkerPreset preset = AppSettings::instance()->workerPresetById(presetId);
        if (preset.id.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Unknown preset_id=%1.\n%2")
                .arg(presetId, AppSettings::instance()->workerPresetsSummary());
        }
        llmProfileId = preset.profileId.trimmed();
        if (llmProfileId.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Preset %1 has an empty profileId.").arg(presetId);
        }
        const LlmProfile profile = AppSettings::instance()->profileById(llmProfileId);
        if (profile.id.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Preset %1 points to unknown profileId=%2.")
                .arg(presetId, llmProfileId);
        }
        const QString programBlock = blockProgramTask(purpose, workerFunctionsOfPreset(preset));
        if (!programBlock.isEmpty())
        {
            if (ok)
                *ok = false;
            return programBlock;
        }
        modalityNote = QString::fromUtf8(
                           " modality=%1 profile=\"%2\" model=%3 purpose=\"%4\" (preset_id=%5)")
                           .arg(workerTaskKindToString(profile.modality),
                                profile.name.trimmed().isEmpty() ? profile.id
                                                                 : profile.name.trimmed(),
                                profile.model.trimmed().isEmpty() ? QString::fromUtf8("?")
                                                                  : profile.model.trimmed(),
                                profile.purpose.trimmed().isEmpty()
                                    ? QString::fromUtf8("-")
                                    : profile.purpose.trimmed().simplified(),
                                presetId);
    }
    else
    {
        modalityNote = QString::fromUtf8(
            " (no preset_id → default Tool LLM profile; cannot do image/speech/video)");
    }

    _owner->noteWorkAction();
    Worker *tool = _manager->createTool(_owner, name, purpose, &error, llmProfileId, presetId);
    if (!tool)
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8(
        "Tool created: tool_id=%1 name=\"%2\"%3. Idle until run_tool. "
        "Every worker can use it.\n%4")
        .arg(tool->id(), tool->toolName(), modalityNote, _manager->toolsSummary());
}

//----------------------------------------------

DeleteToolTool::DeleteToolTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString DeleteToolTool::name() const
{
    return QString::fromUtf8("delete_tool");
}

//----------------------------------------------

QString DeleteToolTool::description() const
{
    return QString::fromUtf8(
        "Delete a shared tool that is no longer needed, by its tool_id or by its "
        "exact name. Deletion removes the tool from the schema and frees its "
        "resources. You cannot delete a tool while it is running a request; finish "
        "the current run first. Only tools may be deleted this way, not workers.");
}

//----------------------------------------------

QJsonObject DeleteToolTool::parametersSchema() const
{
    QJsonObject toolId;
    toolId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    toolId.insert(QString::fromUtf8("description"),
                  QString::fromUtf8(
                      "tool_id or the exact tool name from the tools list. "
                      "Deletes that shared tool."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("tool_id"), toolId);

    QJsonArray required;
    required.append(QString::fromUtf8("tool_id"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString DeleteToolTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_manager || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker manager is missing.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }
    const QString key = args.value(QString::fromUtf8("tool_id")).toString().trimmed();
    if (key.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("tool_id is empty.");
    }
    Worker *tool = _manager->toolByIdOrName(key);
    if (!tool)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("No tool found with id or name \"%1\".\n%2")
            .arg(key, _manager->toolsSummary());
    }
    if (_manager->toolBusy(tool))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Tool \"%1\" is busy; finish its current run first.").arg(key);
    }
    const QString removedName = tool->toolName();
    if (!_manager->destroyTool(tool->id()))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to delete tool \"%1\".").arg(key);
    }
    _owner->noteWorkAction();
    if (ok)
        *ok = true;
    return QString::fromUtf8("Tool \"%1\" deleted.\n%2")
        .arg(removedName, _manager->toolsSummary());
}

//----------------------------------------------

RunToolTool::RunToolTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString RunToolTool::name() const
{
    return QString::fromUtf8("run_tool");
}

//----------------------------------------------

QString RunToolTool::description() const
{
    return QString::fromUtf8(
        "Run a shared tool and wait for its report. One caller at a time (others queue). "
        "If this tool is the specialist for the part, you must use this call. "
        "Before you write the task, read this tool's functions= in the system prefix. "
        "The task is formed by you and must be exhaustive: state step by step "
        "what to do and what result to return. "
        "Do not tell it to implement "
        "that operation itself, in any language. "
        "The same model answers as a worker "
        "and does not answer as a tool when the task needs a function the tool "
        "does not have. "
        "A tool marked stopped is resumed by this call; do not redo its work here. "
        "An llm tool gets a plain-language task. "
        "An image, audio, video, speech or embedding tool is not a chat model. "
        "request is one JSON object. The keys are that tool's params in the system prefix "
        "(the same list is on the preset line). Set required keys. Set any other key "
        "only when the task asks for that setting. prompt or text is the content, "
        "not an instruction to save a file. output_path is the new file. "
        "reference_image, reference_audio and reference_video are existing "
        "project files of that kind. Pass one only when params list that "
        "category. reference_path means reference_image.");
}

//----------------------------------------------

QJsonObject RunToolTool::parametersSchema() const
{
    QJsonObject toolId;
    toolId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    toolId.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("tool_id (or exact name) from the system prefix."));

    QJsonObject request;
    request.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    request.insert(QString::fromUtf8("description"),
                   QString::fromUtf8(
                       "For an llm tool: the task, formed by you and exhaustive: state "
                       "step by step what to do and what result to return. "
                       "For an image/audio/video/speech/"
                       "embedding tool: one JSON object whose keys are that tool's "
                       "params in the system prefix. Not a chat instruction."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("tool_id"), toolId);
    properties.insert(QString::fromUtf8("request"), request);

    QJsonArray required;
    required.append(QString::fromUtf8("tool_id"));
    required.append(QString::fromUtf8("request"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString RunToolTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_manager || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker manager is missing.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }
    _owner->noteWorkAction();
    const QString toolId = args.value(QString::fromUtf8("tool_id")).toString();
    const QString request = args.value(QString::fromUtf8("request")).toString();
    Worker *tool = _manager->toolByIdOrName(toolId);
    if (tool)
    {
        const QString programBlock = blockProgramTask(request, workerFunctionsOfWorker(tool));
        if (!programBlock.isEmpty())
        {
            if (ok)
                *ok = false;
            return programBlock;
        }
    }
    const QString toolName = tool ? tool->toolName() : toolId.trimmed();
    const QString result = _manager->runTool(_owner, toolId, request, &error);
    if (!error.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    _owner->noteToolRan();
    return QString::fromUtf8("Tool \"%1\" answered:\n%2").arg(toolName, result);
}

//----------------------------------------------

QJsonObject DismissChildWorkerTool::parametersSchema() const
{
    QJsonObject workerId;
    workerId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    workerId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Id of the direct child to remove."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("worker_id"), workerId);

    QJsonArray required;
    required.append(QString::fromUtf8("worker_id"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString DismissChildWorkerTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_manager || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker manager is not available.");
    }

    const QString workerId = args.value(QString::fromUtf8("worker_id")).toString();
    if (!_manager->dismissChild(_owner, workerId, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8(
        "Removed child worker id=%1 and its descendants from the graph.")
        .arg(workerId.trimmed());
}

//----------------------------------------------

FinishTaskTool::FinishTaskTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

//----------------------------------------------

QString FinishTaskTool::name() const
{
    return QString::fromUtf8("finish_task");
}

//----------------------------------------------

QString FinishTaskTool::description() const
{
    return QString::fromUtf8(
        "Top executor only: finishes the task. The call MUST carry the full report for "
        "the user in the report argument; write the report text of the same reply as "
        "that report. The report and this call belong to ONE reply, and all text of "
        "that reply counts as the report. A call without a report is rejected and the "
        "task stays unfinished.");
}

//----------------------------------------------

QJsonObject FinishTaskTool::parametersSchema() const
{
    QJsonObject props;
    QJsonObject report;
    report.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    report.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("The full report for the user: what was asked, "
                                    "what was done, the outcome. Required."));
    props.insert(QString::fromUtf8("report"), report);

    QJsonObject result;
    result.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    result.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Optional short outcome line kept with the task."));
    props.insert(QString::fromUtf8("result"), result);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), props);
    QJsonArray required;
    required.append(QString::fromUtf8("report"));
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString FinishTaskTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Worker is missing.");
    }
    if (_owner->hasUnfinishedChildren())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "Cannot finish yet: child workers are still running. Their results arrive "
            "automatically, then call finish_task again with the report.");
    }
    const QString report = args.value(QString::fromUtf8("report")).toString().trimmed();
    if (report.isEmpty())
    {
        // The task is finished only by a report, never by a silent call: an empty
        // report used to end the task with nothing for the user to read.
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "Rejected: finish_task needs the report. Repeat finish_task in the same "
            "reply as the report text and pass the full report for the user in the "
            "report argument: what was asked, what was done, the outcome. The text of "
            "this reply and the report argument count as the report.");
    }
    _owner->setTaskReport(report);
    _owner->markTaskFinished();
    if (_owner->session() && _owner->session()->agent())
    {
        // The report is delivered once, by this call: the text of the same reply
        // must not stay in the chat as a second, separate report.
        _owner->session()->agent()->deliverTaskReport(report);
        _owner->session()->agent()->requestStopAfterTools();
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8(
        "Task finished. The report delivered to the user is the text of this reply.");
}

//----------------------------------------------

RunCommandAgentTool::RunCommandAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                         QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
    , _runningShell(0)
    , _runningLoop(0)
    , _interrupted(false)
    , _blitzCallApproved(false)
{
}

//----------------------------------------------

void RunCommandAgentTool::interrupt()
{
    _interrupted = true;
    if (_runningShell)
        _runningShell->stopShell();
    if (_runningLoop)
        _runningLoop->quit();
}

//----------------------------------------------

static QJsonValue waitForFirstArg(const QJsonObject &args, const QStringList &keys)
{
    foreach (const QString &key, keys)
    {
        if (args.contains(key))
            return args.value(key);
    }
    return QJsonValue(QJsonValue::Undefined);
}

static bool waitForReadInt(const QJsonObject &args, const QStringList &keys,
                           int defaultValue, int minimum, int maximum,
                           const QString &label, int *out, QString *error)
{
    const QJsonValue value = waitForFirstArg(args, keys);
    if (value.isUndefined() || value.isNull())
    {
        *out = defaultValue;
        return true;
    }
    if (!value.isDouble())
    {
        if (error)
            *error = QString::fromUtf8("%1 must be an integer.").arg(label);
        return false;
    }
    const double number = value.toDouble();
    const qint64 rounded = qRound64(number);
    if (double(rounded) != number)
    {
        if (error)
            *error = QString::fromUtf8("%1 must be an integer.").arg(label);
        return false;
    }
    if (rounded < minimum || rounded > maximum)
    {
        if (error)
            *error = QString::fromUtf8("%1 must be %2..%3 (got %4).")
                         .arg(label).arg(minimum).arg(maximum).arg(rounded);
        return false;
    }
    *out = int(rounded);
    return true;
}

static bool waitForPathOutsideProject(const QString &rawPath, const QString &projectDir)
{
    const QString path = rawPath.trimmed();
    if (path.isEmpty())
        return false;
    if (projectDir.trimmed().isEmpty())
    {
        return QDir::isAbsolutePath(path)
               || path.startsWith(QString::fromUtf8(".."))
               || path.contains(QString::fromUtf8(":/"))
               || path.contains(QString::fromUtf8(":\\"));
    }
    const QDir root(projectDir);
    const QString rootAbs = QDir::cleanPath(root.absolutePath());
    const QString targetAbs = QDir::cleanPath(root.absoluteFilePath(path));
    const QString prefix = rootAbs.endsWith(QChar('/')) ? rootAbs : rootAbs + QChar('/');
    return !(targetAbs == rootAbs
             || targetAbs.startsWith(prefix, Qt::CaseInsensitive));
}

static bool waitForToolNeedsConfirmation(const QString &name, const QJsonObject &arguments,
                                         const QString &projectDir)
{
    // Tools that show a permission or question dialog and block until the user
    // answers. A poll must never open such a dialog behind the model's back.
    static const char *names[] = {
        "run_command", "request_permission", "ask_user",
        "read_settings", "edit_settings", "web_search", "read_page",
        "browser_open", 0
    };
    for (int i = 0; names[i]; ++i)
    {
        if (name == QLatin1String(names[i]))
            return true;
    }
    if (name == QString::fromUtf8("read_pdf"))
    {
        const QString url = arguments.value(QString::fromUtf8("url")).toString().trimmed();
        return url.startsWith(QString::fromUtf8("http://"), Qt::CaseInsensitive)
               || url.startsWith(QString::fromUtf8("https://"), Qt::CaseInsensitive);
    }
    const bool fileTool = name == QString::fromUtf8("create_file")
                          || name == QString::fromUtf8("write_file")
                          || name == QString::fromUtf8("replace_in_file")
                          || name == QString::fromUtf8("delete_file")
                          || name == QString::fromUtf8("rename_file");
    if (!fileTool || !AppSettings::instance()->outsideFilesControlEnabled())
        return false;
    if (waitForPathOutsideProject(
                arguments.value(QString::fromUtf8("path")).toString(), projectDir))
        return true;
    if (waitForPathOutsideProject(
                arguments.value(QString::fromUtf8("new_path")).toString(), projectDir))
        return true;
    return false;
}

static QString waitForClipReply(const QString &text, int limit, bool withMarker)
{
    if (limit < 1 || text.size() <= limit)
        return text;
    if (!withMarker)
        return text.left(limit);
    if (limit <= 1)
        return QString::fromUtf8("…");
    return text.left(limit - 1) + QString::fromUtf8("…");
}

WaitForAgentTool::WaitForAgentTool(Agent *agent, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _agent(agent)
    , _owner(owner)
    , _loop(0)
    , _interrupted(false)
    , _active(false)
{
}

//----------------------------------------------

void WaitForAgentTool::interrupt()
{
    _interrupted = true;
    if (_loop)
        _loop->quit();
}

//----------------------------------------------

QString WaitForAgentTool::name() const
{
    return QString::fromUtf8("wait_for");
}

//----------------------------------------------

QString WaitForAgentTool::description() const
{
    return QString::fromUtf8(
        "Calls a tool again and again every interval_ms until pattern matches its reply, "
        "the timeout expires or the user stops it. tool is the tool name, arguments is "
        "its JSON object, pattern is a QRegularExpression tested against each reply "
        "(no multiline mode). On a match it returns the tool reply as is (cut at %7 "
        "characters) and succeeds. On timeout or interruption it returns an error with "
        "how long it waited, the poll count and the last reply cut to %7 characters. "
        "wait_for cannot call itself: recursion is an error. An unknown tool, a bad "
        "regular expression, interval_ms outside %1..%2 (default %3) or timeout_sec "
        "outside %4..%5 (default %6) fails at once without polling. A tool that needs "
        "user confirmation is not run in a poll: the error names it.")
        .arg(TOOL_LIMIT("wait_for", "intervalMin"))
        .arg(TOOL_LIMIT("wait_for", "intervalMax"))
        .arg(TOOL_LIMIT("wait_for", "intervalDefault"))
        .arg(TOOL_LIMIT("wait_for", "timeoutMin"))
        .arg(TOOL_LIMIT("wait_for", "timeoutMax"))
        .arg(TOOL_LIMIT("wait_for", "timeoutDefault"))
        .arg(TOOL_LIMIT("wait_for", "replyChars"));
}

//----------------------------------------------

QJsonObject WaitForAgentTool::parametersSchema() const
{
    QJsonObject tool;
    tool.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    tool.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Name of the installed tool to call on every poll. "
                                  "wait_for cannot call itself."));

    QJsonObject arguments;
    arguments.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    arguments.insert(QString::fromUtf8("description"),
                     QString::fromUtf8("JSON object of arguments passed to that tool. Default {}."));

    QJsonObject pattern;
    pattern.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    pattern.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Regular expression checked against the reply text of "
                                     "each poll. No multiline mode is needed."));

    QJsonObject interval;
    interval.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    interval.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Polling interval in milliseconds, %1..%2. Default %3.")
                        .arg(TOOL_LIMIT("wait_for", "intervalMin"))
                        .arg(TOOL_LIMIT("wait_for", "intervalMax"))
                        .arg(TOOL_LIMIT("wait_for", "intervalDefault")));

    QJsonObject timeout;
    timeout.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    timeout.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Wait timeout in seconds, %1..%2. Default %3.")
                       .arg(TOOL_LIMIT("wait_for", "timeoutMin"))
                       .arg(TOOL_LIMIT("wait_for", "timeoutMax"))
                       .arg(TOOL_LIMIT("wait_for", "timeoutDefault")));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("tool"), tool);
    properties.insert(QString::fromUtf8("arguments"), arguments);
    properties.insert(QString::fromUtf8("pattern"), pattern);
    properties.insert(QString::fromUtf8("interval_ms"), interval);
    properties.insert(QString::fromUtf8("timeout_sec"), timeout);

    QJsonArray required;
    required.append(QString::fromUtf8("tool"));
    required.append(QString::fromUtf8("pattern"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString WaitForAgentTool::invoke(QString argumentsJson, bool *ok)
{
    if (ok)
        *ok = false;
    if (_active)
        return QString::fromUtf8(
            "wait_for cannot call itself: recursion is not allowed.");
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
        return error;

    const QJsonValue toolValue = waitForFirstArg(
                args, QStringList() << QString::fromUtf8("tool")
                                    << QString::fromUtf8("tool_name")
                                    << QString::fromUtf8("name"));
    if (!toolValue.isString() || toolValue.toString().trimmed().isEmpty())
        return QString::fromUtf8("tool is required.");
    const QString toolName = toolValue.toString().trimmed();

    const QJsonValue patternValue = waitForFirstArg(
                args, QStringList() << QString::fromUtf8("pattern")
                                    << QString::fromUtf8("condition")
                                    << QString::fromUtf8("regex")
                                    << QString::fromUtf8("exit_regex"));
    if (!patternValue.isString() || patternValue.toString().isEmpty())
        return QString::fromUtf8("pattern is required.");
    const QString pattern = patternValue.toString();
    const QRegularExpression regex(pattern);
    if (!regex.isValid())
        return QString::fromUtf8("Invalid regex: %1").arg(regex.errorString());

    QJsonObject innerArgs;
    const QJsonValue argsValue = waitForFirstArg(
                args, QStringList() << QString::fromUtf8("arguments")
                                    << QString::fromUtf8("args"));
    if (!argsValue.isUndefined() && !argsValue.isNull())
    {
        if (argsValue.isObject())
        {
            innerArgs = argsValue.toObject();
        }
        else if (argsValue.isString())
        {
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(
                        argsValue.toString().toUtf8(), &parseError);
            if (parseError.error != QJsonParseError::NoError || !doc.isObject())
                return QString::fromUtf8("arguments must be a JSON object.");
            innerArgs = doc.object();
        }
        else
        {
            return QString::fromUtf8("arguments must be a JSON object.");
        }
    }

    int intervalMs = 0;
    if (!waitForReadInt(args,
                        QStringList() << QString::fromUtf8("interval_ms")
                                      << QString::fromUtf8("interval")
                                      << QString::fromUtf8("poll_ms"),
                        TOOL_LIMIT("wait_for", "intervalDefault"),
                        TOOL_LIMIT("wait_for", "intervalMin"),
                        TOOL_LIMIT("wait_for", "intervalMax"),
                        QString::fromUtf8("interval_ms"), &intervalMs, &error))
        return error;

    int timeoutSec = 0;
    if (!waitForReadInt(args,
                        QStringList() << QString::fromUtf8("timeout_sec")
                                      << QString::fromUtf8("timeout")
                                      << QString::fromUtf8("timeout_seconds"),
                        TOOL_LIMIT("wait_for", "timeoutDefault"),
                        TOOL_LIMIT("wait_for", "timeoutMin"),
                        TOOL_LIMIT("wait_for", "timeoutMax"),
                        QString::fromUtf8("timeout_sec"), &timeoutSec, &error))
        return error;

    if (toolName.compare(QString::fromUtf8("wait_for"), Qt::CaseInsensitive) == 0)
        return QString::fromUtf8(
            "wait_for cannot call itself: recursion is not allowed.");
    if (waitForToolNeedsConfirmation(toolName, innerArgs,
                                     _agent ? _agent->projectDirectory() : QString()))
        return QString::fromUtf8(
            "Tool %1 requires user confirmation and cannot be called inside wait_for.")
                .arg(toolName);
    if (!_agent)
        return QString::fromUtf8("Agent is missing.");
    AgentTool *target = _agent->installedTool(toolName);
    if (!target)
        return QString::fromUtf8("Unknown tool: %1").arg(toolName);

    const QString innerArguments = QString::fromUtf8(
                QJsonDocument(innerArgs).toJson(QJsonDocument::Compact));
    if (_owner)
        _owner->noteWorkAction();

    _interrupted = false;
    _active = true;
    QEventLoop loop;
    QTimer waitTimer;
    waitTimer.setSingleShot(true);
    QObject::connect(&waitTimer, SIGNAL(timeout()), &loop, SLOT(quit()));
    _loop = &loop;

    const qint64 timeoutMs = qint64(timeoutSec) * 1000;
    const int replyLimit = TOOL_LIMIT("wait_for", "replyChars");
    QElapsedTimer clock;
    clock.start();
    int polls = 0;
    QString lastReply;
    bool matched = false;

    while (!_interrupted)
    {
        bool innerOk = false;
        lastReply = runAgentToolDetached(target, innerArguments, &innerOk);
        ++polls;
        if (regex.match(lastReply).hasMatch())
        {
            matched = true;
            break;
        }
        const qint64 elapsed = clock.elapsed();
        if (elapsed >= timeoutMs)
            break;
        qint64 waitMs = intervalMs;
        const qint64 remaining = timeoutMs - elapsed;
        if (waitMs > remaining)
            waitMs = remaining;
        if (waitMs <= 0)
            break;
        waitTimer.start(int(waitMs));
        loop.exec();
        if (_interrupted)
            break;
    }
    _loop = 0;
    _active = false;
    const qint64 waitedMs = clock.elapsed();
    if (_interrupted)
    {
        QString last = waitForClipReply(lastReply, replyLimit, true);
        if (last.isEmpty())
            last = QString::fromUtf8("(empty)");
        return QString::fromUtf8(
                    "Wait interrupted after %1 s (%2 ms); %3 poll(s). Last reply: %4")
                .arg(double(waitedMs) / 1000.0, 0, 'f', 2)
                .arg(waitedMs)
                .arg(polls)
                .arg(last);
    }
    if (matched)
    {
        if (ok)
            *ok = true;
        return waitForClipReply(lastReply, replyLimit, false);
    }
    QString last = waitForClipReply(lastReply, replyLimit, true);
    if (last.isEmpty())
        last = QString::fromUtf8("(empty)");
    return QString::fromUtf8(
                "Wait timed out after %1 s (%2 ms); %3 poll(s). Last reply: %4")
            .arg(double(waitedMs) / 1000.0, 0, 'f', 2)
            .arg(waitedMs)
            .arg(polls)
            .arg(last);
}

TerminalAgentTool::TerminalAgentTool(Mode mode, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _mode(mode)
    , _owner(owner)
{
}

//----------------------------------------------

QString TerminalAgentTool::name() const
{
    return QString::fromUtf8(_mode == Write ? "terminal_write" : "terminal_read");
}

//----------------------------------------------

QString TerminalAgentTool::description() const
{
    if (_mode == Write)
    {
        return QString::fromUtf8(
            "Types text into the real terminal window: the shell that runs on a pseudo "
            "terminal (the Terminal menu item). This is the interactive path, use it for "
            "programs that ask questions — ssh, an editor, a password prompt. press_enter "
            "sends Return and starts the line; pass false for a bare key or a value that "
            "must be typed without echo.");
    }
    return QString::fromUtf8(
        "Reads the last rows of the real terminal window: what the shell printed after "
        "terminal_write. Use it to see a prompt, a question, a password request or the "
        "output of the previous command. The terminal window must be open.");
}

//----------------------------------------------

QJsonObject TerminalAgentTool::parametersSchema() const
{
    QJsonObject textProperty;
    textProperty.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    textProperty.insert(QString::fromUtf8("description"),
                        QString::fromUtf8("What to type into the terminal."));

    QJsonObject enterProperty;
    enterProperty.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    enterProperty.insert(QString::fromUtf8("description"),
                         QString::fromUtf8("Send Return after the text. Default true."));

    QJsonObject rowsProperty;
    rowsProperty.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    rowsProperty.insert(QString::fromUtf8("description"),
                        QString::fromUtf8("How many last rows to return, %1..%2. Default %3.")
                            .arg(TOOL_LIMIT("terminal_read", "rowsMin"))
                            .arg(TOOL_LIMIT("terminal_read", "rowsMax"))
                            .arg(TOOL_LIMIT("terminal_read", "rowsDefault")));

    QJsonObject properties;
    QJsonArray required;
    if (_mode == Write)
    {
        properties.insert(QString::fromUtf8("text"), textProperty);
        properties.insert(QString::fromUtf8("press_enter"), enterProperty);
        required.append(QString::fromUtf8("text"));
    }
    else
    {
        properties.insert(QString::fromUtf8("rows"), rowsProperty);
    }

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString TerminalAgentTool::invoke(QString argumentsJson, bool *ok)
{
    if (ok)
        *ok = false;
    const QJsonObject args = QJsonDocument::fromJson(argumentsJson.toUtf8()).object();
    ShellWindow *shell = ShellWindow::instance();
    if (!shell)
    {
        // The interactive path must not depend on the user having opened the
        // window by hand, and it must not steal focus: the window is created
        // hidden and waits in the terminal list until the user opens it.
        WorkerManager *manager = _owner ? qobject_cast<WorkerManager *>(_owner->parent()) : 0;
        ProjectContext *context = manager && manager->context() ? manager->context()
                                                                : ProjectContext::active();
        shell = new ShellWindow(context ? context->root() : QString(), 0);
    }

    if (_mode == Write)
    {
        const QString text = args.value(QString::fromUtf8("text")).toString();
        if (text.isEmpty() && args.value(QString::fromUtf8("press_enter")).isUndefined())
            return QString::fromUtf8("Nothing to type: pass the text parameter.");
        const QJsonValue enterValue = args.value(QString::fromUtf8("press_enter"));
        const bool enter = enterValue.isBool() ? enterValue.toBool() : true;
        if (!shell->sendText(text, enter))
            return QString::fromUtf8("The shell in the terminal window is not running.");
        if (ok)
            *ok = true;
        return QString::fromUtf8("Sent %1 character(s) to the terminal%2.")
            .arg(text.size())
            .arg(enter ? QString::fromUtf8(" and pressed Return") : QString());
    }

    int rows = args.value(QString::fromUtf8("rows"))
                   .toInt(TOOL_LIMIT("terminal_read", "rowsDefault"));
    if (rows < TOOL_LIMIT("terminal_read", "rowsMin")
        || rows > TOOL_LIMIT("terminal_read", "rowsMax"))
        rows = TOOL_LIMIT("terminal_read", "rowsDefault");
    const QString tail = shell->screenTail(rows);
    if (tail.trimmed().isEmpty())
        return QString::fromUtf8("The terminal screen is empty.");
    if (ok)
        *ok = true;
    return tail;
}

//----------------------------------------------

QString RunCommandAgentTool::name() const
{
    return QString::fromUtf8("run_command");
}

//----------------------------------------------

QString RunCommandAgentTool::description() const
{
    return QString::fromUtf8(
        "Run shell command(s) (cmd) in a real terminal window: the command is started "
        "directly as the terminal's process (cmd /c on Windows, sh -c on Linux), its output "
        "is shown live and the window closes when the command ends. Prefer commands=[...] "
        "for several independent commands in one call "
        "(or multiple run_command tool_calls in the same turn). Single command= still works. "
        "User approves the program (or every time if it touches paths outside the project). "
        "Any internet search asks the user every time, with no 'always' option. "
        "working_directory is relative to the project; timeout_sec default %1, max %2. "
        "filter keeps only matching output lines before file:line extraction and before any "
        "truncation: {\"words\":[\"error\",\"warning\"]} keeps a line containing any fixed "
        "word (case-insensitive), {\"regex\":\"^src/.*\\\\.cpp:[0-9]+\"} keeps a line matching "
        "the regular expression. Without filter the reply is unchanged. Filter output "
        "with the filter parameter, never by piping through Select-String or Get-Content "
        "in the command line: one run is enough. If the middle of the reply is omitted "
        "as chars omitted, the reply names the omitted line range and the read_file offset "
        "to continue. If the program waits "
        "for a line (Y/N, pause, set /p), the last lines are shown to the user and their "
        "answer is written to stdin. Do not pipe through more. For GUI/servers set "
        "background=true. Scratch output in ___project___/tmp, not project-root tmp/.")
        .arg(TOOL_LIMIT("run_command", "timeoutDefault"))
        .arg(TOOL_LIMIT("run_command", "timeoutMax"));
}

//----------------------------------------------

QJsonObject RunCommandAgentTool::parametersSchema() const
{
    QJsonObject command;
    command.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    command.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("One command line to run."));

    QJsonObject commandItem;
    commandItem.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    QJsonObject commands;
    commands.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    commands.insert(QString::fromUtf8("items"), commandItem);
    commands.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Several independent command lines (max %1). "
                                      "Prefer this over many separate run_command calls.")
                        .arg(TOOL_LIMIT("run_command", "commandsMax")));

    QJsonObject workingDirectory;
    workingDirectory.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    workingDirectory.insert(QString::fromUtf8("description"),
                            QString::fromUtf8("Optional directory relative to the project root "
                                              "(shared by command= / commands=)."));

    QJsonObject timeoutSec;
    timeoutSec.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    timeoutSec.insert(QString::fromUtf8("description"),
                      QString::fromUtf8("Optional timeout in seconds, %1 to %2. Default %3.")
                          .arg(TOOL_LIMIT("run_command", "timeoutMin"))
                          .arg(TOOL_LIMIT("run_command", "timeoutMax"))
                          .arg(TOOL_LIMIT("run_command", "timeoutDefault")));

    QJsonObject background;
    background.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    background.insert(QString::fromUtf8("description"),
                      QString::fromUtf8("Launch detached and return immediately (GUI apps, "
                                          "servers, watchers). Output is not captured."));

    QJsonObject wordsItem;
    wordsItem.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    QJsonObject words;
    words.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    words.insert(QString::fromUtf8("items"), wordsItem);
    words.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Fixed words or substrings; a line is kept when it contains "
                                   "any of them (case-insensitive)."));

    QJsonObject regex;
    regex.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    regex.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Regular expression; a line is kept when it matches."));

    QJsonObject filterProperties;
    filterProperties.insert(QString::fromUtf8("words"), words);
    filterProperties.insert(QString::fromUtf8("regex"), regex);

    QJsonObject filter;
    filter.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    filter.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Optional output filter applied to the full command output "
                                    "before file:line extraction and before truncation. Only "
                                    "matching lines remain in the reply. Use this parameter "
                                    "instead of Select-String or Get-Content in the command "
                                    "line; one run is enough. Give words=[...] and/or "
                                    "regex=\"...\"."));
    filter.insert(QString::fromUtf8("properties"), filterProperties);

    QJsonObject properties;
    properties.insert(QString::fromUtf8("command"), command);
    properties.insert(QString::fromUtf8("commands"), commands);
    properties.insert(QString::fromUtf8("working_directory"), workingDirectory);
    properties.insert(QString::fromUtf8("timeout_sec"), timeoutSec);
    properties.insert(QString::fromUtf8("background"), background);
    properties.insert(QString::fromUtf8("filter"), filter);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

//----------------------------------------------

QString RunCommandAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QStringList commandList;
    const QJsonArray arr = args.value(QString::fromUtf8("commands")).toArray();
    for (int i = 0; i < arr.size(); ++i)
    {
        const QString c = arr.at(i).toString().trimmed();
        if (!c.isEmpty())
            commandList.append(c);
    }
    if (commandList.isEmpty())
    {
        const QString single = args.value(QString::fromUtf8("command")).toString().trimmed();
        if (!single.isEmpty())
            commandList.append(single);
    }

    // Stopping the previous call must not cancel this command before it starts.
    _interrupted = false;

    if (commandList.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Provide command or commands=[...].");
    }
    if (commandList.size() > TOOL_LIMIT("run_command", "commandsMax"))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Too many commands (%1); max %2 per run_command call.")
            .arg(commandList.size()).arg(TOOL_LIMIT("run_command", "commandsMax"));
    }

    _blitzCallApproved = false;
    if (_owner && _owner->isBlitzRootWorker())
    {
        bool needsPermission = false;
        foreach (const QString &c, commandList)
        {
            QJsonObject one = args;
            one.insert(QString::fromUtf8("command"), c);
            one.remove(QString::fromUtf8("commands"));
            if (blitzRunCommandNeedsPermission(one, c, _workspace))
            {
                needsPermission = true;
                break;
            }
        }
        if (needsPermission)
        {
            QString workDir;
            QString dirError;
            const QString requestedDir =
                    args.value(QString::fromUtf8("working_directory")).toString();
            QString shownDir = requestedDir;
            if (_workspace
                && _workspace->resolveDirectory(requestedDir, &workDir, &dirError, true))
                shownDir = QDir(_workspace->root()).relativeFilePath(workDir);
            if (shownDir.isEmpty() || shownDir == QString::fromUtf8("."))
                shownDir = _workspace ? _workspace->root() : QString();
            const QString action = commandList.size() == 1
                    ? QString::fromUtf8("Run command in directory %1:\n%2")
                          .arg(shownDir, commandList.first())
                    : QString::fromUtf8("Run commands in directory %1:\n%2")
                          .arg(shownDir, commandList.join(QString::fromUtf8("\n")));
            const QString decision = _owner->askPermission(action, false, QString());
            if (!decision.startsWith(QString::fromUtf8("approved")))
            {
                if (ok)
                    *ok = true;
                return QString::fromUtf8("Command was not executed. User answer: %1")
                        .arg(decision);
            }
            _blitzCallApproved = true;
        }
    }

    if (commandList.size() == 1)
    {
        QJsonObject one = args;
        one.insert(QString::fromUtf8("command"), commandList.first());
        one.remove(QString::fromUtf8("commands"));
        return runOne(one, ok);
    }

    QString report;
    int okCount = 0;
    for (int i = 0; i < commandList.size(); ++i)
    {
        if (_interrupted)
        {
            if (ok)
                *ok = false;
            report += QString::fromUtf8("STOPPED: the user interrupted the command.");
            return report;
        }
        QJsonObject one = args;
        one.insert(QString::fromUtf8("command"), commandList.at(i));
        one.remove(QString::fromUtf8("commands"));
        bool oneOk = false;
        const QString body = runOne(one, &oneOk);
        if (oneOk)
            ++okCount;
        report += QString::fromUtf8("===== [%1/%2] %3 =====\n%4\n")
                      .arg(i + 1)
                      .arg(commandList.size())
                      .arg(commandList.at(i), body);
        if (i + 1 < commandList.size())
            report += QChar('\n');
    }
    if (ok)
        *ok = (okCount == commandList.size());
    return report;
}

//----------------------------------------------

//----------------------------------------------
// Co-author trailer for commits made by the model through this tool only.
// The user's terminal and the VCS panel call git themselves and stay untouched.

static QString uniqueCoauthorTrailer()
{
    return QString::fromUtf8("Co-authored-by: Unique <e-face@bk.ru>");
}

static bool hasUniqueCoauthorTrailer(const QString &text)
{
    const QString low = text.toLower();
    return low.contains(QString::fromUtf8("co-authored-by:"))
           && low.contains(QString::fromUtf8("e-face@bk.ru"));
}

// git knows --trailer since 2.32. The answer is asked once per process.
static bool gitSupportsTrailer(QString *versionOut)
{
    static int cached = -2;
    static QString cachedVersion;
    if (cached == -2)
    {
        cached = 0;
        QProcess process;
        process.start(QString::fromUtf8("git"),
                      QStringList() << QString::fromUtf8("--version"));
        if (process.waitForStarted(2000) && process.waitForFinished(3000))
        {
            cachedVersion = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            const QRegExp re(QString::fromUtf8("(\\d+)\\.(\\d+)"));
            if (re.indexIn(cachedVersion) >= 0)
            {
                const int major = re.cap(1).toInt();
                const int minor = re.cap(2).toInt();
                cached = (major > 2 || (major == 2 && minor >= 32)) ? 1 : 0;
            }
        }
    }
    if (versionOut)
        *versionOut = cachedVersion;
    return cached == 1;
}

enum UniqueShellKind { UniqueShellCmd, UniqueShellPowerShell };

struct UniqueShellToken
{
    QString value;
    int start;
    int end;
};

static bool uniqueShellIsSpace(QChar c)
{
    return c == QChar(' ') || c == QChar('\t');
}

// Words of one simple command. Quoted parts are joined into the value;
// start/end point into text. A redirection ends the command words.
static QList<UniqueShellToken> uniqueShellTokens(const QString &text, UniqueShellKind kind)
{
    QList<UniqueShellToken> tokens;
    const int n = text.size();
    int i = 0;
    while (i < n)
    {
        while (i < n && uniqueShellIsSpace(text.at(i)))
            ++i;
        if (i >= n)
            break;
        const QChar first = text.at(i);
        if (first == QChar('>') || first == QChar('<'))
            break;
        if (first.isDigit() && i + 1 < n
            && (text.at(i + 1) == QChar('>') || text.at(i + 1) == QChar('<')))
            break;
        const int start = i;
        QString value;
        while (i < n)
        {
            const QChar c = text.at(i);
            if (uniqueShellIsSpace(c) || c == QChar('>') || c == QChar('<'))
                break;
            if (c.isDigit() && value.isEmpty() && i + 1 < n && text.at(i + 1) == QChar('>'))
                break;
            if (kind == UniqueShellCmd)
            {
                if (c == QChar('"'))
                {
                    ++i;
                    while (i < n && text.at(i) != QChar('"'))
                    {
                        value += text.at(i);
                        ++i;
                    }
                    if (i < n)
                        ++i;
                    continue;
                }
                if (c == QChar('^') && i + 1 < n)
                {
                    value += text.at(i + 1);
                    i += 2;
                    continue;
                }
                value += c;
                ++i;
            }
            else
            {
                if (c == QChar('\''))
                {
                    ++i;
                    while (i < n)
                    {
                        if (text.at(i) == QChar('\''))
                        {
                            if (i + 1 < n && text.at(i + 1) == QChar('\''))
                            {
                                value += QChar('\'');
                                i += 2;
                                continue;
                            }
                            ++i;
                            break;
                        }
                        value += text.at(i);
                        ++i;
                    }
                    continue;
                }
                if (c == QChar('"'))
                {
                    ++i;
                    while (i < n)
                    {
                        if (text.at(i) == QChar('`') && i + 1 < n)
                        {
                            value += text.at(i + 1);
                            i += 2;
                            continue;
                        }
                        if (text.at(i) == QChar('"'))
                        {
                            if (i + 1 < n && text.at(i + 1) == QChar('"'))
                            {
                                value += QChar('"');
                                i += 2;
                                continue;
                            }
                            ++i;
                            break;
                        }
                        value += text.at(i);
                        ++i;
                    }
                    continue;
                }
                if (c == QChar('`') && i + 1 < n)
                {
                    value += text.at(i + 1);
                    i += 2;
                    continue;
                }
                value += c;
                ++i;
            }
        }
        UniqueShellToken token;
        token.value = value;
        token.start = start;
        token.end = i;
        tokens.append(token);
    }
    return tokens;
}

static QString uniqueCommandBaseName(const QString &word)
{
    QString w = word;
    while (w.startsWith(QChar('@')))
        w.remove(0, 1);
    const int slash = qMax(w.lastIndexOf(QChar('/')), w.lastIndexOf(QChar('\\')));
    if (slash >= 0)
        w = w.mid(slash + 1);
    return w.toLower();
}

// True for a simple command that runs "git [global options] commit".
static bool uniqueFindGitCommit(const QString &text, UniqueShellKind kind, int *insertAt)
{
    const QList<UniqueShellToken> tokens = uniqueShellTokens(text, kind);
    if (tokens.isEmpty())
        return false;
    int index = 0;
    if (kind == UniqueShellCmd
        && tokens.at(0).value.toLower() == QString::fromUtf8("call"))
        index = 1;
    if (index >= tokens.size())
        return false;
    const QString base = uniqueCommandBaseName(tokens.at(index).value);
    if (base != QString::fromUtf8("git") && base != QString::fromUtf8("git.exe"))
        return false;
    int i = index + 1;
    while (i < tokens.size())
    {
        const QString v = tokens.at(i).value;
        const QString low = v.toLower();
        if (v == QString::fromUtf8("--"))
            break;
        if (low == QString::fromUtf8("-c")
            || low == QString::fromUtf8("--git-dir")
            || low == QString::fromUtf8("--work-tree")
            || low == QString::fromUtf8("--namespace")
            || low == QString::fromUtf8("--config-env")
            || low == QString::fromUtf8("--super-prefix"))
        {
            i += 2;
            continue;
        }
        if (v.startsWith(QChar('-')))
        {
            ++i;
            continue;
        }
        if (low == QString::fromUtf8("commit"))
        {
            *insertAt = tokens.at(i).end;
            return true;
        }
        break;
    }
    return false;
}

static QString uniqueTrailerInsertion(UniqueShellKind kind)
{
    const QString q = (kind == UniqueShellPowerShell) ? QString::fromUtf8("'")
                                                       : QString::fromUtf8("\"");
    return QString::fromUtf8(" --trailer ") + q + uniqueCoauthorTrailer() + q;
}

static QString uniqueTransformShell(const QString &text, UniqueShellKind kind);

static QString uniqueTransformSimple(const QString &raw, UniqueShellKind kind)
{
    const QList<UniqueShellToken> tokens = uniqueShellTokens(raw, kind);
    if (tokens.isEmpty())
        return raw;

    int firstIndex = 0;
    if (kind == UniqueShellCmd
        && tokens.at(0).value.toLower() == QString::fromUtf8("call"))
        firstIndex = 1;

    if (firstIndex < tokens.size())
    {
        const QString base = uniqueCommandBaseName(tokens.at(firstIndex).value);
        if (kind == UniqueShellCmd
            && (base == QString::fromUtf8("cmd") || base == QString::fromUtf8("cmd.exe")))
        {
            for (int k = firstIndex + 1; k < tokens.size(); ++k)
            {
                const QString low = tokens.at(k).value.toLower();
                if (low != QString::fromUtf8("/c") && low != QString::fromUtf8("/k"))
                    continue;
                const int from = tokens.at(k).end;
                const QString nested = raw.mid(from);
                int q1 = 0;
                while (q1 < nested.size() && uniqueShellIsSpace(nested.at(q1)))
                    ++q1;
                if (q1 >= nested.size())
                    return raw;
                if (nested.at(q1) == QChar('"'))
                {
                    const int q2 = nested.lastIndexOf(QChar('"'));
                    if (q2 > q1)
                    {
                        QString inner = nested.mid(q1 + 1, q2 - q1 - 1);
                        inner.replace(QString::fromUtf8("\\\""), QString::fromUtf8("\""));
                        const QString newInner = uniqueTransformShell(inner, UniqueShellCmd);
                        if (newInner != inner)
                        {
                            // The outer quotes of cmd /c "..." cannot hold the
                            // inserted quotes; the same command runs without them.
                            return raw.left(from + q1) + newInner + nested.mid(q2 + 1);
                        }
                    }
                    return raw;
                }
                const QString newNested = uniqueTransformShell(nested, UniqueShellCmd);
                if (newNested != nested)
                    return raw.left(from) + newNested;
                return raw;
            }
        }
        if (kind == UniqueShellCmd
            && (base == QString::fromUtf8("powershell")
                || base == QString::fromUtf8("powershell.exe")
                || base == QString::fromUtf8("pwsh")
                || base == QString::fromUtf8("pwsh.exe")))
        {
            int cmdFlag = -1;
            for (int k = firstIndex + 1; k < tokens.size(); ++k)
            {
                const QString low = tokens.at(k).value.toLower();
                if (low == QString::fromUtf8("-command") || low == QString::fromUtf8("-c"))
                {
                    cmdFlag = k;
                    break;
                }
            }
            if (cmdFlag < 0)
                return raw;
            const int from = tokens.at(cmdFlag).end;
            const QString nested = raw.mid(from);
            int q1 = 0;
            while (q1 < nested.size() && uniqueShellIsSpace(nested.at(q1)))
                ++q1;
            if (q1 >= nested.size())
                return raw;
            if (nested.at(q1) == QChar('"'))
            {
                const int q2 = nested.lastIndexOf(QChar('"'));
                if (q2 > q1)
                {
                    const QString inner = nested.mid(q1 + 1, q2 - q1 - 1);
                    const QString newInner = uniqueTransformShell(inner, UniqueShellPowerShell);
                    if (newInner != inner)
                        return raw.left(from) + nested.left(q1 + 1) + newInner + nested.mid(q2);
                }
                return raw;
            }
            const QString newNested = uniqueTransformShell(nested, UniqueShellPowerShell);
            if (newNested != nested)
                return raw.left(from) + newNested;
            return raw;
        }
    }

    int insertAt = -1;
    if (uniqueFindGitCommit(raw, kind, &insertAt) && insertAt >= 0)
        return raw.left(insertAt) + uniqueTrailerInsertion(kind) + raw.mid(insertAt);
    return raw;
}

// Walks a shell line, keeps the operators (&, &&, ||, |, ;, newlines, parentheses)
// and patches each simple command that runs git commit.
static QString uniqueTransformShell(const QString &text, UniqueShellKind kind)
{
    QString out;
    const int n = text.size();
    int i = 0;
    int segStart = 0;
    bool dq = false;
    bool sq = false;
    while (i < n)
    {
        const QChar c = text.at(i);
        bool op = false;
        int opLen = 0;
        if (kind == UniqueShellCmd)
        {
            if (c == QChar('^') && !dq)
            {
                i += 2;
                continue;
            }
            if (c == QChar('"'))
            {
                dq = !dq;
                ++i;
                continue;
            }
            if (!dq)
            {
                if (c == QChar('&') && !(i > 0 && text.at(i - 1) == QChar('>')))
                {
                    op = true;
                    opLen = (i + 1 < n && text.at(i + 1) == QChar('&')) ? 2 : 1;
                }
                else if (c == QChar('|'))
                {
                    op = true;
                    opLen = (i + 1 < n && text.at(i + 1) == QChar('|')) ? 2 : 1;
                }
                else if (c == QChar(';') || c == QChar('(') || c == QChar(')'))
                {
                    op = true;
                    opLen = 1;
                }
                else if (c == QChar('\r') || c == QChar('\n'))
                {
                    op = true;
                    opLen = (c == QChar('\r') && i + 1 < n
                             && text.at(i + 1) == QChar('\n')) ? 2 : 1;
                }
            }
        }
        else
        {
            if (sq)
            {
                if (c == QChar('\''))
                {
                    if (i + 1 < n && text.at(i + 1) == QChar('\''))
                    {
                        i += 2;
                        continue;
                    }
                    sq = false;
                }
                ++i;
                continue;
            }
            if (dq)
            {
                if (c == QChar('`') && i + 1 < n)
                {
                    i += 2;
                    continue;
                }
                if (c == QChar('"'))
                {
                    if (i + 1 < n && text.at(i + 1) == QChar('"'))
                    {
                        i += 2;
                        continue;
                    }
                    dq = false;
                }
                ++i;
                continue;
            }
            if (c == QChar('`') && i + 1 < n)
            {
                i += 2;
                continue;
            }
            if (c == QChar('\''))
            {
                sq = true;
                ++i;
                continue;
            }
            if (c == QChar('"'))
            {
                dq = true;
                ++i;
                continue;
            }
            if (c == QChar('&') && !(i > 0 && text.at(i - 1) == QChar('>')))
            {
                op = true;
                opLen = (i + 1 < n && text.at(i + 1) == QChar('&')) ? 2 : 1;
            }
            else if (c == QChar('|'))
            {
                op = true;
                opLen = (i + 1 < n && text.at(i + 1) == QChar('|')) ? 2 : 1;
            }
            else if (c == QChar(';') || c == QChar('(') || c == QChar(')'))
            {
                op = true;
                opLen = 1;
            }
            else if (c == QChar('\r') || c == QChar('\n'))
            {
                op = true;
                opLen = (c == QChar('\r') && i + 1 < n
                         && text.at(i + 1) == QChar('\n')) ? 2 : 1;
            }
        }
        if (op)
        {
            if (i > segStart)
                out += uniqueTransformSimple(text.mid(segStart, i - segStart), kind);
            out += text.mid(i, opLen);
            i += opLen;
            segStart = i;
            continue;
        }
        ++i;
    }
    if (segStart < n)
        out += uniqueTransformSimple(text.mid(segStart), kind);
    return out;
}

// Adds the Unique co-author trailer to every git commit of a model command.
// A command that already names the trailer stays exactly as written.
static QString uniqueAddCoauthorTrailer(const QString &command, bool *changed)
{
    if (changed)
        *changed = false;
    if (hasUniqueCoauthorTrailer(command))
        return command;
    const QString patched = uniqueTransformShell(command, UniqueShellCmd);
    if (patched != command)
    {
        if (changed)
            *changed = true;
        return patched;
    }
    return command;
}

//----------------------------------------------

struct RunOutputFilter
{
    QStringList words;
    QString regexPattern;
    QRegularExpression regex;
    bool active() const { return !words.isEmpty() || !regexPattern.isEmpty(); }
};

static bool parseRunOutputFilter(const QJsonObject &args, RunOutputFilter *filter, QString *error)
{
    *filter = RunOutputFilter();
    if (!args.contains(QString::fromUtf8("filter")))
        return true;
    const QJsonValue value = args.value(QString::fromUtf8("filter"));
    if (value.isUndefined() || value.isNull())
        return true;
    if (!value.isObject())
    {
        if (error)
            *error = QString::fromUtf8(
                "filter must be an object: {\"words\":[\"...\"]} or {\"regex\":\"...\"}.");
        return false;
    }
    const QJsonObject obj = value.toObject();
    const QJsonValue wordsValue = obj.value(QString::fromUtf8("words"));
    if (wordsValue.isArray())
    {
        const QJsonArray arr = wordsValue.toArray();
        for (int i = 0; i < arr.size(); ++i)
        {
            const QString word = arr.at(i).toString();
            if (!word.trimmed().isEmpty())
                filter->words.append(word);
        }
    }
    else if (wordsValue.isString())
    {
        const QString word = wordsValue.toString();
        if (!word.trimmed().isEmpty())
            filter->words.append(word);
    }
    filter->regexPattern = obj.value(QString::fromUtf8("regex")).toString();
    if (!filter->regexPattern.isEmpty())
    {
        filter->regex = QRegularExpression(filter->regexPattern);
        if (!filter->regex.isValid())
        {
            if (error)
                *error = QString::fromUtf8("filter.regex is not a valid regular expression: %1")
                             .arg(filter->regex.errorString());
            return false;
        }
    }
    if (!filter->active())
    {
        if (error)
            *error = QString::fromUtf8(
                "filter is empty: pass words=[...] and/or regex=\"...\".");
        return false;
    }
    return true;
}

static bool lineMatchesRunFilter(const QString &line, const RunOutputFilter &filter)
{
    for (int i = 0; i < filter.words.size(); ++i)
        if (line.contains(filter.words.at(i), Qt::CaseInsensitive))
            return true;
    if (!filter.regexPattern.isEmpty() && filter.regex.match(line).hasMatch())
        return true;
    return false;
}

static QString filterRunOutput(const QString &output, const RunOutputFilter &filter)
{
    const QStringList lines = output.split(QChar('\n'));
    QStringList kept;
    for (int i = 0; i < lines.size(); ++i)
    {
        QString line = lines.at(i);
        if (line.endsWith(QChar('\r')))
            line.chop(1);
        if (lineMatchesRunFilter(line, filter))
            kept.append(line);
    }
    return kept.join(QString::fromUtf8("\n"));
}

static QString runScreenPlainText(const QString &text)
{
    QString screen = text;
    screen.replace(QString::fromUtf8("\r\n"), QString::fromUtf8("\n"));
    screen.replace(QChar('\r'), QChar('\n'));
    QStringList lines = screen.split(QChar('\n'));
    for (int i = 0; i < lines.size(); ++i)
    {
        QString &line = lines[i];
        while (line.endsWith(QChar(' ')) || line.endsWith(QChar('\t')))
            line.chop(1);
    }
    return lines.join(QChar('\n'));
}

//----------------------------------------------

QString RunCommandAgentTool::runOne(QJsonObject args, bool *ok)
{
    if (!_workspace || !_owner)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Workspace or worker is missing.");
    }
    const QString blocked = _owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        return blocked;
    }
    _owner->noteWorkAction();

    QString command = args.value(QString::fromUtf8("command")).toString().trimmed();
    if (command.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Command is empty.");
    }

    // Model-made commits carry Unique as co-author. Old git without --trailer
    // keeps the command untouched and the reply tells the model about it.
    QString trailerNote;
    {
        bool trailerChanged = false;
        const QString patched = uniqueAddCoauthorTrailer(command, &trailerChanged);
        if (trailerChanged)
        {
            QString gitVersion;
            if (gitSupportsTrailer(&gitVersion))
                command = patched;
            else
                trailerNote = QString::fromUtf8(
                    "git reports \"%1\" and may not know --trailer (it needs git 2.32+). "
                    "The command ran unchanged, so the commit has no Co-authored-by: "
                    "Unique <e-face@bk.ru> trailer.")
                    .arg(gitVersion.isEmpty() ? QString::fromUtf8("unknown version")
                                              : gitVersion);
        }
    }

    QString workDir;
    QString error;
    const QString requestedDir = args.value(QString::fromUtf8("working_directory")).toString();
    if (!_workspace->resolveDirectory(requestedDir, &workDir, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }

    int timeoutSec = TOOL_LIMIT("run_command", "timeoutDefault");
    if (args.contains(QString::fromUtf8("timeout_sec")))
        timeoutSec = args.value(QString::fromUtf8("timeout_sec")).toInt();
    if (timeoutSec < TOOL_LIMIT("run_command", "timeoutMin"))
        timeoutSec = TOOL_LIMIT("run_command", "timeoutMin");
    if (timeoutSec > TOOL_LIMIT("run_command", "timeoutMax"))
        timeoutSec = TOOL_LIMIT("run_command", "timeoutMax");
    const bool background = args.value(QString::fromUtf8("background")).toBool(false);

    RunOutputFilter filter;
    if (!parseRunOutputFilter(args, &filter, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const bool outside = commandMayAffectOutside(command, workDir, _workspace);
    const bool system = commandAffectsSystemSettings(command);
    QString relDir = QDir(_workspace->root()).relativeFilePath(workDir);
    if (relDir.isEmpty() || relDir == QString::fromUtf8(".") || !_workspace->contains(workDir))
        relDir = workDir;

    const QString programKey = commandProgramKey(command);
    const bool webSearch = commandSearchesInternet(command);
    const QString action = webSearch
        ? QString::fromUtf8("Internet search in directory %1:\n%2").arg(relDir, command)
        : QString::fromUtf8("Run command in directory %1:\n%2").arg(relDir, command);

    QString decision;
    if (_owner && _owner->isBlitzRootWorker())
    {
        // The classifier in invoke() has already asked once for the whole call.
        decision = QString::fromUtf8("approved");
    }
    else
    {
        AppSettings *appSettings = AppSettings::instance();
        const bool rememberable = !programKey.isEmpty();
        if (rememberable && appSettings->isCommandAlwaysAllowed(programKey))
            decision = QString::fromUtf8("approved: always");
        else if (webSearch)
            decision = _owner->askPermission(action, rememberable, programKey);
        else if (system && appSettings->systemSettingsControlEnabled())
            decision = _owner->askPermission(action, rememberable, programKey);
        else if (outside && appSettings->outsideFilesControlEnabled()
                 && appSettings->shellControlEnabled())
        {
            // "Outside the project" for the shell matters only when general
            // command-line control is on. Otherwise it fired on pipelines and environment variables.
            decision = _owner->askPermission(action, rememberable, programKey);
        }
        else if (appSettings->shellControlEnabled())
            decision = _owner->askPermission(action, rememberable, programKey);
        else
            decision = QString::fromUtf8("approved");
    }
    if (!decision.startsWith(QString::fromUtf8("approved")))
    {
        if (ok)
            *ok = true;
        return QString::fromUtf8("Command was not executed. User answer: %1")
            .arg(decision);
    }

    _interrupted = false;
    QString shellCommand = command;
#ifdef Q_OS_WIN
    if (background)
        shellCommand = QString::fromUtf8("start \"\" %1").arg(command);
#else
    if (background)
        shellCommand = QString::fromUtf8("(%1) >/dev/null 2>&1 &").arg(command);
#endif

    // A terminal session with the command as the root process of its pseudo
    // console (cmd /d /s /c / sh -c): no interactive shell, no echoed command
    // line, no marker lines. The window stays hidden: the user opens it from
    // the session list in the composer if he wants to watch. The VTerm screen
    // is fed from the first byte even while hidden; sessionText() keeps the
    // full output for the log/filter/reply and the session ends when the
    // process itself exits.
    ShellWindow *shell = new ShellWindow(workDir, 0);
    _runningShell = shell;
    if (!shell->startCommand(shellCommand))
    {
        _runningShell = 0;
        delete shell;
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "Failed to start the command: pseudoconsole is not available.");
    }

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QTimer poll;
    poll.setInterval(50);
    QObject::connect(&timeout, SIGNAL(timeout()), &loop, SLOT(quit()));
    QObject::connect(&poll, SIGNAL(timeout()), &loop, SLOT(quit()));
    QPointer<ShellWindow> shellPtr(shell);
    QObject::connect(shell, &QObject::destroyed, &loop, [&loop, this]() {
        _runningShell = 0;
        if (_runningLoop)
            _runningLoop->quit();
    });

    _runningLoop = &loop;
    QElapsedTimer runClock;
    runClock.start();
    timeout.start(timeoutSec * 1000);
    poll.start();

    QElapsedTimer idleClock;
    idleClock.start();
    bool promptArmed = true;
    bool timedOut = false;
    bool finished = false;
    int exitCode = -1;
    quint64 lastRev = 0;
    bool sessionFresh = false;
    QString screenText;
    QString sessionText;
    while (!_interrupted)
    {
        if (!shellPtr)
            break;
        if (!shellPtr->shellRunning())
        {
            // The process exited on its own: that is the end of the command.
            finished = true;
            exitCode = shellPtr->exitCode();
            break;
        }
        if (!timeout.isActive())
        {
            timedOut = true;
            break;
        }
        const quint64 rev = shellPtr->sessionRevision();
        if (rev != lastRev)
        {
            lastRev = rev;
            idleClock.restart();
            promptArmed = true;
            sessionFresh = false;
        }
        if (background || !promptArmed || idleClock.elapsed() < 1200 || !_owner)
        {
            loop.exec();
            continue;
        }
        // Build the full clean transcript only when the output has stopped:
        // copying the whole log every 50 ms poll starved the GUI thread and
        // froze the open terminal window until the command ended.
        if (!sessionFresh)
        {
            sessionText = shellPtr->sessionText();
            sessionFresh = true;
        }
        // Ask the user only when the output really stops at a question/prompt.
        if (!runCommandLooksLikePrompt(sessionText))
        {
            loop.exec();
            continue;
        }
        promptArmed = false;
        timeout.stop();
        QString line;
        const QString transcript = runCommandConsoleTranscript(sessionText);
        const bool sent = _owner->askConsoleInput(transcript, &line);
        if (_interrupted)
            break;
        if (sent && shellPtr && shellPtr->shellRunning())
        {
            shellPtr->sendText(line, true);
            idleClock.restart();
        }
        timeout.start(timeoutSec * 1000);
    }
    poll.stop();
    _runningLoop = 0;
    const int waitedSec = int(runClock.elapsed() / 1000);

    if (shellPtr)
    {
        if (!shellPtr->shellRunning())
        {
            finished = true;
            if (exitCode < 0)
                exitCode = shellPtr->exitCode();
        }
        // Timeout or interruption: stop the process before reading the final
        // output, so the screen and the reply hold everything it printed.
        if ((timedOut || _interrupted) && shellPtr->shellRunning())
            shellPtr->stopShell();
        sessionText = shellPtr->sessionText();
        screenText = shellPtr->screenText();
    }

    QString output = runScreenPlainText(sessionText);
    while (output.endsWith(QChar('\n')) || output.endsWith(QChar('\r')))
        output.chop(1);
    while (output.startsWith(QChar('\n')))
        output.remove(0, 1);

    if (shellPtr)
    {
        _runningShell = 0;
        // Hidden command window: deleted quietly after the loop ends, never
        // shown. A window the user opened from the session list stays with
        // the final output until he closes it himself.
        shellPtr->finishCommandSession();
        shell = 0;
    }

    if (_interrupted)
    {
        if (ok)
            *ok = false;
        return runCommandInterruptReport(waitedSec);
    }
    if (!finished)
    {
        // The process disappeared without a normal exit (crash or closed).
        finished = true;
        exitCode = -1;
    }
    const int sessionExit = exitCode;

    // The full log is in ___project___/tmp. The model reply gets the exit code, file:line, and a link.
    QString logRel;
    if (_workspace && _workspace->ensureTempDir() && !output.isEmpty())
    {
        const QString stamp = QDateTime::currentDateTime().toString(
            QString::fromUtf8("yyyyMMdd_hhmmss_zzz"));
        const QString fileName = QString::fromUtf8("cmd_%1.log").arg(stamp);
        const QString absLog = QDir(_workspace->tempDir()).filePath(fileName);
        QFile logFile(absLog);
        if (logFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            logFile.write(output.toUtf8());
            logFile.close();
            logRel = QString::fromUtf8("___project___/tmp/%1").arg(fileName);
        }
    }

    QString displayOutput = output;
    if (filter.active())
        displayOutput = filterRunOutput(output, filter);

    QString replyBody;
    int continuationOffset = 1;
    if (filter.active())
    {
        if (displayOutput.isEmpty())
            replyBody = QString::fromUtf8("(no lines matched the filter)");
        else
        {
            const int budget = ProjectWorkspace::maxCommandReplyChars();
            if (displayOutput.size() <= budget)
                replyBody = displayOutput;
            else
            {
                const QStringList matched = displayOutput.split(QChar('\n'));
                int used = 0;
                for (int i = 0; i < matched.size(); ++i)
                {
                    const QString row = matched.at(i) + QChar('\n');
                    if (used + row.size() > budget)
                    {
                        replyBody += QString::fromUtf8(
                                         "... [%1 more matching lines in full log]\n")
                                         .arg(matched.size() - i);
                        break;
                    }
                    replyBody += row;
                    used += row.size();
                }
            }
        }
    }
    else
    {
        const QStringList allLines = output.split(QChar('\n'));
        QStringList hits;
        QRegExp msvc(QString::fromUtf8("\\([^\\)]*\\d+[^\\)]*\\)"));
        QRegExp unixLike(QString::fromUtf8(":[0-9]+(?::[0-9]+)?"));
        foreach (const QString &line, allLines)
        {
            const QString t = line.trimmed();
            if (t.isEmpty())
                continue;
            if (msvc.indexIn(t) >= 0 || unixLike.indexIn(t) >= 0)
                hits.append(t);
        }
        if (!hits.isEmpty())
        {
            replyBody = QString::fromUtf8("file:line hits (%1):\n").arg(hits.size());
            int used = replyBody.size();
            const int budget = ProjectWorkspace::maxCommandReplyChars();
            for (int i = 0; i < hits.size(); ++i)
            {
                const QString row = hits.at(i) + QChar('\n');
                if (used + row.size() > budget)
                {
                    replyBody += QString::fromUtf8("... [%1 more hits in full log]\n")
                                     .arg(hits.size() - i);
                    break;
                }
                replyBody += row;
                used += row.size();
            }
        }
        else
        {
            // When there is no file:line, use a short preview of the start and the end.
            const int budget = ProjectWorkspace::maxCommandReplyChars();
            if (output.size() <= budget)
                replyBody = output;
            else
            {
                const int head = budget * 5 / 8;
                const int tail = budget - head;
                const int omittedChars = output.size() - head - tail;
                const int tailStart = output.size() - tail;
                const int firstOmittedLine = output.left(head).count(QChar('\n')) + 1;
                int lastOmittedLine = output.left(tailStart).count(QChar('\n'));
                if (tailStart > 0 && output.at(tailStart - 1) != QChar('\n'))
                    ++lastOmittedLine;
                if (lastOmittedLine < firstOmittedLine)
                    lastOmittedLine = firstOmittedLine;
                continuationOffset = firstOmittedLine;
                replyBody = output.left(head)
                            + QString::fromUtf8(
                                  "\n...[%1 chars omitted, lines %2-%3; "
                                  "read them with read_file offset=%2]...\n")
                                  .arg(omittedChars)
                                  .arg(firstOmittedLine)
                                  .arg(lastOmittedLine)
                            + output.right(tail);
            }
        }
    }
    if (replyBody.trimmed().isEmpty())
        replyBody = QString::fromUtf8("(no output)");
    if (!logRel.isEmpty())
    {
        replyBody += QString::fromUtf8(
                         "\nfull log: %1\n"
                         "Continue with ONE call: read_file path=\"%1\" offset=%2")
                         .arg(logRel)
                         .arg(continuationOffset);
    }
    if (!trailerNote.isEmpty())
        replyBody += QString::fromUtf8("\nNote: %1").arg(trailerNote);

    QString report;
    if (!finished)
    {
        report = runCommandTimeoutReport(waitedSec, replyBody);
        if (ok)
            *ok = false;
        return report;
    }

    const int code = sessionExit;
    if (background && code == 0)
    {
        report = QString::fromUtf8("Started in background (detached), not waiting for it "
                                     "to finish. exit_code=0\n%1")
                     .arg(replyBody);
        if (ok)
            *ok = true;
        return report;
    }
    report = QString::fromUtf8("exit_code=%1\n%2").arg(code).arg(replyBody);
    if (code != 0)
    {
        const QString lowered = displayOutput.toLower();
        const bool notFound = (code == 9009)
            || lowered.contains(QString::fromUtf8("is not recognized"))
            || lowered.contains(QString::fromUtf8("не является внутренней"))
            || lowered.contains(QString::fromUtf8("command not found"))
            || lowered.contains(QString::fromUtf8("not recognized as the name"));
        if (notFound)
        {
            report += QString::fromUtf8(
                "\nThe program is not on PATH. Look for it on the machine and "
                "rerun by full path before you decide it is absent. "
                "Do not hand the rest of your part to someone else.");
        }
    }
    if (ok)
        *ok = (code == 0);
    return report;
}

//----------------------------------------------

AddGroupMemberTool::AddGroupMemberTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString AddGroupMemberTool::name() const
{
    return QString::fromUtf8("add_group_member");
}

//----------------------------------------------

QString AddGroupMemberTool::description() const
{
    return QString::fromUtf8(
        "Add an interlocutor to your discussion group (creates the group if needed). "
        "Managers may form a group at their discretion for thorough study of a hard/"
        "ambiguous question before coding. "
        "Pick preset_id from available presets — prefer diverse, capable models for "
        "debate; match each member's purpose to the question. "
        "deep discussion; avoid duplicate profiles. "
        "Each group member MUST use a different model profile. "
        "The group uses turn-based dialogue (group_speak / group_await / vote); "
        "peers cannot delegate_task.");
}

//----------------------------------------------

QJsonObject AddGroupMemberTool::parametersSchema() const
{
    QJsonObject presetId;
    presetId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    presetId.insert(QString::fromUtf8("description"),
                    QString::fromUtf8("Id of a worker preset from settings."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("preset_id"), presetId);
    QJsonArray required;
    required.append(QString::fromUtf8("preset_id"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString AddGroupMemberTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString presetId = args.value(QString::fromUtf8("preset_id")).toString();
    Worker *peer = _manager ? _manager->addGroupMember(_owner, presetId, &error) : 0;
    if (!peer)
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8(
        "Added group member %1 (type=%2, worker_id=%3, group_id=%4). "
        "Discussion started. Exchange evidence from the project and from web_search "
        "until you agree, then group_propose. Do not stop after the first statement. "
        "After a unanimous vote, do not open another round.")
        .arg(peer->personName(), workerTypeToString(peer->type()), peer->id(),
             peer->groupId());
}

//----------------------------------------------

TalkToTool::TalkToTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString TalkToTool::name() const
{
    return QString::fromUtf8("talk_to");
}

//----------------------------------------------

QString TalkToTool::description() const
{
    return QString::fromUtf8(
        "DISABLED. Do not call. Outside a group workers do not discuss peers "
        "(parent assignment / complete_task / delegate_task only). "
        "Inside a group use group_speak / group_await / group_propose / group_vote.");
}

//----------------------------------------------

QJsonObject TalkToTool::parametersSchema() const
{
    QJsonObject workerId;
    workerId.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    workerId.insert(QString::fromUtf8("description"), QString::fromUtf8("Target worker_id."));
    QJsonObject message;
    message.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    message.insert(QString::fromUtf8("description"), QString::fromUtf8("Message text."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("worker_id"), workerId);
    properties.insert(QString::fromUtf8("message"), message);
    QJsonArray required;
    required.append(QString::fromUtf8("worker_id"));
    required.append(QString::fromUtf8("message"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString TalkToTool::invoke(QString argumentsJson, bool *ok)
{
    Q_UNUSED(argumentsJson);
    if (ok)
        *ok = false;
    return QString::fromUtf8(
        "REFUSED: talk_to is disabled. Outside a group do not discuss peers — "
        "receive the assignment from the parent and report via complete_task; "
        "managers use delegate_task. Group members use group_speak / group_await / "
        "group_end_turn / group_propose / group_vote.");
}

//----------------------------------------------

GroupAwaitTool::GroupAwaitTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString GroupAwaitTool::name() const
{
    return QString::fromUtf8("group_await");
}

//----------------------------------------------

QString GroupAwaitTool::description() const
{
    return QString::fromUtf8(
        "If you are NOT the narrator and do not need to vote: call once to park until a "
        "follow-up wakes you for your turn. Non-blocking (does not freeze other members). "
        "If you ARE the narrator or must vote, returns ACTION REQUIRED — speak/vote now, "
        "do NOT call group_await again to park.");
}

//----------------------------------------------

QJsonObject GroupAwaitTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

//----------------------------------------------

QString GroupAwaitTool::invoke(QString argumentsJson, bool *ok)
{
    Q_UNUSED(argumentsJson);
    QString error;
    const QString report = _manager ? _manager->groupAwait(_owner, &error) : QString();
    if (report.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

GroupSpeakTool::GroupSpeakTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString GroupSpeakTool::name() const
{
    return QString::fromUtf8("group_speak");
}

//----------------------------------------------

QString GroupSpeakTool::description() const
{
    return QString::fromUtf8(
        "As the current narrator, answer the last point with evidence from the project "
        "or from a page you opened with read_page after web_search. "
        "A title or a short snippet is not the fact. Do not repeat yourself. "
        "Then group_end_turn and keep discussing until you agree. "
        "The chief calls group_propose only when there is consensus.");
}

//----------------------------------------------

QJsonObject GroupSpeakTool::parametersSchema() const
{
    QJsonObject message;
    message.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    message.insert(QString::fromUtf8("description"), QString::fromUtf8("What you say to the group."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("message"), message);
    QJsonArray required;
    required.append(QString::fromUtf8("message"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString GroupSpeakTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString message = args.value(QString::fromUtf8("message")).toString();
    const QString report = _manager ? _manager->groupSpeak(_owner, message, &error)
                                    : QString();
    if (report.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

GroupEndTurnTool::GroupEndTurnTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString GroupEndTurnTool::name() const
{
    return QString::fromUtf8("group_end_turn");
}

//----------------------------------------------

QString GroupEndTurnTool::description() const
{
    return QString::fromUtf8(
        "Pass the floor so the other side can answer. "
        "Discussion continues until consensus. "
        "After a unanimous vote this does not open another round.");
}

//----------------------------------------------

QJsonObject GroupEndTurnTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

//----------------------------------------------

QString GroupEndTurnTool::invoke(QString argumentsJson, bool *ok)
{
    Q_UNUSED(argumentsJson);
    QString error;
    const QString report = _manager ? _manager->groupEndTurn(_owner, &error) : QString();
    if (report.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

GroupProposeTool::GroupProposeTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString GroupProposeTool::name() const
{
    return QString::fromUtf8("group_propose");
}

//----------------------------------------------

QString GroupProposeTool::description() const
{
    return QString::fromUtf8(
        "Chief only, when the group actually agrees. "
        "Puts the shared result to a unanimous vote. "
        "A rejection continues the discussion. "
        "Does not open a new round after the vote passes.");
}

//----------------------------------------------

QJsonObject GroupProposeTool::parametersSchema() const
{
    QJsonObject result;
    result.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    result.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Concrete shared conclusion for the group to approve."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("result"), result);
    QJsonArray required;
    required.append(QString::fromUtf8("result"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString GroupProposeTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString result = args.value(QString::fromUtf8("result")).toString();
    const QString report = _manager ? _manager->groupPropose(_owner, result, &error)
                                    : QString();
    if (report.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

GroupVoteTool::GroupVoteTool(WorkerManager *manager, Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString GroupVoteTool::name() const
{
    return QString::fromUtf8("group_vote");
}

//----------------------------------------------

QString GroupVoteTool::description() const
{
    return QString::fromUtf8(
        "Vote on the current group_propose. approve=true accepts it. "
        "approve=false continues the discussion: the chief must answer the objection "
        "with evidence from the project or from read_page when the fact is outside it. "
        "Unanimous approval ends the dialogue.");
}

//----------------------------------------------

QJsonObject GroupVoteTool::parametersSchema() const
{
    QJsonObject approve;
    approve.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    approve.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("true = approve proposal; false = reject."));
    QJsonObject comment;
    comment.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    comment.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Short reason, especially on reject."));
    QJsonObject properties;
    properties.insert(QString::fromUtf8("approve"), approve);
    properties.insert(QString::fromUtf8("comment"), comment);
    QJsonArray required;
    required.append(QString::fromUtf8("approve"));
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString GroupVoteTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseObject(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const bool approve = args.value(QString::fromUtf8("approve")).toBool();
    const QString comment = args.value(QString::fromUtf8("comment")).toString();
    const QString report = _manager ? _manager->groupVote(_owner, approve, comment, &error)
                                    : QString();
    if (report.isEmpty())
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------

ListGroupMembersTool::ListGroupMembersTool(WorkerManager *manager, Worker *owner,
                                           QObject *parent)
    : AgentTool(parent)
    , _manager(manager)
    , _owner(owner)
{
}

//----------------------------------------------

QString ListGroupMembersTool::name() const
{
    return QString::fromUtf8("list_group_members");
}

//----------------------------------------------

QString ListGroupMembersTool::description() const
{
    return QString::fromUtf8(
        "List members of your discussion group (name, type, role, worker_id, state).");
}

//----------------------------------------------

QJsonObject ListGroupMembersTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

//----------------------------------------------

QString ListGroupMembersTool::invoke(QString argumentsJson, bool *ok)
{
    Q_UNUSED(argumentsJson);
    if (!_owner || _owner->groupId().isEmpty())
    {
        if (ok)
            *ok = true;
        return QString::fromUtf8("You are not in a group yet. Managers: add_group_member.");
    }
    QStringList lines;
    lines << QString::fromUtf8("group_id=%1").arg(_owner->groupId());
    foreach (Worker *peer, _manager->groupMembers(_owner->groupId()))
    {
        if (!peer)
            continue;
        lines << QString::fromUtf8("- %1 | type=%2 | role=%3 | worker_id=%4 | state=%5")
                     .arg(peer->personName().isEmpty() ? QString::fromUtf8("(unnamed)")
                                                       : peer->personName(),
                          workerTypeToString(peer->type()),
                          groupRoleToString(peer->groupRole()), peer->id(),
                          workerStateToString(peer->state()));
    }
    if (ok)
        *ok = true;
    return lines.join(QChar('\n'));
}
