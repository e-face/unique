#include "commandregistry.h"
//----------------------------------------------
#include "commandsession.h"
#include "terminalwindow.h"
//----------------------------------------------
#include <QMetaObject>
//----------------------------------------------

CommandRegistry *CommandRegistry::instance()
{
    static CommandRegistry registry;
    return &registry;
}

//----------------------------------------------

CommandRegistry::CommandRegistry(QObject *parent)
    : QObject(parent)
{
}

//----------------------------------------------

CommandSession *CommandRegistry::startCommand(const QString &program,
                                               const QStringList &arguments,
                                               const QString &workDir, bool nullStdin,
                                               const QString &label)
{
    CommandSession *session = new CommandSession(label);
    _sessions.append(session);
    QObject::connect(session, SIGNAL(mayBeDestroyed()),
                     this, SLOT(sltMayBeDestroyed()));
    QObject::connect(session, SIGNAL(stateChanged()),
                     this, SIGNAL(sessionsChanged()));
    session->start(program, arguments, workDir, nullStdin);
    emit sessionsChanged();
    return session;
}

//----------------------------------------------

void CommandRegistry::openTerminal(CommandSession *session)
{
    if (!session)
        return;
    TerminalWindow *win = _terminals.value(session, 0);
    if (win)
    {
        win->show();
        win->raise();
        win->activateWindow();
        return;
    }
    win = new TerminalWindow(session);
    _terminals.insert(session, win);
    QObject::connect(win, &QObject::destroyed, this, [this, session]() {
        _terminals.remove(session);
        if (session)
            session->setTerminalOpen(false);
    });
    session->setTerminalOpen(true);
    win->show();
    win->raise();
    win->activateWindow();
}

//----------------------------------------------

void CommandRegistry::sltMayBeDestroyed()
{
    CommandSession *session = qobject_cast<CommandSession *>(sender());
    if (!session)
        return;
    if (!_sessions.contains(session))
        return;
    _sessions.removeAll(session);
    _terminals.remove(session);
    session->deleteLater();
    emit sessionsChanged();
}
