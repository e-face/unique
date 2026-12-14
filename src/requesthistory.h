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
class RequestHistory
{
public:
    /** Oldest request first, the newest one last. */
    static QList<RequestHistoryItem> items();
    /** Remembers a sent request; only the last 10 of them are kept. */
    static void add(const QString &text, const QStringList &attachments);

private:
    static QString filePath();
};

#endif // REQUESTHISTORY_H
