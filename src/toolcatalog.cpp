#include "toolcatalog.h"
//----------------------------------------------
#include "agent.h"
#include "agenttool.h"
#include "mcphub.h"
#include "toolplugin.h"
#include "applocale.h"
#include "toollimits.h"
//----------------------------------------------
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibrary>
#include <QMutex>
#include <QMutexLocker>

//----------------------------------------------

namespace
{

// A plugin tool reply is returned to the model whole, without a size limit, so
// the buffer is large enough for a complete outline of a big source file.
const int kPluginOutputBytes = 8 * 1024 * 1024;

/**
 * @brief Refresh the numbers of a catalogue line from config/tool_limits.ini.
 *
 * The catalogue keeps its translated wording, so only the default numbers are
 * rewritten here: an edit of tool_limits.ini changes what the model reads in
 * the short tool list too. A phrase that does not match (another language, a
 * reworded translation) is left untouched.
 */
static QString catalogueLimits(QString text)
{
    text.replace(QString::fromUtf8("depth 1 to 3"),
                 QString::fromUtf8("depth %1 to %2")
                     .arg(TOOL_LIMIT("list_directory", "depthMin"))
                     .arg(TOOL_LIMIT("list_directory", "depthMax")));
    text.replace(QString::fromUtf8("at most 200 entries"),
                 QString::fromUtf8("at most %1 entries")
                     .arg(TOOL_LIMIT("list_directory", "maxEntriesMax")));
    text.replace(QString::fromUtf8("up to eight patterns"),
                 QString::fromUtf8("up to %1 patterns")
                     .arg(TOOL_LIMIT("search_files", "patternsMax")));
    text.replace(QString::fromUtf8("Returns up to 200 hits"),
                 QString::fromUtf8("Returns up to %1 hits")
                     .arg(TOOL_LIMIT("search_files", "maxHitsMax")));
    text.replace(QString::fromUtf8("up to 5 files"),
                 QString::fromUtf8("up to %1 files")
                     .arg(TOOL_LIMIT("search_files", "schemaFilesMax")));
    text.replace(QString::fromUtf8("20000 characters"),
                 QString::fromUtf8("%1 characters")
                     .arg(TOOL_LIMIT("search_files", "schemaMaxChars")));
    text.replace(QString::fromUtf8("no more than 32"),
                 QString::fromUtf8("no more than %1")
                     .arg(TOOL_LIMIT("find_in_files", "pathsMax")));
    text.replace(QString::fromUtf8("Up to 200 hits"),
                 QString::fromUtf8("Up to %1 hits")
                     .arg(TOOL_LIMIT("find_in_files", "maxHitsMax")));
    text.replace(QString::fromUtf8("at 36 to 300 dots per inch"),
                 QString::fromUtf8("at %1 to %2 dots per inch")
                     .arg(TOOL_LIMIT("pdf_page_image", "dpiMin"))
                     .arg(TOOL_LIMIT("pdf_page_image", "dpiMax")));
    text.replace(QString::fromUtf8("at most 12 at a time"),
                 QString::fromUtf8("at most %1 at a time")
                     .arg(TOOL_LIMIT("pdf_page_image", "pagesMax")));
    text.replace(QString::fromUtf8("(1 to 200, default 40)"),
                 QString::fromUtf8("(%1 to %2, default %3)")
                     .arg(TOOL_LIMIT("terminal_read", "rowsMin"))
                     .arg(TOOL_LIMIT("terminal_read", "rowsMax"))
                     .arg(TOOL_LIMIT("terminal_read", "rowsDefault")));
    text.replace(QString::fromUtf8("At most 5 instances"),
                 QString::fromUtf8("At most %1 instances")
                     .arg(TOOL_LIMIT("mcp", "maxInstances")));
    text.replace(QString::fromUtf8("Results from 1 to 30."),
                 QString::fromUtf8("Results from %1 to %2.")
                     .arg(TOOL_LIMIT("web_search", "limitMin"))
                     .arg(TOOL_LIMIT("web_search", "limitMax")));
    text.replace(QString::fromUtf8("up to 30 addresses"),
                 QString::fromUtf8("up to %1 addresses")
                     .arg(TOOL_LIMIT("read_page", "urlsMax")));
    text.replace(QString::fromUtf8("cut at 20000 characters"),
                 QString::fromUtf8("cut at %1 characters")
                     .arg(TOOL_LIMIT("browser", "textMaxChars")));
    text.replace(QString::fromUtf8("interval_ms 100..10000 (default 500)"),
                 QString::fromUtf8("interval_ms %1..%2 (default %3)")
                     .arg(TOOL_LIMIT("wait_for", "intervalMin"))
                     .arg(TOOL_LIMIT("wait_for", "intervalMax"))
                     .arg(TOOL_LIMIT("wait_for", "intervalDefault")));
    text.replace(QString::fromUtf8("timeout_sec 1..1200 (default 60)"),
                 QString::fromUtf8("timeout_sec %1..%2 (default %3)")
                     .arg(TOOL_LIMIT("wait_for", "timeoutMin"))
                     .arg(TOOL_LIMIT("wait_for", "timeoutMax"))
                     .arg(TOOL_LIMIT("wait_for", "timeoutDefault")));
    text.replace(QString::fromUtf8("reply cap 10000 characters"),
                 QString::fromUtf8("reply cap %1 characters")
                     .arg(TOOL_LIMIT("wait_for", "replyChars")));
    return text;
}

/**
 * @brief Fills the limit markers of a plugin description or schema.
 *
 * A plugin does not link Unique and cannot read tool_limits.ini, so it writes
 * {{section.key}} into its texts; the numbers are filled in here. An edit of
 * the ini therefore changes what the model reads without a rebuild.
 */
static QString applyLimitMarkers(QString text)
{
    text.replace(QString::fromUtf8("{{file_schema.filesMax}}"),
                 QString::number(TOOL_LIMIT("file_schema", "filesMax")));
    return text;
}

struct PluginTool
{
    QString            id;
    QString            title;
    QString            description;
    QJsonObject        schema;
    UniqueToolInvokeFn invoke;
};

typedef int (*PluginAbiFn)();
typedef const char *(*PluginTextFn)();
typedef int (*PluginCountFn)();
typedef int (*PluginToolFn)(int, UniqueToolSpec *);

struct LoadedLibrary
{
    QLibrary               *library;
    QList<PluginTool>       tools;
    QString                 title;
    PluginTextFn            titleFn;
    PluginCountFn           countFn;
    PluginToolFn            toolFn;
    UniqueToolSetLanguageFn setLanguage;
    QString                 language;
};

QList<LoadedLibrary> gLibraries;
QMutex gLoadMutex;

/**
 * @brief Current text of a plugin tool.
 *
 * A plugin localizes its own strings, and the language can change while the
 * program runs, so a tool that is already installed in a worker asks here
 * instead of keeping the text it was created with.
 */
QString pluginToolText(const QString &id, const QString &fallback,
                       QJsonObject *schemaOut)
{
    for (int i = 0; i < gLibraries.size(); ++i)
    {
        const QList<PluginTool> &tools = gLibraries[i].tools;
        for (int k = 0; k < tools.size(); ++k)
        {
            if (tools[k].id != id)
                continue;
            if (schemaOut)
                *schemaOut = tools[k].schema;
            return tools[k].description;
        }
    }
    return fallback;
}

//----------------------------------------------

/**
 * @brief Calls one plugin entry point and turns its return code into text.
 */
static QString invokePluginEntry(UniqueToolInvokeFn invoke, const QByteArray &args, bool *ok)
{
    if (!invoke)
    {
        if (ok)
            *ok = false;
        return QString::fromUtf8("Plugin tool has no entry point.");
    }
    QByteArray output(kPluginOutputBytes, 0);
    int callOk = 0;
    const int rc = invoke(args.constData(), output.data(), output.size(), &callOk);
    if (rc != 0)
    {
        if (ok)
            *ok = false;
        if (rc > 0)
            return QString::fromUtf8("Plugin tool reply does not fit the buffer.");
        const QString message = QString::fromUtf8(output.constData()).trimmed();
        return message.isEmpty()
               ? QString::fromUtf8("Plugin tool failed.")
               : message;
    }
    if (ok)
        *ok = (callOk != 0);
    return QString::fromUtf8(output.constData());
}

//----------------------------------------------

class PluginAgentTool : public AgentTool
{
public:
    PluginAgentTool(const QString &id, const QString &description,
                    const QJsonObject &schema, UniqueToolInvokeFn invoke,
                    QObject *parent)
        : AgentTool(parent)
        , _id(id)
        , _description(description)
        , _schema(schema)
        , _invoke(invoke)
    {
    }

