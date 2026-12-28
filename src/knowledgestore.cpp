#include "knowledgestore.h"
#include "idgen.h"
#ifndef UNIQUE_NO_APPSETTINGS
#include "appsettings.h"
#include "projectcontext.h"
#endif
#include "chatsession.h"
//----------------------------------------------
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegExp>
#include <QSaveFile>
#include <QUuid>
#include <QtAlgorithms>
#include <QtGlobal>

//----------------------------------------------

/** Index format: v5 keeps a reference, a label and the request stamp of the last read. */
static const int    kIndexVersion      = 5;
/** Length of an item id: it becomes the file name, so it must stay short. */
static const int    kIdLength          = 10;
static const int    kMaxEntries        = 50;
static const int    kMaxLessonChars    = 4000;
static const int    kMaxTaskChars      = 600;
/** Fallback label length when the model passed no description: a few words, not a sentence. */
static const int    kMaxDescriptionChars = 60;
static const int    kMaxDescriptionWords = 8;
/** A note body is a file of its own, so it may be longer than a single line. */
static const int    kMaxNoteChars      = 4000;
static const double kMergeThreshold    = 0.80;
static const int    kMinCommonTokens   = 2;
static const int    kMaxNotes          = 40;

/** How many user requests an item may stay unread. Comes from the program settings. */
static int idleLimit()
{
#ifdef UNIQUE_NO_APPSETTINGS
    return 30;
#else
    return AppSettings::instance()->knowledgeIdleRequests();
#endif
}

//----------------------------------------------

/**
 * @brief Fields of a lesson as they are written into its file.
 *        The index keeps only the label, so parsing happens once, on the way to disk.
 */
struct LegacyLesson
{
    QString task;
    QString lessons;
    QString command;
    QString error;
    QString fix;
    QString path;
    QString tags;
};

//----------------------------------------------

KnowledgeStore::KnowledgeStore(QObject *parent)
    : QObject(parent)
    , _requestCounter(0)
    , _dirtyUses(false)
    , _inLoad(false)
    , _loadedExists(false)
    , _loadedMtime(0)
    , _loadedSize(0)
{
}

//----------------------------------------------

KnowledgeStore *KnowledgeStore::instance()
{
#ifndef UNIQUE_NO_APPSETTINGS
    if (ProjectContext *context = ProjectContext::active())
        return context->knowledgeStore();
#endif
    static KnowledgeStore store;
    return &store;
}

//----------------------------------------------

void KnowledgeStore::setStoreDir(const QString &dir)
{
    _storeDir = dir;
    _loadedDir.clear();
}

//----------------------------------------------

QString KnowledgeStore::storeDir() const
{
    if (!_storeDir.isEmpty())
        return _storeDir;
#ifdef UNIQUE_NO_APPSETTINGS
    return ChatStore::storeDir();
#else
    return QString();
#endif
}

//----------------------------------------------

QString KnowledgeStore::filePath() const
{
    const QString dir = storeDir();
    if (dir.isEmpty())
        return QString();
    return dir + QString::fromUtf8("/knowledge.json");
}

//----------------------------------------------

QString KnowledgeStore::knowledgeDir() const
{
    const QString dir = storeDir();
    if (dir.isEmpty())
        return QString();
    return dir + QString::fromUtf8("/knowledge");
}

//----------------------------------------------

QString KnowledgeStore::newId() const
{
    // A member function now: the index is visible, so the id cannot repeat.
    QStringList taken;
    foreach (const KnowledgeEntry &entry, _entries)
        taken.append(entry.id);
    QString id = uniqueNewId(taken);
    id.remove(QChar('{'));
    id.remove(QChar('}'));
    id.remove(QChar('-'));
    return id.left(kIdLength).toLower();
}

//----------------------------------------------

QString KnowledgeStore::uniqueId() const
{
    for (int attempt = 0; attempt < 64; ++attempt)
    {
        const QString id = newId();
        bool taken = false;
        foreach (const KnowledgeEntry &entry, _entries)
        {
            if (entry.id == id)
            {
                taken = true;
                break;
            }
        }
        if (!taken)
        {
            foreach (const KnowledgeNote &note, _notes)
            {
                if (note.id == id)
                {
                    taken = true;
                    break;
                }
            }
        }
        if (!taken)
            return id;
    }
    return QString::fromUtf8("item%1").arg(_entries.size() + _notes.size());
}

