#include "browsertools.h"


//----------------------------------------------
#include "browserlauncher.h"
#include "browserlocator.h"
#include "cdpclient.h"
#include "cdpsession.h"
#include "projectworkspace.h"
#include "toollimits.h"
#include "worker.h"
//----------------------------------------------
#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStringList>
#include <QUrl>

//----------------------------------------------

namespace
{

bool parseArgs(QString argumentsJson, QJsonObject *object, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(argumentsJson.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        if (error)
            *error = QString::fromUtf8("Invalid JSON arguments.");
        return false;
    }
    if (object)
        *object = document.object();
    return true;
}

//----------------------------------------------

bool addressIsLocal(const QString &url)
{
    const QUrl parsed(url);
    const QString scheme = parsed.scheme().toLower();
    if (scheme.isEmpty() || scheme == QString::fromUtf8("file")
        || scheme == QString::fromUtf8("about") || scheme == QString::fromUtf8("data"))
        return true;
    const QString host = parsed.host().toLower();
    return host == QString::fromUtf8("localhost") || host == QString::fromUtf8("127.0.0.1")
           || host == QString::fromUtf8("::1");
}

//----------------------------------------------

/// A page outside this computer needs the user's permission, the same as a web search.
bool approvedAddress(Worker *owner, const QString &url, bool *ok, QString *error)
{
    if (addressIsLocal(url))
        return true;
    if (!owner)
    {
        if (ok)
            *ok = false;
        if (error)
            *error = QString::fromUtf8("Worker is missing.");
        return false;
    }
    const QString blocked = owner->openingBlockReason();
    if (!blocked.isEmpty())
    {
        if (ok)
            *ok = false;
        if (error)
            *error = blocked;
        return false;
    }
    const QString decision = owner->askPermission(
        QString::fromUtf8("Open the page in the headless browser:\n%1").arg(url), true,
        QString::fromUtf8("tool:internet"));
    if (!decision.startsWith(QString::fromUtf8("approved")))
    {
        if (ok)
            *ok = true;
        if (error)
            *error = QString::fromUtf8("Not opened. User answer: %1").arg(decision);
        return false;
    }
    owner->noteWorkAction();
    return true;
}

//----------------------------------------------

/// One browser connection for the whole program: our own process or a foreign one.
class BrowserRuntime : public QObject
{
public:
    enum Mode { NotConnected, OwnProcess, AttachedProcess };

    static BrowserRuntime *instance()
    {
        static BrowserRuntime *runtime = new BrowserRuntime();
        return runtime;
    }

    BrowserLauncher *launcher() const { return BrowserLauncher::instance(); }
    CdpClient       *client() const { return _client; }
    CdpSession      *session() const { return _session; }

    Mode        mode() const { return _mode; }
    bool        owned() const { return _mode == OwnProcess; }
    bool        connected() const { return _mode != NotConnected; }
    QString     host() const { return _host; }
    int         port() const { return _port; }
    QString     endpoint() const { return _endpoint; }
    QJsonObject version() const { return _version; }

    /// Start our own browser, headless or visible, and connect to its first page.
    bool startOwn(bool headless, const QString &profilePath, QString *error)
    {
        BrowserLauncher *start = launcher();
        if (!start->ensureStarted(error, headless, profilePath))
            return false;
        _client->close();
        _session->reset();
        _mode = OwnProcess;
        _host = QString::fromUtf8("127.0.0.1");
        _port = start->port();
        _endpoint = start->httpEndpoint();
        _version = QJsonObject();
        if (!_client->connectTo(_endpoint, error))
        {
            _mode = NotConnected;
            return false;
        }
        _version = _client->versionInfo(0);
        return _session->ensureReady(error);
    }

    /// Connect to a browser that is already running. Nothing is started here.
    bool attach(const QString &host, int port, const QString &target, QString *error)
    {
        const QString endpoint = QString::fromUtf8("http://%1:%2").arg(host).arg(port);
        QJsonObject info;
        QString probeError;
        if (!_client->probe(endpoint, &info, &probeError))
        {
            if (error)
                *error = noDevtoolsText(host, port, probeError);
            return false;
        }
        // A throwaway browser of ours cannot be handed to anyone: it is stopped.
        if (_mode == OwnProcess)
        {
            _client->close();
            _session->reset();
            launcher()->stop();
        }
        _client->close();
        _session->reset();
        _mode = AttachedProcess;
        _host = host;
        _port = port;
        _endpoint = endpoint;
        _version = info;
        if (!_client->connectTo(endpoint, error))
            return false;
        const QString wanted = target.trimmed();
        if (!wanted.isEmpty()
            && wanted.compare(QString::fromUtf8("first"), Qt::CaseInsensitive) != 0)
        {
            if (!selectTarget(wanted, error))
                return false;
        }
        return _session->ensureReady(error);
    }

    /// Switch to another tab. A new page target has its own console and network.
    bool selectTarget(const QString &target, QString *error)
    {
        if (_mode == NotConnected)
        {
            if (error)
                *error = notConnectedText();
            return false;
        }
        if (!_client->selectPage(target, error))
            return false;
        _session->reset();
        return _session->ensureReady(error);
    }

    QJsonArray pages(QString *error)
    {
        if (_mode == NotConnected)
        {
            if (error)
                *error = notConnectedText();
            return QJsonArray();
        }
        return _client->pages(error);
    }