    virtual QString name() const
    {
        return _id;
    }

    virtual bool hostTranslatesText() const
    {
        return false;
    }

    virtual QString description() const
    {
        return pluginToolText(_id, _description, 0);
    }

    virtual QJsonObject parametersSchema() const
    {
        QJsonObject schema;
        pluginToolText(_id, QString(), &schema);
        return schema.isEmpty() ? _schema : schema;
    }

    virtual QString invoke(QString argumentsJson, bool *ok)
    {
        if (!_invoke)
        {
            if (ok)
                *ok = false;
            return QString::fromUtf8("Plugin tool has no entry point.");
        }
        QByteArray args = argumentsJson.toUtf8();
        // Plugins only see the arguments string. Pass the open project so a
        // relative path in the call resolves to a project file.
        QJsonParseError parseError;
        const QJsonDocument incoming = QJsonDocument::fromJson(args, &parseError);
        if (parseError.error == QJsonParseError::NoError && incoming.isObject())
        {
            QJsonObject obj = incoming.object();
            Agent *agent = qobject_cast<Agent *>(parent());
            if (agent)
            {
                const QString root = agent->projectDirectory().trimmed();
                if (!root.isEmpty())
                    obj.insert(QString::fromUtf8("project_root"), root);
            }
            // A plugin does not link Unique, so the numeric limits travel with
            // the call (see src/toolplugin.h).
            obj.insert(QString::fromUtf8("max_paths"),
                       TOOL_LIMIT("file_schema", "filesMax"));
            args = QJsonDocument(obj).toJson(QJsonDocument::Compact);
        }
        return invokePluginEntry(_invoke, args, ok);
    }

private:
    QString            _id;
    QString            _description;
    QJsonObject        _schema;
    UniqueToolInvokeFn _invoke;
};

//----------------------------------------------

struct BuiltinRow
{
    const char *id;
    const char *title;
    const char *description;
    bool        decisionsOnly;
};

const BuiltinRow kBuiltins[] = {
    { "read_file", "Read file",
      "Reads project text files. One call can pass several paths. "
      "For a long file the first line and the line count are set; the reply hints how to continue reading. "
      "mode=outline gives declarations with line ranges, symbol=NAME only the body of one function, "
      "since=HASH only what changed since your previous call.",
      false },
    { "list_directory", "List directory",
      "Shows the project directory tree as text: two spaces per level, a slash after a folder, "
      "a size after a file. depth 1 to 3, at most 200 entries, optional glob such as *.cpp.",
      false },
    { "search_files", "Search in project",
      "Searches project files for literal substrings, or regular expressions when "
      "regex=true, applied to each line. path may be a folder or a file, and glob "
      "filters names; up to eight patterns. Returns up to 200 hits with context. "
      "files_only=true lists matching files with bytes, lines and hits (cheaper; "
      "wins over schema). A zero-match literal with regex signs (|, \\, (, [, +, {, ^, $) "
      "hints to repeat with regex=true. name_only=true with glob lists matching paths with bytes "
      "and lines without reading contents (glob required; pattern optional). "
      "schema=true with language returns file_schema outlines "
      "of up to 5 files and 20000 characters, with a hint to call file_schema "
      "separately for the rest. Skips PDF, binary and hidden .git files.",
      false },
    { "find_in_files", "Search in files",
      "Searches explicitly named files (no more than 32) for an exact substring or a regular expression. "
      "The expression is applied to each line separately. Up to 200 hits.",
      false },
    { "create_file", "Create file",
      "Creates new text files in the project. One call can pass several path-and-content pairs. "
      "A path outside the project needs confirmation. Scratch files go to ___project___/tmp.",
      false },
    { "write_file", "Write file",
      "Writes or fully overwrites project text files. "
      "Several files in one call. Set verify=true to re-read each written file and report "
      "bytes read, SHA-256 match, line endings, BOM and first/last line. "
      "A path outside the project needs confirmation.",
      false },
    { "replace_in_file", "Replace in file",
      "Replaces text in one project file: an exact fragment, or a regular expression "
      "when regex=true. If the fragment occurs more than once, the file is not changed "
      "until replacing all occurrences is enabled. Empty new text deletes the fragment. "
      "With regex=true the replacement may use \\1 or $1 capture groups. "
      "If the fragment is missing, the file stays as it was. "
      "edits=[{old,new},...] applies several replacements in order in memory and "
      "writes the file once; a failed edit leaves the file unchanged and names its "
      "number; the reply lists each edit and its lines. "
      "Set verify=true to re-read the changed file and report bytes read, "
      "SHA-256 match, line endings, BOM and shortened lines around the replacement "
      "(one block at the end of the reply).",
      false },
    { "delete_file", "Delete file",
      "Deletes a file. Does not delete a directory. A path outside the project needs confirmation.",
      false },
    { "rename_file", "Rename file",
      "Renames or moves a file. Does not overwrite an existing file. "
      "Does not rename directories.",
      false },
    { "read_pdf", "PDF text",
      "Extracts text from a PDF in the project or from an http(s) address. Decodes Flate and LZW compression. "
      "A slice can be taken: from which character and how many. A download by address asks permission "
      "the same way as a web search.",
      false },
    { "pdf_page_image", "PDF page image",
      "Renders PDF pages to PNG at 36 to 300 dots per inch. "
      "Pages are set by number, by range 1-3 or by list 1,4; at most 12 at a time. "
      "The files go to the given folder or to ___project___/tmp, and they can be shown in chat as a picture.",
      false },
    { "run_command", "Command",
      "Runs shell commands in a real terminal window: the command is typed into a shell on a "
      "pseudo terminal, the output is read and the window is closed when the command ends. "
      "Several independent commands can be passed in one call. The user confirms a program and "
      "paths outside the project. The filter argument keeps only matching output lines before "
      "file:line extraction and before truncation: words are fixed words (case-insensitive), "
      "regex is a regular expression. Without filter the reply is unchanged. "
      "Filter output with the filter parameter, never by piping through Select-String "
      "or Get-Content in the command line: one run is enough. A truncated reply names "
      "the omitted line range and read_file offset. If the program "
      "waits for an input line, the last lines are shown to the user and the answer is written "
      "to its stdin. For window programs and servers the background mode is used.",
      false },
    { "wait_for", "Wait for condition",
      "Polls a tool and checks a regular expression against each reply until it matches. "
      "interval_ms 100..10000 (default 500), timeout_sec 1..1200 (default 60), reply cap "
      "10000 characters. On a match it returns the tool reply; on timeout it returns the "
      "waited time, poll count and last reply. wait_for cannot call itself; an unknown tool, "
      "a bad regex, interval or timeout fails at once; a tool that needs user confirmation "
      "is not run in a poll.",
      false },
    { "terminal_write", "Terminal: type text",
      "Types text into the interactive terminal window: a real shell on a pseudo terminal. "
      "Enter is sent unless the call says otherwise. The window is created hidden when it does "
      "not exist yet, and the user opens it from the terminal list. Use it for programs that ask "
      "questions: ssh, password prompts, editors, installers.",
      false },
    { "terminal_read", "Terminal: read screen",
      "Returns the last rows of the interactive terminal screen (1 to 200, default 40). "
      "Read it after terminal_write to see a prompt, a password question or the output of an "
      "interactive program. The command window of run_command is a different window.",
      false },
    { "request_permission", "Ask permission",
      "Asks the user for permission before an action: a web search when the tool does not run it itself, "
      "and also deletion, renaming, overwriting and other destructive file changes. "
      "The answer is approved or rejected. The Always option remembers the program.",
      false },
    { "mcp_status", "MCP status",
      "Shows the MCP servers configured in the program and every instance that is open "
      "right now, with its owner and function count. Read-only: it starts and stops nothing. "
      "Call it before mcp_control to learn the server names.",
      false },
    { "mcp_control", "MCP control",
      "Opens or closes your own MCP server instance. action=open with a server name from "
      "mcp_status starts an instance that belongs to you alone and adds its functions to "
      "your list as mcp_<server>_<function>; action=close stops it. Every worker opens its "
      "own instance, so two workers never share one server. At most 5 instances exist at a time.",
      false },
    { "web_search", "Web search",
      "Searches the internet and returns titles, addresses and short snippets. "
      "A snippet without a number, date or fact does not replace the page: the page is read in a separate call. "
      "The engine is set by the call: DuckDuckGo, Bing, Google or Yandex. Results from 1 to 30. "
      "The first call is confirmed by the user. If the result list was not parsed, that does not mean the web is empty.",
      false },
    { "read_page", "Read page text",
      "Reads http(s) pages as text. One address goes to url, up to 30 addresses go to urls in one call. "
      "The addresses come from search results, not the search result page itself. "
      "The first call is confirmed by the user, and the Always option then covers the search, this reading and PDF downloads. "
      "You can set from which character each page is read and how much. The batch shares the total text volume, so with many addresses each page is shorter. "
      "A title and a short excerpt are not a fact.",
      false },
    { "plan_work", "Work plan",
      "Records the plan of the current task, then the plan is carried out. For each part it is stated "
      "whether to do it itself, hand it to a child worker or make a repeating step a tool. "
      "If this call is not in the specialization, the plan step is skipped.",
      false },
    { "delegate_task", "Delegate task",
      "Creates a child worker for a part that is cheaper as its own chat: a large "
      "independent piece, a lack of context, another modality (image, speech, audio, video). "
      "A short lookup stays here. "
      "An already finished child can be called again.",
      false },
    { "list_child_workers", "Child workers",
      "A list of direct child workers: identifier, type, state and task. "
      "The identifier is needed to continue the same worker, including one that has already finished.",
      false },
    { "get_child_result", "Child result",
      "The full report of one direct child worker. A short report also arrives by itself "
      "but may be clipped; this call reads it in full.",
      false },
    { "dismiss_child_worker", "Dismiss child worker",
      "Removes a finished or temporary direct child worker together with its descendants. "
      "A worker with a still running assignment is not dismissed.",
      false },
    { "create_tool", "Create tool",
      "Creates a shared tool for a narrow job that will repeat: fetch, parse, "
      "build, lint, convert, batch edit. A one-off step is not made a tool. "
      "A created tool can be deleted with the delete_tool function.",
      false },
    { "delete_tool", "Delete tool",
      "Deletes a shared tool by tool_id or by its exact name. A busy tool cannot be deleted — "
      "its current run must finish first. Deletes tools only, not workers.",
      false },
    { "run_tool", "Run tool",
      "Runs a shared tool and waits for its report. One worker calls it at a time, "
      "the others wait in a queue. A text tool receives the task in plain language. "
      "An image, audio, video, speech or embedding tool receives one JSON object "
      "with its parameters, not a chat instruction.",
      false },
    { "complete_task", "Complete task",
      "A child worker tells the parent that its part is done. The root worker does not have this call: "
      "it answers the user with a chat message.",
      false },
    { "finish_task", "Finish task with report",
      "The task counts as finished only with this call, and the report is required: the full "
      "report text for the user goes into the report argument. The report is delivered once — "
      "by this call; do not repeat it as separate reply text. A call without a report is rejected "
      "and the task stays unfinished.",
      false },
    { "add_group_member", "Add group member",
      "Adds an interlocutor to the discussion group and creates the group if it does not exist yet. "
      "Each member must have its own model profile. Members speak in turn "
      "and do not create child workers.",
      false },
    { "list_group_members", "Group members",
      "The list of the members of your group: name, type, role, identifier and state.",
      false },
    { "group_speak", "Speak in group",
      "The narrator answers with facts from the project or from a page opened after a search. "
      "A title and a short excerpt do not count as a fact. Do not repeat yourself.",
      false },
    { "group_await", "Await the group",
      "A member who does not need to speak or vote right now waits for its turn. "
      "This does not stop the others. The narrator and the one who must vote do not park with this call.",
      false },
    { "group_end_turn", "End turn",
      "Passes the floor to the other side. The discussion continues until agreement. "
      "After a unanimous vote no new round is opened.",
      false },
    { "group_propose", "Propose to group",
      "The chief puts the shared answer to a vote when agreement already exists. "
      "A rejection continues the discussion. After a unanimous decision no new round is opened.",
      false },
    { "group_vote", "Vote in group",
      "A vote on the current proposal. Everyone approving ends the discussion. "
      "A rejection returns the floor to the debate until there is agreement.",
      false },
    { "ask_user", "Ask the user",
      "Asks the user one question and waits for the answer. Several unknowns are listed "
      "in that same question. An empty answer or a cancel means the detail is still unknown: "
      "that part is not filled in with a guess.",
      false },
    { "read_settings", "Read settings",
      "Reads the program or project settings: worker limits, action control flags, "
      "always allowed commands, model profiles, presets and MCP servers. "
      "The API key is not shown, only the fact that it is set. "
      "MCP servers (a user may write NCP) are program tool servers, not model profiles. "
      "Every read is confirmed by the user.",
      false },
    { "edit_settings", "Edit settings",
      "Changes the program or project settings when a profile or a setting does not fit the task. "
      "The settings are read first. The user sees every field as an old value and a new value "
      "and confirms the write. The API key cannot be read or written. "
      "MCP servers are edited only in the program settings: they are not invented and ports are not scanned.",
      false },
    { "propose_decision", "Propose decision",
      "Records a structured decision: which options were considered, which one was chosen, "
      "why and with what confidence. The result is saved in the project. "
      "The call exists only for a worker of the Decisions class; a checkbox on an ordinary text worker does not add it.",
      true }
};

//----------------------------------------------

// The browser tools form their own category. The title "Web" is the same in
// every language on purpose: it is a section name in the tool list, not a
// sentence, so it is not put through the translator.
const char *kWebLibraryId = "web";
const char *kWebLibraryTitle = "Web";

struct WebBuiltinRow
{
    const char *id;
    const char *title;
    const char *description;
};

// lupdate cannot see a title passed through a variable, so the titles of the web
// builtins are listed here: only this keeps the ToolCatalog translations alive in
// the .ts file. Nothing is executed, the array exists for the extraction pass.
const char *const kWebBuiltinTitles[] = {
    QT_TRANSLATE_NOOP("ToolCatalog", "Launch browser"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Attach to a browser"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Open tabs"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Browser status"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Open page"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Page screenshot"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Close browser"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Page structure"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Page text"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Computed style"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Evaluate in page"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Console lines"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Network requests"),
    QT_TRANSLATE_NOOP("ToolCatalog", "Click the node"),
    // The category title of the browser tools goes through the same catalogue.
    QT_TRANSLATE_NOOP("ToolCatalog", "Web"),
};

const WebBuiltinRow kWebBuiltins[] = {
    { "browser_launch", "Launch browser",
      "Starts a headless Chromium-based browser with the DevTools port open and returns "
      "the endpoint. One browser serves the whole program: a second call returns the "
      "running process. The browser is found by the browser/path setting, the "
      "UNIQUE_BROWSER variable, or the usual folders of Chrome, Edge, Chromium, Brave, "
      "Vivaldi, Opera and Yandex Browser.",
      },
    { "browser_attach", "Attach to a browser",
      "Connects to a browser that is already running with --remote-debugging-port and a "
      "separate --user-data-dir, and switches to the tab named by target. Nothing is "
      "started; the process stays foreign.",
      },
    { "browser_targets", "Open tabs",
      "Lists the open tabs of the connected browser with id, kind, title, address and the "
      "chosen one.",
      },
    { "browser_status", "Browser status",
      "Reports whether the headless browser runs, its family, executable, DevTools port, "
      "endpoint, profile folder, version and the pages that are open.",
      },
    { "browser_open", "Open page",
      "Opens an address in the headless browser and waits for the load event. A local page "
      "(file:///, localhost, 127.0.0.1) opens at once; an outside address needs the user's "
      "confirmation, like a web search. Returns the final address and the page title.",
      },
    { "browser_screenshot", "Page screenshot",
      "Saves a PNG of the open page; full_page also captures the part below the viewport. "
      "The file goes to the given project path, otherwise to ___project___/tmp. "
      "The browser has to be running: call browser_open first.",
      },
    { "browser_close", "Close browser",
      "Closes the headless browser and deletes its throwaway profile. Safe to call when "
      "the browser is already closed.",
      },
    { "browser_dom", "Page structure",
      "Shows the structure of the open page: a compact tag tree with id and classes, or the "
      "HTML of one node when a selector is given. depth limits the levels.",
      },
    { "browser_text", "Page text",
      "Returns the visible text of the page or of one node, cut at 20000 characters with an "
      "explicit truncation mark.",
      },
    { "browser_styles", "Computed style",
      "Returns the computed style of a node as the browser calculates it, plus the bounding "
      "box: display, position, size, margins, paddings, fonts, colours, borders, overflow, "
      "opacity, z-index and the flex or grid properties of a layout box.",
      },
    { "browser_eval", "Evaluate in page",
      "Runs one JavaScript expression in the page with returnByValue and awaitPromise; a "
      "thrown error comes back as a short readable line.",
      },
    { "browser_console", "Console lines",
      "Returns the console and log lines collected since the page was opened: level, text, "
      "source and line. only_errors keeps the errors only.",
      },
    { "browser_network", "Network requests",
      "Returns the requests of the page: method, address, status, resource type, mime type "
      "and size. only_failed keeps failures and 4xx/5xx answers.",
      },
    { "browser_click", "Click the node",
      "Scrolls the node into view, clicks its centre, waits and reports the address and the "
      "title before and after the click.",
      },
};

//----------------------------------------------

bool validToolId(const QString &id)
{
    if (id.isEmpty() || id.size() > 64)
        return false;
    const QChar first = id.at(0);
    if (!(first.isLetter() || first == QChar('_')))
        return false;
    for (int i = 1; i < id.size(); ++i)
    {
        const QChar c = id.at(i);
        if (!(c.isLetterOrNumber() || c == QChar('_')))
            return false;
    }
    return true;
}

//----------------------------------------------

bool loadOneLibrary(const QString &path, QList<ToolOffer> *offers)
{
    if (!offers)
        return false;
    QLibrary *library = new QLibrary(path);
    library->setLoadHints(QLibrary::PreventUnloadHint);
    if (!library->load())
    {
        qWarning("Unique: plugin %s not loaded: %s",
                 qPrintable(path), qPrintable(library->errorString()));
        delete library;
        return false;
    }
    PluginAbiFn abi = (PluginAbiFn)library->resolve("unique_plugin_abi");
    PluginTextFn libraryId = (PluginTextFn)library->resolve("unique_plugin_id");
    PluginTextFn libraryTitle = (PluginTextFn)library->resolve("unique_plugin_title");
    PluginCountFn countFn = (PluginCountFn)library->resolve("unique_plugin_tool_count");
    PluginToolFn toolFn = (PluginToolFn)library->resolve("unique_plugin_tool");
    // Optional: a library that localizes its own strings exports it. A library
    // without it keeps its English strings and works as before.
    UniqueToolSetLanguageFn setLanguage =
        (UniqueToolSetLanguageFn)library->resolve("unique_plugin_set_language");
    if (!abi || abi() != UNIQUE_TOOL_PLUGIN_ABI || !libraryId || !countFn || !toolFn)
    {
        qWarning("Unique: plugin %s skipped: abi=%d expected=%d id=%d count=%d tool=%d",
                 qPrintable(path), abi ? abi() : -1, UNIQUE_TOOL_PLUGIN_ABI,
                 libraryId ? 1 : 0, countFn ? 1 : 0, toolFn ? 1 : 0);
        library->unload();
        delete library;
        return false;
    }
    // Localization belongs to the plugin: pass the current interface language
    // once, then read its already localized title and tools.
    const QString language = AppLocale::instance()->language();
    if (setLanguage)
        setLanguage(language.toUtf8().constData());

    const QString idText = QString::fromUtf8(libraryId()).trimmed();
    QString titleText;
    if (libraryTitle && libraryTitle())
        titleText = QString::fromUtf8(libraryTitle()).trimmed();
    if (titleText.isEmpty())
        titleText = idText;
    if (idText.isEmpty())
    {
        library->unload();
        delete library;
        return false;
    }

    LoadedLibrary loaded;
    loaded.library = library;
    loaded.title = titleText;
    loaded.titleFn = libraryTitle;
    loaded.countFn = countFn;
    loaded.toolFn = toolFn;
    loaded.setLanguage = setLanguage;
    loaded.language = language;
    const int count = countFn();
    for (int i = 0; i < count; ++i)
    {
        UniqueToolSpec spec;
        spec.id = 0;
        spec.title = 0;
        spec.description = 0;
        spec.schemaJson = 0;
        spec.invoke = 0;
        if (!toolFn(i, &spec) || !spec.id || !spec.invoke)
        {
            qWarning("Unique: plugin %s tool index %d skipped: no id or no entry point",
                     qPrintable(path), i);
            continue;
        }
        const QString toolId = QString::fromUtf8(spec.id).trimmed();
        if (!validToolId(toolId))
        {
            qWarning("Unique: plugin %s tool '%s' skipped: invalid id",
                     qPrintable(path), qPrintable(toolId));
            continue;
        }
        bool clash = false;
        foreach (const ToolOffer &have, *offers)
        {
            if (have.id == toolId)
            {
                clash = true;
                break;
            }
        }
        if (clash)
        {
            qWarning("Unique: plugin %s tool %s skipped: this id is already offered",
                     qPrintable(path), qPrintable(toolId));
            continue;
        }
        ToolOffer offer;
        offer.id = toolId;
        offer.title = spec.title ? QString::fromUtf8(spec.title).trimmed() : toolId;
        if (offer.title.isEmpty())
            offer.title = toolId;
        offer.description = applyLimitMarkers(spec.description
                             ? QString::fromUtf8(spec.description).trimmed()
                             : QString());
        offer.libraryId = idText;
        offer.libraryTitle = titleText;
        offer.builtin = false;
        offer.decisionsOnly = false;
        offers->append(offer);

        PluginTool tool;
        tool.id = toolId;
        tool.title = offer.title;
        tool.description = applyLimitMarkers(spec.description
                           ? QString::fromUtf8(spec.description).trimmed()
                           : offer.title);
        const QByteArray schemaBytes = spec.schemaJson
                                       ? applyLimitMarkers(
                                             QString::fromUtf8(spec.schemaJson)).toUtf8()
                                       : QByteArray("{}");
        const QJsonDocument doc = QJsonDocument::fromJson(schemaBytes);
        tool.schema = doc.isObject() ? doc.object() : QJsonObject();
        tool.invoke = spec.invoke;
        loaded.tools.append(tool);
    }
    if (loaded.tools.isEmpty())
    {
        qWarning("Unique: plugin %s (id=%s) skipped: it offers no usable tool",
                 qPrintable(path), qPrintable(idText));
        library->unload();
        delete library;
        return false;
    }
    gLibraries.append(loaded);
    return true;
}

}

