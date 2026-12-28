#include "projectfiletools.h"
//----------------------------------------------
#include "appsettings.h"
#include "filechangestore.h"
#include "knowledgestore.h"
#include "projectcontext.h"
#include "projectworkspace.h"
#include "toollimits.h"
#include "worker.h"
#include "workermanager.h"
//----------------------------------------------
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QCryptographicHash>
#include <QPair>
#include <QRegularExpression>
#include <QStringList>
#include <QVector>

//----------------------------------------------

static FileChangeStore *projectFileChanges(ProjectWorkspace *workspace)
{
    ProjectContext *context = workspace ? workspace->context() : 0;
    return context ? context->fileChangeStore() : FileChangeStore::instance();
}

static KnowledgeStore *projectKnowledge(ProjectWorkspace *workspace)
{
    ProjectContext *context = workspace ? workspace->context() : 0;
    return context ? context->knowledgeStore() : KnowledgeStore::instance();
}

//----------------------------------------------

static bool refuseUntilPlanned(Worker *owner, bool *ok, QString *error)
{
    if (!owner)
        return false;
    const QString block = owner->openingBlockReason();
    if (block.isEmpty())
        return false;
    if (ok)
        *ok = false;
    if (error)
        *error = block;
    return true;
}

//----------------------------------------------

static QString nextFileContextId()
{
    static int seq = 0;
    ++seq;
    return QString::fromUtf8("fc%1").arg(seq);
}

//----------------------------------------------

static bool claimPathForOwner(Worker *owner, ProjectWorkspace *workspace, QString absolute,
                              QString *error)
{
    if (!owner || !workspace)
        return true;
    WorkerManager *manager = qobject_cast<WorkerManager *>(owner->parent());
    if (!manager)
        return true;
    QString rel = workspace->toRelative(absolute);
    if (rel.isEmpty())
        rel = absolute;
    return manager->claimFilePath(owner, rel, error);
}

//----------------------------------------------

static bool parseArgs(QString argumentsJson, QJsonObject *object, QString *error)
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

static QJsonObject pathOnlySchema()
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("File path relative to the project directory."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);

    QJsonArray required;
    required.append(QString::fromUtf8("path"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

static bool ensureParentDir(QString absolutePath, QString *error)
{
    const QString parent = QFileInfo(absolutePath).absolutePath();
    QDir dir;
    if (dir.exists(parent))
        return true;
    if (!dir.mkpath(parent))
    {
        if (error)
            *error = QString::fromUtf8("Failed to create directory: %1").arg(parent);
        return false;
    }
    return true;
}

//----------------------------------------------

static QString readAllText(QString path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return ProjectWorkspace::decodeText(file.readAll());
}

//----------------------------------------------

static bool confirmIfOutside(Worker *owner, ProjectWorkspace *workspace,
                             QString absolutePath, QString actionText, QString *error)
{
    if (!workspace || workspace->contains(absolutePath))
        return true;
    if (!AppSettings::instance()->outsideFilesControlEnabled())
        return true;
    if (!owner)
    {
        if (error)
            *error = QString::fromUtf8(
                "Path is outside the project directory. User approval is required.");
        return false;
    }
    const QString decision = owner->askPermission(actionText, true);
    if (!decision.startsWith(QString::fromUtf8("approved")))
    {
        if (error)
            *error = QString::fromUtf8("User rejected the change outside the project: %1")
                         .arg(decision);
        return false;
    }
    return true;
}

//----------------------------------------------

CreateFileAgentTool::CreateFileAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                         QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
{
}

//----------------------------------------------

QString CreateFileAgentTool::name() const
{
    return QString::fromUtf8("create_file");
}

//----------------------------------------------

static QJsonObject filesBatchSchema(bool contentRequired, bool includeVerify = false)
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("File path relative to the project directory."));

    QJsonObject content;
    content.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    content.insert(QString::fromUtf8("description"),
                   contentRequired
                       ? QString::fromUtf8("Full UTF-8 text content of the file.")
                       : QString::fromUtf8("Optional initial UTF-8 content."));

    QJsonObject fileItemProps;
    fileItemProps.insert(QString::fromUtf8("path"), path);
    fileItemProps.insert(QString::fromUtf8("content"), content);
    QJsonArray fileItemRequired;
    fileItemRequired.append(QString::fromUtf8("path"));
    if (contentRequired)
        fileItemRequired.append(QString::fromUtf8("content"));
    QJsonObject fileItem;
    fileItem.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    fileItem.insert(QString::fromUtf8("properties"), fileItemProps);
    fileItem.insert(QString::fromUtf8("required"), fileItemRequired);

    QJsonObject files;
    files.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    files.insert(QString::fromUtf8("items"), fileItem);
    files.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Several files (max %1). Prefer this over many separate "
                                   "calls when creating/writing independent files.")
                     .arg(TOOL_LIMIT("write_file", "filesMax")));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("content"), content);
    properties.insert(QString::fromUtf8("files"), files);
    if (includeVerify)
    {
        QJsonObject verify;
        verify.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
        verify.insert(QString::fromUtf8("description"),
                      QString::fromUtf8("After writing, re-read each file from disk and "
                                        "add a verification block: bytes read, SHA-256 match "
                                        "(line endings normalized), actual line endings "
                                        "(LF/CRLF) and count, BOM, first and last line. "
                                        "Default false."));
        properties.insert(QString::fromUtf8("verify"), verify);
    }

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

//----------------------------------------------

static bool collectFileEntries(const QJsonObject &args, bool contentRequired,
                               QList<QPair<QString, QString> > *out, QString *error)
{
    if (!out)
        return false;
    out->clear();
    const QJsonArray filesArr = args.value(QString::fromUtf8("files")).toArray();
    for (int i = 0; i < filesArr.size(); ++i)
    {
        const QJsonObject item = filesArr.at(i).toObject();
        const QString p = item.value(QString::fromUtf8("path")).toString().trimmed();
        if (p.isEmpty())
            continue;
        const QString c = item.value(QString::fromUtf8("content")).toString();
        if (contentRequired && !item.contains(QString::fromUtf8("content")))
        {
            if (error)
                *error = QString::fromUtf8("files[%1]: content is required.").arg(i);
            return false;
        }
        out->append(qMakePair(p, c));
    }
    if (out->isEmpty())
    {
        const QString p = args.value(QString::fromUtf8("path")).toString().trimmed();
        if (p.isEmpty())
        {
            if (error)
                *error = QString::fromUtf8("Provide path+content or files=[{path,content},...].");
            return false;
        }
        if (contentRequired && !args.contains(QString::fromUtf8("content")))
        {
            if (error)
                *error = QString::fromUtf8("content is required.");
            return false;
        }
        out->append(qMakePair(p, args.value(QString::fromUtf8("content")).toString()));
    }
    if (out->size() > TOOL_LIMIT("write_file", "filesMax"))
    {
        if (error)
            *error = QString::fromUtf8("Too many files (%1); max %2 per call.")
                         .arg(out->size()).arg(TOOL_LIMIT("write_file", "filesMax"));
        return false;
    }
    return true;
}

//----------------------------------------------

QString CreateFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Create new file(s) in the project. Prefer files=[{path,content},...] for several "
        "independent files in one call. Single path=/content= still works. Paths outside "
        "need user approval. Put scratch files in ___project___/tmp, not project-root tmp/.");
}

//----------------------------------------------

QJsonObject CreateFileAgentTool::parametersSchema() const
{
    return filesBatchSchema(false);
}

//----------------------------------------------