    /// Every page tool starts here: connected, socket open, domains enabled.
    bool ensureReady(QString *error)
    {
        if (_mode == NotConnected)
        {
            if (error)
                *error = notConnectedText();
            return false;
        }
        if (_mode == OwnProcess && !launcher()->isRunning())
        {
            _mode = NotConnected;
            if (error)
                *error = notConnectedText();
            return false;
        }
        if (_client->isConnected())
            return true;
        // The socket dropped: reconnect to the same address and the same page.
        _session->reset();
        if (!_client->connectTo(_endpoint, error))
            return false;
        return _session->ensureReady(error);
    }

    /// Disconnect. Only a browser of our own is stopped; a foreign one keeps running.
    void close()
    {
        _client->close();
        _session->reset();
        if (_mode == OwnProcess)
            launcher()->stop();
        _mode = NotConnected;
        _host.clear();
        _port = 0;
        _endpoint.clear();
        _version = QJsonObject();
    }

    static QString notConnectedText()
    {
        return QString::fromUtf8(
            "The browser is not connected. Call browser_open to start your own browser, or "
            "browser_attach to connect to a browser that is already running with "
            "--remote-debugging-port=N --user-data-dir=<folder>.");
    }

    static QString noDevtoolsText(const QString &host, int port, const QString &detail)
    {
        QString text =
            QString::fromUtf8(
                "No DevTools port answers at %1:%2.\n"
                "A browser started without --remote-debugging-port cannot be attached to: "
                "Chromium does not open DevTools after the fact, so a window that is already "
                "running without the port stays out of reach even when it is right there on "
                "the screen.\n"
                "Start the browser again with a debugging port and a separate profile:\n"
                "  msedge.exe --remote-debugging-port=9222 --user-data-dir=\"%%TEMP%%\\unique-profile\"\n"
                "or chrome.exe with the same two arguments. Recent Chrome and Edge refuse the "
                "debugging port on the default profile, which is why --user-data-dir is "
                "required. Then call browser_attach with that host and port.")
                .arg(host)
                .arg(port);
        if (!detail.isEmpty())
            text += QString::fromUtf8("\nDetail: ") + detail;
        return text;
    }

private:
    BrowserRuntime()
        : _client(new CdpClient(this))
        , _session(new CdpSession(_client, this))
        , _mode(NotConnected)
        , _port(0)
    {
    }

    CdpClient   *_client;
    CdpSession  *_session;
    Mode         _mode;
    QString      _host;
    int          _port;
    QString      _endpoint;
    QJsonObject  _version;
};

//----------------------------------------------

QString describeRuntime()
{
    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->connected())
        return QString::fromUtf8("The browser is not connected. Call browser_open or "
                                 "browser_attach.");
    QString text;
    if (runtime->owned())
    {
        BrowserLauncher *launcher = runtime->launcher();
        text = QString::fromUtf8("ownership: own process started by Unique (%1)")
                   .arg(launcher->family());
        text += QString::fromUtf8("\nheadless: %1")
                    .arg(launcher->headless() ? QString::fromUtf8("true")
                                              : QString::fromUtf8("false"));
        if (!launcher->executable().isEmpty())
            text += QString::fromUtf8("\nexecutable: ") + launcher->executable();
        text += QString::fromUtf8("\nprofile: ") + launcher->profileDir();
    }
    else
    {
        text = QString::fromUtf8("ownership: another process, not started by Unique "
                                 "(browser_close will not stop it)");
    }
    text += QString::fromUtf8("\nport: %1\nendpoint: %2")
                .arg(runtime->port())
                .arg(runtime->endpoint());
    const QJsonObject version = runtime->version();
    const QString browser = version.value(QString::fromUtf8("Browser")).toString();
    if (!browser.isEmpty())
        text += QString::fromUtf8("\nversion: ") + browser;
    const QString target = runtime->client()->selectedTargetId();
    text += QString::fromUtf8("\ntarget: %1")
                .arg(target.isEmpty() ? QString::fromUtf8("(none)") : target);
    return text;
}

//----------------------------------------------

QString jsonScalar(const QJsonObject &object, const QString &key)
{
    const QJsonValue value = object.value(key);
    if (value.isString())
        return value.toString();
    if (value.isDouble())
        return QString::number(value.toInt());
    return QString();
}

//----------------------------------------------

/// Every page tool needs the same start: connected, socket open, domains enabled.
BrowserRuntime *runtimeReady(QString *error)
{
    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->ensureReady(error))
        return 0;
    return runtime;
}

//----------------------------------------------

/// ___project___/tmp inside the project, created on demand.
QString projectTempPath(ProjectWorkspace *workspace, const QString &leaf)
{
    QString base;
    if (workspace && workspace->isSet())
        base = QDir(workspace->root()).filePath(QString::fromUtf8("___project___/tmp"));
    if (base.isEmpty())
        base = QDir::tempPath();
    QDir().mkpath(base);
    return QDir(base).filePath(leaf);
}

} // namespace

//----------------------------------------------

