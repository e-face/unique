#ifndef COMMANDRUNNER_H
#define COMMANDRUNNER_H

#include <QObject>
#include <QFileInfo>
#include <QProcess>
#include <QStringList>

/**
 * Executes one shell command on its own thread so a long build does not stall
 * the UI. The object is created on the UI thread, moved to a QThread, and then
 * sltStart() is queued. Output arrives as outputChunk(); the run ends with
 * finished() (normal exit or crash) or failed() (the program did not start).
 */
class CommandRunner : public QObject
{
    Q_OBJECT
public:
    explicit CommandRunner(QObject *parent = 0);
    ~CommandRunner();

    void setLaunch(const QString &program, const QStringList &arguments,
                   const QString &workDir, bool nullStdin);

public slots:
    void sltStart();
    void sltWrite(const QByteArray &bytes);
    void sltKill();

signals:
    void started();
    void outputChunk(const QByteArray &chunk);
    void failed(const QString &error);
    void finished(int exitCode, int exitStatus);

private slots:
    void sltStarted();
    void sltReadyRead();
    void sltProcFinished(int exitCode, QProcess::ExitStatus status);
    void sltProcError(QProcess::ProcessError error);

private:
    void drain();
    void killTree();

    QString     _program;
    QStringList _arguments;
    QString     _workDir;
    bool        _nullStdin;

    QProcess   *_process;
    bool        _done;
};

#endif // COMMANDRUNNER_H