QString CreateFileAgentTool::createOne(QString relPath, QString content, bool *ok)
{
    QString error;
    if (content.toUtf8().size() > ProjectWorkspace::maxWriteBytes())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Content is too large (limit %1 bytes).")
               .arg(ProjectWorkspace::maxWriteBytes());
    }

    QString absolute;
    if (!_workspace || !_workspace->resolvePath(relPath, false, true, &absolute, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!confirmIfOutside(_owner, _workspace, absolute,
                          QObject::tr("Create file outside the project:\n%1").arg(absolute),
                          &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!claimPathForOwner(_owner, _workspace, absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (QFileInfo(absolute).exists())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("File already exists: %1").arg(relPath);
    }
    if (!ensureParentDir(absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QFile file(absolute);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to create file: %1").arg(file.errorString());
    }
    if (file.write(content.toUtf8()) < 0)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Write error: %1").arg(file.errorString());
    }
    file.close();
    projectFileChanges(_workspace)->noteCreated(absolute, content);
    const QString shown = _workspace->toRelative(absolute);
    if (_owner)
        _owner->noteFileChanged(shown);
    if (ok)
        *ok = true;
    return QString::fromUtf8("Created file: %1 (%2 bytes)")
           .arg(shown)
           .arg(QFileInfo(absolute).size());
}

//----------------------------------------------

QString CreateFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (refuseUntilPlanned(_owner, ok, &error))
        return error;
    if (_owner)
        _owner->noteWorkAction();
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QList<QPair<QString, QString> > entries;
    if (!collectFileEntries(args, false, &entries, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    if (entries.size() == 1)
        return createOne(entries.first().first, entries.first().second, ok);

    QString report;
    int okCount = 0;
    for (int i = 0; i < entries.size(); ++i)
    {
        bool oneOk = false;
        const QString body = createOne(entries.at(i).first, entries.at(i).second, &oneOk);
        if (oneOk)
            ++okCount;
        report += QString::fromUtf8("===== %1 =====\n%2\n")
                      .arg(entries.at(i).first, body);
        if (i + 1 < entries.size())
            report += QChar('\n');
    }
    if (ok)
        *ok = (okCount == entries.size());
    return report;
}

//----------------------------------------------

WriteFileAgentTool::WriteFileAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                       QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
{
}

//----------------------------------------------

QString WriteFileAgentTool::name() const
{
    return QString::fromUtf8("write_file");
}

//----------------------------------------------

QString WriteFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Write or overwrite text file(s) in the project. Prefer files=[{path,content},...] "
        "for several independent files in one call. Single path=/content= still works. "
        "Set verify=true to re-read each written file from disk and append a verification "
        "block: bytes read, SHA-256 match after line-ending normalization, actual line "
        "endings (LF or CRLF) and count, BOM, first and last line. "
        "Paths outside need user approval. Put scratch in ___project___/tmp, not "
        "project-root tmp/.");
}

//----------------------------------------------

QJsonObject WriteFileAgentTool::parametersSchema() const
{
    return filesBatchSchema(true, true);
}

//----------------------------------------------

static QByteArray normalizeWrittenLineEndings(const QByteArray &bytes)
{
    // QIODevice::Text turns every '\n' into CRLF on Windows, so content that
    // already contains CRLF lands on disk as CR CR LF. Collapse any run of
    // '\r' before '\n' (and a lone '\r') to one '\n' on both sides.
    QByteArray out;
    out.reserve(bytes.size());
    for (int i = 0; i < bytes.size(); ++i)
    {
        const char c = bytes.at(i);
        if (c == '\r')
        {
            int j = i;
            while (j < bytes.size() && bytes.at(j) == '\r')
                ++j;
            if (j < bytes.size() && bytes.at(j) == '\n')
            {
                i = j - 1;
                continue;
            }
            out.append('\n');
            i = j - 1;
        }
        else if (c == '\n')
            out.append('\n');
        else
            out.append(c);
    }
    return out;
}

static QString sha256Hex(const QByteArray &bytes)
{
    return QString::fromLatin1(
                QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

static bool hasUtf8Bom(const QByteArray &raw)
{
    return raw.size() >= 3
           && static_cast<unsigned char>(raw.at(0)) == 0xEF
           && static_cast<unsigned char>(raw.at(1)) == 0xBB
           && static_cast<unsigned char>(raw.at(2)) == 0xBF;
}

static QString lineEndingSummary(const QByteArray &raw)
{
    int crlf = 0;
    int lf = 0;
    int cr = 0;
    for (int i = 0; i < raw.size(); ++i)
    {
        const char c = raw.at(i);
        if (c == '\r')
        {
            int j = i;
            while (j < raw.size() && raw.at(j) == '\r')
                ++j;
            if (j < raw.size() && raw.at(j) == '\n')
            {
                ++crlf;
                i = j;
            }
            else
            {
                cr += (j - i);
                i = j - 1;
            }
        }
        else if (c == '\n')
            ++lf;
    }
    QStringList parts;
    if (crlf)
        parts.append(QString::fromUtf8("CRLF (%1)").arg(crlf));
    if (lf)
        parts.append(QString::fromUtf8("LF (%1)").arg(lf));
    if (cr)
        parts.append(QString::fromUtf8("CR (%1)").arg(cr));
    if (parts.isEmpty())
        return QString::fromUtf8("нет");
    return parts.join(QString::fromUtf8(", "));
}

static QString verificationTextLine(const QByteArray &raw, bool first)
{
    QString text = ProjectWorkspace::decodeText(raw);
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);
    text.replace(QString::fromUtf8("\r\n"), QString::fromUtf8("\n"));
    text.replace(QChar('\r'), QChar('\n'));
    QStringList lines = text.split(QChar('\n'));
    while (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    if (lines.isEmpty())
        return QString::fromUtf8("\"\"");
    QString line = first ? lines.first() : lines.last();
    line.replace(QChar('\t'), QChar(' '));
    if (line.size() > 80)
        line = line.left(80) + QString::fromUtf8("…");
    return QString::fromUtf8("\"%1\"").arg(line);
}

static QString contextAroundLine(const QByteArray &raw, int lineNumber)
{
    QString text = ProjectWorkspace::decodeText(raw);
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);
    text.replace(QString::fromUtf8("\r\n"), QString::fromUtf8("\n"));
    text.replace(QChar('\r'), QChar('\n'));
    QStringList lines = text.split(QChar('\n'));
    if (lines.isEmpty())
        return QString();
    const int target = qBound(1, lineNumber, lines.size());
    const int from = qMax(1, target - 1);
    const int to = qMin(lines.size(), target + 1);
    QStringList out;
    for (int i = from; i <= to; ++i)
    {
        QString line = lines.at(i - 1);
        line.replace(QChar('\t'), QChar(' '));
        line.replace(QChar('\r'), QChar(' '));
        if (line.size() > 80)
            line = line.left(80) + QString::fromUtf8("…");
        out.append(QString::fromUtf8("    %1: \"%2\"").arg(i).arg(line));
    }
    return out.join(QString::fromUtf8("\n"));
}

/**
 * @brief Re-read the just written file and build the verify=true report block.
 *        Hashes are compared after normalizing line endings (QIODevice::Text
 *        writes CRLF on Windows). Sets @p verified true only when the file was
 *        read and its SHA-256 matched the written content. When @p contextLine
 *        is positive (replace_in_file), up to three shortened lines around
 *        that line are shown as well.
 */
static QString verificationBlock(const QString &absolutePath, const QString &content,
                                 bool *verified, int contextLine = 0)
{
    if (verified)
        *verified = false;
    QFile file(absolutePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        return QString::fromUtf8(
                    "Проверка записи (verify): провал (FAILED) — "
                    "не удалось перечитать файл с диска: %1")
                .arg(file.errorString());
    }
    const QByteArray raw = file.readAll();
    if (file.error() != QFile::NoError)
    {
        const QString error = file.errorString();
        file.close();
        return QString::fromUtf8(
                    "Проверка записи (verify): провал (FAILED) — "
                    "ошибка чтения файла с диска: %1")
                .arg(error);
    }
    file.close();

    const QByteArray written = content.toUtf8();
    const QString writtenHash = sha256Hex(normalizeWrittenLineEndings(written));
    const QString readHash = sha256Hex(normalizeWrittenLineEndings(raw));
    const bool match = (writtenHash == readHash);

    QStringList lines;
    lines.append(QString::fromUtf8("Проверка записи (verify): %1")
                 .arg(match ? QString::fromUtf8("OK")
                            : QString::fromUtf8("провал (FAILED)")));
    lines.append(QString::fromUtf8("  прочитано с диска: %1 байт").arg(raw.size()));
    if (match)
    {
        lines.append(QString::fromUtf8("  содержимое: совпало (SHA-256 match)"));
        lines.append(QString::fromUtf8(
                         "  SHA-256 (переводы строк нормализованы): %1").arg(readHash));
    }
    else
    {
        lines.append(QString::fromUtf8("  содержимое: не совпало (SHA-256 mismatch)"));
        lines.append(QString::fromUtf8("  SHA-256 записанного: %1").arg(writtenHash));
        lines.append(QString::fromUtf8("  SHA-256 прочитанного: %1").arg(readHash));
    }
    lines.append(QString::fromUtf8("  переводы строк на диске: %1")
                 .arg(lineEndingSummary(raw)));
    lines.append(QString::fromUtf8("  BOM: %1")
                 .arg(hasUtf8Bom(raw) ? QString::fromUtf8("есть (UTF-8)")
                                      : QString::fromUtf8("нет")));
    lines.append(QString::fromUtf8("  первая строка: %1")
                 .arg(verificationTextLine(raw, true)));
    lines.append(QString::fromUtf8("  последняя строка: %1")
                 .arg(verificationTextLine(raw, false)));
    if (contextLine > 0)
    {
        const QString context = contextAroundLine(raw, contextLine);
        if (!context.isEmpty())
        {
            lines.append(QString::fromUtf8("  строки вокруг замены:"));
            lines.append(context);
        }
    }
    if (verified)
        *verified = match;
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

QString WriteFileAgentTool::writeOne(QString relPath, QString content, bool verify, bool *ok)
{
    QString error;
    if (content.toUtf8().size() > ProjectWorkspace::maxWriteBytes())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Content is too large (limit %1 bytes).")
               .arg(ProjectWorkspace::maxWriteBytes());
    }

    QString absolute;
    if (!_workspace || !_workspace->resolvePath(relPath, false, true, &absolute, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!confirmIfOutside(_owner, _workspace, absolute,
                          QObject::tr("Modify file outside the project:\n%1").arg(absolute),
                          &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!claimPathForOwner(_owner, _workspace, absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!ensureParentDir(absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const QString previous = QFileInfo(absolute).exists() ? readAllText(absolute) : QString();
    QFile file(absolute);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to write file: %1").arg(file.errorString());
    }
    if (file.write(content.toUtf8()) < 0)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Write error: %1").arg(file.errorString());
    }
    file.close();
    projectFileChanges(_workspace)->noteWritten(absolute, previous, content);
    const QString shown = _workspace->toRelative(absolute);
    if (_owner)
        _owner->noteFileChanged(shown);
    QString response = QString::fromUtf8("Wrote file: %1 (%2 bytes)")
                           .arg(shown)
                           .arg(QFileInfo(absolute).size());
    if (verify)
    {
        bool verified = false;
        response += QString::fromUtf8("\n")
                    + verificationBlock(absolute, content, &verified);
        if (ok)
            *ok = verified;
    }
    else if (ok)
        *ok = true;
    return response;
}

//----------------------------------------------

ReplaceInFileAgentTool::ReplaceInFileAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                               QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
{
}

//----------------------------------------------

QString ReplaceInFileAgentTool::name() const
{
    return QString::fromUtf8("replace_in_file");
}

//----------------------------------------------

QString ReplaceInFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Replace text in one project file. Use this instead of a python or "
        "PowerShell patch script. Provide either edits=[{old,new},...] for several "
        "replacements in one call, or top-level old and new for one replacement. "
        "With edits, all pairs are applied in order to the text in memory and the "
        "file is written once; if any edit fails (old is missing, old is ambiguous "
        "with replace_all=false, or regex is invalid), the file stays unchanged and "
        "the error names the failing edit by its 1-based number. replace_all, regex "
        "and verify apply to every edit. With edits, the reply lists each edit's "
        "number and changed lines, and verify=true adds one verification block at "
        "the end. path is the file. By default old is an exact "
        "fragment and new is its replacement: old must not be empty, an empty new "
        "deletes the fragment, replace_all defaults to false, and if old occurs "
        "more than once the file is not changed and the call reports how many times "
        "it occurs. With regex=true old is a regular expression instead "
        "(QRegularExpression, Perl syntax, case sensitive): '.' does not match a "
        "newline, write \\n for one; \\w and \\d are ASCII; in a file with CRLF "
        "line ends write \\r?\\n. Then new is a replacement template: \\1...\\9 or "
        "$1...$9 insert capture group 1...9, \\0 or $0 the whole match, \\n and \\t "
        "a newline and a tab, \\\\ a backslash, $$ a dollar sign; an empty new "
        "deletes every match. An invalid expression is reported with its character "
        "offset and the file is not changed. With regex=true and replace_all=false "
        "the call names the lines of several matches. If old is missing, the file "
        "is not changed. Set verify=true to re-read the changed file from disk and "
        "append a verification block: bytes read, SHA-256 match after line-ending "
        "normalization, actual line endings (LF or CRLF) and count, BOM, and one or "
        "two shortened lines around the replacement. A failed check makes the call "
        "unsuccessful.");
}

//----------------------------------------------

QJsonObject ReplaceInFileAgentTool::parametersSchema() const
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("File path relative to the project directory."));

    QJsonObject editOld;
    editOld.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    editOld.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Fragment to find; must not be empty. With "
                                     "regex=true it is a regular expression."));
    QJsonObject editNew;
    editNew.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    editNew.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Replacement text; empty deletes the fragment. "
                                     "With regex=true it is a replacement template: "
                                     "\\1...\\9 or $1...$9 are capture groups, \\n a "
                                     "newline."));
    QJsonObject editProperties;
    editProperties.insert(QString::fromUtf8("old"), editOld);
    editProperties.insert(QString::fromUtf8("new"), editNew);
    QJsonArray editRequired;
    editRequired.append(QString::fromUtf8("old"));
    editRequired.append(QString::fromUtf8("new"));
    QJsonObject editItem;
    editItem.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    editItem.insert(QString::fromUtf8("properties"), editProperties);
    editItem.insert(QString::fromUtf8("required"), editRequired);
    QJsonObject edits;
    edits.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    edits.insert(QString::fromUtf8("items"), editItem);
    edits.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Several replacements for one file, each an object "
                                   "{old, new}. Applied in order to the text in memory and "
                                   "written once; a failed edit leaves the file unchanged "
                                   "and names its edit number. Use either edits or top-level "
                                   "old/new."));

    QJsonObject oldText;
    oldText.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    oldText.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Fragment to find; must not be empty. With "
                                     "regex=true it is a regular expression."));

    QJsonObject newText;
    newText.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    newText.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("Replacement text; empty deletes the fragment. "
                                     "With regex=true it is a replacement template: "
                                     "\\1...\\9 or $1...$9 are capture groups, \\n a "
                                     "newline."));

    QJsonObject replaceAll;
    replaceAll.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    replaceAll.insert(QString::fromUtf8("description"),
                      QString::fromUtf8("Replace every occurrence. Default false."));

    QJsonObject regex;
    regex.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    regex.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Treat old as a regular expression and new as a "
                                   "replacement template. Default false (exact "
                                   "fragment)."));

    QJsonObject verify;
    verify.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    verify.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Re-read the changed file and append one verification "
                                    "block at the end: bytes read, SHA-256 match, line "
                                    "endings, BOM and shortened lines around the replacement. "
                                    "Default false."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("edits"), edits);
    properties.insert(QString::fromUtf8("old"), oldText);
    properties.insert(QString::fromUtf8("new"), newText);
    properties.insert(QString::fromUtf8("replace_all"), replaceAll);
    properties.insert(QString::fromUtf8("regex"), regex);
    properties.insert(QString::fromUtf8("verify"), verify);

    QJsonArray required;
    required.append(QString::fromUtf8("path"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

// Line number (1-based) of a character offset in the text.
static int lineNumberAt(const QString &text, int offset)
{
    int line = 1;
    const int limit = qMin(offset, text.size());
    for (int i = 0; i < limit; ++i)
    {
        if (text.at(i) == QChar('\n'))
            ++line;
    }
    return line;
}

// "3, 7, 12" for the first twelve matches, "..." when there are more.
static QString matchLinesText(const QString &text, const QVector<int> &offsets)
{
    QStringList parts;
    for (int i = 0; i < offsets.size() && i < 12; ++i)
        parts << QString::number(lineNumberAt(text, offsets.at(i)));
    if (offsets.size() > 12)
        parts << QString::fromUtf8("...");
    return parts.join(QString::fromUtf8(", "));
}

// Expands the replacement template of regex mode for one match. Both forms of a
// back reference work: \1...\9 and $1...$9 are capture groups, \0 and $0 the whole
// match. \n, \t and \r are a newline, a tab and a carriage return, \\ a backslash,
// $$ a dollar sign. Any other character after a backslash stands for itself.
static QString expandRegexReplacement(const QString &replacement,
                                      const QRegularExpressionMatch &match)
{
    QString out;
    const int size = replacement.size();
    for (int i = 0; i < size; ++i)
    {
        const QChar c = replacement.at(i);
        if (c == QChar('\\') && i + 1 < size)
        {
            const QChar next = replacement.at(i + 1);
            if (next >= QChar('0') && next <= QChar('9'))
            {
                const int group = next.digitValue();
                out += (group == 0) ? match.captured(0) : match.captured(group);
                ++i;
                continue;
            }
            if (next == QChar('n'))
            {
                out += QChar('\n');
                ++i;
                continue;
            }
            if (next == QChar('t'))
            {
                out += QChar('\t');
                ++i;
                continue;
            }
            if (next == QChar('r'))
            {
                out += QChar('\r');
                ++i;
                continue;
            }
            out += next;
            ++i;
            continue;
        }
        if (c == QChar('$') && i + 1 < size)
        {
            const QChar next = replacement.at(i + 1);
            if (next >= QChar('0') && next <= QChar('9'))
            {
                const int group = next.digitValue();
                out += (group == 0) ? match.captured(0) : match.captured(group);
                ++i;
                continue;
            }
            if (next == QChar('&'))
            {
                out += match.captured(0);
                ++i;
                continue;
            }
            if (next == QChar('$'))
            {
                out += QChar('$');
                ++i;
                continue;
            }
        }
        out += c;
    }
    return out;
}

//----------------------------------------------

struct ReplacementStep
{
    QString updated;
    int     count;
    int     firstLine;
    QString lineList;
};

/**
 * @brief Applies one replacement to text in memory. Does not touch the file.
 *        The messages match the single-replacement messages; callers prefix
 *        them with the edit number when applying an edits array.
 */
static bool applyReplacementToText(const QString &previous, const QString &fragment,
                                   const QString &replacement, bool useRegex,
                                   bool replaceAll, ReplacementStep *result,
                                   QString *error, bool *softFailure)
{
    if (softFailure)
        *softFailure = false;
    if (fragment.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("old is empty.");
        return false;
    }
    if (useRegex)
    {
        QRegularExpression expression(fragment);
        if (!expression.isValid())
        {
            if (error)
                *error = QString::fromUtf8("Invalid regular expression at offset %1: %2")
                        .arg(expression.patternErrorOffset())
                        .arg(expression.errorString());
            return false;
        }
        QVector<int> starts;
        QRegularExpressionMatchIterator scan = expression.globalMatch(previous);
        while (scan.hasNext())
        {
            const QRegularExpressionMatch match = scan.next();
            starts.append(match.capturedStart());
        }
        const int count = starts.size();
        if (count == 0)
        {
            if (error)
                *error = QString::fromUtf8(
                            "No match for the regular expression. File unchanged.");
            if (softFailure)
                *softFailure = true;
            return false;
        }
        if (count > 1 && !replaceAll)
        {
            if (error)
                *error = QString::fromUtf8(
                            "Regular expression occurs %1 times (lines %2). File unchanged. "
                            "Pass a more specific expression, or set replace_all=true.")
                        .arg(count)
                        .arg(matchLinesText(previous, starts));
            if (softFailure)
                *softFailure = true;
            return false;
        }
        const bool crlf = previous.contains(QString::fromUtf8("\r\n"));
        QString updated;
        int last = 0;
        QRegularExpressionMatchIterator it = expression.globalMatch(previous);
        while (it.hasNext())
        {
            const QRegularExpressionMatch match = it.next();
            updated += previous.mid(last, match.capturedStart() - last);
            QString piece = expandRegexReplacement(replacement, match);
            if (crlf)
                piece.replace(QChar('\n'), QString::fromUtf8("\r\n"));
            updated += piece;
            last = match.capturedEnd();
        }
        updated += previous.mid(last);
        if (result)
        {
            result->updated = updated;
            result->count = count;
            result->firstLine = lineNumberAt(previous, starts.first());
            result->lineList = matchLinesText(previous, starts);
        }
        return true;
    }

    QString needle = fragment;
    QString repl = replacement;
    QVector<int> starts;
    int from = 0;
    while (from <= previous.size() - needle.size())
    {
        const int at = previous.indexOf(needle, from);
        if (at < 0)
            break;
        starts.append(at);
        from = at + needle.size();
    }
    if (starts.isEmpty() && needle.contains(QChar('\n'))
        && previous.contains(QString::fromUtf8("\r\n")))
    {
        needle.replace(QChar('\n'), QString::fromUtf8("\r\n"));
        repl.replace(QChar('\n'), QString::fromUtf8("\r\n"));
        from = 0;
        while (from <= previous.size() - needle.size())
        {
            const int at = previous.indexOf(needle, from);
            if (at < 0)
                break;
            starts.append(at);
            from = at + needle.size();
        }
    }
    const int count = starts.size();
    if (count == 0)
    {
        if (error)
            *error = QString::fromUtf8("Fragment not found. File unchanged.");
        if (softFailure)
            *softFailure = true;
        return false;
    }
    if (count > 1 && !replaceAll)
    {
        if (error)
            *error = QString::fromUtf8(
                        "Fragment occurs %1 times. File unchanged. "
                        "Pass a longer old fragment, or set replace_all=true.")
                    .arg(count);
        if (softFailure)
            *softFailure = true;
        return false;
    }
    QString updated = previous;
    updated.replace(needle, repl);
    if (result)
    {
        result->updated = updated;
        result->count = count;
        result->firstLine = lineNumberAt(previous, starts.first());
        result->lineList = matchLinesText(previous, starts);
    }
    return true;
}

//----------------------------------------------

QString ReplaceInFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QString error;
    if (refuseUntilPlanned(_owner, ok, &error))
        return error;
    if (_owner)
        _owner->noteWorkAction();

    QJsonObject args;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const QString relPath = args.value(QString::fromUtf8("path")).toString().trimmed();
    const bool replaceAll = args.value(QString::fromUtf8("replace_all")).toBool(false);
    const bool useRegex = args.value(QString::fromUtf8("regex")).toBool(false);
    const bool verify = args.value(QString::fromUtf8("verify")).toBool(false);
    if (relPath.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("path is empty.");
    }

    struct EditText
    {
        QString oldText;
        QString newText;
    };
    QList<EditText> editTexts;
    bool editsMode = false;
    QString fragment;
    QString replacement;
    if (args.contains(QString::fromUtf8("edits")))
    {
        const QJsonValue editsValue = args.value(QString::fromUtf8("edits"));
        if (!editsValue.isArray())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("edits must be an array of {old, new} objects.");
        }
        const QJsonArray array = editsValue.toArray();
        if (array.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("edits is empty.");
        }
        if (!args.value(QString::fromUtf8("old")).toString().isEmpty()
            || args.contains(QString::fromUtf8("new")))
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Provide either edits or old/new, not both.");
        }
        for (int i = 0; i < array.size(); ++i)
        {
            const QJsonValue value = array.at(i);
            if (!value.isObject())
            {
                if (ok)
                    *ok = false;
                return QString::fromUtf8("Edit %1: expected an object with old and new.")
                        .arg(i + 1);
            }
            const QJsonObject item = value.toObject();
            const bool oldOk = item.contains(QString::fromUtf8("old"))
                    && item.value(QString::fromUtf8("old")).isString();
            const bool newOk = !item.contains(QString::fromUtf8("new"))
                    || item.value(QString::fromUtf8("new")).isString();
            if (!oldOk || !newOk)
            {
                if (ok)
                    *ok = false;
                return QString::fromUtf8("Edit %1: old and new must be strings.")
                        .arg(i + 1);
            }
            EditText edit;
            edit.oldText = item.value(QString::fromUtf8("old")).toString();
            edit.newText = item.value(QString::fromUtf8("new")).toString();
            if (edit.oldText.isEmpty())
            {
                if (ok)
                    *ok = false;
                return QString::fromUtf8("Edit %1: old is empty.").arg(i + 1);
            }
            editTexts.append(edit);
        }
        editsMode = true;
    }
    else
    {
        fragment = args.value(QString::fromUtf8("old")).toString();
        replacement = args.value(QString::fromUtf8("new")).toString();
        if (fragment.isEmpty())
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("old is empty.");
        }
    }

    QString absolute;
    if (!_workspace || !_workspace->resolvePath(relPath, true, false, &absolute, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!confirmIfOutside(_owner, _workspace, absolute,
                          QObject::tr("Modify file outside the project:\n%1").arg(absolute),
                          &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!claimPathForOwner(_owner, _workspace, absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QFile file(absolute);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to read file: %1").arg(file.errorString());
    }
    const QByteArray raw = file.readAll();
    file.close();
    if (raw.contains('\0'))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("File looks binary.");
    }

    const QString previous = ProjectWorkspace::decodeText(raw);
    QString updated;
    int count = 0;
    int firstMatchLine = 0;
    QStringList editReports;
    if (editsMode)
    {
        updated = previous;
        for (int i = 0; i < editTexts.size(); ++i)
        {
            ReplacementStep step;
            QString stepError;
            bool softFailure = false;
            if (!applyReplacementToText(updated, editTexts.at(i).oldText,
                                        editTexts.at(i).newText, useRegex,
                                        replaceAll, &step, &stepError, &softFailure))
            {
                Q_UNUSED(softFailure);
                if (ok)
                    *ok = false;
                QString message = QString::fromUtf8("Edit %1: %2")
                                      .arg(i + 1).arg(stepError);
                if (!message.contains(QString::fromUtf8("File unchanged.")))
                    message += QString::fromUtf8(" File unchanged.");
                return message;
            }
            if (i == 0)
                firstMatchLine = step.firstLine;
            editReports.append(QString::fromUtf8("Edit %1: %2 occurrence(s), lines %3")
                                   .arg(i + 1).arg(step.count).arg(step.lineList));
            updated = step.updated;
            count += step.count;
        }
    }
    else
    {
        ReplacementStep step;
        QString stepError;
        bool softFailure = false;
        if (!applyReplacementToText(previous, fragment, replacement, useRegex,
                                    replaceAll, &step, &stepError, &softFailure))
        {
            if (ok)
                *ok = softFailure;
            return stepError;
        }
        updated = step.updated;
        count = step.count;
        firstMatchLine = step.firstLine;
    }
    if (updated.toUtf8().size() > ProjectWorkspace::maxWriteBytes())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Content is too large (limit %1 bytes).")
            .arg(ProjectWorkspace::maxWriteBytes());
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to write file: %1").arg(file.errorString());
    }
    if (file.write(updated.toUtf8()) < 0)
    {
        file.close();
        if (ok)
            *ok = false;
        return QString::fromUtf8("Write error: %1").arg(file.errorString());
    }
    file.close();

    projectFileChanges(_workspace)->noteWritten(absolute, previous, updated);
    const QString shown = _workspace->toRelative(absolute);
    if (_owner)
        _owner->noteFileChanged(shown);
    QString response;
    if (editsMode)
    {
        response = QString::fromUtf8("Replaced %1 edit(s) in %2.")
                       .arg(editTexts.size())
                       .arg(shown);
        foreach (const QString &line, editReports)
            response += QString::fromUtf8("\n") + line;
    }
    else
    {
        response = QString::fromUtf8("Replaced %1 occurrence(s) in %2.")
                       .arg(count)
                       .arg(shown);
    }
    if (verify)
    {
        bool verified = false;
        response += QString::fromUtf8("\n")
                    + verificationBlock(absolute, updated, &verified, firstMatchLine);
        if (ok)
            *ok = verified;
    }
    else if (ok)
        *ok = true;
    return response;
}

