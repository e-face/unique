#include "cdpclient.h"
//----------------------------------------------
#include <QEventLoop>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

//----------------------------------------------

namespace
{

const int kBacklogSize = 128;

} // namespace

//----------------------------------------------

CdpClient::CdpClient(QObject *parent)
    : QObject(parent)
    , _network(new QNetworkAccessManager(this))
    , _socket(0)
    , _lastId(0)
    , _callLoop(0)
    , _eventLoop(0)
    , _waitHit(false)
{
}

//----------------------------------------------

bool CdpClient::isConnected() const
{
    return _socket && _socket->state() == QAbstractSocket::ConnectedState;
}

//----------------------------------------------

QByteArray CdpClient::httpGet(const QString &url, QString *error, int timeoutMs)
{
    return httpRequest(url, QByteArray("GET"), error, timeoutMs);
}

//----------------------------------------------

QByteArray CdpClient::httpRequest(const QString &url, const QByteArray &method,
                                 QString *error, int timeoutMs)
{
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QString::fromUtf8("UniqueBrowser/1.0"));
    QNetworkReply *reply = _network->sendCustomRequest(request, method);
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(reply, SIGNAL(finished()), &loop, SLOT(quit()));
    QObject::connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
    timer.start(timeoutMs);
    loop.exec();
    QByteArray body;
    if (!reply->isFinished())
    {
        reply->abort();
        if (error)
            *error = QString::fromUtf8("No answer from %1 within %2 ms.")
                         .arg(url)
                         .arg(timeoutMs);
        reply->deleteLater();
        return body;
    }
    body = reply->readAll();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || status != 200)
    {
        if (error)
            *error = QString::fromUtf8("GET %1 returned %2: %3")
                         .arg(url)
                         .arg(status)
                         .arg(reply->errorString());
        body.clear();
    }
    reply->deleteLater();
    return body;
}

//----------------------------------------------

QJsonObject CdpClient::versionInfo(QString *error)
{
    if (_httpEndpoint.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The browser endpoint is not known.");
        return QJsonObject();
    }
    const QByteArray body = httpGet(_httpEndpoint + QString::fromUtf8("/json/version"), error);
    if (body.isEmpty())
        return QJsonObject();
    const QJsonDocument document = QJsonDocument::fromJson(body);
    if (!document.isObject())
    {
        if (error)
            *error = QString::fromUtf8("/json/version did not return a JSON object.");
        return QJsonObject();
    }
    return document.object();
}

//----------------------------------------------

QJsonArray CdpClient::targetList(QString *error)
{
    if (_httpEndpoint.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The browser endpoint is not known.");
        return QJsonArray();
    }
    const QByteArray body = httpGet(_httpEndpoint + QString::fromUtf8("/json/list"), error);
    if (body.isEmpty())
        return QJsonArray();
    const QJsonDocument document = QJsonDocument::fromJson(body);
    if (!document.isArray())
    {
        if (error)
            *error = QString::fromUtf8("/json/list did not return a JSON array.");
        return QJsonArray();
    }
    return document.array();
}

//----------------------------------------------

QString CdpClient::pageWebSocketUrl(QString *error)
{
    QString listError;
    const QJsonArray pages = targetList(&listError);
    for (int i = 0; i < pages.size(); ++i)
    {
        const QJsonObject page = pages.at(i).toObject();
        if (page.value(QString::fromUtf8("type")).toString()
            != QString::fromUtf8("page"))
            continue;
        const QString url = page.value(QString::fromUtf8("webSocketDebuggerUrl")).toString();
        if (!url.isEmpty())
            return url;
    }
    if (error)
        *error = listError;
    return QString();
}

//----------------------------------------------

QString CdpClient::browserWebSocketUrl() const
{
    return _browserWebSocketUrl;
}

//----------------------------------------------

bool CdpClient::openBlankPage(QString *error)
{
    // Chrome 111 and newer create a page only on PUT; older builds accept GET.
    const QString address = _httpEndpoint + QString::fromUtf8("/json/new?about:blank");
    if (!httpRequest(address, QByteArray("PUT"), error, 15000).isEmpty())
        return true;
    if (!httpRequest(address, QByteArray("GET"), error, 15000).isEmpty())
        return true;
    return false;
}

//----------------------------------------------

