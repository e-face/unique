#include "mcphub.h"
#include "idgen.h"
#include "agent.h"
#include "agenttool.h"
#include "applocale.h"
#include "appsettings.h"
#include "projectcontext.h"
#include "appversion.h"
#include "secretbox.h"
#include "toollimits.h"
//----------------------------------------------
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QUuid>

//----------------------------------------------

namespace
{

const int kConnectMs = 20000;
const int kCallMs    = 120000;
const int kMaxTools  = 200;
const int kMaxReply  = 200000;

QString slugText(const QString &text, int maxLen)
{
    QString out;
    const QString lower = text.toLower();
    for (int i = 0; i < lower.size(); ++i)
    {
        const QChar c = lower.at(i);
        if (c.isLetterOrNumber())
        {
            out += c;
            continue;
        }
        if (!out.isEmpty() && !out.endsWith(QLatin1Char('_')))
            out += QLatin1Char('_');
    }
    while (out.endsWith(QLatin1Char('_')))
        out.chop(1);
    if (out.isEmpty())
        out = QString::fromUtf8("x");
    if (out.at(0).isDigit())
        out.prepend(QLatin1Char('s'));
    if (out.size() > maxLen)
        out = out.left(maxLen);
    while (out.endsWith(QLatin1Char('_')))
        out.chop(1);
    return out;
}

QStringList splitArgs(const QString &line)
{
    QStringList out;
    QString cur;
    bool quote = false;
    QChar mark;
    for (int i = 0; i < line.size(); ++i)
    {
        const QChar c = line.at(i);
        if (!quote && (c == QLatin1Char('"') || c == QLatin1Char('\'')))
        {
            quote = true;
            mark = c;
            continue;
        }
        if (quote && c == mark)
        {
            quote = false;
            continue;
        }
        if (!quote && c.isSpace())
        {
            if (!cur.isEmpty())
            {
                out.append(cur);
                cur.clear();
            }
            continue;
        }
        cur += c;
    }
    if (!cur.isEmpty())
        out.append(cur);
    return out;
}

QString resolveProgram(const QString &program)
{
    if (program.contains(QLatin1Char('/')) || program.contains(QLatin1Char('\\'))
        || program.contains(QLatin1Char('.')))
        return program;
#ifdef Q_OS_WIN
    const QString path = QProcessEnvironment::systemEnvironment().value(
        QString::fromUtf8("PATH"));
    const QStringList dirs = path.split(QLatin1Char(';'), QString::SkipEmptyParts);
    const QStringList suffixes =
        QStringList() << QString::fromUtf8(".exe")
                      << QString::fromUtf8(".cmd")
                      << QString::fromUtf8(".bat");
    foreach (const QString &dir, dirs)
    {
        foreach (const QString &suffix, suffixes)
        {
            const QString candidate = QDir(dir).filePath(program + suffix);
            if (QFileInfo(candidate).isFile())
                return candidate;
        }
    }
#else
    Q_UNUSED(program);
#endif
    return program;
}

QString clipText(QString text, int limit)
{
    text.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (text.size() <= limit)
        return text;
    return text.left(limit) + QString::fromUtf8("…");
}

int jsonId(const QJsonValue &value)
{
    if (value.isDouble())
        return int(value.toDouble());
    if (value.isString())
        return value.toString().toInt();
    return -1;
}

QJsonObject objectValue(const QJsonValue &value)
{
    if (value.isObject())
        return value.toObject();
    return QJsonObject();
}

//----------------------------------------------

class McpAgentTool : public AgentTool
{
public:
    McpAgentTool(const QString &id, const QString &templateId, const QString &ownerId,
                 const QString &instanceId, const QString &mcpName,
                 const QString &description, const QJsonObject &schema, QObject *parent)
        : AgentTool(parent)
        , _id(id)
        , _templateId(templateId)
        , _ownerId(ownerId)
        , _serverId(instanceId)
        , _mcpName(mcpName)
        , _description(description)
        , _schema(schema)
    {
    }

    virtual QString name() const
    {
        return _id;
    }

    virtual QString description() const
    {
        return _description;
    }

    virtual QJsonObject parametersSchema() const
    {
        return _schema;
    }

    virtual bool requiresMainThread() const
    {
        return true;
    }

    virtual QString invoke(QString argumentsJson, bool *ok)
    {
        return McpHub::instance()->callForOwner(_templateId, _ownerId, _mcpName,
                                                argumentsJson, ok);
    }

    virtual void interrupt()
    {
        McpHub::instance()->interrupt(_serverId);
    }

private:
    QString     _id;
    QString     _templateId;
    QString     _ownerId;
    QString     _serverId;
    QString     _mcpName;
    QString     _description;
    QJsonObject _schema;
};

}

//----------------------------------------------

class McpHub::McpSession : public QObject
{
public:
    struct ToolRec
    {
        QString     id;
        QString     mcpName;
        QString     title;
        QString     description;
        QJsonObject schema;
    };

    McpSession(const McpServerConfig &config, const QString &instanceId,
               const QString &ownerId, QObject *parent)
        : QObject(parent)
        , _config(config)
        , _instanceId(instanceId)
        , _ownerId(ownerId)
        , _process(0)
        , _network(0)
        , _nextId(0)
        , _callDepth(0)
        , _interrupt(false)
        , _dead(false)
        , _ready(false)
        , _activeReply(0)
        , _aborting(false)
    {
    }

    ~McpSession()
    {
        stopProcess();
    }

    QString serverId() const
    {
        return _config.id;
    }

    QString instanceId() const
    {
        return _instanceId;
    }

    QString ownerId() const
    {
        return _ownerId;
    }

    McpServerConfig config() const
    {
        return _config;
    }

    bool ready() const
    {
        return _ready && !_dead;
    }

    QString errorText() const
    {
        return _error;
    }

    QList<ToolRec> tools() const
    {
        return _tools;
    }

    void stopProcess()
    {
        _dead = true;
        _ready = false;
        if (_process)
        {
            if (_process->state() != QProcess::NotRunning)
            {
                _process->kill();
                _process->waitForFinished(300);
            }
            _process->deleteLater();
            _process = 0;
        }
    }

    void interruptCall()
    {
        _interrupt = true;
    }

