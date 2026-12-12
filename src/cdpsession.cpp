#include "cdpsession.h"
//----------------------------------------------
#include "cdpclient.h"
//----------------------------------------------
#include <QByteArray>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>

//----------------------------------------------

namespace
{

const int kConsoleCap = 300;
const int kNetworkCap = 400;
const int kTextMax = 20000;
const int kHtmlMax = 20000;
const int kTreeMax = 20000;

QString jsonQuoted(const QString &text)
{
    QJsonArray array;
    array.append(text);
    const QByteArray bytes = QJsonDocument(array).toJson(QJsonDocument::Compact);
    QString quoted = QString::fromUtf8(bytes);
    if (quoted.startsWith(QChar('[')) && quoted.endsWith(QChar(']')))
        quoted = quoted.mid(1, quoted.size() - 2);
    return quoted;
}

QString valueToText(const QJsonValue &value)
{
    if (value.isString())
        return value.toString();
    if (value.isBool())
        return value.toBool() ? QString::fromUtf8("true") : QString::fromUtf8("false");
    if (value.isDouble())
    {
        const double number = value.toDouble();
        if (qFuzzyCompare(number + 1.0, double(qRound(number)) + 1.0))
            return QString::number(qint64(number));
        return QString::number(number);
    }
    if (value.isNull())
        return QString::fromUtf8("null");
    if (value.isUndefined())
        return QString::fromUtf8("undefined");
    if (value.isObject())
        return QString::fromUtf8(QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact));
    if (value.isArray())
        return QString::fromUtf8(QJsonDocument(value.toArray()).toJson(QJsonDocument::Compact));
    return QString();
}

/// One line of a console call: strings as they are, objects as compact JSON.
QString consoleArgumentText(const QJsonObject &argument)
{
    const QJsonValue value = argument.value(QString::fromUtf8("value"));
    if (!value.isUndefined() && !value.isNull())
        return valueToText(value);
    const QString description = argument.value(QString::fromUtf8("description")).toString();
    if (!description.isEmpty())
        return description.section(QChar('\n'), 0, 0).trimmed();
    return argument.value(QString::fromUtf8("type")).toString();
}

QString shortened(QString text, int limit, bool *truncated)
{
    const bool cut = text.size() > limit;
    if (cut)
        text = text.left(limit);
    if (truncated)
        *truncated = cut;
    return text;
}

} // namespace

//----------------------------------------------

CdpSession::CdpSession(CdpClient *client, QObject *parent)
    : QObject(parent)
    , _client(client)
    , _ready(false)
    , _networkEnabled(false)
    , _cssDomainChecked(false)
    , _cssDomainWorks(false)
{
    if (_client)
    {
        QObject::connect(_client, SIGNAL(eventReceived(QString,QJsonObject)),
                         this, SLOT(sltEvent(QString,QJsonObject)));
    }
}

//----------------------------------------------

void CdpSession::reset()
{
    _console.clear();
    _network.clear();
    _networkByRequest.clear();
    _ready = false;
    _networkEnabled = false;
}

//----------------------------------------------

bool CdpSession::ensureReady(QString *error)
{
    if (!_client)
    {
        if (error)
            *error = QString::fromUtf8("The DevTools client is missing.");
        return false;
    }
    if (_ready)
        return true;
    const char *domains[] = { "Page.enable", "Runtime.enable", "Log.enable", 0 };
    for (int i = 0; domains[i]; ++i)
    {
        QString failure;
        _client->call(QString::fromUtf8(domains[i]), QJsonObject(), &failure);
        if (!failure.isEmpty())
        {
            if (error)
                *error = failure;
            return false;
        }
    }
    _ready = true;
    return true;
}

//----------------------------------------------

void CdpSession::storeConsole(const ConsoleEntry &entry)
{
    _console.append(entry);
    if (_console.size() > kConsoleCap)
        _console.remove(0, _console.size() - kConsoleCap);
}

//----------------------------------------------

