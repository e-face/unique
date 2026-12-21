#ifndef TOOLRUNNER_H
#define TOOLRUNNER_H

#include <QString>

class AgentTool;

/**
 * @brief Run one tool call on its own worker thread without blocking the GUI.
 *
 * Every call gets a dedicated QThread. Tools that work with QWidget objects or
 * with QObject singletons that live in the GUI thread report
 * AgentTool::requiresMainThread() == true (or are listed in toolrunner.cpp):
 * their worker thread posts a queued event to the main thread and waits for
 * the answer, while the caller's nested event loop keeps processing GUI
 * events. All other tools execute their invoke() directly in the worker thread.
 *
 * The function keeps the synchronous protocol of AgentTool::invoke(): it
 * returns when the tool is done and writes *ok exactly as invoke() would.
 */
QString runAgentToolDetached(AgentTool *tool, const QString &argumentsJson, bool *ok);

/** True when the tool body must run in the object's (GUI) thread. */
bool agentToolNeedsMainThread(AgentTool *tool);

#endif // TOOLRUNNER_H