    bool connectServer()
    {
        _error.clear();
        _tools.clear();
        _ready = false;
        _dead = false;
        _interrupt = false;
        _replies.clear();
        _buffer.clear();
        _stderr.clear();
        stopProcess();
        _dead = false;
        if (_config.transport == QString::fromUtf8("http"))
            return connectHttp();
        return connectStdio();
    }

    QString callTool(const QString &mcpName, const QJsonObject &args, bool *ok)
    {
        if (ok)
            *ok = false;
        if (!ready())
        {
            return _error.isEmpty()
                   ? QString::fromUtf8("MCP server is not connected.")
                   : _error;
        }
        QJsonObject params;
        params.insert(QString::fromUtf8("name"), mcpName);
        params.insert(QString::fromUtf8("arguments"), args);
        ++_callDepth;
        const QJsonObject result = rpc(QString::fromUtf8("tools/call"), params, kCallMs, false);
        --_callDepth;
        if (_callDepth == 0)
            _interrupt = false;
        if (_dead || result.contains(QString::fromUtf8("__error")))
        {
            const QString message = result.value(QString::fromUtf8("__error")).toString();
            return message.isEmpty()
                   ? QString::fromUtf8("MCP tool call failed.")
                   : message;
        }
        const bool isError = result.value(QString::fromUtf8("isError")).toBool(false);
        QString text = formatResult(result);
        if (text.size() > kMaxReply)
        {
            text = text.left(kMaxReply)
                   + QString::fromUtf8("\n… truncated");
        }
        if (ok)
            *ok = !isError;
        if (text.isEmpty())
            text = isError
                   ? QString::fromUtf8("MCP tool failed.")
                   : QString::fromUtf8("OK");
        return text;
    }

private:
    bool connectStdio()
    {
        const QString program = resolveProgram(_config.command.trimmed());
        if (program.isEmpty())
        {
            _error = McpHub::tr("Specify a command.");
            _dead = true;
            return false;
        }
        _process = new QProcess(this);
        _process->setProcessChannelMode(QProcess::SeparateChannels);
        // One program-wide MCP entry serves every project: $PROJECT in the command
        // line or the work dir becomes the folder of the project that is open now,
        // so the server does not have to be re-configured for every new project.
        QString mcpWorkDir = _config.workDir.trimmed();
        QString mcpArguments = _config.arguments;
        ProjectContext *mcpContext = ProjectContext::active();
        const QString mcpProjectDir = (mcpContext && mcpContext->isOpen())
                ? QDir::toNativeSeparators(mcpContext->root()).trimmed()
                : QString();
        if (!mcpProjectDir.isEmpty())
        {
            mcpWorkDir.replace(QString::fromUtf8("$PROJECT"), mcpProjectDir);
            mcpArguments.replace(QString::fromUtf8("$PROJECT"), mcpProjectDir);
        }
        if (!mcpWorkDir.isEmpty())
            _process->setWorkingDirectory(mcpWorkDir);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        const QStringList lines = _config.environment.split(QLatin1Char('\n'));
        foreach (QString line, lines)
        {
            line = line.trimmed();
            const int eq = line.indexOf(QLatin1Char('='));
            if (eq <= 0)
                continue;
            env.insert(line.left(eq).trimmed(), line.mid(eq + 1));
        }
        _process->setProcessEnvironment(env);
        connect(_process, &QProcess::readyReadStandardOutput, this, [this]() {
            _buffer.append(_process->readAllStandardOutput());
            consume();
        });
        connect(_process, &QProcess::readyReadStandardError, this, [this]() {
            _stderr.append(_process->readAllStandardError());
            if (_stderr.size() > 4000)
                _stderr = _stderr.right(4000);
        });
        connect(_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
            if (_process && _process->state() == QProcess::NotRunning)
                markDead();
        });
        connect(_process, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
                this, [this](int, QProcess::ExitStatus) { markDead(); });
        _process->start(program, splitArgs(mcpArguments));
        if (!_process->waitForStarted(8000))
        {
            _error = _process->errorString();
            markDead();
            return false;
        }
        const QStringList versions =
            QStringList() << QString::fromUtf8("2024-11-05")
                          << QString::fromUtf8("2025-03-26");
        bool inited = false;
        foreach (const QString &version, versions)
        {
            if (_dead)
                break;
            const QJsonObject result = rpc(QString::fromUtf8("initialize"),
                                           initParams(version), kConnectMs, false);
            if (!result.contains(QString::fromUtf8("__error")))
            {
                const QString agreed = result.value(QString::fromUtf8("protocolVersion")).toString();
                _protocol = agreed.isEmpty() ? version : agreed;
                inited = true;
                break;
            }
            _error = result.value(QString::fromUtf8("__error")).toString();
        }
        if (!inited || _dead)
        {
            if (_error.isEmpty())
                _error = stderrHint();
            markDead();
            return false;
        }
        notify(QString::fromUtf8("notifications/initialized"), QJsonObject());
        if (_dead || !loadTools())
        {
            markDead();
            return false;
        }
        _ready = true;
        _error.clear();
        return true;
    }

    bool connectHttp()
    {
        const QUrl url = QUrl::fromUserInput(_config.url.trimmed());
        if (!url.isValid()
            || (url.scheme() != QString::fromUtf8("http")
                && url.scheme() != QString::fromUtf8("https")))
        {
            _error = McpHub::tr("Specify an http or https address.");
            _dead = true;
            return false;
        }
        _httpUrl = url;
        if (!_network)
            _network = new QNetworkAccessManager(this);
        const QStringList versions =
            QStringList() << QString::fromUtf8("2024-11-05")
                          << QString::fromUtf8("2025-03-26");
        bool inited = false;
        foreach (const QString &version, versions)
        {
            _protocol = version;
            const QJsonObject result = rpc(QString::fromUtf8("initialize"),
                                           initParams(version), kConnectMs, false);
            if (!result.contains(QString::fromUtf8("__error")))
            {
                const QString agreed = result.value(QString::fromUtf8("protocolVersion")).toString();
                if (!agreed.isEmpty())
                    _protocol = agreed;
                inited = true;
                break;
            }
            _error = result.value(QString::fromUtf8("__error")).toString();
            _sessionId.clear();
        }
        if (!inited)
        {
            _dead = true;
            return false;
        }
        notify(QString::fromUtf8("notifications/initialized"), QJsonObject());
        if (_dead || !loadTools())
        {
            _dead = true;
            return false;
        }
        _ready = true;
        _error.clear();
        return true;
    }

    QJsonObject initParams(const QString &version) const
    {
        QJsonObject client;
        client.insert(QString::fromUtf8("name"), QString::fromUtf8(UNIQUE_APP_NAME));
        client.insert(QString::fromUtf8("version"), QString::fromUtf8(UNIQUE_APP_VERSION));
        QJsonObject caps;
        QJsonObject roots;
        roots.insert(QString::fromUtf8("listChanged"), false);
        caps.insert(QString::fromUtf8("roots"), roots);
        QJsonObject params;
        params.insert(QString::fromUtf8("protocolVersion"), version);
        params.insert(QString::fromUtf8("capabilities"), caps);
        params.insert(QString::fromUtf8("clientInfo"), client);
        return params;
    }

    bool loadTools()
    {
        _tools.clear();
        QString cursor;
        for (int page = 0; page < 20; ++page)
        {
            QJsonObject params;
            if (!cursor.isEmpty())
                params.insert(QString::fromUtf8("cursor"), cursor);
            const QJsonObject result = rpc(QString::fromUtf8("tools/list"), params, kConnectMs, false);
            if (result.contains(QString::fromUtf8("__error")))
            {
                _error = result.value(QString::fromUtf8("__error")).toString();
                return false;
            }
            const QJsonArray tools = result.value(QString::fromUtf8("tools")).toArray();
            foreach (const QJsonValue &item, tools)
            {
                if (_tools.size() >= kMaxTools)
                    break;
                const QJsonObject obj = item.toObject();
                const QString name = obj.value(QString::fromUtf8("name")).toString().trimmed();
                if (name.isEmpty())
                    continue;
                ToolRec rec;
                rec.mcpName = name;
                rec.title = obj.value(QString::fromUtf8("title")).toString().trimmed();
                if (rec.title.isEmpty())
                    rec.title = name;
                rec.description = obj.value(QString::fromUtf8("description")).toString().trimmed();
                rec.schema = objectValue(obj.value(QString::fromUtf8("inputSchema")));
                if (rec.schema.isEmpty())
                {
                    rec.schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
                    rec.schema.insert(QString::fromUtf8("additionalProperties"), true);
                }
                _tools.append(rec);
            }
            cursor = result.value(QString::fromUtf8("nextCursor")).toString();
            if (cursor.isEmpty() || _tools.size() >= kMaxTools)
                break;
        }
        return true;
    }

    void notify(const QString &method, const QJsonObject &params)
    {
        QJsonObject msg;
        msg.insert(QString::fromUtf8("jsonrpc"), QString::fromUtf8("2.0"));
        msg.insert(QString::fromUtf8("method"), method);
        if (!params.isEmpty())
            msg.insert(QString::fromUtf8("params"), params);
        post(msg, false);
    }

    QJsonObject rpc(const QString &method, const QJsonObject &params, int timeoutMs, bool /*note*/)
    {
        const int id = ++_nextId;
        QJsonObject msg;
        msg.insert(QString::fromUtf8("jsonrpc"), QString::fromUtf8("2.0"));
        msg.insert(QString::fromUtf8("id"), id);
        msg.insert(QString::fromUtf8("method"), method);
        msg.insert(QString::fromUtf8("params"), params);
        if (!post(msg, true))
        {
            QJsonObject err;
            err.insert(QString::fromUtf8("__error"),
                       _error.isEmpty() ? QString::fromUtf8("MCP transport failed.") : _error);
            return err;
        }
        if (!waitId(id, timeoutMs))
        {
            QJsonObject err;
            if (_interrupt)
                err.insert(QString::fromUtf8("__error"), QString::fromUtf8("MCP call interrupted."));
            else if (!_error.isEmpty() && _dead)
                err.insert(QString::fromUtf8("__error"), _error);
            else
                err.insert(QString::fromUtf8("__error"), QString::fromUtf8("MCP server timed out."));
            return err;
        }
        const QJsonObject reply = _replies.take(id);
        if (reply.contains(QString::fromUtf8("error")))
        {
            const QJsonObject errObj = reply.value(QString::fromUtf8("error")).toObject();
            QString message = errObj.value(QString::fromUtf8("message")).toString();
            if (message.isEmpty())
                message = QString::fromUtf8("MCP request failed.");
            QJsonObject err;
            err.insert(QString::fromUtf8("__error"), message);
            return err;
        }
        return objectValue(reply.value(QString::fromUtf8("result")));
    }

    bool post(const QJsonObject &msg, bool track)
    {
        const QByteArray json = QJsonDocument(msg).toJson(QJsonDocument::Compact);
        if (_config.transport != QString::fromUtf8("http"))
        {
            if (!_process || _process->state() == QProcess::NotRunning)
            {
                markDead();
                return false;
            }
            QByteArray frame = json;
            frame.append('\n');
            return _process->write(frame) == frame.size();
        }
        if (!_network)
            _network = new QNetworkAccessManager(this);
        QNetworkRequest req(_httpUrl);
        req.setHeader(QNetworkRequest::ContentTypeHeader,
                      QString::fromUtf8("application/json"));
        req.setRawHeader("Accept", "application/json, text/event-stream");
        if (!_protocol.isEmpty())
            req.setRawHeader("MCP-Protocol-Version", _protocol.toUtf8());
        if (!_sessionId.isEmpty())
            req.setRawHeader("Mcp-Session-Id", _sessionId.toUtf8());
        const QStringList headerLines = _config.headers.split(QLatin1Char('\n'));
        foreach (QString line, headerLines)
        {
            line = line.trimmed();
            const int colon = line.indexOf(QLatin1Char(':'));
            if (colon <= 0)
                continue;
            req.setRawHeader(line.left(colon).trimmed().toUtf8(),
                             line.mid(colon + 1).trimmed().toUtf8());
        }
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
        QNetworkReply *reply = _network->post(req, json);
        if (track)
            _activeReply = reply;
        connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
            ingestHttp(reply->readAll(),
                       reply->header(QNetworkRequest::ContentTypeHeader).toString());
            rememberSession(reply);
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, track]() {
            rememberSession(reply);
            const QByteArray rest = reply->readAll();
            if (!rest.isEmpty())
            {
                ingestHttp(rest, reply->header(QNetworkRequest::ContentTypeHeader).toString());
            }
            if (track
                && reply->error() != QNetworkReply::NoError
                && reply->error() != QNetworkReply::OperationCanceledError
                && _replies.isEmpty())
            {
                _error = reply->errorString();
            }
            if (reply == _activeReply)
                _activeReply = 0;
            reply->deleteLater();
        });
        if (!track)
            waitReply(reply, 8000);
        return true;
    }

    void waitReply(QNetworkReply *reply, int timeoutMs)
    {
        QElapsedTimer elapsed;
        elapsed.start();
        while (reply && !reply->isFinished() && !_interrupt && !_dead)
        {
            if (elapsed.elapsed() >= timeoutMs)
                return;
            pump(40);
        }
    }

    void rememberSession(QNetworkReply *reply)
    {
        if (!reply)
            return;
        const QByteArray id = reply->rawHeader("Mcp-Session-Id");
        if (!id.isEmpty())
            _sessionId = QString::fromUtf8(id);
    }

    void ingestHttp(const QByteArray &chunk, const QString &contentType)
    {
        if (chunk.isEmpty())
            return;
        const bool sse = contentType.contains(QString::fromUtf8("event-stream"))
                         || chunk.startsWith("data:")
                         || chunk.startsWith("event:");
        if (!sse)
        {
            handleMessage(chunk);
            return;
        }
        _sse.append(chunk);
        int split = -1;
        while ((split = _sse.indexOf("\n\n")) >= 0 || (split = _sse.indexOf("\r\n\r\n")) >= 0)
        {
            const int width = _sse.mid(split).startsWith("\r\n\r\n") ? 4 : 2;
            const QByteArray event = _sse.left(split);
            _sse.remove(0, split + width);
            QByteArray data;
            const QList<QByteArray> lines = event.split('\n');
            foreach (QByteArray line, lines)
            {
                if (line.endsWith('\r'))
                    line.chop(1);
                if (line.startsWith("data:"))
                {
                    QByteArray piece = line.mid(5);
                    if (piece.startsWith(' '))
                        piece.remove(0, 1);
                    if (!data.isEmpty())
                        data.append('\n');
                    data.append(piece);
                }
            }
            if (!data.isEmpty())
                handleMessage(data);
        }
    }

    bool waitId(int id, int timeoutMs)
    {
        QElapsedTimer elapsed;
        elapsed.start();
        while (!_replies.contains(id) && !_interrupt && !_dead)
        {
            if (elapsed.elapsed() >= timeoutMs)
                return false;
            pump(40);
        }
        return _replies.contains(id);
    }

    void pump(int ms)
    {
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
        timer.start(ms);
        loop.exec();
    }

    void markDead()
    {
        _dead = true;
        _ready = false;
        if (_error.isEmpty())
            _error = stderrHint();
        if (_error.isEmpty())
            _error = QString::fromUtf8("MCP server stopped.");
    }

    QString stderrHint() const
    {
        QString text = QString::fromUtf8(_stderr).trimmed();
        if (text.size() > 240)
            text = text.right(240);
        return text;
    }

    void consume()
    {
        while (!_buffer.isEmpty())
        {
            int i = 0;
            while (i < _buffer.size())
            {
                const char c = _buffer.at(i);
                if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
                    break;
                ++i;
            }
            if (i > 0)
                _buffer.remove(0, i);
            if (_buffer.isEmpty())
                return;
            if (_buffer.startsWith("Content-Length:") || _buffer.startsWith("content-length:"))
            {
                int headerEnd = _buffer.indexOf("\r\n\r\n");
                int sep = 4;
                if (headerEnd < 0)
                {
                    headerEnd = _buffer.indexOf("\n\n");
                    sep = 2;
                }
                if (headerEnd < 0)
                    return;
                const QByteArray header = _buffer.left(headerEnd);
                const int colon = header.indexOf(':');
                bool okLen = false;
                const int len = colon < 0
                                ? 0
                                : header.mid(colon + 1).trimmed().toInt(&okLen);
                if (!okLen || len < 0 || len > 8 * 1024 * 1024)
                {
                    _buffer.clear();
                    return;
                }
                if (_buffer.size() < headerEnd + sep + len)
                    return;
                const QByteArray body = _buffer.mid(headerEnd + sep, len);
                _buffer.remove(0, headerEnd + sep + len);
                handleMessage(body);
                continue;
            }
            const int nl = _buffer.indexOf('\n');
            if (nl < 0)
                return;
            QByteArray line = _buffer.left(nl);
            _buffer.remove(0, nl + 1);
            if (line.endsWith('\r'))
                line.chop(1);
            if (!line.isEmpty())
                handleMessage(line);
        }
    }

    void handleMessage(const QByteArray &body)
    {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
            return;
        const QJsonObject obj = doc.object();
        const bool hasMethod = obj.contains(QString::fromUtf8("method"));
        const bool hasId = obj.contains(QString::fromUtf8("id"))
                           && !obj.value(QString::fromUtf8("id")).isNull();
        if (hasMethod && hasId)
        {
            answerServer(obj);
            return;
        }
        if (hasMethod)
            return;
        if (!hasId)
            return;
        const int id = jsonId(obj.value(QString::fromUtf8("id")));
        if (id > 0)
        {
            _replies.insert(id, obj);
            if (_activeReply && !_aborting && _activeReply->isRunning())
            {
                _aborting = true;
                _activeReply->abort();
                _aborting = false;
            }
        }
    }

    void answerServer(const QJsonObject &request)
    {
        const QString method = request.value(QString::fromUtf8("method")).toString();
        QJsonObject reply;
        reply.insert(QString::fromUtf8("jsonrpc"), QString::fromUtf8("2.0"));
        reply.insert(QString::fromUtf8("id"), request.value(QString::fromUtf8("id")));
        if (method == QString::fromUtf8("ping"))
        {
            reply.insert(QString::fromUtf8("result"), QJsonObject());
        }
        else if (method == QString::fromUtf8("roots/list"))
        {
            QJsonArray roots;
            ProjectContext *context = ProjectContext::active();
            const QString root = context ? context->root().trimmed() : QString();
            if (!root.isEmpty())
            {
                QJsonObject one;
                one.insert(QString::fromUtf8("uri"), QUrl::fromLocalFile(root).toString());
                one.insert(QString::fromUtf8("name"), QString::fromUtf8("project"));
                roots.append(one);
            }
            QJsonObject result;
            result.insert(QString::fromUtf8("roots"), roots);
            reply.insert(QString::fromUtf8("result"), result);
        }
        else
        {
            QJsonObject err;
            err.insert(QString::fromUtf8("code"), -32601);
            err.insert(QString::fromUtf8("message"), QString::fromUtf8("Method not found"));
            reply.insert(QString::fromUtf8("error"), err);
        }
        post(reply, false);
    }

    static QString formatResult(const QJsonObject &result)
    {
        QString text;
        const QJsonArray content = result.value(QString::fromUtf8("content")).toArray();
        foreach (const QJsonValue &item, content)
        {
            const QJsonObject part = item.toObject();
            const QString type = part.value(QString::fromUtf8("type")).toString();
            if (!text.isEmpty())
                text += QLatin1Char('\n');
            if (type == QString::fromUtf8("text") || part.contains(QString::fromUtf8("text")))
            {
                text += part.value(QString::fromUtf8("text")).toString();
                continue;
            }
            if (type == QString::fromUtf8("image"))
            {
                const QString mime = part.value(QString::fromUtf8("mimeType")).toString();
                const int n = part.value(QString::fromUtf8("data")).toString().size();
                text += QString::fromUtf8("[image %1, %2 chars]").arg(mime).arg(n);
                continue;
            }
            text += QString::fromUtf8(QJsonDocument(part).toJson(QJsonDocument::Compact));
        }
        if (text.isEmpty() && result.contains(QString::fromUtf8("structuredContent")))
        {
            text = QString::fromUtf8(QJsonDocument(result.value(QString::fromUtf8("structuredContent")).toObject())
                                     .toJson(QJsonDocument::Compact));
        }
        return text;
    }

    McpServerConfig          _config;
    QString                  _instanceId;
    QString                  _ownerId;
    QProcess                *_process;
    QNetworkAccessManager   *_network;
    QUrl                     _httpUrl;
    QString                  _sessionId;
    QString                  _protocol;
    QByteArray               _buffer;
    QByteArray               _sse;
    QByteArray               _stderr;
    QHash<int, QJsonObject>  _replies;
    QList<ToolRec>           _tools;
    QString                  _error;
    int                      _nextId;
    int                      _callDepth;
    bool                     _interrupt;
    bool                     _dead;
    bool                     _ready;
    QNetworkReply           *_activeReply;
    bool                     _aborting;
};