//----------------------------------------------

QString KnowledgeStore::clip(QString text, int maxChars)
{
    text = text.trimmed();
    if (text.size() <= maxChars)
        return text;
    return text.left(maxChars - 1) + QString::fromUtf8("…");
}

//----------------------------------------------

QSet<QString> KnowledgeStore::tokens(QString text)
{
    static QSet<QString> stop;
    if (stop.isEmpty())
    {
        const char *words[] = {
            "the", "and", "for", "with", "that", "this", "from", "into", "use", "using",
            "all", "any", "are", "not", "you", "your", "must", "should", "file", "files",
            "task", "make", "sure", "add", "new", "one", "two", "also", "then", "than",
            "will", "can", "может", "нужно", "надо", "чтобы", "это", "все", "для", "или",
            "при", "как", "так", "что", "его", "она", "они", "файл", "файлы", "задача",
            "сделать", "сделай", "добавить", "добавь", "создать", "создай", 0 };
        for (int i = 0; words[i]; ++i)
            stop.insert(QString::fromUtf8(words[i]));
    }

    QSet<QString> out;
    const QString lower = text.toLower();
    QRegExp re(QString::fromUtf8("[\\w\\.\\-/\\\\+#]+"));
    int pos = 0;
    while ((pos = re.indexIn(lower, pos)) != -1)
    {
        QString word = re.cap(0);
        pos += qMax(1, re.matchedLength());
        while (word.endsWith(QChar('.')) || word.endsWith(QChar(',')))
            word.chop(1);
        if (word.size() < 3)
            continue;
        if (stop.contains(word))
            continue;
        out.insert(word);
    }
    return out;
}

//----------------------------------------------

double KnowledgeStore::similarity(const QSet<QString> &a, const QSet<QString> &b)
{
    if (a.isEmpty() || b.isEmpty())
        return 0;
    int overlap = 0;
    foreach (const QString &token, a)
    {
        if (b.contains(token))
            ++overlap;
    }
    if (overlap < kMinCommonTokens)
        return 0;
    const int denom = a.size() + b.size() - overlap;
    if (denom <= 0)
        return 0;
    return double(overlap) / double(denom);
}

//----------------------------------------------

void KnowledgeStore::ensureLoaded()
{
    const QString dir = storeDir();
    if (dir.isEmpty())
        return;
    if (dir != _loadedDir)
    {
        if (!_loadedDir.isEmpty() && _dirtyUses)
            save();
        _loadedDir = dir;
        load();
        return;
    }
    // External edit: re-read by mtime and size before the next read or save.
    const QString path = filePath();
    const QFileInfo info(path);
    const bool exists = info.exists() && info.isFile();
    const qint64 mtime = exists ? info.lastModified().toMSecsSinceEpoch() : 0;
    const qint64 size = exists ? info.size() : 0;
    if (exists != _loadedExists || mtime != _loadedMtime || size != _loadedSize)
    {
        load();
        emit indexChanged();
    }
}

//----------------------------------------------

void KnowledgeStore::invalidate()
{
    _entries.clear();
    _notes.clear();
    _requestCounter = 0;
    _dirtyUses = false;
    _loadedDir.clear();
    _inLoad = false;
    _loadedExists = false;
    _loadedMtime = 0;
    _loadedSize = 0;
}

//----------------------------------------------

static QString firstLine(const QString &text)
{
    foreach (const QString &raw, text.split(QChar('\n')))
    {
        const QString line = raw.trimmed();
        if (!line.isEmpty())
            return line;
    }
    return QString();
}

//----------------------------------------------

/**
 * @brief Fallback label when the model passed no description: a few words of the task.
 */
static QString shortLabel(const QString &text)
{
    QString value = firstLine(text).simplified();
    if (value.isEmpty())
        return value;
    for (int i = 8; i < value.size(); ++i)
    {
        const QChar c = value.at(i);
        const bool dot = (c == QChar('.')
                          && (i + 1 >= value.size() || value.at(i + 1).isSpace()));
        if (dot || c == QChar(':') || c == QChar(';') || c == QChar(','))
        {
            value = value.left(i);
            break;
        }
    }
    value = value.simplified();
    const QStringList words = value.split(QChar(' '), QString::SkipEmptyParts);
    if (words.size() > kMaxDescriptionWords)
        value = words.mid(0, kMaxDescriptionWords).join(QString::fromUtf8(" "));
    while (!value.isEmpty())
    {
        const QChar last = value.at(value.size() - 1);
        if (!last.isSpace() && last != QChar('.') && last != QChar(':')
            && last != QChar(';') && last != QChar(','))
            break;
        value.chop(1);
    }
    return value;
}

