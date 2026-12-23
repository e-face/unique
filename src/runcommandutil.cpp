#include "runcommandutil.h"
#include <QStringList>

namespace
{
QString plainOutput(const QString &text)
{
    QString screen = text;
    screen.replace(QString::fromUtf8("\r\n"), QString::fromUtf8("\n"));
    screen.replace(QChar('\r'), QChar('\n'));
    QStringList lines = screen.split(QChar('\n'));
    for (int i = 0; i < lines.size(); ++i)
    {
        QString &line = lines[i];
        while (line.endsWith(QChar(' ')) || line.endsWith(QChar('\t')))
            line.chop(1);
    }
    return lines.join(QChar('\n'));
}
} // namespace

bool runCommandLooksLikePrompt(const QString &output)
{
    if (output.isEmpty())
        return false;
    // Only the last non-empty line can be a question. Greeting/prompt lines
    // printed earlier (a shell banner ending with ">") must never trigger a
    // request: a bare ">" is deliberately not a prompt pattern here.
    const bool endsWithNewline = output.endsWith(QChar('\n'))
                                 || output.endsWith(QChar('\r'));
    QString trimmed = output;
    while (trimmed.endsWith(QChar('\n')) || trimmed.endsWith(QChar('\r'))
           || trimmed.endsWith(QChar(' ')) || trimmed.endsWith(QChar('\t')))
        trimmed.chop(1);
    if (trimmed.isEmpty())
        return false;
    const int nl = trimmed.lastIndexOf(QChar('\n'));
    const int cr = trimmed.lastIndexOf(QChar('\r'));
    const int cut = qMax(nl, cr);
    const QString last = (cut >= 0 ? trimmed.mid(cut + 1) : trimmed).trimmed();
    if (last.isEmpty() || last.size() > 240)
        return false;
    const QString low = last.toLower();
    static const char *const patterns[] = {
        "[y/n]", "(y/n)", "y/n", "[yes/no]", "(yes/no)", "yes/no",
        "press any key", "press enter", "hit any key",
        "нажмите любую", "нажмите enter",
        "password", "пароль", "overwrite", "перезаписа", "перезапис",
        "введите", "are you sure", "do you want", "continue?", "proceed?", "confirm"
    };
    for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); ++i)
    {
        if (low.contains(QString::fromUtf8(patterns[i])))
            return true;
    }
    // A question mark or a trailing colon ("Enter file name:") counts while
    // the line is unfinished (no trailing newline); "enter" likewise.
    if (endsWithNewline)
        return false;
    const QChar tail = last.at(last.size() - 1);
    if (tail == QChar('?') || tail == QChar(':'))
        return true;
    if (low.contains(QString::fromUtf8("enter")))
        return true;
    return false;
}

QString runCommandConsoleTranscript(const QString &output)
{
    const QString text = plainOutput(output);
    QStringList lines = text.split(QChar('\n'));
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();
    const int start = qMax(0, lines.size() - 14);
    QString result = lines.mid(start).join(QString::fromUtf8("\n"));
    if (result.size() > 1600)
        result = result.right(1600);
    return result;
}

QString runCommandTimeoutReport(int waitedSec, const QString &replyBody)
{
    return QString::fromUtf8(
               "TIMEOUT: waited %1 seconds, the command did not finish; the process "
               "tree was stopped and the terminal closed. The command is either "
               "long-running (GUI, server, watcher — rerun with background=true) or "
               "waits for input (add flags like /y, -y, --yes). Partial output:\n%2")
        .arg(waitedSec)
        .arg(replyBody);
}

QString runCommandInterruptReport(int waitedSec)
{
    return QString::fromUtf8(
               "STOPPED: the user interrupted the command after %1 seconds; the "
               "process tree was stopped and the terminal closed.")
        .arg(waitedSec);
}
