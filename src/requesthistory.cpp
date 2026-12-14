#include "requesthistory.h"
#include "appsettings.h"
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

QString RequestHistory::filePath()
{
    AppSettings *settings = AppSettings::instance();
    if (!settings)
        return QString();
    const QString store = AppSettings::projectStoreDir(settings->projectRoot());
    if (store.isEmpty())
        return QString();
    return QDir(store).filePath(QString::fromUtf8("request_history.json"));
}

//----------------------------------------------

QList<RequestHistoryItem> RequestHistory::items()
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
    return list;
}

//----------------------------------------------

void RequestHistory::add(const QString &text, const QStringList &attachments)
{
    const QString path = filePath();
    if (path.isEmpty())
        return;
    const QString body = text.trimmed();
    if (body.isEmpty() && attachments.isEmpty())
        return;

    QList<RequestHistoryItem> list = items();
    RequestHistoryItem item;
    item.text = body;
    item.attachments = attachments;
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
