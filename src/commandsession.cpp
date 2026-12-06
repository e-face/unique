#include "commandsession.h"
//----------------------------------------------
#include "commandrunner.h"
//----------------------------------------------
#include <QThread>
//----------------------------------------------

CommandSession::CommandSession(const QString &label, QObject *parent)
    : QObject(parent)
    , _label(label)
    , _exitCode(-1)
    , _exitStatus(0)
    , _running(false)
    , _started(false)
    , _finished(false)
    , _toolWaiting(false)
    , _terminals(0)
    , _thread(0)
    , _runner(0)
{
}

//----------------------------------------------

CommandSession::~CommandSession()
{
    if (_thread)
    {
        if (_runner)
        {
            if (_running && _thread->isRunning())
                QMetaObject::invokeMethod(_runner, "sltKill", Qt::BlockingQueuedConnection);
            QObject::disconnect(_runner, 0, 0, 0);
            _runner = 0;
        }
        _thread->quit();
        _thread->wait();
        delete _thread;
        _thread = 0;
    }
}

//----------------------------------------------

void CommandSession::start(const QString &program, const QStringList &arguments,
                           const QString &workDir, bool nullStdin)
{
    _commandLine = program;
    if (!arguments.isEmpty())
        _commandLine += QString::fromUtf8(" ") + arguments.join(QString::fromUtf8(" "));
    _thread = new QThread();
    _runner = new CommandRunner();
    _runner->setLaunch(program, arguments, workDir, nullStdin);
    QObject::connect(_thread, &QThread::finished, _runner, &QObject::deleteLater);
    _runner->moveToThread(_thread);
    QObject::connect(_runner, &CommandRunner::outputChunk,
                     this, &CommandSession::sltOutput);
    QObject::connect(_runner, &CommandRunner::started,
                     this, &CommandSession::sltStarted);
    QObject::connect(_runner, &CommandRunner::failed,
                     this, &CommandSession::sltFailed);
    QObject::connect(_runner, &CommandRunner::finished,
                     this, &CommandSession::sltFinished);
    _running = true;
    _thread->start();
    QMetaObject::invokeMethod(_runner, "sltStart", Qt::QueuedConnection);
    emit stateChanged();
}

//----------------------------------------------

void CommandSession::setToolWaiting(bool on)
{
    _toolWaiting = on;
    checkDone();
}

//----------------------------------------------

void CommandSession::setTerminalOpen(bool on)
{
    if (on)
        _terminals += 1;
    else if (_terminals > 0)
        _terminals -= 1;
    checkDone();
}

//----------------------------------------------

void CommandSession::checkDone()
{
    if (_finished && !_toolWaiting && _terminals <= 0)
        emit mayBeDestroyed();
}

//----------------------------------------------

void CommandSession::writeInput(const QByteArray &bytes)
{
    if (_runner && _running)
        QMetaObject::invokeMethod(_runner, "sltWrite", Qt::QueuedConnection,
                                  Q_ARG(QByteArray, bytes));
}

//----------------------------------------------

void CommandSession::kill()
{
    if (_runner && _running)
        QMetaObject::invokeMethod(_runner, "sltKill", Qt::QueuedConnection);
}

//----------------------------------------------

void CommandSession::sltOutput(const QByteArray &chunk)
{
    if (chunk.isEmpty())
        return;
    _out += chunk;
    emit outputAppended(chunk);
}

//----------------------------------------------

void CommandSession::sltStarted()
{
    _started = true;
    emit startedOkSignal();
    emit stateChanged();
}

//----------------------------------------------

void CommandSession::sltFailed(const QString &error)
{
    _fail = error;
    _finished = true;
    _running = false;
    emit finishedSignal();
    emit stateChanged();
    checkDone();
}

//----------------------------------------------

void CommandSession::sltFinished(int exitCode, int exitStatus)
{
    _exitCode = exitCode;
    _exitStatus = exitStatus;
    _finished = true;
    _running = false;
    emit finishedSignal();
    emit stateChanged();
    checkDone();
}