BrowserLaunchTool::BrowserLaunchTool(Worker *owner, ProjectWorkspace *workspace,
                                     QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserLaunchTool::name() const
{
    return QString::fromUtf8("browser_launch");
}

QString BrowserLaunchTool::description() const
{
    return QString::fromUtf8(
        "Starts your own Chromium-based browser with the DevTools port open and returns the "
        "endpoint and the port. headless=false opens a normal visible window with a separate "
        "profile in ___project___/tmp: the user can work in that window while the agent drives "
        "it. One process serves the whole program: a second call returns the running one. To "
        "reach a browser that is already running instead, use browser_attach; a browser "
        "started without --remote-debugging-port cannot be reached at all. Close your own "
        "browser with browser_close when the work is done.");
}

QJsonObject BrowserLaunchTool::parametersSchema() const
{
    QJsonObject headless;
    headless.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    headless.insert(QString::fromUtf8("description"),
                    QString::fromUtf8(
                              "Run without a window. Default true. false opens a "
                              "visible window the user can work in."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("headless"), headless);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserLaunchTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const bool headless = args.value(QString::fromUtf8("headless")).toBool(true);
    BrowserRuntime *runtime = BrowserRuntime::instance();
    QString profilePath;
    if (!headless)
        profilePath = projectTempPath(_workspace, QString::fromUtf8("profile-visible"));
    if (!runtime->startOwn(headless, profilePath, &error))
    {
        if (ok)
            *ok = false;
        return error.isEmpty() ? BrowserLocator::locate().errorText() : error;
    }
    if (ok)
        *ok = true;
    QString text = describeRuntime();
    if (!headless)
    {
        text += QString::fromUtf8(
                    "\nThe window stays open. To reach it after Unique restarts, call "
                    "browser_attach with port %1; the profile %2 keeps the session.")
                    .arg(runtime->port())
                    .arg(profilePath);
    }
    return text;
}

//----------------------------------------------

BrowserStatusTool::BrowserStatusTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

QString BrowserStatusTool::name() const
{
    return QString::fromUtf8("browser_status");
}

QString BrowserStatusTool::description() const
{
    return QString::fromUtf8(
        "Reports the connection: whether the browser is our own process or another one we "
        "only attached to, its family, executable and version, the DevTools port and "
        "endpoint, the profile folder, the chosen tab and the number of open tabs. When "
        "nothing is connected it says so and names browser_open and browser_attach.");
}

QJsonObject BrowserStatusTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

QString BrowserStatusTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->connected())
    {
        if (ok)
            *ok = true;
        return QString::fromUtf8(
            "The browser is not connected. Call browser_open to start your own browser or "
            "browser_attach to connect to one that is already running with a DevTools port.");
    }
    QString text = describeRuntime();
    error.clear();
    if (runtime->ensureReady(&error))
    {
        const QJsonArray pages = runtime->pages(0);
        text += QString::fromUtf8("\ntabs: %1").arg(pages.size());
        const QString selected = runtime->client()->selectedTargetId();
        for (int i = 0; i < pages.size(); ++i)
        {
            const QJsonObject page = pages.at(i).toObject();
            const bool current =
                page.value(QString::fromUtf8("id")).toString() == selected;
            text += QString::fromUtf8("\n%1 %2 | %3")
                        .arg(current ? QString::fromUtf8("*") : QString::fromUtf8("-"),
                             jsonScalar(page, QString::fromUtf8("title")),
                             jsonScalar(page, QString::fromUtf8("url")));
        }
    }
    else if (!error.isEmpty())
    {
        text += QString::fromUtf8("\nDevTools: ") + error;
    }
    if (ok)
        *ok = true;
    return text;
}

//----------------------------------------------