//----------------------------------------------

/** The label for the index: the one the model wrote, or a short fallback. */
static QString labelFor(const QString &proposed, const QString &task, const QString &body)
{
    const QString clean = proposed.simplified();
    if (!clean.isEmpty())
        return clean.size() <= kMaxDescriptionChars
                   ? clean
                   : clean.left(kMaxDescriptionChars - 1) + QString::fromUtf8("…");
    const QString fallback = shortLabel(task.isEmpty() ? body : task);
    return fallback.size() <= kMaxDescriptionChars
               ? fallback
               : fallback.left(kMaxDescriptionChars - 1) + QString::fromUtf8("…");
}

//----------------------------------------------

/** Task line of an item file, or the first non-empty line when there is no such section. */
static QString itemTaskLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    const QString text = QString::fromUtf8(file.readAll());
    file.close();
    const QStringList lines = text.split(QChar('\n'));
    for (int i = 0; i < lines.size(); ++i)
    {
        if (lines.at(i).trimmed().compare(QString::fromUtf8("## Задача"), Qt::CaseInsensitive) != 0)
            continue;
        for (int j = i + 1; j < lines.size(); ++j)
        {
            const QString line = lines.at(j).trimmed();
            if (!line.isEmpty() && !line.startsWith(QChar('#')))
                return line;
        }
    }
    return firstLine(text);
}

//----------------------------------------------

/** One markdown section of an item file; an empty value writes nothing. */
static QString itemSection(const char *title, const QString &value)
{
    const QString text = value.trimmed();
    if (text.isEmpty())
        return QString();
    return QString::fromUtf8("## ") + QString::fromUtf8(title) + QString::fromUtf8("\n")
           + text + QString::fromUtf8("\n\n");
}

//----------------------------------------------

static QString entryBody(const QString &task, const LegacyLesson &lesson)
{
    QString body;
    body += itemSection("Задача", task);
    body += itemSection("Команда", lesson.command);
    body += itemSection("Ошибка", lesson.error);
    body += itemSection("Исправление", lesson.fix);
    body += itemSection("Путь", lesson.path);
    body += itemSection("Урок", lesson.lessons);
    return body;
}

//----------------------------------------------

/** CMD:/ERR:/FIX:/PATH:/TAGS: lines inside a lesson body. */
static void parseLessonFields(const QString &lessons, LegacyLesson *lesson)
{
    if (!lesson)
        return;
    foreach (const QString &raw, lessons.split(QChar('\n')))
    {
        const QString line = raw.trimmed();
        if (line.startsWith(QString::fromUtf8("CMD:"), Qt::CaseInsensitive))
            lesson->command = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("ERR:"), Qt::CaseInsensitive))
            lesson->error = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("FIX:"), Qt::CaseInsensitive))
            lesson->fix = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("PATH:"), Qt::CaseInsensitive))
            lesson->path = line.mid(5).trimmed();
        else if (line.startsWith(QString::fromUtf8("TAGS:"), Qt::CaseInsensitive))
            lesson->tags = line.mid(5).trimmed().toLower();
    }
}

//----------------------------------------------

QString KnowledgeStore::writeItemFile(const QString &rel, const QString &body)
{
    if (rel.trimmed().isEmpty())
        return QString();
    const QString path = knowledgeDir() + QString::fromUtf8("/") + rel;
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return QString();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    file.write(body.toUtf8());
    if (!file.commit())
        return QString();
    return rel;
}

//----------------------------------------------

void KnowledgeStore::dropEntryFile(const KnowledgeEntry &entry)
{
    if (entry.relPath.trimmed().isEmpty())
        return;
    QFile::remove(knowledgeDir() + QString::fromUtf8("/") + entry.relPath);
}

//----------------------------------------------