//----------------------------------------------

ToolCatalog *ToolCatalog::instance()
{
    static ToolCatalog *catalog = new ToolCatalog();
    return catalog;
}

//----------------------------------------------

ToolCatalog::ToolCatalog()
    : _loaded(false)
{
}

//----------------------------------------------

void ToolCatalog::ensureLoaded()
{
    QMutexLocker lock(&gLoadMutex);
    if (_loaded)
        return;
    _loaded = true;
    _loadedLang = AppLocale::instance()->language();
    const int builtinCount = int(sizeof(kBuiltins) / sizeof(kBuiltins[0]));
    for (int i = 0; i < builtinCount; ++i)
    {
        ToolOffer offer;
        offer.id = QString::fromUtf8(kBuiltins[i].id);
        offer.title = QCoreApplication::translate("ToolCatalog", kBuiltins[i].title);
        offer.description = catalogueLimits(AppLocale::instance()->toolText(
            offer.id, QString::fromUtf8("description"), QString(),
            QCoreApplication::translate("ToolCatalog", kBuiltins[i].description)));
        offer.builtin = true;
        offer.decisionsOnly = kBuiltins[i].decisionsOnly;
        _offers.append(offer);
    }

    // The browser tools are built in, yet they are shown as the "Web" section:
    // they belong to one subject and must not be mixed with the other tools.
    const int webCount = int(sizeof(kWebBuiltins) / sizeof(kWebBuiltins[0]));
    for (int i = 0; i < webCount; ++i)
    {
        ToolOffer offer;
        offer.id = QString::fromUtf8(kWebBuiltins[i].id);
        offer.title = QCoreApplication::translate("ToolCatalog", kWebBuiltins[i].title);
        offer.description = catalogueLimits(AppLocale::instance()->toolText(
            offer.id, QString::fromUtf8("description"), QString(),
            QCoreApplication::translate("ToolCatalog", kWebBuiltins[i].description)));
        offer.libraryId = QString::fromUtf8(kWebLibraryId);
        offer.libraryTitle = QCoreApplication::translate("ToolCatalog", kWebLibraryTitle);
        offer.builtin = true;
        offer.decisionsOnly = false;
        _offers.append(offer);
    }

    const QDir dir(QCoreApplication::applicationDirPath()
                   + QString::fromUtf8("/plugins"));
    if (!dir.exists())
        return;
    const QStringList names = dir.entryList(
        QStringList() << QString::fromUtf8("*.dll")
                      << QString::fromUtf8("*.so")
                      << QString::fromUtf8("*.dylib"),
        QDir::Files);
    foreach (const QString &name, names)
        loadOneLibrary(QFileInfo(dir.filePath(name)).absoluteFilePath(), &_offers);

    // The plugins localize their own strings, so a language switch must reach
    // every loaded library at once.
    QObject::connect(AppLocale::instance(), &AppLocale::languageChanged,
                     QCoreApplication::instance(),
                     [](const QString &) {
                         ToolCatalog::instance()->refreshPluginTexts();
                     });
}