//----------------------------------------------

McpHub *McpHub::instance()
{
    static McpHub *hub = new McpHub();
    return hub;
}

//----------------------------------------------

McpHub::McpHub(QObject *parent)
    : QObject(parent)
    , _loading(false)
{
}

//----------------------------------------------

McpHub::~McpHub()
{
    qDeleteAll(_sessions);
    _sessions.clear();
}

//----------------------------------------------

QList<McpServerConfig> McpHub::servers() const
{
    return _servers;
}

//----------------------------------------------

QString McpHub::statusText(const QString &serverId) const
{
    const McpSession *session = 0;
    foreach (const McpSession *item, _sessions)
    {
        if (item && item->serverId() == serverId)
        {
            session = item;
            break;
        }
    }
    bool enabled = true;
    foreach (const McpServerConfig &config, _servers)
    {
        if (config.id == serverId)
        {
            enabled = config.enabled;
            break;
        }
    }
    if (!enabled)
        return tr("off");
    if (!session)
        return tr("not started");
    if (session->ready())
    {
        const int count = session->tools().size();
        if (count == 0)
            return tr("no tools");
        return tr("%1 functions").arg(count);
    }
    const QString error = clipText(session->errorText(), 180);
    if (error.isEmpty())
        return tr("connecting…");
    return tr("error: %1").arg(error);
}

