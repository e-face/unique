#include "requesthistory.h"
#include "projectcontext.h"
//----------------------------------------------
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

//----------------------------------------------

/** How many last requests the history of a project keeps. */
static const int kRequestHistoryLimit = 10;

//----------------------------------------------

// Two history entries are the same request when their texts are equal (the text
// is trimmed when it is saved). A request with an empty text is only the same
// when it carries the same files.
static bool sameRequest(const RequestHistoryItem &a, const RequestHistoryItem &b)
{
    if (a.text != b.text)
        return false;
    if (!a.text.isEmpty())
        return true;
    return a.attachments == b.attachments;
}

//----------------------------------------------

RequestHistory::RequestHistory(const QString &storeDir, QObject *parent)
    : _storeDir(storeDir)
{
    Q_UNUSED(parent);
}

//----------------------------------------------

RequestHistory::~RequestHistory()
{
}

//----------------------------------------------

QString RequestHistory::filePath() const
{
    if (_storeDir.isEmpty())
        return QString();
    return QDir(_storeDir).filePath(QString::fromUtf8("request_history.json"));
}

//----------------------------------------------

QList<RequestHistoryItem> RequestHistory::items()
{
    if (ProjectContext *context = ProjectContext::active())
    {
        if (context->requestHistory())
            return context->requestHistory()->list();
    }
    return QList<RequestHistoryItem>();
}

//----------------------------------------------

void RequestHistory::add(const QString &text, const QStringList &attachments)
{
    if (ProjectContext *context = ProjectContext::active())
    {
        if (context->requestHistory())
            context->requestHistory()->remember(text, attachments);
    }
}

//----------------------------------------------

QList<RequestHistoryItem> RequestHistory::list() const
{
    QList<RequestHistoryItem> list;
    const QString path = filePath();
    if (path.isEmpty() || !QFileInfo::exists(path))
        return list;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return list;
    const QByteArray bytes = file.readAll();
    file.close();

    const QJsonObject root = QJsonDocument::fromJson(bytes).object();
    const QJsonArray requests = root.value(QString::fromUtf8("requests")).toArray();
    for (int i = 0; i < requests.size(); ++i)
    {
        const QJsonObject object = requests.at(i).toObject();
        RequestHistoryItem item;
        item.text = object.value(QString::fromUtf8("text")).toString();
        const QJsonArray files = object.value(QString::fromUtf8("attachments")).toArray();
        for (int f = 0; f < files.size(); ++f)
        {
            const QString one = files.at(f).toString().trimmed();
            if (!one.isEmpty())
                item.attachments.append(one);
        }
        if (item.text.isEmpty() && item.attachments.isEmpty())
            continue;
        list.append(item);
    }
    while (list.size() > kRequestHistoryLimit)
        list.removeFirst();
    // A history saved by an older version may hold the same request several
    // times: the last occurrence stays, the earlier ones are dropped. The order
    // of the remaining requests (oldest first) is kept.
    QList<RequestHistoryItem> unique;
    for (int i = list.size() - 1; i >= 0; --i)
    {
        bool duplicate = false;
        for (int k = 0; k < unique.size(); ++k)
        {
            if (sameRequest(list.at(i), unique.at(k)))
            {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
            unique.prepend(list.at(i));
    }
    while (unique.size() > kRequestHistoryLimit)
        unique.removeFirst();
    return unique;
}

//----------------------------------------------

void RequestHistory::remember(const QString &text, const QStringList &attachments)
{
    const QString path = filePath();
    if (path.isEmpty())
        return;
    const QString body = text.trimmed();
    if (body.isEmpty() && attachments.isEmpty())
        return;

    QList<RequestHistoryItem> list = this->list();
    RequestHistoryItem item;
    item.text = body;
    item.attachments = attachments;
    // A repeated request is not listed twice: the older entry goes away and the
    // request is added again as the newest one, at the end of the list.
    for (int i = list.size() - 1; i >= 0; --i)
    {
        if (sameRequest(list.at(i), item))
            list.removeAt(i);
    }
    list.append(item);
    while (list.size() > kRequestHistoryLimit)
        list.removeFirst();

    QJsonArray requests;
    for (int i = 0; i < list.size(); ++i)
    {
        QJsonObject object;
        object.insert(QString::fromUtf8("text"), list.at(i).text);
        object.insert(QString::fromUtf8("attachments"),
                      QJsonArray::fromStringList(list.at(i).attachments));
        requests.append(object);
    }
    QJsonObject root;
    root.insert(QString::fromUtf8("version"), 1);
    root.insert(QString::fromUtf8("requests"), requests);

    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
}
