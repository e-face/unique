#include "knowledgestore.h"
//----------------------------------------------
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

static const int    kMaxEntries        = 300;
static const int    kMaxLessonChars    = 2000;
static const int    kMaxTaskChars      = 600;
static const double kMergeThreshold    = 0.80;
/** Task-similarity threshold for a hint: below it is noise that only spends tokens. */
static const double kRecallThreshold   = 0.25;
static const int    kMinCommonTokens   = 2;
/** How many records go into the hint for a new worker. */
static const int    kHintMaxEntries    = 3;
/** Total hint size in characters, including the header. */
static const int    kHintMaxChars      = 900;
/** TTL of a lesson with no uses: 90 days. */
static const qint64 kLessonTtlMs       = 90LL * 24 * 3600 * 1000;
/** A note is one short line: it is read by every chat of the project. */
static const int    kMaxNoteChars      = 200;
static const int    kMaxNotes          = 40;
/** Notes in the hint: a few, and never more than this many characters in total. */
static const int    kHintMaxNotes      = 6;
static const int    kHintNotesChars    = 600;

//----------------------------------------------

KnowledgeStore::KnowledgeStore()
    : _dirtyUses(false)
{
}

//----------------------------------------------

KnowledgeStore *KnowledgeStore::instance()
{
    static KnowledgeStore store;
    return &store;
}

//----------------------------------------------

QString KnowledgeStore::filePath() const
{
    return ChatStore::storeDir() + QString::fromUtf8("/knowledge.json");
}

//----------------------------------------------

QString KnowledgeStore::newId()
{
    QString id = QUuid::createUuid().toString();
    if (id.startsWith(QChar('{')))
        id.remove(0, 1);
    if (id.endsWith(QChar('}')))
        id.chop(1);
    return id;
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
    const QString dir = ChatStore::storeDir();
    if (dir == _loadedDir)
        return;
    if (!_loadedDir.isEmpty() && _dirtyUses)
        save();
    _loadedDir = dir;
    load();
}

//----------------------------------------------

void KnowledgeStore::invalidate()
{
    _entries.clear();
    _dirtyUses = false;
    _loadedDir.clear();
}

//----------------------------------------------

//----------------------------------------------

static void parseLessonFields(const QString &lessons, KnowledgeEntry *entry)
{
    if (!entry)
        return;
    foreach (const QString &raw, lessons.split(QChar('\n')))
    {
        const QString line = raw.trimmed();
        if (line.startsWith(QString::fromUtf8("CMD:"), Qt::CaseInsensitive))
            entry->command = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("ERR:"), Qt::CaseInsensitive))
            entry->error = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("FIX:"), Qt::CaseInsensitive))
            entry->fix = line.mid(4).trimmed();
        else if (line.startsWith(QString::fromUtf8("PATH:"), Qt::CaseInsensitive))
            entry->path = line.mid(5).trimmed();
        else if (line.startsWith(QString::fromUtf8("TAGS:"), Qt::CaseInsensitive))
            entry->tags = line.mid(5).trimmed().toLower();
    }
}

//----------------------------------------------

