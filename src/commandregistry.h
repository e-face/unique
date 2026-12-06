#ifndef COMMANDREGISTRY_H
#define COMMANDREGISTRY_H

//----------------------------------------------
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class CommandSession;
class TerminalWindow;

//----------------------------------------------

/**
 * @brief Owns every running command session and the terminal windows opened
 *        for them. A session is dropped once it has finished and nothing
 *        (neither the tool nor a terminal) still references it.
 */
class CommandRegistry : public QObject
{
    Q_OBJECT
public:
    static CommandRegistry *instance();

    CommandSession *startCommand(const QString &program, const QStringList &arguments,
                                 const QString &workDir, bool nullStdin,
                                 const QString &label);

    QList<CommandSession *> sessions() const { return _sessions; }
    void openTerminal(CommandSession *session);

signals:
    void sessionsChanged();

private slots:
    void sltMayBeDestroyed();

private:
    explicit CommandRegistry(QObject *parent = 0);

    QList<CommandSession *>              _sessions;
    QHash<CommandSession *, TerminalWindow *> _terminals;
};

#endif // COMMANDREGISTRY_H
