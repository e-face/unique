#ifndef RUNCOMMANDUTIL_H
#define RUNCOMMANDUTIL_H

#include <QString>

// Helpers of the run_command tool shared with GUI tests.
// They do not depend on Qt Widgets: only QString/QStringList.

/** True when the tail of the command output really waits for console input
 *  (a question, [Y/n], Password:, Press any key ...). A greeting or a shell
 *  prompt ending with '>' is never a reason to ask the user. */
bool runCommandLooksLikePrompt(const QString &output);

/** Last lines of the command output shown in the console input request. */
QString runCommandConsoleTranscript(const QString &output);

/** Explicit timeout reply: how long the tool waited and that the process was stopped. */
QString runCommandTimeoutReport(int waitedSec, const QString &replyBody);

/** Explicit interruption reply: how long the tool waited and that the process was stopped. */
QString runCommandInterruptReport(int waitedSec);

#endif // RUNCOMMANDUTIL_H