void KnowledgeStore::load()
{
    _entries.clear();
    _notes.clear();
    _dirtyUses = false;
    QFile file(filePath());
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();
    // Short keys are the stored form; the long ones are still read for older files.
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
        KnowledgeEntry entry;
        entry.id = field(object, "i", "id");
        entry.workerType = field(object, "k", "workerType");
        entry.task = field(object, "t", "task");
        entry.lessons = field(object, "l", "lessons");
        entry.command = field(object, "c", "command");
        entry.error = field(object, "x", "error");
        entry.fix = field(object, "f", "fix");
        entry.path = field(object, "p", "path");
        entry.tags = field(object, "g", "tags");
        entry.created = qint64(object.contains(QString::fromUtf8("a"))
                                   ? object.value(QString::fromUtf8("a")).toDouble()
                                   : object.value(QString::fromUtf8("created")).toDouble());
        entry.uses = object.contains(QString::fromUtf8("u"))
                         ? object.value(QString::fromUtf8("u")).toInt()
                         : object.value(QString::fromUtf8("uses")).toInt();
        entry.ok = object.contains(QString::fromUtf8("o"))
                       ? object.value(QString::fromUtf8("o")).toBool(true)
                       : object.value(QString::fromUtf8("ok")).toBool(true);
        if (entry.command.isEmpty() && entry.error.isEmpty())
            parseLessonFields(entry.lessons, &entry);
        if (entry.lessons.trimmed().isEmpty())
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
        note.id = field(object, "i", "id");
        note.text = field(object, "t", "text");
        note.created = qint64(object.contains(QString::fromUtf8("a"))
                                  ? object.value(QString::fromUtf8("a")).toDouble()
                                  : object.value(QString::fromUtf8("created")).toDouble());
        if (note.text.trimmed().isEmpty())
            continue;
        if (note.id.isEmpty())
            note.id = newId();
        _notes.append(note);
    }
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
        if (!entry.id.isEmpty())
            object.insert(QString::fromUtf8("i"), entry.id);
        if (!entry.workerType.isEmpty())
            object.insert(QString::fromUtf8("k"), entry.workerType);
        if (!entry.task.isEmpty())
            object.insert(QString::fromUtf8("t"), entry.task);
        if (!entry.lessons.isEmpty())
            object.insert(QString::fromUtf8("l"), entry.lessons);
        if (!entry.command.isEmpty())
            object.insert(QString::fromUtf8("c"), entry.command);
        if (!entry.error.isEmpty())
            object.insert(QString::fromUtf8("x"), entry.error);
        if (!entry.fix.isEmpty())
            object.insert(QString::fromUtf8("f"), entry.fix);
        if (!entry.path.isEmpty())
            object.insert(QString::fromUtf8("p"), entry.path);
        if (!entry.tags.isEmpty())
            object.insert(QString::fromUtf8("g"), entry.tags);
        object.insert(QString::fromUtf8("a"), double(entry.created));
        if (entry.uses > 0)
            object.insert(QString::fromUtf8("u"), entry.uses);
        object.insert(QString::fromUtf8("o"), entry.ok);
        list.append(object);
    }

    QJsonArray notes;
    foreach (const KnowledgeNote &note, _notes)
    {
        QJsonObject object;
        object.insert(QString::fromUtf8("i"), note.id);
        object.insert(QString::fromUtf8("t"), note.text);
        object.insert(QString::fromUtf8("a"), double(note.created));
        notes.append(object);
    }

    QJsonObject root;
    root.insert(QString::fromUtf8("v"), 3);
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
    return true;
}

//----------------------------------------------

static bool olderAndLessUsed(const KnowledgeEntry &a, const KnowledgeEntry &b)
{
    if (a.uses != b.uses)
        return a.uses < b.uses;
    return a.created < b.created;
}

//----------------------------------------------

