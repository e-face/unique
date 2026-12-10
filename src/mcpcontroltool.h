#ifndef MCPCONTROLTOOL_H
#define MCPCONTROLTOOL_H

#include "agenttool.h"

class Agent;
class Worker;

/**
 * @brief mcp_status: MCP templates and live instances for the model.
 *
 * Read-only: it never starts or stops anything.
 */
class McpStatusTool : public AgentTool
{
    Q_OBJECT
public:
    McpStatusTool(Worker *worker, Agent *agent);

    virtual QString name() const;
    virtual QString description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString invoke(QString argumentsJson, bool *ok);

private:
    Worker *_worker;
    Agent  *_agent;
};

/**
 * @brief mcp_control: open and close the caller's own MCP server instance.
 *
 * Unique never starts a server on its own: the worker opens one instance from a
 * settings template, works with it, and closes it. The same instance is closed by
 * the agent when the task ends, is interrupted, or the worker is removed.
 */
class McpControlTool : public AgentTool
{
    Q_OBJECT
public:
    McpControlTool(Worker *worker, Agent *agent);

    virtual QString name() const;
    virtual QString description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString invoke(QString argumentsJson, bool *ok);

private:
    Worker *_worker;
    Agent  *_agent;
};

#endif // MCPCONTROLTOOL_H