BrowserOpenTool::BrowserOpenTool(Worker *owner, ProjectWorkspace *workspace,
                                 QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserOpenTool::name() const
{
    return QString::fromUtf8("browser_open");
}

QString BrowserOpenTool::description() const
{
    return QString::fromUtf8(
        "Opens an address and waits for the load event. Without target it works in the tab "
        "that is already chosen; with target it first switches to an existing tab (a tab id, "
        "a substring of its address or title, or first) instead of opening a new one, and the "
        "console and network buffers start empty for that tab. A local page (file:///, "
        "localhost, 127.0.0.1) opens at once; an outside address needs the user's "
        "confirmation. Starts your own browser if nothing is connected yet.");
}

QJsonObject BrowserOpenTool::parametersSchema() const
{
    QJsonObject url;
    url.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    url.insert(QString::fromUtf8("description"),
               QString::fromUtf8( "Address to open: http(s) or file:/// for a local page."));

    QJsonObject width;
    width.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    width.insert(QString::fromUtf8("description"),
                 QString::fromUtf8( "Viewport width in pixels, %1 to %2. Default %3.")
                     .arg(TOOL_LIMIT("browser", "widthMin"))
                     .arg(TOOL_LIMIT("browser", "widthMax"))
                     .arg(TOOL_LIMIT("browser", "widthDefault")));

    QJsonObject height;
    height.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    height.insert(QString::fromUtf8("description"),
                  QString::fromUtf8( "Viewport height in pixels, %1 to %2. Default %3.")
                      .arg(TOOL_LIMIT("browser", "heightMin"))
                      .arg(TOOL_LIMIT("browser", "heightMax"))
                      .arg(TOOL_LIMIT("browser", "heightDefault")));

    QJsonObject target;
    target.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    target.insert(QString::fromUtf8("description"),
                  QString::fromUtf8( "Existing tab to switch to: its id, a substring of its "
                                    "address or title, or first. Empty means the chosen tab."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("url"), url);
    properties.insert(QString::fromUtf8("target"), target);
    properties.insert(QString::fromUtf8("width"), width);
    properties.insert(QString::fromUtf8("height"), height);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserOpenTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString target = args.value(QString::fromUtf8("target")).toString().trimmed();
    QString url = args.value(QString::fromUtf8("url")).toString().trimmed();
    if (url.isEmpty() && target.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("url is empty. Give an address, or target to switch to an "
                                 "existing tab.");
    }
    if (!url.contains(QString::fromUtf8("://")))
    {
        // A bare path is a project file, not an address.
        if (_workspace)
        {
            QString absolute;
            QString pathError;
            if (_workspace->resolvePath(url, true, false, &absolute, &pathError))
                url = QUrl::fromLocalFile(absolute).toString();
        }
    }
    if (!url.isEmpty() && !approvedAddress(_owner, url, ok, &error))
        return error;

    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->ensureReady(&error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!target.isEmpty() && !runtime->selectTarget(target, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (url.isEmpty())
    {
        QString title;
        QString current;
        runtime->session()->pageTitle(&title, 0);
        runtime->session()->pageUrl(&current, 0);
        if (ok)
            *ok = true;
        return QString::fromUtf8("Switched to tab: %1\ntitle: %2\ntarget: %3")
            .arg(current, title, runtime->client()->selectedTargetId());
    }
    int width = args.value(QString::fromUtf8("width"))
                    .toInt(TOOL_LIMIT("browser", "widthDefault"));
    int height = args.value(QString::fromUtf8("height"))
                     .toInt(TOOL_LIMIT("browser", "heightDefault"));
    if (width < TOOL_LIMIT("browser", "widthMin") || width > TOOL_LIMIT("browser", "widthMax"))
        width = TOOL_LIMIT("browser", "widthDefault");
    if (height < TOOL_LIMIT("browser", "heightMin")
        || height > TOOL_LIMIT("browser", "heightMax"))
        height = TOOL_LIMIT("browser", "heightDefault");
    if (!runtime->session()->setViewport(width, height, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!runtime->session()->navigate(url, &error, 45000))
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString title;
    QString finalUrl;
    runtime->session()->pageTitle(&title, 0);
    runtime->session()->pageUrl(&finalUrl, 0);
    if (ok)
        *ok = true;
    return QString::fromUtf8("Opened: %1\ntitle: %2\nviewport: %3x%4")
        .arg(finalUrl.isEmpty() ? url : finalUrl, title)
        .arg(width)
        .arg(height);
}

//----------------------------------------------

BrowserScreenshotTool::BrowserScreenshotTool(Worker *owner, ProjectWorkspace *workspace,
                                             QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
    , _counter(0)
{
}

QString BrowserScreenshotTool::name() const
{
    return QString::fromUtf8("browser_screenshot");
}

QString BrowserScreenshotTool::description() const
{
    return QString::fromUtf8(
        "Saves a PNG of the open page. full_page also captures the part below the "
        "viewport. The file goes to the given project path, otherwise into "
        "___project___/tmp. Works with your own browser and with one reached by "
        "browser_attach, so the page must be connected first.");
}

QJsonObject BrowserScreenshotTool::parametersSchema() const
{
    QJsonObject path;
    path.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    path.insert(QString::fromUtf8("description"),
                QString::fromUtf8( "Project path of the PNG. Empty means ___project___/tmp."));

    QJsonObject fullPage;
    fullPage.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    fullPage.insert(QString::fromUtf8("description"),
                    QString::fromUtf8( "Capture the whole page, not only the viewport. Default false."));

    QJsonObject width;
    width.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    width.insert(QString::fromUtf8("description"),
                 QString::fromUtf8( "Viewport width in pixels, %1 to %2. Default current.")
                     .arg(TOOL_LIMIT("browser", "widthMin"))
                     .arg(TOOL_LIMIT("browser", "widthMax")));

    QJsonObject height;
    height.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    height.insert(QString::fromUtf8("description"),
                  QString::fromUtf8( "Viewport height in pixels, %1 to %2. Default current.")
                      .arg(TOOL_LIMIT("browser", "heightMin"))
                      .arg(TOOL_LIMIT("browser", "heightMax")));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("path"), path);
    properties.insert(QString::fromUtf8("full_page"), fullPage);
    properties.insert(QString::fromUtf8("width"), width);
    properties.insert(QString::fromUtf8("height"), height);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserScreenshotTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const bool fullPage = args.value(QString::fromUtf8("full_page")).toBool(false);
    const int width = args.value(QString::fromUtf8("width")).toInt(0);
    const int height = args.value(QString::fromUtf8("height")).toInt(0);

    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (width > 0 && height > 0
        && !runtime->session()->setViewport(width, height, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }

    QString target;
    const QString requested = args.value(QString::fromUtf8("path")).toString().trimmed();
    if (requested.isEmpty())
    {
        QString dir;
        if (_workspace)
        {
            _workspace->ensureTempDir();
            dir = _workspace->tempDir();
        }
        if (dir.isEmpty())
            dir = QDir::tempPath();
        ++_counter;
        target = QDir(dir).filePath(QString::fromUtf8("browser-shot-%1-%2.png")
                                        .arg(QDateTime::currentDateTime()
                                                 .toString(QString::fromUtf8("yyyyMMdd-HHmmss")))
                                        .arg(_counter));
    }
    else
    {
        QString absolute;
        QString pathError;
        if (_workspace)
        {
            if (!_workspace->resolvePath(requested, false, true, &absolute, &pathError))
            {
                if (ok)
                    *ok = false;
                return pathError;
            }
        }
        else
        {
            absolute = requested;
        }
        QDir().mkpath(QFileInfo(absolute).absolutePath());
        target = absolute;
    }

    QByteArray png;
    if (!runtime->session()->screenshot(target, fullPage, &error, &png))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    const QString shown = _workspace ? _workspace->toRelative(target) : target;
    return QString::fromUtf8("Screenshot saved: %1\nsize: %2 bytes\nfull_page: %3")
        .arg(shown)
        .arg(png.size())
        .arg(fullPage ? QString::fromUtf8("true") : QString::fromUtf8("false"));
}

//----------------------------------------------

BrowserCloseTool::BrowserCloseTool(Worker *owner, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
{
}

QString BrowserCloseTool::name() const
{
    return QString::fromUtf8("browser_close");
}

QString BrowserCloseTool::description() const
{
    return QString::fromUtf8(
        "Ends the browser connection. For a browser that Unique started itself the process "
        "is stopped and its profile removed. For a browser reached with browser_attach the "
        "process belongs to someone else and keeps running: only the connection is closed "
        "and the answer says so. Safe to call when nothing is connected.");
}

QJsonObject BrowserCloseTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

QString BrowserCloseTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = BrowserRuntime::instance();
    const bool owned = runtime->owned();
    const bool wasConnected = runtime->connected();
    const QString endpoint = runtime->endpoint();
    runtime->close();
    if (ok)
        *ok = true;
    if (!wasConnected)
        return QString::fromUtf8("Nothing was connected.");
    if (owned)
        return QString::fromUtf8("The browser of Unique is stopped and its profile is removed.");
    return QString::fromUtf8(
               "Disconnected from %1. That browser was not started by Unique, so it keeps "
               "running with its tabs: browser_close never stops a foreign process.")
        .arg(endpoint);
}

//----------------------------------------------
// browser_dom
//----------------------------------------------
BrowserDomTool::BrowserDomTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserDomTool::name() const
{
    return QString::fromUtf8("browser_dom");
}

QString BrowserDomTool::description() const
{
    return QString::fromUtf8(
        "Shows the structure of the open page. Without selector it returns a compact tree of "
        "tags with id, class, type, href, src and alt. With selector it returns the HTML of "
        "that node; html=false returns only the tag tree inside the node. depth limits the "
        "levels, -1 or 0 means the whole subtree. Use it before browser_click or "
        "browser_styles to learn what the page has.");
}

QJsonObject BrowserDomTool::parametersSchema() const
{
    QJsonObject selector;
    selector.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    selector.insert(QString::fromUtf8("description"),
                    QString::fromUtf8( "CSS selector of the node. Empty means the whole page."));

    QJsonObject html;
    html.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    html.insert(QString::fromUtf8("description"),
                QString::fromUtf8(
                          "Return the HTML of the node instead of the tag tree. "
                          "Default false."));

    QJsonObject depth;
    depth.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    depth.insert(QString::fromUtf8("description"),
                 QString::fromUtf8( "How many levels to show. 0 or -1 means all of them."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("selector"), selector);
    properties.insert(QString::fromUtf8("html"), html);
    properties.insert(QString::fromUtf8("depth"), depth);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserDomTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString selector = args.value(QString::fromUtf8("selector")).toString().trimmed();
    const bool html = args.value(QString::fromUtf8("html")).toBool(false);
    const int depth = args.value(QString::fromUtf8("depth")).toInt(0);

    QString text;
    const bool success = selector.isEmpty()
                             ? runtime->session()->domTree(depth, &text, &error)
                             : runtime->session()->domNode(selector, html, depth, &text, &error);
    if (!success)
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return text.isEmpty() ? QString::fromUtf8("The page has no visible elements.") : text;
}

//----------------------------------------------
// browser_text
//----------------------------------------------

BrowserTextTool::BrowserTextTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserTextTool::name() const
{
    return QString::fromUtf8("browser_text");
}

QString BrowserTextTool::description() const
{
    return QString::fromUtf8(
        "Returns the visible text of the page, or of one node when selector is set. The text "
        "is cut at %1 characters and says so when it happens. Use it to read what the user "
        "would see, instead of parsing HTML in browser_eval.")
        .arg(TOOL_LIMIT("browser", "textMaxChars"));
}

QJsonObject BrowserTextTool::parametersSchema() const
{
    QJsonObject selector;
    selector.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    selector.insert(QString::fromUtf8("description"),
                    QString::fromUtf8( "CSS selector of the node. Empty means the whole page."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("selector"), selector);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserTextTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString selector = args.value(QString::fromUtf8("selector")).toString().trimmed();
    QString text;
    bool truncated = false;
    if (!runtime->session()->pageText(selector, &text, &truncated, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    if (text.trimmed().isEmpty())
        return QString::fromUtf8("The page has no visible text.");
    return truncated ? QString::fromUtf8("(the text is truncated)\n") + text : text;
}

//----------------------------------------------
// browser_styles
//----------------------------------------------

BrowserStylesTool::BrowserStylesTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserStylesTool::name() const
{
    return QString::fromUtf8("browser_styles");
}

QString BrowserStylesTool::description() const
{
    return QString::fromUtf8(
        "Returns the computed style of a node exactly as the browser calculates it: display, "
        "position, size, margins, paddings, fonts, colours, borders, overflow, opacity, "
        "z-index and the flex or grid properties when the node is a layout box. The first line "
        "gives the bounding box from getBoundingClientRect. Use it to explain why an element "
        "looks wrong instead of guessing from CSS files.");
}

QJsonObject BrowserStylesTool::parametersSchema() const
{
    QJsonObject selector;
    selector.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    selector.insert(QString::fromUtf8("description"), QString::fromUtf8( "CSS selector of the node."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("selector"), selector);

    QJsonArray required;
    required.append(QString::fromUtf8("selector"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

QString BrowserStylesTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString selector = args.value(QString::fromUtf8("selector")).toString().trimmed();
    if (selector.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("selector is empty.");
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString text;
    if (!runtime->session()->computedStyles(selector, &text, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return text;
}

//----------------------------------------------
// browser_eval
//----------------------------------------------

BrowserEvalTool::BrowserEvalTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserEvalTool::name() const
{
    return QString::fromUtf8("browser_eval");
}

QString BrowserEvalTool::description() const
{
    return QString::fromUtf8(
        "Runs one JavaScript expression in the open page with returnByValue and awaitPromise, "
        "so a value or a promise result comes back as JSON text. A thrown error is reported as "
        "a short readable line, not as a stack. Use it for computed numbers and small checks "
        "that the other browser tools do not cover.");
}

QJsonObject BrowserEvalTool::parametersSchema() const
{
    QJsonObject expression;
    expression.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    expression.insert(QString::fromUtf8("description"),
                      QString::fromUtf8( "JavaScript expression or statement to evaluate."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("expression"), expression);

    QJsonArray required;
    required.append(QString::fromUtf8("expression"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

QString BrowserEvalTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString expression = args.value(QString::fromUtf8("expression")).toString();
    if (expression.trimmed().isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("expression is empty.");
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString value;
    bool exception = false;
    if (!runtime->session()->evaluate(expression, &value, &exception, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (exception)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("The expression threw: %1").arg(value);
    }
    if (ok)
        *ok = true;
    return value.isEmpty() ? QString::fromUtf8("(no value)") : value;
}

//----------------------------------------------
// browser_console
//----------------------------------------------

BrowserConsoleTool::BrowserConsoleTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserConsoleTool::name() const
{
    return QString::fromUtf8("browser_console");
}

QString BrowserConsoleTool::description() const
{
    return QString::fromUtf8(
        "Returns the console and log lines collected since the page was opened: level, text, "
        "source and line number. Runtime and Log are enabled from the start, so an error that "
        "appeared on load is already here. only_errors keeps the errors only; limit keeps the "
        "last lines.");
}

QJsonObject BrowserConsoleTool::parametersSchema() const
{
    QJsonObject limit;
    limit.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    limit.insert(QString::fromUtf8("description"),
                 QString::fromUtf8( "How many last lines to return, 1 to %1. Default %2.")
                     .arg(TOOL_LIMIT("browser", "consoleMax"))
                     .arg(TOOL_LIMIT("browser", "consoleDefault")));

    QJsonObject onlyErrors;
    onlyErrors.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    onlyErrors.insert(QString::fromUtf8("description"),
                      QString::fromUtf8( "Return only error lines. Default false."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("limit"), limit);
    properties.insert(QString::fromUtf8("only_errors"), onlyErrors);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserConsoleTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    int limit = args.value(QString::fromUtf8("limit"))
                    .toInt(TOOL_LIMIT("browser", "consoleDefault"));
    if (limit < 1 || limit > TOOL_LIMIT("browser", "consoleMax"))
        limit = TOOL_LIMIT("browser", "consoleDefault");
    const bool onlyErrors = args.value(QString::fromUtf8("only_errors")).toBool(false);

    const QVector<ConsoleEntry> entries = runtime->session()->consoleEntries(limit, onlyErrors);
    if (entries.isEmpty())
    {
        if (ok)
            *ok = true;
        return onlyErrors
                   ? QString::fromUtf8("No console errors were collected.")
                   : QString::fromUtf8("The console is empty.");
    }
    QStringList lines;
    for (int i = 0; i < entries.size(); ++i)
    {
        const ConsoleEntry &entry = entries.at(i);
        QString place = entry.source;
        if (entry.line > 0)
            place += QString::fromUtf8(":%1").arg(entry.line);
        lines << QString::fromUtf8("[%1] %2 (%3)")
                     .arg(entry.level.isEmpty() ? QString::fromUtf8("log") : entry.level,
                          entry.text, place);
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8("%1 console line(s):\n%2")
        .arg(entries.size())
        .arg(lines.join(QChar('\n')));
}

//----------------------------------------------
// browser_network
//----------------------------------------------

BrowserNetworkTool::BrowserNetworkTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserNetworkTool::name() const
{
    return QString::fromUtf8("browser_network");
}

QString BrowserNetworkTool::description() const
{
    return QString::fromUtf8(
        "Returns the network requests of the page: method, address, status, resource type, "
        "mime type and size. Network is switched on by the first call, so open the page again "
        "if it was loaded earlier. only_failed keeps the requests that failed and the answers "
        "with status 4xx or 5xx: a broken picture or style sheet shows up here at once.");
}

QJsonObject BrowserNetworkTool::parametersSchema() const
{
    QJsonObject limit;
    limit.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    limit.insert(QString::fromUtf8("description"),
                 QString::fromUtf8( "How many last requests to return, 1 to %1. Default %2.")
                     .arg(TOOL_LIMIT("browser", "networkMax"))
                     .arg(TOOL_LIMIT("browser", "networkDefault")));

    QJsonObject onlyFailed;
    onlyFailed.insert(QString::fromUtf8("type"), QString::fromUtf8("boolean"));
    onlyFailed.insert(QString::fromUtf8("description"),
                      QString::fromUtf8(
                                "Return failed requests and 4xx/5xx answers only. "
                                "Default false."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("limit"), limit);
    properties.insert(QString::fromUtf8("only_failed"), onlyFailed);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserNetworkTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (!runtime->session()->enableNetwork(&error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    int limit = args.value(QString::fromUtf8("limit"))
                    .toInt(TOOL_LIMIT("browser", "networkDefault"));
    if (limit < 1 || limit > TOOL_LIMIT("browser", "networkMax"))
        limit = TOOL_LIMIT("browser", "networkDefault");
    const bool onlyFailed = args.value(QString::fromUtf8("only_failed")).toBool(false);

    const QVector<NetworkEntry> entries =
        runtime->session()->networkEntries(limit, onlyFailed);
    if (entries.isEmpty())
    {
        if (ok)
            *ok = true;
        return onlyFailed
                   ? QString::fromUtf8("No failed request was collected.")
                   : QString::fromUtf8("No request was collected yet. Reopen the page so the "
                                       "requests pass through the enabled network domain.");
    }
    QStringList lines;
    for (int i = 0; i < entries.size(); ++i)
    {
        const NetworkEntry &entry = entries.at(i);
        QString status = entry.status > 0 ? QString::number(entry.status)
                                          : QString::fromUtf8("(no answer)");
        if (entry.failed)
            status += QString::fromUtf8(" failed");
        QString line = QString::fromUtf8("%1 %2 -> %3").arg(entry.method, entry.url, status);
        if (!entry.resourceType.isEmpty())
            line += QString::fromUtf8(" [%1]").arg(entry.resourceType);
        if (!entry.mimeType.isEmpty())
            line += QString::fromUtf8(" %1").arg(entry.mimeType);
        if (entry.bytes > 0)
            line += QString::fromUtf8(" %1 bytes").arg(entry.bytes);
        if (!entry.failure.isEmpty())
            line += QString::fromUtf8(" (%1)").arg(entry.failure);
        lines << line;
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8("%1 request(s):\n%2")
        .arg(entries.size())
        .arg(lines.join(QChar('\n')));
}

//----------------------------------------------
// browser_click
//----------------------------------------------

BrowserClickTool::BrowserClickTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserClickTool::name() const
{
    return QString::fromUtf8("browser_click");
}

QString BrowserClickTool::description() const
{
    return QString::fromUtf8(
        "Scrolls the node into view, clicks its centre with a real mouse press and release, "
        "waits wait_ms and returns the address and the title before and after. Use it to check "
        "that a button or a link really works, then read the page with browser_text or "
        "browser_dom.");
}

QJsonObject BrowserClickTool::parametersSchema() const
{
    QJsonObject selector;
    selector.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    selector.insert(QString::fromUtf8("description"), QString::fromUtf8( "CSS selector of the node."));

    QJsonObject waitMs;
    waitMs.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    waitMs.insert(QString::fromUtf8("description"),
                  QString::fromUtf8(
                            "How long to wait after the click, 0 to %1 ms. "
                            "Default %2.")
                      .arg(TOOL_LIMIT("browser", "clickWaitMax"))
                      .arg(TOOL_LIMIT("browser", "clickWaitDefault")));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("selector"), selector);
    properties.insert(QString::fromUtf8("wait_ms"), waitMs);

    QJsonArray required;
    required.append(QString::fromUtf8("selector"));

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"), required);
    return schema;
}

QString BrowserClickTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QString selector = args.value(QString::fromUtf8("selector")).toString().trimmed();
    if (selector.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("selector is empty.");
    }
    int waitMs = args.value(QString::fromUtf8("wait_ms"))
                     .toInt(TOOL_LIMIT("browser", "clickWaitDefault"));
    if (waitMs < 0 || waitMs > TOOL_LIMIT("browser", "clickWaitMax"))
        waitMs = TOOL_LIMIT("browser", "clickWaitDefault");
    BrowserRuntime *runtime = runtimeReady(&error);
    if (!runtime)
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString report;
    if (!runtime->session()->click(selector, waitMs, &report, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    if (ok)
        *ok = true;
    return report;
}

//----------------------------------------------
// browser_attach
//----------------------------------------------

BrowserAttachTool::BrowserAttachTool(Worker *owner, ProjectWorkspace *workspace,
                                     QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserAttachTool::name() const
{
    return QString::fromUtf8("browser_attach");
}

QString BrowserAttachTool::description() const
{
    return QString::fromUtf8(
        "Connects to a browser that is already running and keeps its windows and tabs. "
        "Nothing is started: only /json/version, /json/list and the web socket of one tab are "
        "used. target picks the tab: its id, a substring of its address or title, or first; "
        "empty means the first tab. The browser must have been started with "
        "--remote-debugging-port=N and a separate --user-data-dir: a browser started without "
        "the port cannot be reached at all, because Chromium does not open DevTools after the "
        "fact. Recent Chrome and Edge also refuse the port on the default profile. The process "
        "stays foreign: browser_close only disconnects from it, browser_status shows whose it "
        "is.");
}

QJsonObject BrowserAttachTool::parametersSchema() const
{
    QJsonObject host;
    host.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    host.insert(QString::fromUtf8("description"),
                QString::fromUtf8( "Host of the DevTools endpoint. Default 127.0.0.1."));

    QJsonObject port;
    port.insert(QString::fromUtf8("type"), QString::fromUtf8("integer"));
    port.insert(QString::fromUtf8("description"),
                QString::fromUtf8( "DevTools port the browser was started with. Default %1.")
                    .arg(TOOL_LIMIT("browser", "attachPortDefault")));

    QJsonObject target;
    target.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    target.insert(QString::fromUtf8("description"),
                  QString::fromUtf8( "Tab to work in: its id, a substring of its address or "
                                    "title, or first. Empty means the first tab."));

    QJsonObject properties;
    properties.insert(QString::fromUtf8("host"), host);
    properties.insert(QString::fromUtf8("port"), port);
    properties.insert(QString::fromUtf8("target"), target);

    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

QString BrowserAttachTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString host = args.value(QString::fromUtf8("host")).toString().trimmed();
    if (host.isEmpty())
        host = QString::fromUtf8("127.0.0.1");
    int port = args.value(QString::fromUtf8("port"))
                   .toInt(TOOL_LIMIT("browser", "attachPortDefault"));
    if (port <= 0 || port > 65535)
        port = TOOL_LIMIT("browser", "attachPortDefault");
    const QString target = args.value(QString::fromUtf8("target")).toString().trimmed();

    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->attach(host, port, target, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    QString title;
    QString current;
    runtime->session()->pageTitle(&title, 0);
    runtime->session()->pageUrl(&current, 0);
    if (ok)
        *ok = true;
    return QString::fromUtf8("%1\ntab: %2\ntitle: %3\nThe browser keeps running when the "
                             "connection is closed.")
        .arg(describeRuntime(), current, title);
}

//----------------------------------------------
// browser_targets
//----------------------------------------------

BrowserTargetsTool::BrowserTargetsTool(Worker *owner, ProjectWorkspace *workspace,
                                       QObject *parent)
    : AgentTool(parent)
    , _owner(owner)
    , _workspace(workspace)
{
}

QString BrowserTargetsTool::name() const
{
    return QString::fromUtf8("browser_targets");
}

QString BrowserTargetsTool::description() const
{
    return QString::fromUtf8(
        "Lists the open tabs of the connected browser: id, kind, title, address and which one "
        "is chosen now. Works for your own browser and for one reached with browser_attach; "
        "pass an id or a part of the address or title to browser_open with target, or to "
        "browser_attach, to switch. Without a connection it explains that browser_open or "
        "browser_attach comes first.");
}

QJsonObject BrowserTargetsTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    schema.insert(QString::fromUtf8("properties"), QJsonObject());
    return schema;
}

QString BrowserTargetsTool::invoke(QString argumentsJson, bool *ok)
{
    QJsonObject args;
    QString error;
    if (!parseArgs(argumentsJson, &args, &error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    BrowserRuntime *runtime = BrowserRuntime::instance();
    if (!runtime->connected())
    {
        if (ok)
            *ok = false;
        return BrowserRuntime::notConnectedText();
    }
    if (!runtime->ensureReady(&error))
    {
        if (ok)
            *ok = false;
        return error;
    }
    const QJsonArray pages = runtime->pages(&error);
    if (pages.isEmpty())
    {
        if (ok)
            *ok = false;
        return error.isEmpty() ? QString::fromUtf8("The browser reports no open tab.")
                               : error;
    }
    const QString selected = runtime->client()->selectedTargetId();
    QStringList lines;
    for (int i = 0; i < pages.size(); ++i)
    {
        const QJsonObject page = pages.at(i).toObject();
        const QString id = page.value(QString::fromUtf8("id")).toString();
        lines << QString::fromUtf8("%1 %2 [%3] %4 | %5")
                     .arg(id == selected ? QString::fromUtf8("*") : QString::fromUtf8("-"),
                          id,
                          page.value(QString::fromUtf8("type")).toString(),
                          jsonScalar(page, QString::fromUtf8("title")),
                          jsonScalar(page, QString::fromUtf8("url")));
    }
    if (ok)
        *ok = true;
    return QString::fromUtf8("%1 tab(s), %2 marks the chosen one:\n%3")
        .arg(pages.size())
        .arg(QString::fromUtf8("*"))
        .arg(lines.join(QChar('\n')));
}