//----------------------------------------------

QString WriteFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (refuseUntilPlanned(_owner, ok, &error))
        return error;
    if (_owner)
        _owner->noteWorkAction();
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QList<QPair<QString, QString> > entries;
    if (!collectFileEntries(args, true, &entries, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const bool verify = args.value(QString::fromUtf8("verify")).toBool(false);
    if (entries.size() == 1)
        return writeOne(entries.first().first, entries.first().second, verify, ok);

    QString report;
    int okCount = 0;
    for (int i = 0; i < entries.size(); ++i)
    {
        bool oneOk = false;
        const QString body = writeOne(entries.at(i).first, entries.at(i).second, verify, &oneOk);
        if (oneOk)
            ++okCount;
        report += QString::fromUtf8("===== %1 =====\n%2\n")
                      .arg(entries.at(i).first, body);
        if (i + 1 < entries.size())
            report += QChar('\n');
    }
    if (ok)
        *ok = (okCount == entries.size());
    return report;
}

//----------------------------------------------

ReadFileAgentTool::ReadFileAgentTool(ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
{
}

//----------------------------------------------

QString ReadFileAgentTool::name() const
{
    return QString::fromUtf8("read_file");
}

//----------------------------------------------

QString ReadFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Read project text file(s) (~%1 KB/file, ~%2 KB/call). Prefer paths=[...] for several "
        "independent files. Single path= still works. Use offset (1-based line) and limit to "
        "continue a long file — truncated replies include a ready continuation call. "
        "Each file body is tagged [[filectx id=fcN ...]]. FILE_DROP removes a body only "
        "when the program setting to drop large files is on and that body is at least "
        "the configured size. Smaller bodies stay even if you list them. "
        "mode=outline gives declarations with line ranges instead of the text; symbol=NAME "
        "gives only the body of one function, method or class; since=HASH gives only what "
        "changed since your previous call of that file.")
        .arg(TOOL_LIMIT("read_file", "chunkChars") / 1024)
        .arg(TOOL_LIMIT("read_file", "callChars") / 1024);
}

