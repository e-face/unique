#include "browserlauncher.h"
//----------------------------------------------
#include "browserlocator.h"
//----------------------------------------------
#include <QDir>
#include <QEventLoop>
#include <QHostAddress>
#include <QProcess>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>

//----------------------------------------------

namespace
{

const int kStartTimeoutMs = 25000;

int freePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost, 0))
        return 0;
    const quint16 port = probe.serverPort();
    probe.close();
    return int(port);
}

bool portAnswers(int port)
{
    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, quint16(port));
    const bool connected = socket.waitForConnected(200);
    socket.abort();
    return connected;
}

} // namespace

//----------------------------------------------

BrowserLauncher::BrowserLauncher(QObject *parent)
    : QObject(parent)
    , _process(0)
    , _profile(0)
    , _port(0)
    , _headless(true)
{
}

//----------------------------------------------

BrowserLauncher *BrowserLauncher::instance()
{
    static BrowserLauncher *launcher = new BrowserLauncher();
    return launcher;
}

//----------------------------------------------

QString BrowserLauncher::profileDir() const
{
    if (_profile)
        return _profile->path();
    return _profilePath;
}

//----------------------------------------------

QString BrowserLauncher::httpEndpoint() const
{
    if (_port <= 0)
        return QString();
    return QString::fromUtf8("http://127.0.0.1:%1").arg(_port);
}

//----------------------------------------------

bool BrowserLauncher::isRunning() const
{
    return _process && _process->state() != QProcess::NotRunning && _port > 0;
}

//----------------------------------------------

QString BrowserLauncher::logTail() const
{
    QString text = QString::fromLocal8Bit(_log);
    if (text.size() > 800)
        text = text.right(800);
    return text.trimmed();
}

//----------------------------------------------

void BrowserLauncher::sltReadStandardError()
{
    if (!_process)
        return;
    _log += _process->readAllStandardError();
    if (_log.size() > 64 * 1024)
        _log = _log.right(16 * 1024);
}

//----------------------------------------------

bool BrowserLauncher::waitForDevtools(QString *error)
{
    QEventLoop loop;
    QTimer poll;
    poll.setInterval(200);
    QObject::connect(&poll, SIGNAL(timeout()), &loop, SLOT(quit()));
    poll.start();
    const int deadline = kStartTimeoutMs;
    int waited = 0;
    while (waited < deadline)
    {
        loop.exec();
        waited += poll.interval();
        sltReadStandardError();
        if (_log.contains("DevTools listening on"))
        {
            const QString text = QString::fromLocal8Bit(_log);
            const int at = text.indexOf(QString::fromUtf8("DevTools listening on"));
            _devtoolsLine = text.mid(at).section(QChar('\n'), 0, 0).trimmed();
            poll.stop();
            return true;
        }
        if (_process && _process->state() == QProcess::NotRunning)
            break;
        if (portAnswers(_port))
        {
            _devtoolsLine = QString::fromUtf8("port %1 answers").arg(_port);
            poll.stop();
            return true;
        }
    }
    poll.stop();
    if (error)
    {
        const QString tail = logTail();
        *error = QString::fromUtf8("The browser did not open the DevTools port %1 within %2 ms.")
                     .arg(_port)
                     .arg(kStartTimeoutMs);
        if (!tail.isEmpty())
            *error += QString::fromUtf8("\nOutput:\n") + tail;
    }
    return false;
}

//----------------------------------------------

bool BrowserLauncher::ensureStarted(QString *error, bool headless,
                                    const QString &profilePath)
{
    if (isRunning() && _headless == headless
        && (profilePath.isEmpty() || QDir(profilePath).absolutePath() == profileDir()))
        return true;
    if (isRunning())
        stop();

    if (_process)
    {
        delete _process;
        _process = 0;
    }
    delete _profile;
    _profile = 0;
    _profilePath.clear();
    _log.clear();
    _devtoolsLine.clear();
    _startError.clear();
    _port = 0;

    const BrowserLocator::Found found = BrowserLocator::locate();
    if (!found.ok())
    {
        _startError = found.errorText();
        if (error)
            *error = _startError;
        return false;
    }

    _port = freePort();
    if (_port <= 0)
    {
        _startError = QString::fromUtf8("No free local port for the DevTools endpoint.");
        if (error)
            *error = _startError;
        return false;
    }

    if (profilePath.isEmpty())
    {
        _profile = new QTemporaryDir(QDir::tempPath()
                                     + QString::fromUtf8("/unique-cdp-XXXXXX"));
        if (!_profile->isValid())
        {
            _startError =
                QString::fromUtf8("Could not create a throwaway browser profile in %1.")
                    .arg(QDir::tempPath());
            if (error)
                *error = _startError;
            delete _profile;
            _profile = 0;
            return false;
        }
    }
    else
    {
        // A visible window must keep its profile: the user works in it and the
        // agent reconnects to the same DevTools port after a restart.
        if (!QDir().mkpath(profilePath))
        {
            _startError = QString::fromUtf8("Could not create the browser profile folder %1.")
                              .arg(QDir::toNativeSeparators(profilePath));
            if (error)
                *error = _startError;
            return false;
        }
        _profilePath = QDir(profilePath).absolutePath();
    }
    _headless = headless;

    QStringList args;
    if (_headless)
        args << QString::fromUtf8("--headless=new");
    args << QString::fromUtf8("--remote-debugging-port=%1").arg(_port)
         << (QString::fromUtf8("--user-data-dir=")
             + QDir::toNativeSeparators(profileDir()))
         << QString::fromUtf8("--disable-gpu")
         << QString::fromUtf8("--no-first-run")
         << QString::fromUtf8("--no-default-browser-check");
    if (_headless)
        args << QString::fromUtf8("--hide-scrollbars");

    _executable = found.path;
    _family = found.family;
    _process = new QProcess(this);
    _process->setProcessChannelMode(QProcess::SeparateChannels);
    const QString workDir = profileDir();
    if (!workDir.isEmpty())
        _process->setWorkingDirectory(workDir);
    QObject::connect(_process, SIGNAL(readyReadStandardError()),
                     this, SLOT(sltReadStandardError()));
    _process->start(_executable, args);
    if (!_process->waitForStarted(10000))
    {
        _startError = QString::fromUtf8("Could not start %1: %2")
                          .arg(_executable, _process->errorString());
        if (error)
            *error = _startError;
        stop();
        return false;
    }

    if (!waitForDevtools(error))
    {
        _startError = error ? *error : QString();
        stop();
        return false;
    }
    return true;
}

//----------------------------------------------

void BrowserLauncher::stop()
{
    if (_process)
    {
        if (_process->state() != QProcess::NotRunning)
        {
            _process->terminate();
            if (!_process->waitForFinished(5000))
            {
                _process->kill();
                _process->waitForFinished(3000);
            }
        }
        delete _process;
        _process = 0;
    }
    _port = 0;
    _devtoolsLine.clear();
    if (_profile)
    {
        const QString path = _profile->path();
        // The profile folder must not stay behind in %TEMP%.
        _profile->remove();
        delete _profile;
        _profile = 0;
        QDir leftover(path);
        if (leftover.exists())
            leftover.removeRecursively();
    }
    // A profile started with an explicit folder belongs to the user: the folder is
    // kept so the same window and port can be reached again after a restart.
    emit stopped();
}
