#ifndef CDPCLIENT_H
#define CDPCLIENT_H

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>

class QEventLoop;
class QNetworkAccessManager;
class QWebSocket;

//----------------------------------------------

/**
 * @brief Minimal DevTools client: HTTP discovery plus JSON-RPC over WebSocket.
 *
 * The client asks the browser for /json/version, opens the web socket named
 * there and then sends {id, method, params} messages. A reply is matched by id,
 * an event is reported separately. Every wait has a timeout, so a silent
 * browser never blocks a worker forever.
 */
class CdpClient : public QObject
{
    Q_OBJECT

public:
    explicit CdpClient(QObject *parent = 0);

    bool    connectTo(const QString &httpEndpoint, QString *error);
    void    close();
    bool    isConnected() const;
    QString webSocketUrl() const { return _webSocketUrl; }
    QString browserWebSocketUrl() const;
    QString pageWebSocketUrl(QString *error = 0);
    bool    openBlankPage(QString *error = 0);

    /// HTTP only: remember the address and read /json/version, without a page socket.
    bool    probe(const QString &httpEndpoint, QJsonObject *version, QString *error);
    /// Page targets from /json/list, other target kinds removed.
    QJsonArray pages(QString *error);
    /**
     * @brief Open the socket to one page.
     *
     * @a target is "first" or empty for the first page, a target id, or a
     * substring of the address or the title. The buffers of the previous page
     * are dropped, because a page target owns its own console and network.
     */
    bool    selectPage(const QString &target, QString *error);
    QString selectedTargetId() const { return _targetId; }
    QString endpoint() const { return _httpEndpoint; }

    /// /json/version as reported by the browser.
    QJsonObject versionInfo(QString *error);
    /// /json/list: the open pages.
    QJsonArray  targetList(QString *error);

    /// Send a JSON-RPC call and wait for the reply with the same id.
    QJsonObject call(const QString &method, const QJsonObject &params,
                     QString *error, int timeoutMs = 30000);

    /// Wait for a protocol event; an event that already arrived is returned from the backlog.
    bool    waitForEvent(const QString &method, QJsonObject *params,
                         QString *error, int timeoutMs = 30000);

    /// Drop the events already received, so a wait cannot catch the previous page load.
    void    clearEvents();

signals:
    void    eventReceived(const QString &method, const QJsonObject &params);

private slots:
    void    sltTextMessage(const QString &message);

private:
    QByteArray  httpGet(const QString &url, QString *error, int timeoutMs = 15000);
    QByteArray  httpRequest(const QString &url, const QByteArray &method,
                            QString *error, int timeoutMs = 15000);
    bool        openSocket(const QString &wsUrl, QString *error);

    QNetworkAccessManager        *_network;
    QWebSocket                   *_socket;
    QString                       _httpEndpoint;
    QString                       _webSocketUrl;
    QString                       _browserWebSocketUrl;
    QString                       _targetId;
    QHash<int, bool>              _done;
    QHash<int, QJsonObject>       _results;
    QHash<int, QString>           _errors;
    int                           _lastId;
    QEventLoop                   *_callLoop;
    QEventLoop                   *_eventLoop;
    QString                       _waitMethod;
    QJsonObject                   _waitParams;
    bool                          _waitHit;
    QVector<QPair<QString, QJsonObject> > _backlog;
};

#endif // CDPCLIENT_H
