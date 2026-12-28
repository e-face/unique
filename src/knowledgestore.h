#ifndef KNOWLEDGESTORE_H
#define KNOWLEDGESTORE_H

#include "workertypes.h"
#include <QObject>
#include <QList>
#include <QSet>
#include <QString>

class QJsonObject;

//----------------------------------------------

/**
 * @brief A lesson left by a worker after finishing a task.
 */
struct KnowledgeEntry
{
    KnowledgeEntry()
        : created(0)
        , seen(0)
        , ok(true)
    {
    }

    QString id;
    QString workerType;
    /** A label of a few words written by the model: in which situation the item applies. */
    QString description;
    /** Path inside ___project___/knowledge/, for example lessons/<id>.md. The body lives there. */
    QString relPath;
    QString tags;
    qint64  created;
    /** Value of the request counter when the model last opened the item file. */
    int     seen;
    bool    ok;
};

//----------------------------------------------

/**
 * @brief A project rule the user stated: written on purpose, read by every chat.
 */
struct KnowledgeNote
{
    KnowledgeNote()
        : created(0)
        , seen(0)
    {
    }

    QString id;
    QString description;
    QString relPath;
    QString tags;
    qint64  created;
    /** Value of the request counter when the model last opened the item file. */
    int     seen;
};

//----------------------------------------------

/**
 * @brief The project's experience base: what workers learned and what the user ruled.
 *
 * Stored in the project session directory: ___project___/knowledge.json is the whole
 * index and goes into every worker's first message, while the body of each item is a
 * file under ___project___/knowledge/. An item lives for
 * AppSettings::knowledgeIdleRequests() user requests without the model opening its file.
 */
class KnowledgeStore : public QObject
{
    Q_OBJECT
    friend class ProjectContext;
public:
    static KnowledgeStore *instance();

    /**
     * @brief Remember a lesson. A similar record of the same type is updated, not duplicated.
     *        description is the label the model proposes; an empty one is derived from the task.
     */
    void remember(WorkerType type, QString task, QString description, QString lessons, bool ok);

    /**
     * @brief The whole index as one text block for the worker context, or empty.
     */
    QString hintFor(WorkerType type, QString task);

    /** @brief Count the start of a new user request and drop items that went stale. */
    void bumpRequests();

    /** @brief Mark the item whose file is at path as read by the model right now. */
    void markSeenByPath(const QString &path);

    /** @brief Counter of user requests, the clock of the whole store. */
    int requestCounter() const;

    int count();
    /**
     * @brief Store a project rule the user stated. Returns the id, or empty on refusal.
     *        A similar existing note is updated, not duplicated.
     */
    QString rememberNote(QString text, QString description = QString(),
                         QString tags = QString());
    /** @brief Drop a note by id or by a matching phrase. Returns how many were removed. */
    int forgetNote(QString idOrText);
    int noteCount();
    /** @brief One line per note: label plus path. */
    QStringList noteLines(int maxNotes, int maxChars);
    /** Drop the cache after clearing or recreating ___project___. */
    void invalidate();

signals:
    /** The rendered index or the file changed; listeners re-read it. */
    void indexChanged();

private:
    explicit KnowledgeStore(QObject *parent = 0);
    void setStoreDir(const QString &dir);
    QString storeDir() const;
    void ensureLoaded();
    void load();
    bool save();
    QString filePath() const;
    QString knowledgeDir() const;
    /** Writes the body to knowledge/<rel> and returns the relative path, or empty on failure. */
    QString writeItemFile(const QString &rel, const QString &body);
    void    dropEntryFile(const KnowledgeEntry &entry);
    void    dropNoteFile(const KnowledgeNote &note);
    void    migrateLegacy(const QJsonObject &root);
    /** Short id unique among the stored items: 10 characters for the file name. */
    QString uniqueId() const;
    static QSet<QString> tokens(QString text);
    static double similarity(const QSet<QString> &a, const QSet<QString> &b);
    static QString clip(QString text, int maxChars);
    QString newId() const;

    QString              _storeDir;
    QString              _loadedDir;
    QList<KnowledgeEntry> _entries;
    QList<KnowledgeNote>  _notes;
    int                  _requestCounter;
    bool                 _dirtyUses;
    bool                 _inLoad;
    bool                 _loadedExists;
    qint64               _loadedMtime;
    qint64               _loadedSize;
};

#endif // KNOWLEDGESTORE_H