//----------------------------------------------

QJsonObject ReadFileAgentTool::parametersSchema() const
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("One file path relative to the project directory."));

    QJsonObject paths;
    paths.insert(QString::fromUtf8("type"), QString::fromUtf8("array"));
    QJsonObject pathItem;
    pathItem.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    paths.insert(QString::fromUtf8("items"), pathItem);
    paths.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Several relative paths to read in one call (max %1). "
                                   "Prefer this over many separate read_file calls.")
                     .arg(TOOL_LIMIT("read_file", "pathsMax")));

    QJsonObject offset;
    offset.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    offset.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("First line to return, 1-based. Default 1. "
                                    "Applies to path= or to every entry in paths=."));

    QJsonObject limit;
    limit.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    limit.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Maximum number of lines to return per file. "
                                   "Default: as many as fit in one chunk."));

    QJsonObject mode;
    mode.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    mode.insert(QString::fromUtf8("description"),
                QString::fromUtf8("full (default) returns the text; outline returns the "
                                  "declarations with line ranges instead of the text."));

    QJsonObject symbol;
    symbol.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    symbol.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Function, method or class name, optionally as "
                                    "Class::Name. Returns only its body with line numbers. "
                                    "Needs exactly one path."));

    QJsonObject since;
    since.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    since.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("Hash from the previous answer for this file: only the "
                                   "changed lines come back, or unchanged, hash=..."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("paths"), paths);
    properties.insert(QString::fromUtf8("offset"), offset);
    properties.insert(QString::fromUtf8("limit"), limit);
    properties.insert(QString::fromUtf8("mode"), mode);
    properties.insert(QString::fromUtf8("symbol"), symbol);
    properties.insert(QString::fromUtf8("since"), since);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

