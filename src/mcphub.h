#ifndef MCPHUB_H
#define MCPHUB_H

//----------------------------------------------
#include "toolcatalog.h"
//----------------------------------------------
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class Agent;

//----------------------------------------------

/**
 * @brief One MCP server the user configured.
 * transport is "stdio" (a local program) or "http" (one endpoint URL).
 */
struct McpServerConfig
{
    McpServerConfig()
        : transport(QString::fromUtf8("stdio"))
        , enabled(true)
    {
    }

    QString id;
    QString name;
    QString transport;
    QString command;
    QString arguments;
    QString workDir;
    QString environment;
    QString url;
    QString headers;
    bool    enabled;
};

//----------------------------------------------

/**
 * @brief MCP client: stdio and HTTP servers, their tools in the worker catalog.
 *
 * A tool id is mcp_<server>_<tool>. The worker specialization has to include
 * that id before the model can call it.
 */
class McpHub : public QObject
{
    Q_OBJECT
public:
    static McpHub *instance();

    QList<McpServerConfig> servers() const;
    /**
     * @brief Short status for the settings list. Already translated.
     */
    QString statusText(const QString &serverId) const;

    QString addServer(McpServerConfig config);
    void updateServer(const McpServerConfig &config);
    void removeServer(const QString &serverId);
    /** Drop connections and connect every enabled server again. */
    void reconnectAll();

    /**
     * @brief Open a new instance of a template server for one owner.
     *
     * The template is the entry in the settings; the instance is a live process
     * that belongs to a single worker. Unique never starts a server on its own:
     * the model opens an instance with the mcp_control tool.
     * @return instance id, or an empty string on failure with @a error set.
     */
    QString openInstance(const QString &templateId, const QString &ownerId,
                         QString *error);
    /** Close one instance; only its owner may do it. */
    bool closeInstance(const QString &instanceId, const QString &ownerId,
                       QString *error);
    /** Instance of this template owned by this worker, or an empty string. */
    QString instanceFor(const QString &templateId, const QString &ownerId) const;
    /** Close every instance of one owner. */
    void closeInstancesFor(const QString &ownerId);
    /** Close everything: used by Stop and by the program exit. */
    void closeAllInstances();
    /** How many live instances exist now. */
    int instanceCount() const;
    /** Upper bound on live instances in the whole program. */
    static int maxInstances();
    /** Templates and live instances in one short text for the model. */
    QString statusReport() const;
    /** Give the agent the tools of one live instance. */
    void addInstanceTools(Agent *agent, const QString &instanceId);
    /** True when the id names a live instance rather than a template. */
    bool isInstance(const QString &id) const;

    QList<ToolOffer> toolOffers() const;
    void addTools(Agent *agent, const QStringList &enabledIds);

    QString call(const QString &serverId, const QString &mcpName,
                 const QString &argumentsJson, bool *ok);
    /**
     * @brief Call a tool of the caller's live instance of a template.
     *
     * The instance of a worker may be closed and opened again, so the tool finds
     * the current instance instead of remembering a dead one.
     */
    QString callForOwner(const QString &templateId, const QString &ownerId,
                         const QString &mcpName, const QString &argumentsJson,
                         bool *ok);
    void interrupt(const QString &serverId);

signals:
    void changed();

public slots:
    /** Load mcp.ini and connect. Called once at startup. */
    void sltConnectAll();

private:
    explicit McpHub(QObject *parent = 0);
    virtual ~McpHub();
    void load();
    void save() const;
    void connectServer(const QString &serverId);
    /** Close every instance started from this template. */
    void closeInstancesOfTemplate(const QString &templateId);
    /**
     * @brief Add the bundled agent-desktop server to mcp.ini when it is installed.
     *
     * The server is never started here: the model opens it with mcp_control.
     * An entry the user deleted stays deleted (AppSettings::mcpRemovedServers).
     */
    void ensureBundledAgentDesktop();

    class McpSession;
    McpSession *findSession(const QString &serverId) const;

    struct McpBound
    {
        QString     serverId;
        QString     mcpName;
        QString     description;
        QJsonObject schema;
    };

    QList<McpServerConfig>       _servers;
    /** Sealed header/environment text this computer could not open. */
    mutable QHash<QString, QString> _keptSealedHeaders;
    mutable QHash<QString, QString> _keptSealedEnv;
    QList<McpSession *>          _sessions;
    mutable QHash<QString, McpBound> _bound;
    bool                         _loading;
};

#endif // MCPHUB_H