void CdpSession::sltEvent(const QString &method, const QJsonObject &params)
{
    if (method == QString::fromUtf8("Runtime.consoleAPICalled"))
    {
        ConsoleEntry entry;
        entry.level = params.value(QString::fromUtf8("type")).toString();
        QStringList parts;
        const QJsonArray args = params.value(QString::fromUtf8("args")).toArray();
        for (int i = 0; i < args.size(); ++i)
            parts.append(consoleArgumentText(args.at(i).toObject()));
        entry.text = parts.join(QString::fromUtf8(" "))
                         .section(QChar('\n'), 0, 0)
                         .left(2000);
        entry.source = QString::fromUtf8("javascript");
        entry.line = 0;
        const QJsonObject trace = params.value(QString::fromUtf8("stackTrace")).toObject();
        const QJsonArray frames = trace.value(QString::fromUtf8("callFrames")).toArray();
        if (!frames.isEmpty())
        {
            const QJsonObject frame = frames.at(0).toObject();
            const QString url = frame.value(QString::fromUtf8("url")).toString();
            if (!url.isEmpty())
                entry.source = QFileInfo(url).fileName().isEmpty() ? url
                                                                  : QFileInfo(url).fileName();
            entry.line = frame.value(QString::fromUtf8("lineNumber")).toInt() + 1;
        }
        storeConsole(entry);
        return;
    }
    if (method == QString::fromUtf8("Log.entryAdded"))
    {
        const QJsonObject raw = params.value(QString::fromUtf8("entry")).toObject();
        ConsoleEntry entry;
        entry.level = raw.value(QString::fromUtf8("level")).toString();
        entry.text = raw.value(QString::fromUtf8("text")).toString().left(2000);
        entry.source = raw.value(QString::fromUtf8("source")).toString();
        entry.line = raw.value(QString::fromUtf8("lineNumber")).toInt();
        const QString url = raw.value(QString::fromUtf8("url")).toString();
        if (!url.isEmpty() && !QFileInfo(url).fileName().isEmpty())
            entry.source += QString::fromUtf8(" ") + QFileInfo(url).fileName();
        storeConsole(entry);
        return;
    }
    if (!_networkEnabled)
        return;
    if (method == QString::fromUtf8("Network.requestWillBeSent"))
    {
        const QString requestId = params.value(QString::fromUtf8("requestId")).toString();
        const QJsonObject request = params.value(QString::fromUtf8("request")).toObject();
        NetworkEntry entry;
        entry.method = request.value(QString::fromUtf8("method")).toString();
        entry.url = request.value(QString::fromUtf8("url")).toString();
        entry.resourceType = params.value(QString::fromUtf8("type")).toString();
        entry.status = 0;
        entry.bytes = 0;
        entry.failed = false;
        _network.append(entry);
        if (_network.size() > kNetworkCap)
        {
            _network.remove(0, _network.size() - kNetworkCap);
            _networkByRequest.clear();
            for (int i = 0; i < _network.size(); ++i)
                _networkByRequest.insert(_network.at(i).url + QChar(0x1f) + QString::number(i), i);
        }
        _networkByRequest.insert(requestId, _network.size() - 1);
        return;
    }
    if (method == QString::fromUtf8("Network.responseReceived"))
    {
        const int slot = networkSlot(params.value(QString::fromUtf8("requestId")).toString());
        if (slot < 0)
            return;
        const QJsonObject response = params.value(QString::fromUtf8("response")).toObject();
        NetworkEntry &entry = _network[slot];
        entry.status = response.value(QString::fromUtf8("status")).toInt();
        entry.mimeType = response.value(QString::fromUtf8("mimeType")).toString();
        const double encoded = response.value(QString::fromUtf8("encodedDataLength")).toDouble();
        if (encoded > 0)
            entry.bytes = qint64(encoded);
        return;
    }
    if (method == QString::fromUtf8("Network.loadingFinished"))
    {
        const int slot = networkSlot(params.value(QString::fromUtf8("requestId")).toString());
        if (slot < 0)
            return;
        const double encoded = params.value(QString::fromUtf8("encodedDataLength")).toDouble();
        if (encoded > 0)
            _network[slot].bytes = qint64(encoded);
        return;
    }
    if (method == QString::fromUtf8("Network.loadingFailed"))
    {
        const int slot = networkSlot(params.value(QString::fromUtf8("requestId")).toString());
        if (slot < 0)
            return;
        _network[slot].failed = true;
        _network[slot].failure = params.value(QString::fromUtf8("errorText")).toString();
        return;
    }
}

//----------------------------------------------

int CdpSession::networkSlot(const QString &requestId)
{
    QHash<QString, int>::const_iterator it = _networkByRequest.constFind(requestId);
    if (it == _networkByRequest.constEnd())
        return -1;
    const int slot = it.value();
    if (slot < 0 || slot >= _network.size())
        return -1;
    return slot;
}