//----------------------------------------------

QString ReadFileAgentTool::readOne(QString relPath, int offset, int limit, bool *ok) const
{
    QString absolute;
    QString error;
    if (!_workspace || !_workspace->resolvePath(relPath, true, false, &absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QFile file(absolute);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to read file: %1").arg(file.errorString());
    }

    const qint64 size = file.size();
    if (size > ProjectWorkspace::maxReadBytes())
    {
        file.close();
        if (ok)
            *ok = false;
        return QString::fromUtf8(
            "File is too large to read as text (%1 bytes, limit %2). "
            "Use search_files or find_in_files for a substring or a regex.")
            .arg(size)
            .arg(ProjectWorkspace::maxReadBytes());
    }
    const QString text = ProjectWorkspace::decodeText(file.readAll());
    file.close();

    // Chunks with a ready continuation command: the model must not reread the whole
    // file. One next read_file with an offset restores the tail.
    const int startOffset = qMax(1, offset);
    const int lineLimit = qMax(0, limit);
    const QStringList lines = text.split(QChar('\n'));
    const int total = lines.size();
    const int start = startOffset - 1;
    if (start >= total)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("offset %1 is beyond the end: the file has %2 lines.")
            .arg(startOffset)
            .arg(total);
    }

    const int chunkBudget = ProjectWorkspace::maxReadChunkChars();
    QString body;
    int end = start;
    while (end < total)
    {
        if (lineLimit > 0 && end - start >= lineLimit)
            break;
        const QString &line = lines.at(end);
        if (end > start && body.size() + line.size() + 1 > chunkBudget)
            break;
        if (end > start)
            body += QChar('\n');
        if (line.size() > chunkBudget)
            body += line.left(chunkBudget) + QString::fromUtf8("...[line clipped]");
        else
            body += line;
        ++end;
    }

    if (ok)
        *ok = true;

    const QString digest = QString::number(qHash(body), 16);
    const QString fileId = nextFileContextId();
    const QString openTag = QString::fromUtf8("[[filectx id=%1 path=%2 lines=%3-%4]]\n")
                                .arg(fileId, relPath)
                                .arg(start + 1)
                                .arg(end);
    const QString closeTag = QString::fromUtf8("\n[[/filectx]]");
    if (start == 0 && end >= total)
    {
        QString full = openTag;
        full += QString::fromUtf8("[path=%1 lines=1-%2 of %2 digest=%3]\n")
                    .arg(relPath)
                    .arg(total)
                    .arg(digest);
        full += body;
        full += closeTag;
        return full;
    }

    QString result = openTag;
    result += QString::fromUtf8("[path=%1 lines=%2-%3 of %4 digest=%5]\n")
                  .arg(relPath)
                  .arg(start + 1)
                  .arg(end)
                  .arg(total)
                  .arg(digest);
    result += body;
    if (end < total)
    {
        result += QString::fromUtf8(
                      "\n... [%1 more lines]\n"
                      "Continue with ONE call (do not re-read from line 1):\n"
                      "read_file path=\"%2\" offset=%3")
                      .arg(total - end)
                      .arg(relPath)
                      .arg(end + 1);
    }
    result += closeTag;
    return result;
}

//----------------------------------------------

//----------------------------------------------
// Helpers behind the read_file modes: outline, symbol and since.

#include <QCryptographicHash>
#include <QDateTime>
#include <QHash>
#include <QPair>
#include <QRegularExpression>

namespace {

QString navClipText(const QString &text, int maxChars)
{
    if (maxChars <= 0 || text.size() <= maxChars)
        return text;
    return text.left(maxChars - 3) + QString::fromUtf8("...");
}

/** Line where the block opened at startLine closes, by brace balance. */
int navBlockEnd(const QStringList &lines, int startLine)
{
    int depth = 0;
    bool opened = false;
    for (int i = startLine; i < lines.size(); ++i)
    {
        const QString line = lines.at(i);
        for (int j = 0; j < line.size(); ++j)
        {
            const QChar c = line.at(j);
            if (c == QChar('{'))
            {
                ++depth;
                opened = true;
            }
            else if (c == QChar('}'))
            {
                --depth;
                if (opened && depth <= 0)
                    return i;
            }
        }
    }
    return lines.size() - 1;
}

QString navNumbered(const QStringList &lines, int from, int to)
{
    QStringList out;
    for (int i = from; i <= to && i < lines.size(); ++i)
        out.append(QString::fromUtf8("%1: %2").arg(i + 1).arg(lines.at(i)));
    return out.join(QString::fromUtf8("\n"));
}

QStringList navCppOutline(const QStringList &lines, int maxLines)
{
    QStringList out;
    const QRegularExpression reClass(
        QString::fromUtf8("^\\s*(?:class|struct)\\s+([A-Za-z_][A-Za-z0-9_]*).*$"));
    const QRegularExpression reNamespace(
        QString::fromUtf8("^\\s*namespace\\s+([A-Za-z_][A-Za-z0-9_]*).*$"));
    const QRegularExpression reFunc(
        QString::fromUtf8("^([A-Za-z_][A-Za-z0-9_:<>,\\* &]*?[\\*& ])"
                          "([A-Za-z_][A-Za-z0-9_]*(?:::[A-Za-z_][A-Za-z0-9_]*)?)"
                          "\\s*\\([^;]*$"));
    for (int i = 0; i < lines.size() && out.size() < maxLines; ++i)
    {
        const QString line = lines.at(i);
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QString::fromUtf8("//"))
            || trimmed.startsWith(QString::fromUtf8("#")))
            continue;
        QRegularExpressionMatch match = reClass.match(line);
        if (match.hasMatch())
        {
            out.append(QString::fromUtf8("%1-%2 class %3")
                           .arg(i + 1).arg(navBlockEnd(lines, i) + 1)
                           .arg(match.captured(1)));
            continue;
        }
        match = reNamespace.match(line);
        if (match.hasMatch())
        {
            out.append(QString::fromUtf8("%1 namespace %2")
                           .arg(i + 1).arg(match.captured(1)));
            continue;
        }
        match = reFunc.match(line);
        if (match.hasMatch())
        {
            out.append(QString::fromUtf8("%1-%2 %3()")
                           .arg(i + 1).arg(navBlockEnd(lines, i) + 1)
                           .arg(match.captured(2)));
        }
    }
    return out;
}

