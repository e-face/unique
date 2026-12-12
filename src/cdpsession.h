#ifndef CDPSESSION_H
#define CDPSESSION_H

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QVector>

class CdpClient;

//----------------------------------------------

/// One console line, from Runtime.consoleAPICalled or Log.entryAdded.
struct ConsoleEntry
{
    QString level;   ///< log, info, warning, error, debug
    QString text;
    QString source;  ///< javascript, network, rendering, and so on
    int     line;
};

/// One network request, merged from requestWillBeSent, responseReceived and loadingFailed.
struct NetworkEntry
{
    QString method;
    QString url;
    QString resourceType;
    QString mimeType;
    int     status;
    qint64  bytes;
    bool    failed;
    QString failure;
};

//----------------------------------------------

/**
 * @brief Page operations on top of CdpClient.
 *
 * The session owns the console and network ring buffers: the domains are
 * enabled once per connection and every event is kept here, so several tools
 * read the same history. reset() drops everything and is called when the
 * browser is closed or reconnected.
 */
class CdpSession : public QObject
{
    Q_OBJECT

public:
    explicit CdpSession(CdpClient *client, QObject *parent = 0);

    CdpClient *client() const { return _client; }

    /// Page.enable, Runtime.enable and Log.enable once per connection.
    bool    ensureReady(QString *error);

    bool    navigate(const QString &url, QString *error, int timeoutMs = 30000);
    bool    setViewport(int width, int height, QString *error);
    bool    screenshot(const QString &filePath, bool fullPage, QString *error,
                       QByteArray *png = 0);
    bool    pageTitle(QString *title, QString *error);
    bool    pageUrl(QString *url, QString *error);

    /// Compact tag tree of the whole document.
    bool    domTree(int depth, QString *text, QString *error);
    /// HTML of one node, or the tag tree inside it when @a html is false.
    bool    domNode(const QString &selector, bool html, int depth, QString *text,
                    QString *error);
    /// Visible text of a node or of the page.
    bool    pageText(const QString &selector, QString *text, bool *truncated, QString *error);
    /// Computed style of the node plus its bounding box.
    bool    computedStyles(const QString &selector, QString *text, QString *error);
    /// Runtime.evaluate with returnByValue and awaitPromise.
    bool    evaluate(const QString &expression, QString *value, bool *exception,
                     QString *error);

    QVector<ConsoleEntry> consoleEntries(int limit, bool onlyErrors) const;

    /// Network.enable plus the collected requests.
    bool    enableNetwork(QString *error);
    QVector<NetworkEntry> networkEntries(int limit, bool onlyFailed);

    /// Scroll the node into view, click its centre, report the change of address and title.
    bool    click(const QString &selector, int waitMs, QString *report, QString *error);

    /// Drop the buffers and force the domains to be enabled again.
    void    reset();

private slots:
    void    sltEvent(const QString &method, const QJsonObject &params);

private:
    bool    evaluateValue(const QString &expression, QJsonValue *value, bool *exception,
                          QString *error);
    bool    evaluateString(const QString &expression, QString *value, QString *error);
    bool    querySelectorNode(const QString &selector, int *nodeId, QString *error);
    void    nodeTreeText(const QJsonObject &node, int depth, int indent, QString *text) const;
    void    storeConsole(const ConsoleEntry &entry);
    int     networkSlot(const QString &requestId);

    CdpClient            *_client;
    bool                  _ready;
    bool                  _networkEnabled;
    bool                  _cssDomainChecked;
    bool                  _cssDomainWorks;
    QVector<ConsoleEntry> _console;
    QVector<NetworkEntry> _network;
    QHash<QString, int>   _networkByRequest;
};

#endif // CDPSESSION_H