void KnowledgeStore::dropNoteFile(const KnowledgeNote &note)
{
    if (note.relPath.trimmed().isEmpty())
        return;
    QFile::remove(knowledgeDir() + QString::fromUtf8("/") + note.relPath);
}

//----------------------------------------------

int KnowledgeStore::requestCounter() const
{
    const_cast<KnowledgeStore *>(this)->ensureLoaded();
    return _requestCounter;
}

//----------------------------------------------

void KnowledgeStore::load()
{
    struct LoadGuard
    {
        bool *flag;
        explicit LoadGuard(bool *f) : flag(f) { *flag = true; }
        ~LoadGuard() { *flag = false; }
    } loadGuard(&_inLoad);
    _entries.clear();
    _notes.clear();
    _requestCounter = 0;
    _dirtyUses = false;
    const QString path = filePath();
    const QFileInfo stamp(path);
    _loadedExists = stamp.exists() && stamp.isFile();
    _loadedMtime = _loadedExists ? stamp.lastModified().toMSecsSinceEpoch() : 0;
    _loadedSize = _loadedExists ? stamp.size() : 0;
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;
    // Read and close at once: the migration rewrites this very file, and Windows
    // refuses to replace a file that still has an open handle.
    const QByteArray raw = file.readAll();
    file.close();
    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();

    if (root.value(QString::fromUtf8("v")).toInt(0) < kIndexVersion)
    {
        migrateLegacy(root);
        return;
    }

    _requestCounter = root.value(QString::fromUtf8("q")).toInt();

    const QJsonArray list = root.value(QString::fromUtf8("e")).toArray();
    for (int i = 0; i < list.size(); ++i)
    {
        const QJsonObject object = list.at(i).toObject();
        KnowledgeEntry entry;
        entry.id = object.value(QString::fromUtf8("i")).toString();
        entry.workerType = object.value(QString::fromUtf8("k")).toString();
        entry.description = object.value(QString::fromUtf8("d")).toString();
        entry.relPath = object.value(QString::fromUtf8("r")).toString();
        entry.tags = object.value(QString::fromUtf8("g")).toString();
        entry.created = qint64(object.value(QString::fromUtf8("a")).toDouble());
        entry.seen = object.value(QString::fromUtf8("s")).toInt();
        entry.ok = object.value(QString::fromUtf8("o")).toBool(true);
        if (entry.description.trimmed().isEmpty() && entry.relPath.trimmed().isEmpty())
            continue;
        if (entry.id.isEmpty())
            entry.id = newId();
        _entries.append(entry);
    }

    const QJsonArray notes = root.value(QString::fromUtf8("n")).toArray();
    for (int i = 0; i < notes.size(); ++i)
    {
        const QJsonObject object = notes.at(i).toObject();
        KnowledgeNote note;
        note.id = object.value(QString::fromUtf8("i")).toString();
        note.description = object.value(QString::fromUtf8("d")).toString();
        note.relPath = object.value(QString::fromUtf8("r")).toString();
        note.tags = object.value(QString::fromUtf8("g")).toString();
        note.created = qint64(object.value(QString::fromUtf8("a")).toDouble());
        note.seen = object.value(QString::fromUtf8("s")).toInt();
        if (note.description.trimmed().isEmpty() && note.relPath.trimmed().isEmpty())
            continue;
        if (note.id.isEmpty())
            note.id = newId();
        _notes.append(note);
    }

    // Self-healing: an id longer than kIdLength becomes the short form, and its file is
    // renamed to match, so the item names in the index stay readable and cheap.
    bool repaired = false;
    for (int i = 0; i < _entries.size(); ++i)
    {
        KnowledgeEntry &entry = _entries[i];
        if (entry.id.size() <= kIdLength)
            continue;
        const QString fresh = uniqueId();
        const QString folder = entry.relPath.contains(QChar('/'))
                                   ? entry.relPath.left(entry.relPath.indexOf(QChar('/')) + 1)
                                   : QString::fromUtf8("lessons/");
        const QString rel = folder + fresh + QString::fromUtf8(".md");
        const QString oldPath = knowledgeDir() + QString::fromUtf8("/") + entry.relPath;
        const QString newPath = knowledgeDir() + QString::fromUtf8("/") + rel;
        if (!entry.relPath.isEmpty() && QFile::exists(oldPath))
        {
            if (!QFile::rename(oldPath, newPath))
                continue;
            entry.relPath = rel;
        }
        entry.id = fresh;
        repaired = true;
    }
    for (int i = 0; i < _notes.size(); ++i)
    {
        KnowledgeNote &note = _notes[i];
        if (note.id.size() <= kIdLength)
            continue;
        const QString fresh = uniqueId();
        const QString rel = QString::fromUtf8("notes/") + fresh + QString::fromUtf8(".md");
        const QString oldPath = knowledgeDir() + QString::fromUtf8("/") + note.relPath;
        const QString newPath = knowledgeDir() + QString::fromUtf8("/") + rel;
        if (!note.relPath.isEmpty() && QFile::exists(oldPath))
        {
            if (!QFile::rename(oldPath, newPath))
                continue;
            note.relPath = rel;
        }
        note.id = fresh;
        repaired = true;
    }
    if (repaired)
        save();
}

