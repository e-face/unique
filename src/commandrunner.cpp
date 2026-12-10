#include "commandrunner.h"
//----------------------------------------------
#include <QThread>
//----------------------------------------------

static void killProcessTree(QProcess *process)
{
    if (!process)
        return;
#ifdef Q_OS_WIN
    const qint64 pid = process->processId();
    if (pid > 0)
    {
        QProcess::startDetached(QString::fromUtf8("taskkill"),
                                QStringList()
                                    << QString::fromUtf8("/F")
                                    << QString::fromUtf8("/T")
                                    << QString::fromUtf8("/PID")
                                    << QString::number(pid));
    }
#endif
    process->kill();
}

//----------------------------------------------

CommandRunner::CommandRunner(QObject *parent)
    : QObject(parent)
    , _nullStdin(false)
    , _process(0)
    , _done(false)
{
}

//----------------------------------------------

CommandRunner::~CommandRunner()
{
    if (_process)
    {
        killProcessTree(_process);
        _process->deleteLater();
    }
}

//----------------------------------------------

void CommandRunner::setLaunch(const QString &program, const QStringList &arguments,
                              const QString &workDir, bool nullStdin)
{
    _program = program;
    _arguments = arguments;
    _workDir = workDir;
    _nullStdin = nullStdin;
}

//----------------------------------------------

void CommandRunner::sltStart()
{
    if (_done)
        return;

    _process = new QProcess(this);
    _process->setWorkingDirectory(_workDir);
    _process->setProcessChannelMode(QProcess::MergedChannels);
    if (_nullStdin)
        _process->setStandardInputFile(QProcess::nullDevice());

    connect(_process, SIGNAL(started()), this, SLOT(sltStarted()));
    connect(_process, SIGNAL(readyRead()), this, SLOT(sltReadyRead()));
    connect(_process, SIGNAL(finished(int,QProcess::ExitStatus)),
            this, SLOT(sltProcFinished(int,QProcess::ExitStatus)));
    connect(_process, SIGNAL(error(QProcess::ProcessError)),
            this, SLOT(sltProcError(QProcess::ProcessError)));

#ifdef Q_OS_WIN
    // QProcess re-quotes every argument and escapes inner quotes, so
    // cmd /s /c "C:\Program Files\x.exe" --help arrived as
    // \"C:\Program Files\x.exe\" --help: cmd then reports that the program
    // does not exist, and start "" <broken path> opens the Windows dialog
    // "Windows cannot find ...". The command line is handed over untouched
    // through setNativeArguments() instead.
    if (_arguments.size() == 3
        && QFileInfo(_program).fileName().compare(QString::fromUtf8("cmd.exe"),
                                                 Qt::CaseInsensitive) == 0
        && _arguments.at(0) == QString::fromUtf8("/s")
        && _arguments.at(1) == QString::fromUtf8("/c"))
    {
        QString command = _arguments.at(2);
        // /s strips one pair of outer quotes; a command that both starts and
        // ends with a quote needs one more pair so the real quotes survive
        // ("dir" with a path in quotes otherwise loses its closing quote).
        if (command.startsWith(QString::fromUtf8("\""))
            && command.endsWith(QString::fromUtf8("\"")))
        {
            command = QString::fromUtf8("\"") + command + QString::fromUtf8("\"");
        }
        _process->setProgram(_program);
        _process->setNativeArguments(QString::fromUtf8("/s /c ") + command);
        _process->start();
        return;
    }
#endif
    _process->start(_program, _arguments);
}

//----------------------------------------------

void CommandRunner::drain()
{
    if (!_process)
        return;
    const QByteArray chunk = _process->readAll();
    if (!chunk.isEmpty())
        emit outputChunk(chunk);
}

//----------------------------------------------

void CommandRunner::killTree()
{
    if (_process)
        killProcessTree(_process);
}

//----------------------------------------------

void CommandRunner::sltStarted()
{
    if (_done)
        return;
    emit started();
}

//----------------------------------------------

void CommandRunner::sltReadyRead()
{
    drain();
}

//----------------------------------------------

void CommandRunner::sltProcFinished(int exitCode, QProcess::ExitStatus status)
{
    if (_done)
        return;
    _done = true;
    drain();
    emit finished(exitCode, int(status));
}

//----------------------------------------------

void CommandRunner::sltProcError(QProcess::ProcessError error)
{
    if (_done)
        return;
    if (error == QProcess::FailedToStart)
    {
        _done = true;
        const QString err = _process ? _process->errorString() : QString();
        emit failed(err.isEmpty() ? QString::fromUtf8("the command did not start") : err);
    }
    // Other errors (Crashed, Timedout) end through sltProcFinished().
}

//----------------------------------------------

void CommandRunner::sltWrite(const QByteArray &bytes)
{
    if (_process && _process->state() == QProcess::Running)
        _process->write(bytes);
}

//----------------------------------------------

void CommandRunner::sltKill()
{
    if (_done)
        return;
    killTree();
}
