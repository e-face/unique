#ifndef REQUESTHISTORY_H
#define REQUESTHISTORY_H

#include <QList>
#include <QString>
#include <QStringList>

//----------------------------------------------

/**
 * @brief One sent request: the text of the field and the files attached to it.
 */
struct RequestHistoryItem
{
    QString     text;
    QStringList attachments;   ///< paths relative to the project root
};

//----------------------------------------------

/**
 * @brief The last sent requests of the project, 10 at most.
 *
 * Kept between the sessions in the service folder of the project
 * (___project___/request_history.json), so the history of one project never
 * mixes with the history of another one. Without an open project the list is
 * empty and nothing is written.
 */
class QObject;

class RequestHistory
{
public:
    explicit RequestHistory(const QString &storeDir, QObject *parent = 0);
    ~RequestHistory();

    /** Oldest request first, the newest one last. */
    QList<RequestHistoryItem> list() const;
    /** Remembers a sent request; only the last 10 of them are kept. */
    void remember(const QString &text, const QStringList &attachments);
    QString filePath() const;

    /** Active project wrappers. */
    static QList<RequestHistoryItem> items();
    static void add(const QString &text, const QStringList &attachments);

private:
    QString _storeDir;
};

#endif // REQUESTHISTORY_H