void KnowledgeStore::remember(WorkerType type, QString task, QString lessons, bool ok)
{
    const QString text = clip(lessons, kMaxLessonChars);
    if (text.size() < 20)
        return;
    ensureLoaded();

    const QString typeName = workerTypeToString(type);
    const QString taskText = clip(task, kMaxTaskChars);
    const QSet<QString> want = tokens(taskText);
    KnowledgeEntry parsed;
    parseLessonFields(text, &parsed);

    // Dedup: a similar task, the same CMD, or a similar ERR.
    int bestIndex = -1;
    double bestScore = 0;
    for (int i = 0; i < _entries.size(); ++i)
    {
        const KnowledgeEntry &entry = _entries.at(i);
        if (entry.workerType != typeName)
            continue;
        double score = similarity(want, tokens(entry.task));
        if (!parsed.command.isEmpty() && entry.command == parsed.command)
            score = qMax(score, 0.85);
        if (!parsed.error.isEmpty() && !entry.error.isEmpty()
            && similarity(tokens(parsed.error), tokens(entry.error)) >= 0.6)
            score = qMax(score, 0.82);
        if (score > bestScore)
        {
            bestScore = score;
            bestIndex = i;
        }
    }

    if (bestIndex >= 0 && bestScore >= kMergeThreshold)
    {
        KnowledgeEntry &entry = _entries[bestIndex];
        QString merged = text;
        foreach (const QString &line, entry.lessons.split(QChar('\n')))
        {
            const QString trimmed = line.trimmed();
            if (trimmed.isEmpty() || merged.contains(trimmed))
                continue;
            if (merged.size() + trimmed.size() + 1 > kMaxLessonChars)
                break;
            merged += QChar('\n') + trimmed;
        }
        entry.lessons = merged;
        entry.task = taskText;
        entry.created = QDateTime::currentMSecsSinceEpoch();
        entry.ok = ok;
        if (!parsed.command.isEmpty())
            entry.command = parsed.command;
        if (!parsed.error.isEmpty())
            entry.error = parsed.error;
        if (!parsed.fix.isEmpty())
            entry.fix = parsed.fix;
        if (!parsed.path.isEmpty())
            entry.path = parsed.path;
        if (!parsed.tags.isEmpty())
            entry.tags = parsed.tags;
        save();
        return;
    }

    KnowledgeEntry entry;
    entry.id = newId();
    entry.workerType = typeName;
    entry.task = taskText;
    entry.lessons = text;
    entry.command = parsed.command;
    entry.error = parsed.error;
    entry.fix = parsed.fix;
    entry.path = parsed.path;
    entry.tags = parsed.tags;
    entry.created = QDateTime::currentMSecsSinceEpoch();
    entry.ok = ok;
    _entries.append(entry);

    if (_entries.size() > kMaxEntries)
    {
        qStableSort(_entries.begin(), _entries.end(), olderAndLessUsed);
        while (_entries.size() > kMaxEntries)
            _entries.removeFirst();
    }
    save();
}

//----------------------------------------------

struct KnowledgeMatch
{
    int    index;
    double score;
};

//----------------------------------------------

static bool betterMatch(const KnowledgeMatch &a, const KnowledgeMatch &b)
{
    return a.score > b.score;
}

//----------------------------------------------

QList<KnowledgeEntry> KnowledgeStore::recall(WorkerType type, QString task, int maxCount)
{
    ensureLoaded();
    QList<KnowledgeEntry> out;
    if (_entries.isEmpty() || maxCount <= 0)
        return out;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    // Evict stale entries that were never used again.
    for (int i = _entries.size() - 1; i >= 0; --i)
    {
        const KnowledgeEntry &e = _entries.at(i);
        if (e.uses <= 0 && e.created > 0 && (now - e.created) > kLessonTtlMs)
            _entries.removeAt(i);
    }

    const QString typeName = workerTypeToString(type);
    const QSet<QString> want = tokens(task);
    if (want.isEmpty())
        return out;

    QList<KnowledgeMatch> matches;
    for (int i = 0; i < _entries.size(); ++i)
    {
        const KnowledgeEntry &entry = _entries.at(i);
        // Fail-closed recall: failed lessons are only a weak signal.
        // Tags and CMD count up to the threshold; otherwise the error-type index does not fire.
        double score = similarity(want, tokens(entry.task));
        score = qMax(score, 0.8 * similarity(want, tokens(entry.lessons)));
        if (!entry.tags.isEmpty())
            score = qMax(score, 0.75 * similarity(want, tokens(entry.tags)));
        if (!entry.command.isEmpty())
            score = qMax(score, 0.7 * similarity(want, tokens(entry.command)));
        if (!entry.error.isEmpty())
            score = qMax(score, 0.7 * similarity(want, tokens(entry.error)));
        if (score < kRecallThreshold)
            continue;
        if (entry.workerType == typeName)
            score += 0.15;
        if (entry.ok)
            score += 0.20;
        else
            score -= 0.25;
        if (entry.uses > 0)
            score += qMin(0.15, 0.03 * entry.uses);
        KnowledgeMatch match;
        match.index = i;
        match.score = score;
        matches.append(match);
    }
    qStableSort(matches.begin(), matches.end(), betterMatch);

    for (int i = 0; i < matches.size() && out.size() < maxCount; ++i)
    {
        KnowledgeEntry &entry = _entries[matches.at(i).index];
        ++entry.uses;
        _dirtyUses = true;
        out.append(entry);
    }
    return out;
}

//----------------------------------------------