bool CdpClient::probe(const QString &httpEndpoint, QJsonObject *version, QString *error)
{
    close();
    _httpEndpoint = httpEndpoint.trimmed();
    while (_httpEndpoint.endsWith(QChar('/')))
        _httpEndpoint.chop(1);
    if (_httpEndpoint.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The DevTools address is empty.");
        return false;
    }
    const QJsonObject info = versionInfo(error);
    if (info.isEmpty())
        return false;
    _browserWebSocketUrl = info.value(QString::fromUtf8("webSocketDebuggerUrl")).toString();
    if (version)
        *version = info;
    return true;
}

//----------------------------------------------

QJsonArray CdpClient::pages(QString *error)
{
    const QJsonArray all = targetList(error);
    QJsonArray pagesOnly;
    for (int i = 0; i < all.size(); ++i)
    {
        const QJsonObject target = all.at(i).toObject();
        if (target.value(QString::fromUtf8("type")).toString() == QString::fromUtf8("page"))
            pagesOnly.append(target);
    }
    return pagesOnly;
}

//----------------------------------------------

bool CdpClient::openSocket(const QString &wsUrl, QString *error)
{
    if (_socket)
    {
        _socket->close();
        _socket->deleteLater();
        _socket = 0;
    }
    _webSocketUrl = wsUrl;
    _socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    QObject::connect(_socket, SIGNAL(textMessageReceived(QString)),
                     this, SLOT(sltTextMessage(QString)));
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
    QObject::connect(_socket, SIGNAL(connected()), &loop, SLOT(quit()));
    QObject::connect(_socket, SIGNAL(disconnected()), &loop, SLOT(quit()));
    timer.start(15000);
    _socket->open(QUrl(wsUrl));
    loop.exec();
    if (!isConnected())
    {
        if (error)
            *error = QString::fromUtf8("Could not open the DevTools web socket %1: %2")
                         .arg(wsUrl, _socket->errorString());
        close();
        return false;
    }
    return true;
}

//----------------------------------------------

bool CdpClient::selectPage(const QString &target, QString *error)
{
    if (_httpEndpoint.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The browser endpoint is not known. Call browser_attach "
                                       "or browser_open first.");
        return false;
    }
    QJsonArray list = pages(error);
    if (list.isEmpty())
    {
        // No page yet: Chromium can create one through the HTTP endpoint.
        openBlankPage(error);
        list = pages(error);
    }
    if (list.isEmpty())
    {
        if (error && error->isEmpty())
            *error = QString::fromUtf8("The browser reports no page to work with.");
        return false;
    }

    const QString wanted = target.trimmed();
    int chosen = -1;
    if (wanted.isEmpty() || wanted.compare(QString::fromUtf8("first"),
                                           Qt::CaseInsensitive) == 0)
    {
        chosen = 0;
    }
    else
    {
        for (int i = 0; i < list.size() && chosen < 0; ++i)
        {
            if (list.at(i).toObject().value(QString::fromUtf8("id")).toString() == wanted)
                chosen = i;
        }
        const QString needle = wanted.toLower();
        for (int i = 0; i < list.size() && chosen < 0; ++i)
        {
            const QJsonObject page = list.at(i).toObject();
            const QString url =
                page.value(QString::fromUtf8("url")).toString().toLower();
            const QString title =
                page.value(QString::fromUtf8("title")).toString().toLower();
            if (url.contains(needle) || title.contains(needle))
                chosen = i;
        }
        if (chosen < 0)
        {
            if (error)
                *error = QString::fromUtf8("No tab matches \"%1\". Call browser_targets to see "
                                           "the open tabs.").arg(wanted);
            return false;
        }
    }

    const QJsonObject page = list.at(chosen).toObject();
    const QString wsUrl =
        page.value(QString::fromUtf8("webSocketDebuggerUrl")).toString();
    if (wsUrl.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The chosen tab has no DevTools web socket.");
        return false;
    }
    // Another page means another console and another network: the old history is gone.
    _done.clear();
    _results.clear();
    _errors.clear();
    _backlog.clear();
    _targetId = page.value(QString::fromUtf8("id")).toString();
    return openSocket(wsUrl, error);
}

//----------------------------------------------

bool CdpClient::connectTo(const QString &httpEndpoint, QString *error)
{
    if (!probe(httpEndpoint, 0, error))
        return false;
    return selectPage(QString::fromUtf8("first"), error);
}

//----------------------------------------------

