#include "toolrunner.h"
#include "agenttool.h"
//----------------------------------------------
#include <QCoreApplication>
#include <QEvent>
#include <QEventLoop>
#include <QObject>
#include <QSemaphore>
#include <QSet>
#include <QThread>

//----------------------------------------------

namespace
{

/**
 * A queued request from a tool's worker thread to the GUI thread.
 * The payload lives on the worker stack until the semaphore is released.
 */
struct MainCall
{
    AgentTool *tool;
    QString    arguments;
    QString    result;
    bool       ok;
    QSemaphore done;

    MainCall(AgentTool *t, const QString &a)
        : tool(t), arguments(a), result(), ok(false), done(0)
    {
    }
};

class MainInvokeEvent : public QEvent
{
public:
    static QEvent::Type eventType()
    {
        static const QEvent::Type type = static_cast<QEvent::Type>(QEvent::registerEventType());
        return type;
    }

    explicit MainInvokeEvent(MainCall *call)
        : QEvent(eventType()), _call(call)
    {
    }

    MainCall *call() const { return _call; }

private:
    MainCall *_call;
};

/**
 * Lives in the GUI thread. It performs the body of a GUI-affine tool when a
 * queued MainInvokeEvent arrives, so QWidget objects (ShellWindow, dialogs)
 * and the process-wide QObjects keep their main-thread affinity.
 */
class MainToolInvoker : public QObject
{
public:
    bool event(QEvent *event) override
    {
        if (event && event->type() == MainInvokeEvent::eventType())
        {
            MainCall *call = static_cast<MainInvokeEvent *>(event)->call();
            if (call && call->tool)
            {
                bool ok = false;
                call->result = call->tool->invoke(call->arguments, &ok);
                call->ok = ok;
            }
            if (call)
                call->done.release();
            return true;
        }
        return QObject::event(event);
    }
};

MainToolInvoker *mainInvoker()
{
    static MainToolInvoker *instance = 0;
    if (!instance)
        instance = new MainToolInvoker();
    return instance;
}

class ToolCallThread : public QThread
{
public:
    ToolCallThread(AgentTool *tool, const QString &argumentsJson, bool mainThread)
        : _tool(tool)
        , _arguments(argumentsJson)
        , _mainThread(mainThread)
        , _ok(false)
    {
    }

    QString result() const { return _result; }
    bool ok() const { return _ok; }

protected:
    void run() override
    {
        if (_mainThread)
        {
            MainCall call(_tool, _arguments);
            QCoreApplication::postEvent(mainInvoker(), new MainInvokeEvent(&call));
            call.done.acquire();
            _result = call.result;
            _ok = call.ok;
            return;
        }
        bool ok = false;
        _result = _tool->invoke(_arguments, &ok);
        _ok = ok;
    }

private:
    AgentTool *_tool;
    QString    _arguments;
    bool       _mainThread;
    QString    _result;
    bool       _ok;
};

} // namespace

//----------------------------------------------

bool agentToolNeedsMainThread(AgentTool *tool)
{
    if (!tool)
        return false;
    if (tool->requiresMainThread())
        return true;
    const QString name = tool->name();
    if (name.startsWith(QString::fromUtf8("browser_")))
        return true;
    static const QSet<QString> mainTools = {
        QString::fromUtf8("run_command"),
        QString::fromUtf8("wait_for"),
        QString::fromUtf8("terminal_write"),
        QString::fromUtf8("terminal_read"),
        QString::fromUtf8("web_search"),
        QString::fromUtf8("read_page"),
        QString::fromUtf8("read_pdf"),
        QString::fromUtf8("pdf_page_image"),
        QString::fromUtf8("attach_image"),
        QString::fromUtf8("create_file"),
        QString::fromUtf8("write_file"),
        QString::fromUtf8("replace_in_file"),
        QString::fromUtf8("delete_file"),
        QString::fromUtf8("rename_file"),
        QString::fromUtf8("read_settings"),
        QString::fromUtf8("edit_settings"),
        QString::fromUtf8("ask_user"),
        QString::fromUtf8("request_permission"),
        QString::fromUtf8("remember_note"),
        QString::fromUtf8("forget_note"),
        QString::fromUtf8("plan_work"),
        QString::fromUtf8("complete_task"),
        QString::fromUtf8("finish_task"),
        QString::fromUtf8("delegate_task"),
        QString::fromUtf8("dismiss_child_worker"),
        QString::fromUtf8("get_child_result"),
        QString::fromUtf8("list_child_workers"),
        QString::fromUtf8("create_tool"),
        QString::fromUtf8("delete_tool"),
        QString::fromUtf8("run_tool"),
        QString::fromUtf8("add_group_member"),
        QString::fromUtf8("list_group_members"),
        QString::fromUtf8("group_speak"),
        QString::fromUtf8("group_await"),
        QString::fromUtf8("group_end_turn"),
        QString::fromUtf8("group_propose"),
        QString::fromUtf8("group_vote"),
        QString::fromUtf8("mcp_status"),
        QString::fromUtf8("mcp_control")
    };
    return mainTools.contains(name);
}

//----------------------------------------------

QString runAgentToolDetached(AgentTool *tool, const QString &argumentsJson, bool *ok)
{
    if (!tool)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Tool is missing.");
    }

    const bool mainThread = agentToolNeedsMainThread(tool);
    if (mainThread)
        mainInvoker(); // created in the caller (GUI) thread before the worker starts
    ToolCallThread thread(tool, argumentsJson, mainThread);
    thread.start();

    // The caller (usually the GUI thread) waits in a nested event loop, so
    // timers, painting and user input keep working while the tool thread runs.
    QEventLoop loop;
    QObject::connect(&thread, SIGNAL(finished()), &loop, SLOT(quit()));
    if (thread.isRunning())
        loop.exec();
    thread.wait();

    if (ok)
        *ok = thread.ok();
    return thread.result();
}