//----------------------------------------------

static QString plainSecret(const QString &stored, bool *wasPlain, bool *failed)
{
    if (wasPlain)
        *wasPlain = false;
    if (failed)
        *failed = false;
    if (stored.isEmpty())
        return QString();
    if (!SecretBox::isSealed(stored))
    {
        if (wasPlain)
            *wasPlain = true;
        return stored;
    }
    bool ok = true;
    const QString plain = SecretBox::open(stored, &ok);
    if (!ok && failed)
        *failed = true;
    return plain;
}

//----------------------------------------------

static QString sealSecret(const QString &id, const QString &plain,
                          QHash<QString, QString> *kept)
{
    if (plain.isEmpty() && kept && kept->contains(id))
        return kept->value(id);
    if (kept)
        kept->remove(id);
    return SecretBox::seal(plain);
}

//----------------------------------------------

void McpHub::load()
{
    _servers.clear();
    bool reseal = false;
    {
    QSettings settings(AppSettings::configDir() + QString::fromUtf8("/mcp.ini"),
                       QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    const int count = settings.beginReadArray(QString::fromUtf8("servers"));
    for (int i = 0; i < count; ++i)
    {
        settings.setArrayIndex(i);
        McpServerConfig config;
        config.id = settings.value(QString::fromUtf8("id")).toString().trimmed();
        config.name = settings.value(QString::fromUtf8("name")).toString().trimmed();
        config.transport = settings.value(QString::fromUtf8("transport"),
                                          QString::fromUtf8("stdio")).toString().trimmed();
        config.command = settings.value(QString::fromUtf8("command")).toString();
        config.arguments = settings.value(QString::fromUtf8("arguments")).toString();
        config.workDir = settings.value(QString::fromUtf8("workDir")).toString();
        const QString storedEnv = settings.value(QString::fromUtf8("environment")).toString();
        const QString storedHeaders = settings.value(QString::fromUtf8("headers")).toString();
        bool envPlain = false;
        bool envFailed = false;
        bool headersPlain = false;
        bool headersFailed = false;
        config.environment = plainSecret(storedEnv, &envPlain, &envFailed);
        config.url = settings.value(QString::fromUtf8("url")).toString();
        config.headers = plainSecret(storedHeaders, &headersPlain, &headersFailed);
        config.enabled = settings.value(QString::fromUtf8("enabled"), true).toBool();
        if (config.id.isEmpty() || config.name.isEmpty())
            continue;
        if (envFailed && !storedEnv.isEmpty())
            _keptSealedEnv.insert(config.id, storedEnv);
        else
            _keptSealedEnv.remove(config.id);
        if (headersFailed && !storedHeaders.isEmpty())
            _keptSealedHeaders.insert(config.id, storedHeaders);
        else
            _keptSealedHeaders.remove(config.id);
        if ((envPlain && !config.environment.isEmpty())
            || (headersPlain && !config.headers.isEmpty()))
            reseal = true;
        if (config.transport != QString::fromUtf8("http"))
            config.transport = QString::fromUtf8("stdio");
        _servers.append(config);
    }
    settings.endArray();
    }
    ensureBundledAgentDesktop();
    if (reseal)
        save();
}

//----------------------------------------------
// agent-desktop (desktop automation over MCP) ships next to Unique:
//   Windows: <program dir>/agent-desktop/agent-desktop.exe
//   Linux:   <program dir>/agent-desktop/agent-desktop
// Its settings entry is written to mcp.ini once, with the full path of the
// program and the argument "mcp". Nothing is started here: Unique never starts
// an MCP server on its own, the model opens it with the mcp_control tool. A
// server entry the user has deleted (settings.ini, mcp/removedServers) is not
// offered again.

void McpHub::ensureBundledAgentDesktop()
{
    const QString id = QString::fromUtf8("agent-desktop");
    for (int i = 0; i < _servers.size(); ++i)
    {
        if (_servers.at(i).id.compare(id, Qt::CaseInsensitive) == 0
            || _servers.at(i).name.compare(id, Qt::CaseInsensitive) == 0)
            return;
    }
#ifdef Q_OS_WIN
    const QString exeName = QString::fromUtf8("agent-desktop.exe");
#else
    const QString exeName = QString::fromUtf8("agent-desktop");
#endif
    const QString dir = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                        + QString::fromUtf8("/agent-desktop"));
    const QString exe = QDir(dir).filePath(exeName);
    const QFileInfo info(exe);
    if (!info.isFile() || !info.isExecutable())
        return;
    AppSettings *settings = AppSettings::instance();
    if (settings && settings->mcpRemovedServers().contains(id))
        return;
    McpServerConfig config;
    config.id = id;
    config.name = id;
    config.transport = QString::fromUtf8("stdio");
    config.command = QDir::toNativeSeparators(info.absoluteFilePath());
    config.arguments = QString::fromUtf8("mcp");
    config.enabled = true;
    _servers.append(config);
    save();
}