//----------------------------------------------

void KnowledgeStore::migrateLegacy(const QJsonObject &root)
{
    // Long keys are read as well: the oldest files used them.
    const auto field = [](const QJsonObject &object, const char *shortKey,
                          const char *longKey) -> QString
    {
        const QString value = object.value(QString::fromUtf8(shortKey)).toString();
        if (!value.isEmpty())
            return value;
        return object.value(QString::fromUtf8(longKey)).toString();
    };

    QJsonArray list = root.value(QString::fromUtf8("e")).toArray();
    if (list.isEmpty())
        list = root.value(QString::fromUtf8("entries")).toArray();
    for (int i = 0; i < list.size(); ++i)
    {
        const QJsonObject object = list.at(i).toObject();
        LegacyLesson lesson;
        lesson.task = field(object, "t", "task");
        lesson.lessons = field(object, "l", "lessons");
        lesson.command = field(object, "c", "command");
        lesson.error = field(object, "x", "error");
        lesson.fix = field(object, "f", "fix");
        lesson.path = field(object, "p", "path");
        lesson.tags = field(object, "g", "tags");
        if (lesson.command.isEmpty() && lesson.error.isEmpty())
            parseLessonFields(lesson.lessons, &lesson);

        KnowledgeEntry entry;
        entry.id = uniqueId();
        entry.workerType = field(object, "k", "workerType");
        entry.tags = lesson.tags;
        entry.created = qint64(object.value(QString::fromUtf8("a")).toDouble());
        entry.seen = 0;
        entry.ok = object.contains(QString::fromUtf8("o"))
                       ? object.value(QString::fromUtf8("o")).toBool(true)
                       : object.value(QString::fromUtf8("ok")).toBool(true);
        entry.description = labelFor(field(object, "d", "description"),
                                     lesson.task, lesson.lessons);
        const QString oldRel = field(object, "r", "relPath");
        const QString oldPath = knowledgeDir() + QString::fromUtf8("/") + oldRel;
        const QString rel = QString::fromUtf8("lessons/") + entry.id + QString::fromUtf8(".md");
        if (!oldRel.isEmpty() && QFile::exists(oldPath)
            && QFile::rename(oldPath, knowledgeDir() + QString::fromUtf8("/") + rel))
            entry.relPath = rel;
        else
            entry.relPath = writeItemFile(rel, entryBody(lesson.task, lesson));
        if (entry.description.isEmpty() && entry.relPath.isEmpty())
            continue;
        _entries.append(entry);
    }

    const QJsonArray notes = root.value(QString::fromUtf8("n")).toArray();
    for (int i = 0; i < notes.size(); ++i)
    {
        const QJsonObject object = notes.at(i).toObject();
        const QString text = field(object, "t", "text").trimmed();
        KnowledgeNote note;
        note.id = uniqueId();
        note.tags = field(object, "g", "tags");
        note.created = qint64(object.value(QString::fromUtf8("a")).toDouble());
        note.seen = 0;
        const QString oldRel = field(object, "r", "relPath");
        const QString oldPath = knowledgeDir() + QString::fromUtf8("/") + oldRel;
        const QString rel = QString::fromUtf8("notes/") + note.id + QString::fromUtf8(".md");
        if (!oldRel.isEmpty() && QFile::exists(oldPath)
            && QFile::rename(oldPath, knowledgeDir() + QString::fromUtf8("/") + rel))
            note.relPath = rel;
        else if (!text.isEmpty())
            note.relPath = writeItemFile(rel, text + QString::fromUtf8("\n"));

        QString label = field(object, "d", "description");
        if (label.isEmpty())
        {
            const QString fromFile = itemTaskLine(knowledgeDir() + QString::fromUtf8("/")
                                                  + note.relPath);
            label = fromFile.isEmpty() ? text : fromFile;
        }
        note.description = clip(shortLabel(label), kMaxDescriptionChars);
        if (note.description.isEmpty() && note.relPath.isEmpty())
            continue;
        _notes.append(note);
    }

    _requestCounter = 0;
    save();
}