//----------------------------------------------

QList<ToolOffer> ToolCatalog::offers()
{
    ensureLoaded();
    // The builtin titles and descriptions are translated when the catalog is
    // loaded, so a language switch made after that has to refresh them here.
    const QString lang = AppLocale::instance()->language();
    if (_loadedLang != lang)
    {
        // Plugin libraries translate themselves and answer the new language.
        refreshPluginTexts();
        const int builtinCount = int(sizeof(kBuiltins) / sizeof(kBuiltins[0]));
        for (int i = 0; i < _offers.size(); ++i)
        {
            ToolOffer &offer = _offers[i];
            if (!offer.builtin)
                continue;
            for (int k = 0; k < builtinCount; ++k)
            {
                if (offer.id != QString::fromUtf8(kBuiltins[k].id))
                    continue;
                offer.title = QCoreApplication::translate("ToolCatalog", kBuiltins[k].title);
                offer.description = catalogueLimits(AppLocale::instance()->toolText(
                    offer.id, QString::fromUtf8("description"), QString(),
                    QCoreApplication::translate("ToolCatalog", kBuiltins[k].description)));
                break;
            }
            const int webCount = int(sizeof(kWebBuiltins) / sizeof(kWebBuiltins[0]));
            for (int k = 0; k < webCount; ++k)
            {
                if (offer.id != QString::fromUtf8(kWebBuiltins[k].id))
                    continue;
                offer.title = QCoreApplication::translate("ToolCatalog", kWebBuiltins[k].title);
                offer.description = catalogueLimits(AppLocale::instance()->toolText(
                    offer.id, QString::fromUtf8("description"), QString(),
                    QCoreApplication::translate("ToolCatalog", kWebBuiltins[k].description)));
                break;
            }
        }
        _loadedLang = lang;
    }
    QList<ToolOffer> all = _offers;
    all.append(McpHub::instance()->toolOffers());
    // A plugin or an MCP server may expose a function that a builtin already
    // provides (e.g. complete_task). Keep the first offer per id, so a preset
    // list never shows the same function twice.
    QList<ToolOffer> unique;
    QSet<QString> seen;
    foreach (const ToolOffer &offer, all)
    {
        const QString id = offer.id.trimmed();
        if (id.isEmpty() || seen.contains(id))
            continue;
        seen.insert(id);
        unique.append(offer);
    }
    return unique;
}