QStringList navMdOutline(const QStringList &lines, int maxLines)
{
    QStringList out;
    const QRegularExpression reHead(QString::fromUtf8("^(#{1,6})\\s+(.+)$"));
    for (int i = 0; i < lines.size() && out.size() < maxLines; ++i)
    {
        const QRegularExpressionMatch match = reHead.match(lines.at(i));
        if (!match.hasMatch())
            continue;
        out.append(QString::fromUtf8("%1 %2 %3")
                       .arg(i + 1).arg(match.captured(1), match.captured(2).trimmed()));
    }
    return out;
}

QStringList navJsonOutline(const QString &text)
{
    QStringList out;
    const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8());
    if (doc.isObject())
    {
        const QStringList keys = doc.object().keys();
        for (int i = 0; i < keys.size(); ++i)
            out.append(QString::fromUtf8("key %1").arg(keys.at(i)));
        return out;
    }
    if (doc.isArray())
    {
        const QJsonArray array = doc.array();
        out.append(QString::fromUtf8("array of %1 items").arg(array.size()));
        if (!array.isEmpty() && array.at(0).isObject())
        {
            const QStringList keys = array.at(0).toObject().keys();
            for (int i = 0; i < keys.size(); ++i)
                out.append(QString::fromUtf8("key %1").arg(keys.at(i)));
        }
        return out;
    }
    out.append(QString::fromUtf8("not valid JSON"));
    return out;
}

QStringList navPlainOutline(const QString &text, const QStringList &lines, int maxLines)
{
    QStringList out;
    out.append(QString::fromUtf8("%1 lines, %2 chars")
                   .arg(lines.size()).arg(text.size()));
    const int head = qMin(3, lines.size());
    for (int i = 0; i < head && out.size() < maxLines; ++i)
        out.append(QString::fromUtf8("%1: %2").arg(i + 1).arg(lines.at(i)));
    out.append(QString::fromUtf8("..."));
    const int tail = qMax(lines.size() - 3, head);
    for (int i = tail; i < lines.size() && out.size() < maxLines; ++i)
        out.append(QString::fromUtf8("%1: %2").arg(i + 1).arg(lines.at(i)));
    return out;
}

bool navReadAll(ProjectWorkspace *workspace, const QString &rel, QString *text, QString *error)
{
    QString absolute;
    if (!workspace || !workspace->resolvePath(rel, true, false, &absolute, error, true))
        return false;
    QFile file(absolute);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = QString::fromUtf8("cannot open file: %1").arg(rel);
        return false;
    }
    *text = QString::fromUtf8(file.readAll());
    return true;
}

QString navOutlineOne(ProjectWorkspace *workspace, const QString &rel, QString *error)
{
    QString text;
    if (!navReadAll(workspace, rel, &text, error))
        return QString();
    const QStringList lines = text.split(QChar('\n'));
    const QString lower = rel.toLower();
    QStringList body;
    QString kind;
    if (lower.endsWith(QString::fromUtf8(".cpp")) || lower.endsWith(QString::fromUtf8(".h")))
    {
        kind = QString::fromUtf8("cpp");
        body = navCppOutline(lines, 80);
    }
    else if (lower.endsWith(QString::fromUtf8(".md")))
    {
        kind = QString::fromUtf8("md");
        body = navMdOutline(lines, 80);
    }
    else if (lower.endsWith(QString::fromUtf8(".json")))
    {
        kind = QString::fromUtf8("json");
        body = navJsonOutline(text);
    }
    else
    {
        kind = QString::fromUtf8("text");
        body = navPlainOutline(text, lines, 80);
    }
    QString content = body.join(QString::fromUtf8("\n"));
    if (content.trimmed().isEmpty())
        content = QString::fromUtf8("(no declarations found)");
    return QString::fromUtf8("===== %1 (%2, %3 lines) =====\n%4")
        .arg(rel, kind).arg(lines.size()).arg(content);
}

QString navOutlineFiles(ProjectWorkspace *workspace, const QStringList &paths, bool *ok)
{
    QString report;
    int good = 0;
    const int budget = ProjectWorkspace::maxReadCallChars();
    for (int i = 0; i < paths.size(); ++i)
    {
        QString error;
        const QString block = navOutlineOne(workspace, paths.at(i), &error);
        const QString chunk = block.isEmpty()
            ? QString::fromUtf8("===== %1 =====\n%2").arg(paths.at(i), error)
            : block;
        if (!block.isEmpty())
            ++good;
        if (report.size() + chunk.size() > budget && !report.isEmpty())
        {
            report += QString::fromUtf8(
                "\n[call budget exhausted; remaining paths not outlined]\n");
            break;
        }
        report += chunk;
        if (i + 1 < paths.size())
            report += QChar('\n');
    }
    if (ok)
        *ok = (good == paths.size());
    return report;
}

QString navSymbolText(ProjectWorkspace *workspace, const QString &rel,
                      const QString &symbol, bool *ok)
{
    QString text;
    QString error;
    if (!navReadAll(workspace, rel, &text, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QStringList lines = text.split(QChar('\n'));

    QString shortName = symbol;
    const int separator = shortName.lastIndexOf(QString::fromUtf8("::"));
    if (separator >= 0)
        shortName = shortName.mid(separator + 2);
    const QRegularExpression reName(
        QString::fromUtf8("(^|[^A-Za-z0-9_])") + QRegularExpression::escape(shortName)
        + QString::fromUtf8("\\s*\\("));

    QStringList blocks;
    int found = 0;
    int total = 0;
    for (int i = 0; i < lines.size(); ++i)
    {
        const QString trimmed = lines.at(i).trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QString::fromUtf8("//")))
            continue;
        if (!reName.match(lines.at(i)).hasMatch())
            continue;
        if (separator >= 0 && !lines.at(i).contains(symbol.left(separator)))
            continue;
        int open = -1;
        for (int j = i; j < lines.size() && j <= i + 6; ++j)
        {
            if (lines.at(j).contains(QChar('{')))
            {
                open = j;
                break;
            }
            if (lines.at(j).contains(QChar(';')))
                break;
        }
        ++found;
        if (open < 0)
        {
            blocks.append(QString::fromUtf8("%1: %2 (declaration only)")
                              .arg(i + 1).arg(trimmed));
            continue;
        }
        const int close = navBlockEnd(lines, open);
        const QString body = navNumbered(lines, i, close);
        total += body.size();
        blocks.append(body);
        if (total >= ProjectWorkspace::maxReadChunkChars())
        {
            blocks.append(QString::fromUtf8("... %1 more lines cut by the size limit")
                              .arg(qMax(0, close - i + 1)));
            break;
        }
    }

    if (found == 0)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("symbol not found: %1\n%2")
            .arg(symbol, navCppOutline(lines, 10).join(QString::fromUtf8("\n")));
    }
    if (ok)
        *ok = true;
    return navClipText(blocks.join(QString::fromUtf8("\n---\n")),
                       ProjectWorkspace::maxReadChunkChars());
}

QHash<QString, QPair<qint64, QString> > &navSinceStore()
{
    static QHash<QString, QPair<qint64, QString> > store;
    return store;
}

