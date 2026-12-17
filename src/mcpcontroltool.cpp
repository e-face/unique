#include "mcpcontroltool.h"
//----------------------------------------------
#include "agent.h"
#include "mcphub.h"
#include "toollimits.h"
#include "worker.h"
//----------------------------------------------
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

//----------------------------------------------

static QString text(const char *literal)
{
    return QString::fromUtf8(literal);
}

//----------------------------------------------

McpStatusTool::McpStatusTool(Worker *worker, Agent *agent)
    : AgentTool(agent)
    , _worker(worker)
    , _agent(agent)
{
}

//----------------------------------------------

QString McpStatusTool::name() const
{
    return text("mcp_status");
}

//----------------------------------------------

QString McpStatusTool::description() const
{
    return text("Show the MCP servers from the program settings and every instance "
                "that is open right now, with its owner and tool count. Read-only: "
                "it starts and stops nothing. Call it before mcp_control to learn the "
                "server names.");
}

//----------------------------------------------

QJsonObject McpStatusTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    QJsonObject properties;
    QJsonObject server;
    server.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    server.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Optional server name or id to show alone."));
    properties.insert(QString::fromUtf8("server"), server);
    schema.insert(QString::fromUtf8("properties"), properties);
    return schema;
}

//----------------------------------------------

QString McpStatusTool::invoke(QString argumentsJson, bool *ok)
{
    Q_UNUSED(argumentsJson);
    if (ok)
        *ok = true;
    return McpHub::instance()->statusReport();
}

//----------------------------------------------

McpControlTool::McpControlTool(Worker *worker, Agent *agent)
    : AgentTool(agent)
    , _worker(worker)
    , _agent(agent)
{
}

//----------------------------------------------

QString McpControlTool::name() const
{
    return text("mcp_control");
}

//----------------------------------------------

QString McpControlTool::description() const
{
    return text("Open or close your own MCP server instance. action=open with a "
                "server name from mcp_status starts a new instance of that server "
                "that belongs to you alone and adds its tools to your tool list: "
                "after the call the tools appear as mcp_<server>_<tool>. action=close "
                "stops your instance. Every worker opens its own instance, so two "
                "workers never share one server. Up to %1 instances exist at a time.")
            .arg(TOOL_LIMIT("mcp", "maxInstances"));
}

//----------------------------------------------

QJsonObject McpControlTool::parametersSchema() const
{
    QJsonObject schema;
    schema.insert(QString::fromUtf8("type"), QString::fromUtf8("object"));
    QJsonObject properties;

    QJsonObject action;
    action.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    action.insert(QString::fromUtf8("enum"),
                  QJsonArray() << QString::fromUtf8("open") << QString::fromUtf8("close"));
    action.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("open starts your instance, close stops it."));
    properties.insert(QString::fromUtf8("action"), action);

    QJsonObject server;
    server.insert(QString::fromUtf8("type"), QString::fromUtf8("string"));
    server.insert(QString::fromUtf8("description"),
                  QString::fromUtf8("Server name or id from mcp_status."));
    properties.insert(QString::fromUtf8("server"), server);

    schema.insert(QString::fromUtf8("properties"), properties);
    schema.insert(QString::fromUtf8("required"),
                  QJsonArray() << QString::fromUtf8("action"));
    return schema;
}

//----------------------------------------------

QString McpControlTool::invoke(QString argumentsJson, bool *ok)
{
    if (ok)
        *ok = false;
    const QJsonDocument doc = QJsonDocument::fromJson(argumentsJson.toUtf8());
    const QJsonObject args = doc.isObject() ? doc.object() : QJsonObject();
    const QString action = args.value(QString::fromUtf8("action")).toString().trimmed().toLower();
    const QString server = args.value(QString::fromUtf8("server")).toString().trimmed();
    const QString ownerId = _worker ? _worker->id() : QString();

    if (action == QString::fromUtf8("open"))
    {
        if (server.isEmpty())
        {
            return text("server is required for action=open: take a name from mcp_status.");
        }
        QString error;
        const QString instanceId = McpHub::instance()->openInstance(server, ownerId, &error);
        if (instanceId.isEmpty())
        {
            return text("MCP server was not opened: ") + error;
        }
        // The tools of the new instance must reach the running agent at once.
        McpHub::instance()->addInstanceTools(_agent, instanceId);
        if (ok)
            *ok = true;
        return text("MCP instance opened: %1 (server %2, owner %3). Its tools are now "
                    "in your tool list as mcp_<server>_<tool>; close it with "
                    "mcp_control action=close when the work is done.")
                .arg(instanceId.left(8), server, ownerId);
    }

    if (action == QString::fromUtf8("close"))
    {
        QString instanceId = server;
        if (instanceId.isEmpty())
        {
            // Without an id the caller closes its only instance of that template.
            return text("server is required for action=close.");
        }
        if (!McpHub::instance()->isInstance(instanceId))
        {
            instanceId = McpHub::instance()->instanceFor(server, ownerId);
        }
        if (instanceId.isEmpty())
        {
            return text("No open MCP instance of %1 belongs to you.").arg(server);
        }
        QString error;
        if (!McpHub::instance()->closeInstance(instanceId, ownerId, &error))
        {
            return text("MCP instance was not closed: ") + error;
        }
        if (ok)
            *ok = true;
        return text("MCP instance closed: %1. The server tools stay in the tool list "
                    "but report that the server is not open until you open a new one.")
                .arg(instanceId.left(8));
    }

    return text("Unknown action: use open or close.");
}
