#ifndef COMMANDSESSION_H
#define COMMANDSESSION_H

//----------------------------------------------
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

class QThread;
class CommandRunner;

//----------------------------------------------

/**
 * @brief One shell command: runs on its own thread, keeps its output, and
 *        reports state changes. It stays alive after the command ends while a
 *        terminal window or the waiting tool still needs it.
 */
class CommandSession : public QObject
{
    Q_OBJECT
public:
    explicit CommandSession(const QString &label, QObject *parent = 0);
    ~CommandSession();

    QString    label() const { return _label; }
    QString    commandLine() const { return _commandLine; }
    QByteArray output() const { return _out; }
    int        exitCode() const { return _exitCode; }
    int        exitStatus() const { return _exitStatus; }
    bool       isRunning() const { return _running; }
    bool       startedOk() const { return _started; }
    QString    failText() const { return _fail; }

    void setToolWaiting(bool on);
    void setTerminalOpen(bool on);

    void start(const QString &program, const QStringList &arguments,
               const QString &workDir, bool nullStdin);
    void writeInput(const QByteArray &bytes);
    void kill();

signals:
    void outputAppended(const QByteArray &chunk);
    void startedOkSignal();
    void finishedSignal();
    void stateChanged();
    void mayBeDestroyed();

private slots:
    void sltOutput(const QByteArray &chunk);
    void sltStarted();
    void sltFailed(const QString &error);
    void sltFinished(int exitCode, int exitStatus);

private:
    void checkDone();

    QString    _label;
    QString    _commandLine;
    QByteArray _out;
    int        _exitCode;
    int        _exitStatus;
    bool       _running;
    bool       _started;
    bool       _finished;
    QString    _fail;
    bool       _toolWaiting;
    int        _terminals;
    QThread       *_thread;
    CommandRunner *_runner;
};

#endif // COMMANDSESSION_H