//----------------------------------------------

bool CdpSession::navigate(const QString &url, QString *error, int timeoutMs)
{
    if (url.trimmed().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("url is empty.");
        return false;
    }
    if (!ensureReady(error))
        return false;

    QJsonObject params;
    params.insert(QString::fromUtf8("url"), url);
    QString failure;
    // A load event from an earlier page must not be taken for this navigation.
    _client->clearEvents();
    const QJsonObject result =
        _client->call(QString::fromUtf8("Page.navigate"), params, &failure, timeoutMs);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const QString errorText = result.value(QString::fromUtf8("errorText")).toString();
    if (!errorText.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Page.navigate failed: %1").arg(errorText);
        return false;
    }

    // The load event belongs to this navigation: it is the only sane way to
    // know that the page is ready for a screenshot.
    QString waitError;
    if (!_client->waitForEvent(QString::fromUtf8("Page.loadEventFired"), 0,
                               &waitError, timeoutMs))
    {
        if (error)
            *error = QString::fromUtf8("The page did not report the load event: %1")
                         .arg(waitError);
        return false;
    }
    return true;
}

//----------------------------------------------

bool CdpSession::setViewport(int width, int height, QString *error)
{
    if (width <= 0 || height <= 0)
    {
        if (error)
            *error = QString::fromUtf8("The viewport size must be positive.");
        return false;
    }
    if (!ensureReady(error))
        return false;
    QJsonObject params;
    params.insert(QString::fromUtf8("width"), width);
    params.insert(QString::fromUtf8("height"), height);
    params.insert(QString::fromUtf8("deviceScaleFactor"), 1);
    params.insert(QString::fromUtf8("mobile"), false);
    QString failure;
    _client->call(QString::fromUtf8("Emulation.setDeviceMetricsOverride"), params, &failure);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    return true;
}

//----------------------------------------------

bool CdpSession::screenshot(const QString &filePath, bool fullPage, QString *error,
                            QByteArray *png)
{
    if (!ensureReady(error))
        return false;
    QJsonObject params;
    params.insert(QString::fromUtf8("format"), QString::fromUtf8("png"));
    if (fullPage)
        params.insert(QString::fromUtf8("captureBeyondViewport"), true);
    QString failure;
    const QJsonObject result =
        _client->call(QString::fromUtf8("Page.captureScreenshot"), params, &failure, 60000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const QByteArray data = result.value(QString::fromUtf8("data")).toString().toLatin1();
    if (data.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Page.captureScreenshot returned no picture.");
        return false;
    }
    const QByteArray bytes = QByteArray::fromBase64(data);
    if (bytes.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The screenshot data is not valid base64.");
        return false;
    }
    if (!filePath.isEmpty())
    {
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            if (error)
                *error = QString::fromUtf8("Could not write %1: %2")
                             .arg(filePath, file.errorString());
            return false;
        }
        const qint64 written = file.write(bytes);
        file.close();
        if (written != bytes.size())
        {
            if (error)
                *error = QString::fromUtf8("Could not write the whole picture to %1.")
                             .arg(filePath);
            return false;
        }
    }
    if (png)
        *png = bytes;
    return true;
}

//----------------------------------------------