//----------------------------------------------

QStringList ToolCatalog::builtinIds()
{
    ensureLoaded();
    QStringList ids;
    foreach (const ToolOffer &offer, _offers)
    {
        if (offer.builtin)
            ids.append(offer.id);
    }
    return ids;
}

//----------------------------------------------

void ToolCatalog::addPlugins(Agent *agent, const QStringList &enabledIds)
{
    if (!agent)
        return;
    ensureLoaded();
    foreach (const QString &id, enabledIds)
    {
        if (agent->hasTool(id))
            continue;
        PluginTool found;
        bool have = false;
        foreach (const LoadedLibrary &library, gLibraries)
        {
            foreach (const PluginTool &tool, library.tools)
            {
                if (tool.id != id)
                    continue;
                found = tool;
                have = true;
                break;
            }
            if (have)
                break;
        }
        if (!have)
            continue;
        agent->addTool(new PluginAgentTool(found.id, found.description,
                                           found.schema, found.invoke, agent));
    }
}

//----------------------------------------------

QString ToolCatalog::invokePluginTool(const QString &id, const QString &argumentsJson,
                                      bool *ok)
{
    if (ok)
        *ok = false;
    ensureLoaded();
    foreach (const LoadedLibrary &library, gLibraries)
    {
        foreach (const PluginTool &tool, library.tools)
        {
            if (tool.id != id)
                continue;
            return invokePluginEntry(tool.invoke, argumentsJson.toUtf8(), ok);
        }
    }
    return QString::fromUtf8("Plugin tool %1 is not loaded.").arg(id);
}