//----------------------------------------------

bool KnowledgeStore::save()
{
    const QString path = filePath();
    const QString dir = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir))
        return false;

    QJsonArray list;
    foreach (const KnowledgeEntry &entry, _entries)
    {
        QJsonObject object;
        object.insert(QString::fromUtf8("i"), entry.id);
        if (!entry.workerType.isEmpty())
            object.insert(QString::fromUtf8("k"), entry.workerType);
        object.insert(QString::fromUtf8("d"), clip(entry.description, kMaxDescriptionChars));
        if (!entry.relPath.isEmpty())
            object.insert(QString::fromUtf8("r"), entry.relPath);
        if (!entry.tags.isEmpty())
            object.insert(QString::fromUtf8("g"), entry.tags);
        object.insert(QString::fromUtf8("a"), double(entry.created));
        object.insert(QString::fromUtf8("s"), entry.seen);
        object.insert(QString::fromUtf8("o"), entry.ok);
        list.append(object);
    }

    QJsonArray notes;
    foreach (const KnowledgeNote &note, _notes)
    {
        QJsonObject object;
        object.insert(QString::fromUtf8("i"), note.id);
        object.insert(QString::fromUtf8("d"), clip(note.description, kMaxDescriptionChars));
        if (!note.relPath.isEmpty())
            object.insert(QString::fromUtf8("r"), note.relPath);
        if (!note.tags.isEmpty())
            object.insert(QString::fromUtf8("g"), note.tags);
        object.insert(QString::fromUtf8("a"), double(note.created));
        object.insert(QString::fromUtf8("s"), note.seen);
        notes.append(object);
    }

    QJsonObject root;
    root.insert(QString::fromUtf8("v"), kIndexVersion);
    root.insert(QString::fromUtf8("q"), _requestCounter);
    root.insert(QString::fromUtf8("e"), list);
    if (!notes.isEmpty())
        root.insert(QString::fromUtf8("n"), notes);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!file.commit())
        return false;
    _dirtyUses = false;
    const QFileInfo stamp(path);
    _loadedExists = stamp.exists() && stamp.isFile();
    _loadedMtime = _loadedExists ? stamp.lastModified().toMSecsSinceEpoch() : 0;
    _loadedSize = _loadedExists ? stamp.size() : 0;
    if (!_inLoad)
        emit indexChanged();
    return true;
}

//----------------------------------------------

static bool olderAndLessSeen(const KnowledgeEntry &a, const KnowledgeEntry &b)
{
    if (a.seen != b.seen)
        return a.seen < b.seen;
    return a.created < b.created;
}

//----------------------------------------------

void KnowledgeStore::bumpRequests()
{
    ensureLoaded();
    ++_requestCounter;

    const int limit = idleLimit();
    for (int i = _entries.size() - 1; i >= 0; --i)
    {
        const KnowledgeEntry &entry = _entries.at(i);
        if (_requestCounter - entry.seen <= limit)
            continue;
        dropEntryFile(entry);
        _entries.removeAt(i);
    }
    for (int i = _notes.size() - 1; i >= 0; --i)
    {
        const KnowledgeNote &note = _notes.at(i);
        if (_requestCounter - note.seen <= limit)
            continue;
        dropNoteFile(note);
        _notes.removeAt(i);
    }
    save();
}

//----------------------------------------------