void CdpClient::close()
{
    if (_socket)
    {
        _socket->close();
        _socket->deleteLater();
        _socket = 0;
    }
    _webSocketUrl.clear();
    _browserWebSocketUrl.clear();
    _done.clear();
    _results.clear();
    _errors.clear();
    _backlog.clear();
}

//----------------------------------------------

void CdpClient::clearEvents()
{
    _backlog.clear();
}

//----------------------------------------------

void CdpClient::sltTextMessage(const QString &message)
{
    const QJsonDocument document = QJsonDocument::fromJson(message.toUtf8());
    if (!document.isObject())
        return;
    const QJsonObject object = document.object();
    if (object.contains(QString::fromUtf8("id")))
    {
        const int id = object.value(QString::fromUtf8("id")).toInt();
        if (!_done.contains(id))
            return;
        const QJsonObject protocolError =
            object.value(QString::fromUtf8("error")).toObject();
        if (!protocolError.isEmpty())
        {
            _errors.insert(id, QString::fromUtf8("CDP error %1: %2")
                                   .arg(protocolError.value(QString::fromUtf8("code")).toInt())
                                   .arg(protocolError.value(QString::fromUtf8("message")).toString()));
        }
        else
        {
            _results.insert(id, object.value(QString::fromUtf8("result")).toObject());
        }
        _done.insert(id, true);
        if (_callLoop)
            _callLoop->quit();
        return;
    }
    const QString method = object.value(QString::fromUtf8("method")).toString();
    if (method.isEmpty())
        return;
    const QJsonObject params = object.value(QString::fromUtf8("params")).toObject();
    if (method == _waitMethod && _eventLoop)
    {
        _waitParams = params;
        _waitHit = true;
        _eventLoop->quit();
        if (_backlog.size() > kBacklogSize)
            _backlog.remove(0);
        _backlog.append(qMakePair(method, params));
    }
    else
    {
        if (_backlog.size() > kBacklogSize)
            _backlog.remove(0);
        _backlog.append(qMakePair(method, params));
    }
    emit eventReceived(method, params);
}

//----------------------------------------------

QJsonObject CdpClient::call(const QString &method, const QJsonObject &params,
                            QString *error, int timeoutMs)
{
    if (!isConnected())
    {
        if (error)
            *error = QString::fromUtf8("The DevTools connection is not open.");
        return QJsonObject();
    }
    const int id = ++_lastId;
    _done.insert(id, false);
    _results.remove(id);
    _errors.remove(id);

    QJsonObject request;
    request.insert(QString::fromUtf8("id"), id);
    request.insert(QString::fromUtf8("method"), method);
    if (!params.isEmpty())
        request.insert(QString::fromUtf8("params"), params);
    _socket->sendTextMessage(QString::fromUtf8(
        QJsonDocument(request).toJson(QJsonDocument::Compact)));

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
    _callLoop = &loop;
    timer.start(timeoutMs);
    if (!_done.value(id))
        loop.exec();
    _callLoop = 0;

    const bool done = _done.value(id);
    _done.remove(id);
    if (!done)
    {
        if (error)
            *error = QString::fromUtf8("%1 did not answer within %2 ms.")
                         .arg(method)
                         .arg(timeoutMs);
        return QJsonObject();
    }
    const QString failure = _errors.take(id);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return QJsonObject();
    }
    return _results.take(id);
}

//----------------------------------------------

bool CdpClient::waitForEvent(const QString &method, QJsonObject *params,
                            QString *error, int timeoutMs)
{
    for (int i = 0; i < _backlog.size(); ++i)
    {
        if (_backlog.at(i).first != method)
            continue;
        if (params)
            *params = _backlog.at(i).second;
        _backlog.remove(i);
        return true;
    }
    if (!isConnected())
    {
        if (error)
            *error = QString::fromUtf8("The DevTools connection is not open.");
        return false;
    }
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
    _eventLoop = &loop;
    _waitMethod = method;
    _waitHit = false;
    timer.start(timeoutMs);
    loop.exec();
    _eventLoop = 0;
    _waitMethod.clear();
    if (!_waitHit)
    {
        if (error)
            *error = QString::fromUtf8("The event %1 did not arrive within %2 ms.")
                         .arg(method)
                         .arg(timeoutMs);
        return false;
    }
    if (params)
        *params = _waitParams;
    return true;
}