bool CdpSession::evaluateValue(const QString &expression, QJsonValue *value, bool *exception,
                               QString *error)
{
    if (exception)
        *exception = false;
    if (!ensureReady(error))
        return false;
    QJsonObject params;
    params.insert(QString::fromUtf8("expression"), expression);
    params.insert(QString::fromUtf8("returnByValue"), true);
    params.insert(QString::fromUtf8("awaitPromise"), true);
    QString failure;
    const QJsonObject result =
        _client->call(QString::fromUtf8("Runtime.evaluate"), params, &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const QJsonObject details = result.value(QString::fromUtf8("exceptionDetails")).toObject();
    if (!details.isEmpty())
    {
        if (exception)
            *exception = true;
        const QJsonObject thrown = details.value(QString::fromUtf8("exception")).toObject();
        QString text = thrown.value(QString::fromUtf8("description")).toString();
        if (text.isEmpty())
            text = details.value(QString::fromUtf8("text")).toString();
        if (text.isEmpty())
            text = QString::fromUtf8("The expression threw a value.");
        // An Error description carries the stack after the first line.
        text = text.section(QChar('\n'), 0, 0).trimmed();
        if (value)
            *value = QJsonValue(text);
        return true;
    }
    const QJsonObject remote = result.value(QString::fromUtf8("result")).toObject();
    if (value)
        *value = remote.value(QString::fromUtf8("value"));
    return true;
}

//----------------------------------------------

bool CdpSession::evaluateString(const QString &expression, QString *value, QString *error)
{
    QJsonValue result;
    bool exception = false;
    if (!evaluateValue(expression, &result, &exception, error))
        return false;
    if (exception)
    {
        if (error)
            *error = valueToText(result);
        return false;
    }
    if (value)
        *value = valueToText(result);
    return true;
}

//----------------------------------------------

bool CdpSession::pageTitle(QString *title, QString *error)
{
    return evaluateString(QString::fromUtf8("document.title"), title, error);
}

//----------------------------------------------

bool CdpSession::pageUrl(QString *url, QString *error)
{
    return evaluateString(QString::fromUtf8("location.href"), url, error);
}

//----------------------------------------------

bool CdpSession::evaluate(const QString &expression, QString *value, bool *exception,
                          QString *error)
{
    if (expression.trimmed().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("expression is empty.");
        return false;
    }
    QJsonValue result;
    bool failed = false;
    if (!evaluateValue(expression, &result, &failed, error))
        return false;
    if (exception)
        *exception = failed;
    if (value)
        *value = valueToText(result);
    return true;
}

//----------------------------------------------

bool CdpSession::querySelectorNode(const QString &selector, int *nodeId, QString *error)
{
    if (selector.trimmed().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("selector is empty.");
        return false;
    }
    if (!ensureReady(error))
        return false;
    QJsonObject documentParams;
    documentParams.insert(QString::fromUtf8("depth"), 1);
    QString failure;
    const QJsonObject document =
        _client->call(QString::fromUtf8("DOM.getDocument"), documentParams, &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const int rootId = document.value(QString::fromUtf8("root")).toObject()
                           .value(QString::fromUtf8("nodeId")).toInt();
    QJsonObject query;
    query.insert(QString::fromUtf8("nodeId"), rootId);
    query.insert(QString::fromUtf8("selector"), selector);
    failure.clear();
    const QJsonObject found =
        _client->call(QString::fromUtf8("DOM.querySelector"), query, &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const int id = found.value(QString::fromUtf8("nodeId")).toInt();
    if (id <= 0)
    {
        if (error)
            *error = QString::fromUtf8("No node matches the selector \"%1\".").arg(selector);
        return false;
    }
    if (nodeId)
        *nodeId = id;
    return true;
}

//----------------------------------------------

void CdpSession::nodeTreeText(const QJsonObject &node, int depth, int indent,
                              QString *text) const
{
    if (!text)
        return;
    const QString name = node.value(QString::fromUtf8("nodeName")).toString();
    const int nodeType = node.value(QString::fromUtf8("nodeType")).toInt();
    if (nodeType == 3 || nodeType == 8)
        return; // text and comments stay out of the compact tree

    QString line = QString(indent, QChar(' ')) + name.toLower();
    const QJsonArray attributes = node.value(QString::fromUtf8("attributes")).toArray();
    for (int i = 0; i + 1 < attributes.size(); i += 2)
    {
        const QString key = attributes.at(i).toString();
        if (key != QString::fromUtf8("id") && key != QString::fromUtf8("class")
            && key != QString::fromUtf8("type") && key != QString::fromUtf8("href")
            && key != QString::fromUtf8("src") && key != QString::fromUtf8("alt"))
            continue;
        line += QString::fromUtf8(" %1=\"%2\"").arg(key, attributes.at(i + 1).toString());
    }
    *text += line + QChar('\n');

    if (depth == 0)
        return;
    const QJsonArray children = node.value(QString::fromUtf8("children")).toArray();
    for (int i = 0; i < children.size(); ++i)
        nodeTreeText(children.at(i).toObject(), depth < 0 ? -1 : depth - 1, indent + 2, text);
}

//----------------------------------------------

bool CdpSession::domTree(int depth, QString *text, QString *error)
{
    if (!ensureReady(error))
        return false;
    QJsonObject params;
    params.insert(QString::fromUtf8("depth"), depth <= 0 ? -1 : depth);
    params.insert(QString::fromUtf8("pierce"), false);
    QString failure;
    const QJsonObject result =
        _client->call(QString::fromUtf8("DOM.getDocument"), params, &failure, 30000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const QJsonObject root = result.value(QString::fromUtf8("root")).toObject();
    if (root.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("The page has no document tree yet.");
        return false;
    }
    QString tree;
    nodeTreeText(root, depth <= 0 ? -1 : depth, 0, &tree);
    bool cut = false;
    tree = shortened(tree, kTreeMax, &cut);
    if (cut)
        tree += QString::fromUtf8("\n... (the tree is truncated)");
    if (text)
        *text = tree.trimmed();
    return true;
}

//----------------------------------------------

bool CdpSession::domNode(const QString &selector, bool html, int depth, QString *text,
                         QString *error)
{
    int nodeId = 0;
    if (!querySelectorNode(selector, &nodeId, error))
        return false;
    QString failure;
    if (html)
    {
        QJsonObject params;
        params.insert(QString::fromUtf8("nodeId"), nodeId);
        const QJsonObject result =
            _client->call(QString::fromUtf8("DOM.getOuterHTML"), params, &failure, 30000);
        if (!failure.isEmpty())
        {
            if (error)
                *error = failure;
            return false;
        }
        QString outer = result.value(QString::fromUtf8("outerHTML")).toString();
        bool cut = false;
        outer = shortened(outer, kHtmlMax, &cut);
        if (cut)
            outer += QString::fromUtf8("\n... (the HTML is truncated)");
        if (text)
            *text = outer;
        return true;
    }

    QJsonObject params;
    params.insert(QString::fromUtf8("nodeId"), nodeId);
    params.insert(QString::fromUtf8("depth"), depth <= 0 ? -1 : depth);
    const QJsonObject result =
        _client->call(QString::fromUtf8("DOM.describeNode"), params, &failure, 30000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    const QJsonObject node = result.value(QString::fromUtf8("node")).toObject();
    QString tree;
    nodeTreeText(node, depth <= 0 ? -1 : depth, 0, &tree);
    bool cut = false;
    tree = shortened(tree, kTreeMax, &cut);
    if (cut)
        tree += QString::fromUtf8("\n... (the tree is truncated)");
    if (text)
        *text = tree.trimmed();
    return true;
}

//----------------------------------------------

bool CdpSession::pageText(const QString &selector, QString *text, bool *truncated,
                          QString *error)
{
    QString expression;
    if (selector.trimmed().isEmpty())
    {
        expression = QString::fromUtf8(
            "document.body ? document.body.innerText : document.documentElement.innerText");
    }
    else
    {
        expression = QString::fromUtf8(
                         "(() => { const el = document.querySelector(%1); "
                         "if (!el) return null; return el.innerText; })()")
                         .arg(jsonQuoted(selector));
    }
    QJsonValue value;
    bool exception = false;
    if (!evaluateValue(expression, &value, &exception, error))
        return false;
    if (exception)
    {
        if (error)
            *error = valueToText(value);
        return false;
    }
    if (value.isNull() || value.isUndefined())
    {
        if (error)
            *error = QString::fromUtf8("No node matches the selector \"%1\".").arg(selector);
        return false;
    }
    bool cut = false;
    QString visible = shortened(value.toString(), kTextMax, &cut);
    if (cut)
        visible += QString::fromUtf8("\n... (the text is truncated)");
    if (text)
        *text = visible;
    if (truncated)
        *truncated = cut;
    return true;
}

//----------------------------------------------

bool CdpSession::computedStyles(const QString &selector, QString *text, QString *error)
{
    int nodeId = 0;
    if (!querySelectorNode(selector, &nodeId, error))
        return false;

    static const char *wanted[] = {
        "display", "position", "width", "height",
        "margin-top", "margin-right", "margin-bottom", "margin-left",
        "padding-top", "padding-right", "padding-bottom", "padding-left",
        "font-family", "font-size", "font-weight", "line-height",
        "color", "background-color", "box-sizing",
        "border-top-width", "border-right-width", "border-bottom-width", "border-left-width",
        "border-top-style", "border-top-color", "border-radius",
        "overflow", "opacity", "z-index",
        "flex-direction", "flex-wrap", "justify-content", "align-items", "gap",
        "grid-template-columns", "grid-template-rows",
        0
    };

    QHash<QString, QString> computed;
    // A build that once stayed silent on the CSS domain stays silent for the whole
    // session: the second attempt would only add ten seconds per call.
    if (!_cssDomainChecked || _cssDomainWorks)
    {
        QString cssFailure;
        _client->call(QString::fromUtf8("CSS.enable"), QJsonObject(), &cssFailure, 8000);
        QJsonObject params;
        params.insert(QString::fromUtf8("nodeId"), nodeId);
        cssFailure.clear();
        // Not every build answers the CSS domain: Edge 158 stays silent on it, so the
        // silence must not lose the tool. The style is then read through
        // getComputedStyle in the page, which is the same engine calculation.
        const QJsonObject result =
            _client->call(QString::fromUtf8("CSS.getComputedStyleForNode"), params, &cssFailure,
                          10000);
        if (cssFailure.isEmpty())
        {
            const QJsonArray list = result.value(QString::fromUtf8("computedStyle")).toArray();
            for (int i = 0; i < list.size(); ++i)
            {
                const QJsonObject item = list.at(i).toObject();
                computed.insert(item.value(QString::fromUtf8("name")).toString().toLower(),
                                item.value(QString::fromUtf8("value")).toString());
            }
        }
        _cssDomainChecked = true;
        _cssDomainWorks = !computed.isEmpty();
    }

    if (computed.isEmpty())
    {
        QJsonArray names;
        for (int i = 0; wanted[i]; ++i)
            names.append(QString::fromLatin1(wanted[i]));
        const QString expression =
            QString::fromUtf8(
                "(() => { const el = document.querySelector(%1); if (!el) return null; "
                "const s = getComputedStyle(el); const o = {}; %2.forEach(n => "
                "o[n] = s.getPropertyValue(n)); return o; })()")
                .arg(jsonQuoted(selector),
                     QString::fromUtf8(QJsonDocument(names).toJson(QJsonDocument::Compact)));
        QJsonValue styles;
        bool exception = false;
        if (!evaluateValue(expression, &styles, &exception, error))
            return false;
        if (exception)
        {
            if (error)
                *error = valueToText(styles);
            return false;
        }
        if (!styles.isObject())
        {
            if (error)
                *error = QString::fromUtf8("No node matches the selector \"%1\".").arg(selector);
            return false;
        }
        const QJsonObject object = styles.toObject();
        for (QJsonObject::const_iterator it = object.constBegin(); it != object.constEnd(); ++it)
            computed.insert(it.key().toLower(), valueToText(it.value()));
    }

    QStringList lines;
    const QString expression = QString::fromUtf8(
                                   "(() => { const el = document.querySelector(%1); if (!el) return null; "
                                   "const r = el.getBoundingClientRect(); "
                                   "return {x: Math.round(r.x), y: Math.round(r.y), "
                                   "w: Math.round(r.width), h: Math.round(r.height)}; })()")
                                   .arg(jsonQuoted(selector));
    QJsonValue box;
    bool exception = false;
    if (evaluateValue(expression, &box, &exception, error) && !exception && box.isObject())
    {
        const QJsonObject rect = box.toObject();
        lines << QString::fromUtf8("rect: %1x%2 at (%3, %4)")
                     .arg(rect.value(QString::fromUtf8("w")).toInt())
                     .arg(rect.value(QString::fromUtf8("h")).toInt())
                     .arg(rect.value(QString::fromUtf8("x")).toInt())
                     .arg(rect.value(QString::fromUtf8("y")).toInt());
    }
    const QString display = computed.value(QString::fromUtf8("display"));
    const bool layoutBox = display == QString::fromUtf8("flex")
                           || display == QString::fromUtf8("inline-flex")
                           || display == QString::fromUtf8("grid")
                           || display == QString::fromUtf8("inline-grid");
    for (int i = 0; wanted[i]; ++i)
    {
        const QString name = QString::fromLatin1(wanted[i]);
        const QString value = computed.value(name);
        if (value.isEmpty())
            continue;
        if ((name == QString::fromUtf8("flex-direction")
             || name == QString::fromUtf8("flex-wrap")
             || name == QString::fromUtf8("justify-content")
             || name == QString::fromUtf8("align-items")
             || name == QString::fromUtf8("gap")
             || name == QString::fromUtf8("grid-template-columns")
             || name == QString::fromUtf8("grid-template-rows"))
            && !layoutBox)
            continue;
        lines << QString::fromUtf8("%1: %2").arg(name, value);
    }
    if (text)
        *text = lines.join(QChar('\n'));
    return true;
}

//----------------------------------------------

bool CdpSession::enableNetwork(QString *error)
{
    if (!ensureReady(error))
        return false;
    if (_networkEnabled)
        return true;
    QString failure;
    _client->call(QString::fromUtf8("Network.enable"), QJsonObject(), &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }
    _networkEnabled = true;
    return true;
}

//----------------------------------------------

QVector<ConsoleEntry> CdpSession::consoleEntries(int limit, bool onlyErrors) const
{
    QVector<ConsoleEntry> result;
    for (int i = 0; i < _console.size(); ++i)
    {
        const ConsoleEntry &entry = _console.at(i);
        if (onlyErrors && entry.level != QString::fromUtf8("error")
            && entry.level != QString::fromUtf8("assert"))
            continue;
        result.append(entry);
    }
    if (limit > 0 && result.size() > limit)
        result = result.mid(result.size() - limit);
    return result;
}

//----------------------------------------------

QVector<NetworkEntry> CdpSession::networkEntries(int limit, bool onlyFailed)
{
    QVector<NetworkEntry> result;
    for (int i = 0; i < _network.size(); ++i)
    {
        const NetworkEntry &entry = _network.at(i);
        const bool bad = entry.failed || entry.status >= 400;
        if (onlyFailed && !bad)
            continue;
        result.append(entry);
    }
    if (limit > 0 && result.size() > limit)
        result = result.mid(result.size() - limit);
    return result;
}

//----------------------------------------------

bool CdpSession::click(const QString &selector, int waitMs, QString *report, QString *error)
{
    int nodeId = 0;
    if (!querySelectorNode(selector, &nodeId, error))
        return false;

    QString titleBefore;
    QString urlBefore;
    pageTitle(&titleBefore, 0);
    pageUrl(&urlBefore, 0);

    const QString expression = QString::fromUtf8(
                                   "(() => { const el = document.querySelector(%1); if (!el) return null; "
                                   "el.scrollIntoView({block: 'center', inline: 'center'}); "
                                   "const r = el.getBoundingClientRect(); "
                                   "return {x: Math.round(r.x + r.width / 2), "
                                   "y: Math.round(r.y + r.height / 2)}; })()")
                                   .arg(jsonQuoted(selector));
    QJsonValue box;
    bool exception = false;
    if (!evaluateValue(expression, &box, &exception, error))
        return false;
    if (exception)
    {
        if (error)
            *error = valueToText(box);
        return false;
    }
    if (!box.isObject())
    {
        if (error)
            *error = QString::fromUtf8("No node matches the selector \"%1\".").arg(selector);
        return false;
    }
    const QJsonObject point = box.toObject();
    const int x = point.value(QString::fromUtf8("x")).toInt();
    const int y = point.value(QString::fromUtf8("y")).toInt();

    QJsonObject press;
    press.insert(QString::fromUtf8("type"), QString::fromUtf8("mousePressed"));
    press.insert(QString::fromUtf8("x"), x);
    press.insert(QString::fromUtf8("y"), y);
    press.insert(QString::fromUtf8("button"), QString::fromUtf8("left"));
    press.insert(QString::fromUtf8("clickCount"), 1);
    QString failure;
    _client->call(QString::fromUtf8("Input.dispatchMouseEvent"), press, &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }

    QJsonObject release = press;
    release.insert(QString::fromUtf8("type"), QString::fromUtf8("mouseReleased"));
    failure.clear();
    _client->call(QString::fromUtf8("Input.dispatchMouseEvent"), release, &failure, 20000);
    if (!failure.isEmpty())
    {
        if (error)
            *error = failure;
        return false;
    }

    if (waitMs > 0)
    {
        QEventLoop loop;
        QTimer::singleShot(waitMs, &loop, SLOT(quit()));
        loop.exec();
    }

    QString titleAfter;
    QString urlAfter;
    pageTitle(&titleAfter, 0);
    pageUrl(&urlAfter, 0);

    if (report)
    {
        *report = QString::fromUtf8("clicked %1 at (%2, %3), waited %4 ms\n"
                                    "url: %5 -> %6\ntitle: %7 -> %8")
                      .arg(selector)
                      .arg(x)
                      .arg(y)
                      .arg(waitMs)
                      .arg(urlBefore, urlAfter, titleBefore, titleAfter);
    }
    return true;
}