QString KnowledgeStore::hintFor(WorkerType type, QString task)
{
    QString text;
    const QStringList notes = noteLines(kHintMaxNotes, kHintNotesChars);
    if (!notes.isEmpty())
    {
        text = QString::fromUtf8(
            "Project notes (kept for every chat of this project; trust them over "
            "re-discovery):");
        foreach (const QString &line, notes)
            text += QString::fromUtf8("\n") + line;
    }

    const QList<KnowledgeEntry> found = recall(type, task, kHintMaxEntries);
    if (found.isEmpty())
        return text;

    // The hint goes into every worker's first message, so its
    // size is capped hard: the best record is given more fully, the rest by budget.
    text += QString::fromUtf8(
        "\n\nExperience of previous workers (retrieval-first; prefer these lessons before "
        "re-discovering commands/paths). Verified entries are marked; treat failed ones "
        "as warnings only:");
    int n = 0;
    foreach (const KnowledgeEntry &entry, found)
    {
        const int budget = kHintMaxChars - text.size();
        if (budget < 120)
            break;
        ++n;
        QString head = QString::fromUtf8("\n%1. [%2%3] task: %4")
                           .arg(n)
                           .arg(entry.workerType)
                           .arg(entry.ok ? QString::fromUtf8(", ok")
                                         : QString::fromUtf8(", failed"))
                           .arg(clip(entry.task, 120).simplified());
        if (!entry.tags.isEmpty())
            head += QString::fromUtf8("\n   TAGS: ") + clip(entry.tags, 80);
        if (!entry.command.isEmpty())
            head += QString::fromUtf8("\n   CMD: ") + clip(entry.command, 120);
        if (!entry.error.isEmpty())
            head += QString::fromUtf8("\n   ERR: ") + clip(entry.error, 120);
        if (!entry.fix.isEmpty())
            head += QString::fromUtf8("\n   FIX: ") + clip(entry.fix, 120);
        if (!entry.path.isEmpty())
            head += QString::fromUtf8("\n   PATH: ") + clip(entry.path, 120);
        head += QString::fromUtf8("\n   lessons: ");
        QString lessons = entry.lessons.trimmed();
        const int room = budget - head.size();
        if (room < 40)
            break;
        if (lessons.size() > room)
            lessons = lessons.left(room - 3).trimmed() + QString::fromUtf8("...");
        lessons.replace(QChar('\n'), QString::fromUtf8("\n   "));
        text += head + lessons;
    }
    if (n == 0)
        return text;
    return text;
}

//----------------------------------------------

int KnowledgeStore::count()
{
    ensureLoaded();
    return _entries.size();
}

//----------------------------------------------

QString KnowledgeStore::rememberNote(QString text, QString tags)
{
    // One line and a hard cap: every chat reads the notes, so each one must cost almost nothing.
    QString value = clip(text.simplified(), kMaxNoteChars);
    const QString trimmedTags = tags.simplified();
    if (!trimmedTags.isEmpty())
    {
        const QString suffix = QString::fromUtf8(" [") + clip(trimmedTags, 60)
                               + QString::fromUtf8("]");
        if (value.size() + suffix.size() <= kMaxNoteChars)
            value += suffix;
    }
    if (value.size() < 4)
        return QString();
    ensureLoaded();

    const QSet<QString> want = tokens(value);
    for (int i = 0; i < _notes.size(); ++i)
    {
        if (similarity(want, tokens(_notes.at(i).text)) >= kMergeThreshold)
        {
            _notes[i].text = value;
            _notes[i].created = QDateTime::currentMSecsSinceEpoch();
            save();
            return _notes.at(i).id;
        }
    }

    KnowledgeNote note;
    note.id = newId();
    note.text = value;
    note.created = QDateTime::currentMSecsSinceEpoch();
    _notes.append(note);
    while (_notes.size() > kMaxNotes)
        _notes.removeFirst();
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
        if (!hit && want.size() >= 4 && note.text.contains(want, Qt::CaseInsensitive))
            hit = true;
        if (!hit && similarity(wantTokens, tokens(note.text)) >= 0.60)
            hit = true;
        if (hit)
        {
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
        const QString line = QString::fromUtf8("- ") + _notes.at(i).text;
        if (used + line.size() > maxChars && !out.isEmpty())
            break;
        used += line.size();
        out.append(line);
    }
    return out;
}