//----------------------------------------------

void ToolCatalog::refreshPluginTexts()
{
    const QString lang = AppLocale::instance()->language();
    const QByteArray code = lang.toUtf8();
    for (int i = 0; i < gLibraries.size(); ++i)
    {
        LoadedLibrary &library = gLibraries[i];
        // A library without the optional entry point keeps its English strings.
        if (!library.setLanguage)
            continue;
        library.setLanguage(code.constData());
        library.language = lang;

        QString title = (library.titleFn && library.titleFn())
                        ? QString::fromUtf8(library.titleFn()).trimmed()
                        : QString();
        if (title.isEmpty())
            title = library.title;
        library.title = title;

        const int count = library.countFn ? library.countFn() : 0;
        for (int t = 0; t < count; ++t)
        {
            UniqueToolSpec spec;
            spec.id = 0;
            spec.title = 0;
            spec.description = 0;
            spec.schemaJson = 0;
            spec.invoke = 0;
            if (!library.toolFn || !library.toolFn(t, &spec) || !spec.id)
                continue;
            const QString toolId = QString::fromUtf8(spec.id).trimmed();
            const QString toolTitle = spec.title
                                      ? QString::fromUtf8(spec.title).trimmed()
                                      : toolId;
            const QString text = applyLimitMarkers(
                        spec.description
                        ? QString::fromUtf8(spec.description).trimmed()
                        : toolTitle);
            const QByteArray schemaBytes = spec.schemaJson
                                           ? applyLimitMarkers(
                                                 QString::fromUtf8(spec.schemaJson)).toUtf8()
                                           : QByteArray("{}");
            const QJsonDocument doc = QJsonDocument::fromJson(schemaBytes);
            const QJsonObject schema = doc.isObject() ? doc.object() : QJsonObject();

            for (int k = 0; k < library.tools.size(); ++k)
            {
                if (library.tools[k].id != toolId)
                    continue;
                library.tools[k].title = toolTitle;
                library.tools[k].description = text;
                library.tools[k].schema = schema;
                break;
            }
            for (int o = 0; o < _offers.size(); ++o)
            {
                if (_offers[o].builtin || _offers[o].id != toolId)
                    continue;
                _offers[o].title = toolTitle;
                _offers[o].description = text;
                _offers[o].libraryTitle = library.title;
                break;
            }
        }
    }
}