void KnowledgeStore::markSeenByPath(const QString &path)
{
    const QString clean = QDir::cleanPath(path.trimmed());
    if (clean.isEmpty())
        return;
    ensureLoaded();
    const QString prefix = QDir::cleanPath(knowledgeDir()) + QString::fromUtf8("/");
    if (!clean.startsWith(prefix, Qt::CaseInsensitive))
        return;
    const QString rel = clean.mid(prefix.size());
    bool changed = false;
    for (int i = 0; i < _entries.size(); ++i)
    {
        if (_entries.at(i).relPath.compare(rel, Qt::CaseInsensitive) != 0)
            continue;
        _entries[i].seen = _requestCounter;
        changed = true;
    }
    for (int i = 0; i < _notes.size(); ++i)
    {
        if (_notes.at(i).relPath.compare(rel, Qt::CaseInsensitive) != 0)
            continue;
        _notes[i].seen = _requestCounter;
        changed = true;
    }
    if (changed)
        save();
}

//----------------------------------------------

void KnowledgeStore::remember(WorkerType type, QString task, QString description,
                              QString lessons, bool ok)
{
    const QString text = clip(lessons, kMaxLessonChars);
    if (text.size() < 20)
        return;
    ensureLoaded();

    const QString typeName = workerTypeToString(type);
    const QString taskText = clip(task, kMaxTaskChars);
    const QSet<QString> want = tokens(taskText);
    LegacyLesson lesson;
    parseLessonFields(text, &lesson);
    lesson.lessons = text;
    const QString label = labelFor(description, taskText, text);

    // Dedup: a similar label of the same worker type is updated, not duplicated.
    int bestIndex = -1;
    double bestScore = 0;
    for (int i = 0; i < _entries.size(); ++i)
    {
        const KnowledgeEntry &entry = _entries.at(i);
        if (entry.workerType != typeName)
            continue;
        double score = similarity(want, tokens(entry.description));
        if (!entry.description.isEmpty())
            score = qMax(score, similarity(tokens(label), tokens(entry.description)));
        if (!entry.tags.isEmpty())
            score = qMax(score, similarity(want, tokens(entry.tags)));
        if (score > bestScore)
        {
            bestScore = score;
            bestIndex = i;
        }
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (bestIndex >= 0 && bestScore >= kMergeThreshold)
    {
        KnowledgeEntry &entry = _entries[bestIndex];
        if (!description.simplified().isEmpty())
            entry.description = label;
        entry.created = now;
        entry.seen = _requestCounter;
        entry.ok = ok;
        if (!lesson.tags.isEmpty())
            entry.tags = lesson.tags;
        if (entry.relPath.isEmpty())
            entry.relPath = QString::fromUtf8("lessons/") + entry.id + QString::fromUtf8(".md");
        const QString rel = writeItemFile(entry.relPath, entryBody(taskText, lesson));
        if (!rel.isEmpty())
            entry.relPath = rel;
        save();
        return;
    }

    KnowledgeEntry entry;
    entry.id = uniqueId();
    entry.workerType = typeName;
    entry.description = label;
    entry.tags = lesson.tags;
    entry.created = now;
    entry.seen = _requestCounter;
    entry.ok = ok;
    entry.relPath = writeItemFile(QString::fromUtf8("lessons/") + entry.id
                                      + QString::fromUtf8(".md"),
                                  entryBody(taskText, lesson));
    _entries.append(entry);

    if (_entries.size() > kMaxEntries)
    {
        qStableSort(_entries.begin(), _entries.end(), olderAndLessSeen);
        while (_entries.size() > kMaxEntries)
        {
            dropEntryFile(_entries.first());
            _entries.removeFirst();
        }
    }
    save();
}

//----------------------------------------------

QString KnowledgeStore::hintFor(WorkerType, QString)
{
    ensureLoaded();
    if (_entries.isEmpty() && _notes.isEmpty())
        return QString();

    QString text = QString::fromUtf8(
        "Project knowledge (the whole index; each line is one item, its body is a file "
        "under ___project___/knowledge/. An item nobody opens for %1 user requests is "
        "deleted):")
        .arg(idleLimit());
    text += QString::fromUtf8(
        "\nIf the index holds an entry that looks similar to your current task or to one of "
        "its steps, read the file that entry points to with read_file before you act — unless "
        "that file is already in your context. Never guess the body from the label, and do "
        "not reuse an entry about another task just because the words are alike.");

    if (!_notes.isEmpty())
    {
        text += QString::fromUtf8("\nRules given by the user (follow them, do not rewrite "
                                  "them on your own):");
        foreach (const KnowledgeNote &note, _notes)
        {
            text += QString::fromUtf8("\n- %1 — ___project___/knowledge/%2")
                        .arg(clip(note.description, kMaxDescriptionChars))
                        .arg(note.relPath);
        }
    }
    if (!_entries.isEmpty())
    {
        text += QString::fromUtf8("\nLessons of previous workers (context, verify before "
                                  "reuse; \"failed\" marks a dead end):");
        foreach (const KnowledgeEntry &entry, _entries)
        {
            text += QString::fromUtf8("\n- %1%2 — ___project___/knowledge/%3")
                        .arg(clip(entry.description, kMaxDescriptionChars))
                        .arg(entry.ok ? QString() : QString::fromUtf8(" [failed]"))
                        .arg(entry.relPath);
        }
    }
    return text;
}

//----------------------------------------------

int KnowledgeStore::count()
{
    ensureLoaded();
    return _entries.size();
}

//----------------------------------------------

QString KnowledgeStore::rememberNote(QString text, QString description, QString tags)
{
    const QString value = clip(text, kMaxNoteChars);
    if (value.size() < 4)
        return QString();
    ensureLoaded();

    const QString label = labelFor(description, QString(), value);
    const QString trimmedTags = tags.simplified();
    const QSet<QString> want = tokens(label + QString::fromUtf8(" ") + trimmedTags);
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (int i = 0; i < _notes.size(); ++i)
    {
        if (similarity(want, tokens(_notes.at(i).description)) >= kMergeThreshold)
        {
            _notes[i].description = label;
            if (!trimmedTags.isEmpty())
                _notes[i].tags = trimmedTags;
            _notes[i].created = now;
            _notes[i].seen = _requestCounter;
            if (_notes.at(i).relPath.isEmpty())
                _notes[i].relPath = QString::fromUtf8("notes/") + _notes.at(i).id
                                    + QString::fromUtf8(".md");
            const QString rel = writeItemFile(_notes.at(i).relPath,
                                              value + QString::fromUtf8("\n"));
            if (!rel.isEmpty())
                _notes[i].relPath = rel;
            save();
            return _notes.at(i).id;
        }
    }

    KnowledgeNote note;
    note.id = uniqueId();
    note.description = label;
    note.tags = trimmedTags;
    note.created = now;
    note.seen = _requestCounter;
    note.relPath = writeItemFile(QString::fromUtf8("notes/") + note.id
                                     + QString::fromUtf8(".md"),
                                 value + QString::fromUtf8("\n"));
    _notes.append(note);
    while (_notes.size() > kMaxNotes)
    {
        dropNoteFile(_notes.first());
        _notes.removeFirst();
    }
    save();
    return note.id;
}

//----------------------------------------------

int KnowledgeStore::forgetNote(QString idOrText)
{
    const QString want = idOrText.trimmed();
    if (want.isEmpty())
        return 0;
    ensureLoaded();
    if (_notes.isEmpty())
        return 0;

    const QSet<QString> wantTokens = tokens(want);
    int removed = 0;
    for (int i = _notes.size() - 1; i >= 0; --i)
    {
        const KnowledgeNote &note = _notes.at(i);
        bool hit = (note.id == want);
        if (!hit && want.size() >= 4 && note.description.contains(want, Qt::CaseInsensitive))
            hit = true;
        if (!hit && similarity(wantTokens, tokens(note.description)) >= 0.60)
            hit = true;
        if (hit)
        {
            dropNoteFile(note);
            _notes.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0)
        save();
    return removed;
}

//----------------------------------------------

int KnowledgeStore::noteCount()
{
    ensureLoaded();
    return _notes.size();
}

//----------------------------------------------

QStringList KnowledgeStore::noteLines(int maxNotes, int maxChars)
{
    ensureLoaded();
    QStringList out;
    int used = 0;
    for (int i = 0; i < _notes.size() && out.size() < maxNotes; ++i)
    {
        const KnowledgeNote &note = _notes.at(i);
        QString line = QString::fromUtf8("- ") + clip(note.description, kMaxDescriptionChars);
        line += note.relPath.trimmed().isEmpty()
                    ? QString::fromUtf8(" — file missing")
                    : QString::fromUtf8(" — ___project___/knowledge/") + note.relPath;
        if (used + line.size() > maxChars && !out.isEmpty())
            break;
        used += line.size();
        out.append(line);
    }
    return out;
}