QString navSinceText(ProjectWorkspace *workspace, const QString &rel,
                     const QString &since, bool *ok)
{
    Q_UNUSED(since);
    QString absolute;
    QString error;
    if (!workspace || !workspace->resolvePath(rel, true, false, &absolute, &error, true))
    {
        if (ok)
            *ok = false;
        return error.trimmed().isEmpty()
            ? QString::fromUtf8("no such file in the project: %1").arg(rel)
            : error;
    }
    QString text;
    if (!navReadAll(workspace, rel, &text, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString hash = QString::fromUtf8(
        QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Md5)
            .toHex().left(12));
    QHash<QString, QPair<qint64, QString> > &store = navSinceStore();
    const QString previous = store.value(absolute).second;
    store.insert(absolute, qMakePair(QFileInfo(absolute).lastModified().toMSecsSinceEpoch(),
                                     text));
    const QStringList now = text.split(QChar('\n'));

    if (previous.isEmpty())
    {
        const int shown = qMin(200, now.size());
        if (ok)
            *ok = true;
        return navClipText(QString::fromUtf8("first call, hash=%1, %2 lines, showing %3\n")
                               .arg(hash).arg(now.size()).arg(shown)
                           + navNumbered(now, 0, shown - 1), 4000);
    }
    if (previous == text)
    {
        if (ok)
            *ok = true;
        return QString::fromUtf8("unchanged, hash=%1").arg(hash);
    }

    const QStringList before = previous.split(QChar('\n'));
    int head = 0;
    while (head < before.size() && head < now.size() && before.at(head) == now.at(head))
        ++head;
    int tailBefore = before.size() - 1;
    int tailNow = now.size() - 1;
    while (tailBefore >= head && tailNow >= head && before.at(tailBefore) == now.at(tailNow))
    {
        --tailBefore;
        --tailNow;
    }
    const int from = qMin(head, now.size() - 1);
    const int to = qMax(from, tailNow);
    if (ok)
        *ok = true;
    return navClipText(QString::fromUtf8("changed: -%1 +%2 lines, hash=%3\n")
                           .arg(qMax(0, tailBefore - head + 1))
                           .arg(qMax(0, to - from + 1))
                           .arg(hash)
                       + navNumbered(now, from, to), 4000);
}

} // namespace

//----------------------------------------------

QString ReadFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const int offset = qMax(1, args.value(QString::fromUtf8("offset")).toInt(1));
    const int limit = qMax(0, args.value(QString::fromUtf8("limit")).toInt(0));

    QStringList relPaths;
    const QJsonArray pathsArr = args.value(QString::fromUtf8("paths")).toArray();
    for (int i = 0; i < pathsArr.size(); ++i)
    {
        const QString p = pathsArr.at(i).toString().trimmed();
        if (!p.isEmpty())
            relPaths.append(p);
    }
    if (relPaths.isEmpty())
    {
        const QString single = args.value(QString::fromUtf8("path")).toString().trimmed();
        if (!single.isEmpty())
            relPaths.append(single);
    }

    if (relPaths.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Provide path or paths=[...].");
    }
    if (relPaths.size() > 32)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Too many paths (%1); max %2 per read_file call.")
            .arg(relPaths.size()).arg(TOOL_LIMIT("read_file", "pathsMax"));
    }

    // Opening an item of the knowledge base means the item is in use:
    // the store stamps it with the current user-request counter, which keeps it alive.
    foreach (const QString &rel, relPaths)
    {
        QString absolute;
        QString pathError;
        if (_workspace
            && _workspace->resolvePath(rel, false, false, &absolute, &pathError, true))
            projectKnowledge(_workspace)->markSeenByPath(absolute);
    }

    const QString mode = args.value(QString::fromUtf8("mode")).toString().trimmed().toLower();
    const QString symbol = args.value(QString::fromUtf8("symbol")).toString().trimmed();
    const QString since = args.value(QString::fromUtf8("since")).toString().trimmed();

    if (!symbol.isEmpty() && !since.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Use either symbol= or since=, not both.");
    }
    if (mode == QString::fromUtf8("outline") && (!symbol.isEmpty() || !since.isEmpty()))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("mode=outline cannot be combined with symbol= or since=.");
    }
    if (mode == QString::fromUtf8("outline"))
        return navOutlineFiles(_workspace, relPaths, ok);
    if (!symbol.isEmpty())
    {
        if (relPaths.size() != 1)
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("symbol= needs exactly one path, got %1.")
                .arg(relPaths.size());
        }
        return navSymbolText(_workspace, relPaths.first(), symbol, ok);
    }
    if (!since.isEmpty())
    {
        if (relPaths.size() != 1)
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("since= needs exactly one path, got %1.")
                .arg(relPaths.size());
        }
        return navSinceText(_workspace, relPaths.first(), since, ok);
    }

    if (relPaths.size() == 1)
        return readOne(relPaths.first(), offset, limit, ok);

    QString report;
    int okCount = 0;
    const int callBudget = ProjectWorkspace::maxReadCallChars();
    for (int i = 0; i < relPaths.size(); ++i)
    {
        if (report.size() >= callBudget)
        {
            report += QString::fromUtf8(
                          "\n[call budget exhausted; remaining paths not read]\n");
            for (int j = i; j < relPaths.size(); ++j)
            {
                report += QString::fromUtf8(
                              "Continue with ONE call: read_file path=\"%1\" offset=1\n")
                              .arg(relPaths.at(j));
            }
            break;
        }
        bool oneOk = false;
        const QString body = readOne(relPaths.at(i), offset, limit, &oneOk);
        if (oneOk)
            ++okCount;
        QString chunk = QString::fromUtf8("===== %1 =====\n%2\n")
                            .arg(relPaths.at(i), body);
        if (report.size() + chunk.size() > callBudget && !report.isEmpty())
        {
            report += QString::fromUtf8(
                          "\n[call budget exhausted; remaining paths not read]\n");
            for (int j = i; j < relPaths.size(); ++j)
            {
                report += QString::fromUtf8(
                              "Continue with ONE call: read_file path=\"%1\" offset=1\n")
                              .arg(relPaths.at(j));
            }
            break;
        }
        report += chunk;
        if (i + 1 < relPaths.size())
            report += QChar('\n');
    }
    if (ok)
        *ok = (okCount == relPaths.size());
    return report;
}

//----------------------------------------------

DeleteFileAgentTool::DeleteFileAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                         QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
{
}

//----------------------------------------------

QString DeleteFileAgentTool::name() const
{
    return QString::fromUtf8("delete_file");
}

//----------------------------------------------

QString DeleteFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Delete a file (not a directory). Paths outside need user approval.");
}

//----------------------------------------------

QJsonObject DeleteFileAgentTool::parametersSchema() const
{
    return pathOnlySchema();
}

//----------------------------------------------