//----------------------------------------------

void McpHub::save() const
{
    QDir().mkpath(AppSettings::configDir());
    QSettings settings(AppSettings::configDir() + QString::fromUtf8("/mcp.ini"),
                       QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.remove(QString::fromUtf8("servers"));
    settings.beginWriteArray(QString::fromUtf8("servers"));
    for (int i = 0; i < _servers.size(); ++i)
    {
        settings.setArrayIndex(i);
        const McpServerConfig &config = _servers.at(i);
        settings.setValue(QString::fromUtf8("id"), config.id);
        settings.setValue(QString::fromUtf8("name"), config.name);
        settings.setValue(QString::fromUtf8("transport"), config.transport);
        settings.setValue(QString::fromUtf8("command"), config.command);
        settings.setValue(QString::fromUtf8("arguments"), config.arguments);
        settings.setValue(QString::fromUtf8("workDir"), config.workDir);
        settings.setValue(QString::fromUtf8("environment"),
                          sealSecret(config.id, config.environment, &_keptSealedEnv));
        settings.setValue(QString::fromUtf8("url"), config.url);
        settings.setValue(QString::fromUtf8("headers"),
                          sealSecret(config.id, config.headers, &_keptSealedHeaders));
        settings.setValue(QString::fromUtf8("enabled"), config.enabled);
    }
    settings.endArray();
    settings.sync();
}

//----------------------------------------------

void McpHub::connectServer(const QString &serverId)
{
    // The settings list only holds templates. Editing a template must not start
    // anything: its live instances are closed, and the model opens a new one
    // with the mcp_control tool when a task needs it.
    closeInstancesOfTemplate(serverId);
    emit changed();
}

//----------------------------------------------

void McpHub::sltConnectAll()
{
    if (_loading)
        return;
    _loading = true;
    load();
    _loading = false;
    emit changed();
}

//----------------------------------------------

void McpHub::reconnectAll()
{
    // Nothing auto-starts: drop what is running and re-read the templates.
    closeAllInstances();
    load();
    emit changed();
}

//----------------------------------------------

static QString freshId(const QStringList &taken)
{
    QString id = uniqueNewId(taken);
    id.remove(QLatin1Char('{'));
    id.remove(QLatin1Char('}'));
    return id;
}

QString McpHub::addServer(McpServerConfig config)
{
    if (config.id.trimmed().isEmpty())
    {
        QStringList takenServerIds;
        foreach (const McpServerConfig &existingServer, _servers)
            takenServerIds.append(existingServer.id);
        config.id = freshId(takenServerIds);
    }
    config.name = config.name.trimmed();
    _servers.append(config);
    save();
    // The user added the server back: it may be offered again after a removal.
    if (config.id.compare(QString::fromUtf8("agent-desktop"), Qt::CaseInsensitive) == 0)
        AppSettings::instance()->forgetMcpRemovedServer(QString::fromUtf8("agent-desktop"));
    connectServer(config.id);
    return config.id;
}

//----------------------------------------------

void McpHub::updateServer(const McpServerConfig &config)
{
    for (int i = 0; i < _servers.size(); ++i)
    {
        if (_servers.at(i).id != config.id)
            continue;
        _servers[i] = config;
        save();
        connectServer(config.id);
        return;
    }
}

//----------------------------------------------

void McpHub::removeServer(const QString &serverId)
{
    bool removedBundled = false;
    for (int i = _servers.size() - 1; i >= 0; --i)
    {
        if (_servers.at(i).id == serverId)
        {
            if (_servers.at(i).id.compare(QString::fromUtf8("agent-desktop"),
                                          Qt::CaseInsensitive) == 0)
                removedBundled = true;
            _servers.removeAt(i);
        }
    }
    // The bundled agent-desktop stays deleted: it is not written into mcp.ini
    // again on the next start.
    if (removedBundled)
        AppSettings::instance()->noteMcpRemovedServer(QString::fromUtf8("agent-desktop"));
    save();
    connectServer(serverId);
}

//----------------------------------------------

McpHub::McpSession *McpHub::findSession(const QString &serverId) const
{
    // An instance id wins; a template id falls back to its first live instance.
    foreach (McpSession *session, _sessions)
    {
        if (session && session->instanceId() == serverId)
            return session;
    }
    foreach (McpSession *session, _sessions)
    {
        if (session && session->serverId() == serverId)
            return session;
    }
    return 0;
}

//----------------------------------------------

int McpHub::maxInstances()
{
    return TOOL_LIMIT("mcp", "maxInstances");
}

//----------------------------------------------

bool McpHub::isInstance(const QString &id) const
{
    foreach (McpSession *session, _sessions)
    {
        if (session && session->instanceId() == id)
            return true;
    }
    return false;
}

//----------------------------------------------

int McpHub::instanceCount() const
{
    return _sessions.size();
}

//----------------------------------------------

QString McpHub::instanceFor(const QString &templateId, const QString &ownerId) const
{
    foreach (McpSession *session, _sessions)
    {
        if (!session)
            continue;
        if (session->serverId() == templateId && session->ownerId() == ownerId)
            return session->instanceId();
    }
    return QString();
}

//----------------------------------------------

QString McpHub::openInstance(const QString &templateId, const QString &ownerId,
                             QString *error)
{
    if (error)
        error->clear();
    // One instance per worker and template: opening twice returns the same one.
    const QString existing = instanceFor(templateId, ownerId);
    if (!existing.isEmpty())
        return existing;

    McpServerConfig config;
    bool found = false;
    foreach (const McpServerConfig &item, _servers)
    {
        if (item.id == templateId
            || (!item.name.isEmpty() && item.name.compare(templateId, Qt::CaseInsensitive) == 0))
        {
            config = item;
            found = true;
            break;
        }
    }
    if (!found)
    {
        if (error)
            *error = tr("No such MCP server in the settings: %1").arg(templateId);
        return QString();
    }
    if (!config.enabled)
    {
        if (error)
            *error = tr("MCP server is disabled in the settings: %1").arg(templateId);
        return QString();
    }
    if (_sessions.size() >= maxInstances())
    {
        if (error)
            *error = tr("All %1 MCP instances are busy.").arg(maxInstances());
        return QString();
    }

    const QString instanceId = freshId(QStringList());
    McpSession *session = new McpSession(config, instanceId, ownerId, 0);
    _sessions.append(session);
    emit changed();
    if (!session->connectServer())
    {
        const QString text = session->errorText();
        for (int i = _sessions.size() - 1; i >= 0; --i)
        {
            if (_sessions.at(i) != session)
                continue;
            _sessions.removeAt(i);
            session->stopProcess();
            session->deleteLater();
            break;
        }
        emit changed();
        if (error)
            *error = text.isEmpty() ? tr("MCP server failed to start.") : text;
        return QString();
    }
    emit changed();
    return instanceId;
}

//----------------------------------------------

void McpHub::closeInstancesOfTemplate(const QString &templateId)
{
    bool changedAny = false;
    for (int i = _sessions.size() - 1; i >= 0; --i)
    {
        McpSession *session = _sessions.at(i);
        if (!session || session->serverId() != templateId)
            continue;
        _sessions.removeAt(i);
        session->stopProcess();
        session->deleteLater();
        changedAny = true;
    }
    if (changedAny)
        emit changed();
}

//----------------------------------------------

bool McpHub::closeInstance(const QString &instanceId, const QString &ownerId,
                           QString *error)
{
    if (error)
        error->clear();
    for (int i = _sessions.size() - 1; i >= 0; --i)
    {
        McpSession *session = _sessions.at(i);
        if (!session)
            continue;
        if (session->instanceId() != instanceId)
            continue;
        if (!ownerId.isEmpty() && session->ownerId() != ownerId)
        {
            if (error)
                *error = tr("This MCP instance belongs to another worker.");
            return false;
        }
        _sessions.removeAt(i);
        session->stopProcess();
        session->deleteLater();
        emit changed();
        return true;
    }
    if (error)
        *error = tr("No such MCP instance: %1").arg(instanceId);
    return false;
}

//----------------------------------------------

void McpHub::closeInstancesFor(const QString &ownerId)
{
    if (ownerId.isEmpty())
        return;
    bool closed = false;
    for (int i = _sessions.size() - 1; i >= 0; --i)
    {
        McpSession *session = _sessions.at(i);
        if (!session || session->ownerId() != ownerId)
            continue;
        _sessions.removeAt(i);
        session->stopProcess();
        session->deleteLater();
        closed = true;
    }
    if (closed)
        emit changed();
}

//----------------------------------------------

void McpHub::closeAllInstances()
{
    if (_sessions.isEmpty())
        return;
    for (int i = _sessions.size() - 1; i >= 0; --i)
    {
        McpSession *session = _sessions.at(i);
        if (!session)
            continue;
        session->stopProcess();
        session->deleteLater();
    }
    _sessions.clear();
    emit changed();
}

//----------------------------------------------

QString McpHub::statusReport() const
{
    QStringList lines;
    lines << tr("MCP instances: %1 of %2 used").arg(_sessions.size()).arg(maxInstances());
    if (_servers.isEmpty())
    {
        lines << tr("No MCP servers are configured.");
        return lines.join(QString::fromUtf8("\n"));
    }
    lines << tr("Templates:");
    foreach (const McpServerConfig &config, _servers)
    {
        QString name = config.name.trimmed();
        if (name.isEmpty())
            name = config.id;
        lines << tr("  %1 (%2, %3)").arg(name, config.transport,
                                         config.enabled ? tr("enabled") : tr("off"));
    }
    if (_sessions.isEmpty())
    {
        lines << tr("No instance is open. Open one with mcp_control action=open.");
        return lines.join(QString::fromUtf8("\n"));
    }
    lines << tr("Open instances:");
    foreach (const McpSession *session, _sessions)
    {
        if (!session)
            continue;
        QString templateName = session->serverId();
        foreach (const McpServerConfig &config, _servers)
        {
            if (config.id != session->serverId())
                continue;
            if (!config.name.trimmed().isEmpty())
                templateName = config.name.trimmed();
            break;
        }
        const QString state = session->ready()
                ? tr("%1 tools").arg(session->tools().size())
                : (session->errorText().isEmpty() ? tr("starting…")
                                                  : tr("error: %1").arg(clipText(session->errorText(), 120)));
        lines << tr("  %1: %2, owner %3, %4")
                 .arg(session->instanceId().left(8), templateName,
                      session->ownerId(), state);
    }
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

void McpHub::addInstanceTools(Agent *agent, const QString &instanceId)
{
    if (!agent)
        return;
    McpSession *session = findSession(instanceId);
    if (!session || !session->ready())
        return;
    QString templateName = session->serverId();
    foreach (const McpServerConfig &config, _servers)
    {
        if (config.id != session->serverId())
            continue;
        if (!config.name.trimmed().isEmpty())
            templateName = config.name.trimmed();
        break;
    }
    const QString serverSlug = slugText(templateName, 16);
    QStringList used;
    foreach (const McpSession::ToolRec &rec, session->tools())
    {
        QString id = QString::fromUtf8("mcp_%1_%2")
                         .arg(serverSlug, slugText(rec.mcpName, 32));
        if (id.size() > 64)
            id = id.left(64);
        QString unique = id;
        int n = 2;
        while (used.contains(unique))
        {
            unique = id.left(58) + QString::fromUtf8("_%1").arg(n);
            ++n;
        }
        used.append(unique);
        if (agent->hasTool(unique))
            continue;
        agent->addTool(new McpAgentTool(unique, session->serverId(), session->ownerId(),
                                        session->instanceId(), rec.mcpName,
                                        rec.description, rec.schema, agent));
    }
}

//----------------------------------------------

QList<ToolOffer> McpHub::toolOffers() const
{
    QList<ToolOffer> offers;
    QStringList used;
    _bound.clear();
    foreach (const McpSession *session, _sessions)
    {
        if (!session || !session->ready())
            continue;
        QString serverName;
        foreach (const McpServerConfig &config, _servers)
        {
            if (config.id == session->serverId())
            {
                serverName = config.name.trimmed();
                break;
            }
        }
        if (serverName.isEmpty())
            serverName = session->serverId();
        const QString serverSlug = slugText(serverName, 16);
        foreach (const McpSession::ToolRec &rec, session->tools())
        {
            QString id = QString::fromUtf8("mcp_%1_%2")
                             .arg(serverSlug, slugText(rec.mcpName, 32));
            if (id.size() > 64)
                id = id.left(64);
            QString unique = id;
            int n = 2;
            while (used.contains(unique))
            {
                unique = id.left(58) + QString::fromUtf8("_%1").arg(n);
                ++n;
            }
            used.append(unique);
            ToolOffer offer;
            offer.id = unique;
            offer.title = AppLocale::instance()->toolText(
                offer.id, QString::fromUtf8("name"), QString(), rec.title);
            offer.description = AppLocale::instance()->toolText(
                offer.id, QString::fromUtf8("description"), QString(), rec.description);
            offer.libraryId = QString::fromUtf8("mcp:") + session->serverId();
            offer.libraryTitle = QString::fromUtf8("MCP: ") + serverName;
            offer.builtin = false;
            offer.decisionsOnly = false;
            offers.append(offer);
            McpBound bound;
            bound.serverId = session->serverId();
            bound.mcpName = rec.mcpName;
            bound.description = rec.description.isEmpty() ? rec.title : rec.description;
            bound.schema = rec.schema;
            _bound.insert(unique, bound);
        }
    }
    return offers;
}

//----------------------------------------------

void McpHub::addTools(Agent *agent, const QStringList &enabledIds)
{
    if (!agent)
        return;
    toolOffers();
    foreach (const QString &enabled, enabledIds)
    {
        if (agent->hasTool(enabled))
            continue;
        if (!_bound.contains(enabled))
            continue;
        const McpBound bound = _bound.value(enabled);
        agent->addTool(new McpAgentTool(enabled, bound.serverId, QString(), QString(),
                                        bound.mcpName, bound.description, bound.schema,
                                        agent));
    }
}

//----------------------------------------------

QString McpHub::call(const QString &serverId, const QString &mcpName,
                     const QString &argumentsJson, bool *ok)
{
    if (ok)
        *ok = false;
    McpSession *session = findSession(serverId);
    if (!session || !session->ready())
        return QString::fromUtf8("MCP server is not connected.");
    QJsonObject args;
    const QString trimmed = argumentsJson.trimmed();
    if (!trimmed.isEmpty())
    {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(trimmed.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
            return QString::fromUtf8("MCP arguments must be a JSON object.");
        args = doc.object();
    }
    return session->callTool(mcpName, args, ok);
}

//----------------------------------------------

QString McpHub::callForOwner(const QString &templateId, const QString &ownerId,
                             const QString &mcpName, const QString &argumentsJson,
                             bool *ok)
{
    if (ok)
        *ok = false;
    QString instanceId;
    foreach (McpSession *session, _sessions)
    {
        if (!session || !session->ready())
            continue;
        if (session->serverId() != templateId)
            continue;
        if (!ownerId.isEmpty() && session->ownerId() != ownerId)
            continue;
        instanceId = session->instanceId();
        break;
    }
    if (instanceId.isEmpty())
    {
        return tr("The MCP server \"%1\" is not open. Call mcp_control with "
                  "action=open and server=%1 first.").arg(templateId);
    }
    return call(instanceId, mcpName, argumentsJson, ok);
}

//----------------------------------------------

void McpHub::interrupt(const QString &serverId)
{
    McpSession *session = findSession(serverId);
    if (session)
        session->interruptCall();
}

//----------------------------------------------
