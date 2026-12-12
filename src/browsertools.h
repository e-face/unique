#ifndef BROWSERTOOLS_H
#define BROWSERTOOLS_H

#include "agenttool.h"
//----------------------------------------------
#include <QString>

class ProjectWorkspace;
class Worker;

//----------------------------------------------

/**
 * @brief browser_attach: connect to a browser that is already running.
 */
class BrowserAttachTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserAttachTool(Worker *owner, ProjectWorkspace *workspace,
                               QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_targets: the open tabs of the connected or own browser.
 */
class BrowserTargetsTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserTargetsTool(Worker *owner, ProjectWorkspace *workspace,
                                QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_launch: start the headless browser with the DevTools port.
 */
class BrowserLaunchTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserLaunchTool(Worker *owner, ProjectWorkspace *workspace,
                               QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_status: is the browser up, on which port, which page is open.
 */
class BrowserStatusTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserStatusTool(Worker *owner, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker *_owner;
};

//----------------------------------------------

/**
 * @brief browser_open: navigate to an address and wait for the load event.
 */
class BrowserOpenTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserOpenTool(Worker *owner, ProjectWorkspace *workspace,
                             QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_screenshot: PNG of the viewport or of the whole page.
 */
class BrowserScreenshotTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserScreenshotTool(Worker *owner, ProjectWorkspace *workspace,
                                   QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
    int               _counter;
};

//----------------------------------------------

/**
 * @brief browser_close: stop the browser and remove its throwaway profile.
 */
class BrowserCloseTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserCloseTool(Worker *owner, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker *_owner;
};

//----------------------------------------------

/**
 * @brief browser_dom: compact tag tree or the HTML of one node.
 */
class BrowserDomTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserDomTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_text: visible text of the page or of one node.
 */
class BrowserTextTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserTextTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_styles: computed style and the bounding box of a node.
 */
class BrowserStylesTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserStylesTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_eval: one expression in the page, value or a readable exception.
 */
class BrowserEvalTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserEvalTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_console: console and log lines collected by the session.
 */
class BrowserConsoleTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserConsoleTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_network: requests of the page with status and size.
 */
class BrowserNetworkTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserNetworkTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

//----------------------------------------------

/**
 * @brief browser_click: click the centre of a node and report the change.
 */
class BrowserClickTool : public AgentTool
{
    Q_OBJECT

public:
    explicit BrowserClickTool(Worker *owner, ProjectWorkspace *workspace, QObject *parent = 0);

    virtual QString     name() const;
    virtual QString     description() const;
    virtual QJsonObject parametersSchema() const;
    virtual QString     invoke(QString argumentsJson, bool *ok);

private:
    Worker           *_owner;
    ProjectWorkspace *_workspace;
};

#endif // BROWSERTOOLS_H