QString DeleteFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (refuseUntilPlanned(_owner, ok, &error))
        return error;
    if (_owner)
        _owner->noteWorkAction();
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const QString rel = args.value(QString::fromUtf8("path")).toString();
    QString absolute;
    if (!_workspace || !_workspace->resolvePath(rel, true, false, &absolute, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!confirmIfOutside(_owner, _workspace, absolute,
                          QObject::tr("Delete file outside the project:\n%1").arg(absolute),
                          &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!claimPathForOwner(_owner, _workspace, absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QFile file(absolute);
    if (!file.remove())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to delete file: %1").arg(file.errorString());
    }
    projectFileChanges(_workspace)->noteDeleted(absolute);
    if (_owner)
        _owner->noteFileChanged(rel);
    if (ok)
        *ok = true;
    return QString::fromUtf8("Deleted file: %1").arg(rel);
}

//----------------------------------------------

RenameFileAgentTool::RenameFileAgentTool(ProjectWorkspace *workspace, Worker *owner,
                                         QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
    , _owner(owner)
{
}

//----------------------------------------------

QString RenameFileAgentTool::name() const
{
    return QString::fromUtf8("rename_file");
}

//----------------------------------------------

QString RenameFileAgentTool::description() const
{
    return QString::fromUtf8(
        "Rename or move a file. Does not overwrite. Directories cannot be renamed.");
}

//----------------------------------------------

QJsonObject RenameFileAgentTool::parametersSchema() const
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Current file path relative to the project directory."));

    QJsonObject newPath;
    newPath.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    newPath.insert(QString::fromUtf8("description"),
                   QString::fromUtf8("New file path relative to the project directory."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("new_path"), newPath);

    QJsonArray required;
    required.append(QString::fromUtf8("path"));
    required.append(QString::fromUtf8("new_path"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

//----------------------------------------------

QString RenameFileAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (refuseUntilPlanned(_owner, ok, &error))
        return error;
    if (_owner)
        _owner->noteWorkAction();
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    const QString fromRel = args.value(QString::fromUtf8("path")).toString();
    const QString toRel = args.value(QString::fromUtf8("new_path")).toString();

    QString fromAbs;
    if (!_workspace || !_workspace->resolvePath(fromRel, true, false, &fromAbs, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QString toAbs;
    if (!_workspace->resolvePath(toRel, false, true, &toAbs, &error, true))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!confirmIfOutside(_owner, _workspace, fromAbs,
                          QObject::tr("Rename or move outside the project:\n%1\n→ %2")
                              .arg(fromAbs, toAbs),
                          &error)
        || !confirmIfOutside(_owner, _workspace, toAbs,
                             QObject::tr("Create file outside the project:\n%1").arg(toAbs),
                             &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!claimPathForOwner(_owner, _workspace, fromAbs, &error)
        || !claimPathForOwner(_owner, _workspace, toAbs, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (QFileInfo(toAbs).exists())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Destination already exists: %1").arg(toRel);
    }
    if (!ensureParentDir(toAbs, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    if (!QFile::rename(fromAbs, toAbs))
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Failed to rename %1 to %2").arg(fromRel, toRel);
    }
    projectFileChanges(_workspace)->noteRenamed(fromAbs, toAbs);
    if (_owner)
    {
        _owner->noteFileChanged(fromRel);
        _owner->noteFileChanged(toRel);
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8("Renamed file: %1 -> %2").arg(fromRel, toRel);
}

//----------------------------------------------

ListDirectoryAgentTool::ListDirectoryAgentTool(ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _workspace(workspace)
{
}

//----------------------------------------------

QString ListDirectoryAgentTool::name() const
{
    return QString::fromUtf8("list_directory");
}

//----------------------------------------------

QString ListDirectoryAgentTool::description() const
{
    return QString::fromUtf8(
        "Shows the project directory tree as text: two spaces per level, a slash after a "
        "folder, a human readable size after a file. depth %1 to %2 (default %1), at most %4 "
        "entries, and an optional glob such as *.cpp. No file contents are read.")
        .arg(TOOL_LIMIT("list_directory", "depthMin"))
        .arg(TOOL_LIMIT("list_directory", "depthMax"))
        .arg(TOOL_LIMIT("list_directory", "maxEntriesDefault"))
        .arg(TOOL_LIMIT("list_directory", "maxEntriesMax"));
}

//----------------------------------------------

QJsonObject ListDirectoryAgentTool::parametersSchema() const
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Folder relative to the project. Empty or \".\" "
                                  "means the project root."));

    QJsonObject depth;
    depth.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    depth.insert(QString::fromUtf8("description"),
                 QString::fromUtf8("How many levels to descend, %1 to %2. Default %1.")
                     .arg(TOOL_LIMIT("list_directory", "depthMin"))
                     .arg(TOOL_LIMIT("list_directory", "depthMax")));

    QJsonObject maxEntries;
    maxEntries.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    maxEntries.insert(QString::fromUtf8("description"),
                      QString::fromUtf8("How many entries to show, default %1, maximum %2.")
                          .arg(TOOL_LIMIT("list_directory", "maxEntriesDefault"))
                          .arg(TOOL_LIMIT("list_directory", "maxEntriesMax")));

    QJsonObject glob;
    glob.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    glob.insert(QString::fromUtf8("description"),
                QString::fromUtf8("Optional name filter, for example *.cpp or *.cpp;*.h. "
                                  "Folders are always shown."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("depth"), depth);
    properties.insert(QString::fromUtf8("max_entries"), maxEntries);
    properties.insert(QString::fromUtf8("glob"), glob);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

//----------------------------------------------

//----------------------------------------------
// The text tree behind list_directory.

namespace {

QString navHumanSize(qint64 bytes)
{
    if (bytes < 1024)
        return QString::fromUtf8("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QString::fromUtf8("%1 KB").arg(bytes / 1024);
    return QString::fromUtf8("%1 MB").arg(bytes / (1024 * 1024));
}

QRegularExpression navGlobMask(const QString &glob)
{
    const QString trimmed = glob.trimmed();
    if (trimmed.isEmpty())
        return QRegularExpression();
    QStringList parts;
    foreach (const QString &one, trimmed.split(QChar(';'), QString::SkipEmptyParts))
    {
        QString pattern = QRegularExpression::escape(one.trimmed());
        pattern.replace(QString::fromUtf8("\\*"), QString::fromUtf8(".*"));
        pattern.replace(QString::fromUtf8("\\?"), QString::fromUtf8("."));
        parts.append(pattern);
    }
    return QRegularExpression(QString::fromUtf8("^(") + parts.join(QString::fromUtf8("|"))
                              + QString::fromUtf8(")$"));
}

void navTreeWalk(ProjectWorkspace *workspace, const QString &absolute, int level,
                 int maxLevel, int *budget, const QRegularExpression &glob,
                 bool useGlob, QStringList *lines)
{
    if (*budget <= 0)
        return;
    const QFileInfoList infos = QDir(absolute).entryInfoList(
        QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name);
    for (int i = 0; i < infos.size(); ++i)
    {
        if (*budget <= 0)
            return;
        const QFileInfo info = infos.at(i);
        QString canon = QDir::cleanPath(info.canonicalFilePath());
        if (canon.isEmpty())
            canon = QDir::cleanPath(info.absoluteFilePath());
        if (canon.isEmpty() || !workspace->contains(canon))
            continue;
        const QString indent(level * 2, QChar(' '));
        if (info.isDir())
        {
            const int nested = QDir(canon).entryList(QDir::Dirs | QDir::Files
                                                     | QDir::NoDotAndDotDot).size();
            QString suffix;
            if (level >= maxLevel && nested > 0)
                suffix = QString::fromUtf8(" (+%1 files)").arg(nested);
            lines->append(indent + info.fileName() + QString::fromUtf8("/") + suffix);
            --(*budget);
            if (level < maxLevel && nested > 0)
                navTreeWalk(workspace, canon, level + 1, maxLevel, budget, glob, useGlob, lines);
            continue;
        }
        if (useGlob && !glob.match(info.fileName()).hasMatch())
            continue;
        lines->append(indent + info.fileName() + QString::fromUtf8(" ")
                      + navHumanSize(info.size()));
        --(*budget);
    }
}

QString listDirectoryTree(ProjectWorkspace *workspace, const QString &absolute,
                          const QJsonObject &args, bool *ok)
{
    int depth = args.value(QString::fromUtf8("depth"))
                    .toInt(TOOL_LIMIT("list_directory", "depthMin"));
    if (depth < TOOL_LIMIT("list_directory", "depthMin"))
        depth = TOOL_LIMIT("list_directory", "depthMin");
    if (depth > TOOL_LIMIT("list_directory", "depthMax"))
        depth = TOOL_LIMIT("list_directory", "depthMax");

    int maxEntries = args.value(QString::fromUtf8("max_entries"))
                         .toInt(TOOL_LIMIT("list_directory", "maxEntriesDefault"));
    if (maxEntries < 1)
        maxEntries = 1;
    if (maxEntries > TOOL_LIMIT("list_directory", "maxEntriesMax"))
        maxEntries = TOOL_LIMIT("list_directory", "maxEntriesMax");

    const QString globText = args.value(QString::fromUtf8("glob")).toString();
    const QRegularExpression glob = navGlobMask(globText);

    QStringList lines;
    int budget = maxEntries;
    navTreeWalk(workspace, absolute, 0, depth, &budget, glob,
                !globText.trimmed().isEmpty(), &lines);

    QString out = lines.join(QString::fromUtf8("\n"));
    if (budget <= 0)
        out += QString::fromUtf8("\n… truncated, call again with a deeper path");
    if (out.trimmed().isEmpty())
        out = QString::fromUtf8("empty folder");
    if (ok)
        *ok = true;
    if (out.size() > 6000)
        out = out.left(5997) + QString::fromUtf8("...");
    return out;
}

} // namespace

//----------------------------------------------

QString ListDirectoryAgentTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!argumentsJson.trimmed().isEmpty())
    {
        if (!parseArgs(argumentsJson, &args, &error))
        {
            if (ok)
                *ok = false;
            return error;
        }
    }

    const QString rel = args.value(QString::fromUtf8("path")).toString();
    QString absolute;
    if (!_workspace || !_workspace->resolveDirectory(rel, &absolute, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    return listDirectoryTree(_workspace, absolute, args, ok);

    // The old JSON listing is gone: one text-tree format only (see listDirectoryTree).
    QDir dir(absolute);
    const QFileInfoList infos = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                                                  QDir::DirsFirst | QDir::Name);
    QJsonArray entries;
    int skipped = 0;
    for (int i = 0; i < infos.size(); ++i)
    {
        if (entries.size() >= ProjectWorkspace::maxListEntries())
        {
            skipped = infos.size() - i;
            break;
        }

        const QFileInfo info = infos.at(i);
        QString canon = QDir::cleanPath(info.canonicalFilePath());
        if (canon.isEmpty())
            canon = QDir::cleanPath(info.absoluteFilePath());
        if (canon.isEmpty() || !_workspace->contains(canon))
            continue;

        QJsonObject item;
        item.insert(QString::fromUtf8("name"), info.fileName());
        if (info.isDir())
            item.insert(QString::fromUtf8("type"), QString::fromUtf8("dir"));
        else
        {
            item.insert(QString::fromUtf8("type"), QString::fromUtf8("file"));
            item.insert(QString::fromUtf8("size"), info.size());
        }
        entries.append(item);
    }

    QDir rootDir(_workspace->root());
    QString shown = rootDir.relativeFilePath(absolute);
    if (shown.isEmpty() || shown == QString::fromUtf8("."))
        shown = QString::fromUtf8(".");

    QJsonObject result;
    result.insert(QString::fromUtf8("directory"), shown);
    result.insert(QString::fromUtf8("count"), entries.size());
    result.insert(QString::fromUtf8("truncated"), skipped > 0);
    if (skipped > 0)
        result.insert(QString::fromUtf8("omitted"), skipped);
    result.insert(QString::fromUtf8("entries"), entries);

    if (ok)
        *ok = true;
    return QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Indented));
}

//----------------------------------------------
