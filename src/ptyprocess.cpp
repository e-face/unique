#include "ptyprocess.h"
//----------------------------------------------
#include <QFile>
#include <QProcess>
#include <QTimer>
//----------------------------------------------

#ifdef Q_OS_WIN
#include <windows.h>
#include <string>

#ifndef PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE
#define PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE 0x00020016
#endif

typedef void *HPCON_T;
typedef HRESULT (WINAPI *FnCreatePseudoConsole)(COORD, HANDLE, HANDLE, DWORD, HPCON_T *);
typedef HRESULT (WINAPI *FnResizePseudoConsole)(HPCON_T, COORD);
typedef void (WINAPI *FnClosePseudoConsole)(HPCON_T);

static FnCreatePseudoConsole fnCreatePseudoConsole = 0;
static FnResizePseudoConsole fnResizePseudoConsole = 0;
static FnClosePseudoConsole fnClosePseudoConsole = 0;

// MinGW 5.3 has no Vista attribute-list API in its headers, so the pieces are
// declared here and taken from kernel32 at run time.
#ifndef EXTENDED_STARTUPINFO_PRESENT
#define EXTENDED_STARTUPINFO_PRESENT 0x00080000
#endif

typedef void *PtyAttributeList;
typedef BOOL (WINAPI *FnInitAttributeList)(PtyAttributeList, DWORD, DWORD, SIZE_T *);
typedef BOOL (WINAPI *FnUpdateAttribute)(PtyAttributeList, DWORD, DWORD_PTR, void *, SIZE_T,
                                         void *, SIZE_T *);
typedef void (WINAPI *FnDeleteAttributeList)(PtyAttributeList);

typedef struct _PtyStartupInfoEx
{
    STARTUPINFOW StartupInfo;
    PtyAttributeList lpAttributeList;
} PtyStartupInfoEx;

static FnInitAttributeList fnInitAttributeList = 0;
static FnUpdateAttribute fnUpdateAttribute = 0;
static FnDeleteAttributeList fnDeleteAttributeList = 0;

static bool loadConPty()
{
    static bool tried = false;
    static bool ok = false;
    if (tried)
        return ok;
    tried = true;
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    if (!kernel)
        kernel = LoadLibraryW(L"kernel32.dll");
    if (!kernel)
        return false;
    fnCreatePseudoConsole = (FnCreatePseudoConsole)GetProcAddress(kernel, "CreatePseudoConsole");
    fnResizePseudoConsole = (FnResizePseudoConsole)GetProcAddress(kernel, "ResizePseudoConsole");
    fnClosePseudoConsole = (FnClosePseudoConsole)GetProcAddress(kernel, "ClosePseudoConsole");
    ok = fnCreatePseudoConsole && fnResizePseudoConsole && fnClosePseudoConsole;
    fnInitAttributeList = (FnInitAttributeList)GetProcAddress(kernel, "InitializeProcThreadAttributeList");
    fnUpdateAttribute = (FnUpdateAttribute)GetProcAddress(kernel, "UpdateProcThreadAttribute");
    fnDeleteAttributeList = (FnDeleteAttributeList)GetProcAddress(kernel, "DeleteProcThreadAttributeList");
    ok = ok && fnInitAttributeList && fnUpdateAttribute && fnDeleteAttributeList;
    return ok;
}

static std::wstring toWide(const QString &text)
{
    if (text.isEmpty())
        return std::wstring();
    std::wstring wide(text.size(), L'\0');
    text.toWCharArray(&wide[0]);
    return wide;
}

#else

#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <sys/wait.h>

#endif

//----------------------------------------------

#ifdef Q_OS_WIN
PtyReaderThread::PtyReaderThread(void *outRead, QObject *parent)
    : QThread(parent)
    , _outRead(outRead)
{
}
#else
PtyReaderThread::PtyReaderThread(int master, QObject *parent)
    : QThread(parent)
    , _master(master)
{
}
#endif

//----------------------------------------------

void PtyReaderThread::run()
{
#ifdef Q_OS_WIN
    char buffer[8192];
    HANDLE handle = (HANDLE)_outRead;
    while (handle && !isInterruptionRequested())
    {
        DWORD read = 0;
        if (!ReadFile(handle, buffer, sizeof(buffer), &read, NULL))
            break;
        if (read == 0)
            break;
        emit dataReady(QByteArray(buffer, int(read)));
    }
#else
    char buffer[8192];
    while (!isInterruptionRequested())
    {
        const ssize_t got = ::read(_master, buffer, sizeof(buffer));
        if (got <= 0)
            break;
        emit dataReady(QByteArray(buffer, int(got)));
    }
#endif
}

//----------------------------------------------

PtyProcess::PtyProcess(QObject *parent)
    : QObject(parent)
    , _running(false)
    , _reader(0)
    , _exitTimer(0)
    , _exitCode(-1)
#ifdef Q_OS_WIN
    , _hpc(0)
    , _inWrite(0)
    , _outRead(0)
    , _process(0)
#else
    , _master(-1)
    , _childPid(-1)
#endif
{
}

//----------------------------------------------

PtyProcess::~PtyProcess()
{
    stop();
}

//----------------------------------------------

bool PtyProcess::supported()
{
#ifdef Q_OS_WIN
    return loadConPty();
#else
    return true;
#endif
}

//----------------------------------------------

bool PtyProcess::start(const QString &workDir, const QString &shell, int cols, int rows)
{
    return startProcess(workDir, shell, QString(), cols, rows);
}

//----------------------------------------------

bool PtyProcess::startCommand(const QString &workDir, const QString &command, int cols, int rows)
{
    return startProcess(workDir, QString(), command, cols, rows);
}

//----------------------------------------------

bool PtyProcess::startProcess(const QString &workDir, const QString &shell,
                              const QString &command, int cols, int rows)
{
    if (_running)
        return true;
    _exitCode = -1;
    if (cols < 2)
        cols = 80;
    if (rows < 2)
        rows = 24;

#ifdef Q_OS_WIN
    if (!loadConPty())
    {
        emit failedText(QString::fromUtf8("ConPTY недоступен: нужен Windows 10 1809 или новее."));
        return false;
    }

    HANDLE inRead = 0;
    HANDLE inWrite = 0;
    HANDLE outRead = 0;
    HANDLE outWrite = 0;
    SECURITY_ATTRIBUTES security;
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;
    security.lpSecurityDescriptor = NULL;
    if (!CreatePipe(&inRead, &inWrite, &security, 0) ||
        !CreatePipe(&outRead, &outWrite, &security, 0))
    {
        if (inRead) CloseHandle(inRead);
        if (inWrite) CloseHandle(inWrite);
        if (outRead) CloseHandle(outRead);
        if (outWrite) CloseHandle(outWrite);
        emit failedText(QString::fromUtf8("Не удалось создать каналы псевдоконсоли."));
        return false;
    }

    COORD size;
    size.X = (SHORT)cols;
    size.Y = (SHORT)rows;
    HPCON_T console = 0;
    const HRESULT created = fnCreatePseudoConsole(size, inRead, outWrite, 0, &console);
    if (FAILED(created) || !console)
    {
        CloseHandle(inRead);
        CloseHandle(inWrite);
        CloseHandle(outRead);
        CloseHandle(outWrite);
        emit failedText(QString::fromUtf8("CreatePseudoConsole завершился ошибкой."));
        return false;
    }
    // The console owns these ends now.
    CloseHandle(inRead);
    CloseHandle(outWrite);

    PtyStartupInfoEx startup;
    ZeroMemory(&startup, sizeof(startup));
    startup.StartupInfo.cb = sizeof(PtyStartupInfoEx);
    SIZE_T attributeSize = 0;
    fnInitAttributeList(NULL, 1, 0, &attributeSize);
    startup.lpAttributeList = (PtyAttributeList)HeapAlloc(GetProcessHeap(), 0, attributeSize);
    if (!startup.lpAttributeList ||
        !fnInitAttributeList(startup.lpAttributeList, 1, 0, &attributeSize))
    {
        fnClosePseudoConsole(console);
        CloseHandle(inWrite);
        CloseHandle(outRead);
        emit failedText(QString::fromUtf8("Не удалось подготовить атрибуты процесса."));
        return false;
    }
    const BOOL updated = fnUpdateAttribute(startup.lpAttributeList, 0,
                                           PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE,
                                           console, sizeof(console), NULL, NULL);
    if (!updated)
    {
        const DWORD updateError = GetLastError();
        fnDeleteAttributeList(startup.lpAttributeList);
        HeapFree(GetProcessHeap(), 0, startup.lpAttributeList);
        fnClosePseudoConsole(console);
        CloseHandle(inWrite);
        CloseHandle(outRead);
        emit failedText(QString::fromUtf8("Не удалось привязать псевдоконсоль: ошибка %1.")
                        .arg(int(updateError)));
        return false;
    }

    QString program;
    std::wstring commandWide;
    if (!command.isEmpty())
    {
        // Run the command directly as the console's root process. /d skips
        // AutoRun and /s strips only the outer quotes, so &, %VAR%, ( ), inner
        // quotes and the whole line reach cmd exactly as the caller wrote it.
        program = QString::fromLocal8Bit(qgetenv("COMSPEC"));
        if (program.isEmpty())
            program = QString::fromUtf8("cmd.exe");
        const QString line = QString::fromUtf8("\"%1\" /d /s /c \"%2\"").arg(program, command);
        commandWide = toWide(line);
    }
    else
    {
        program = shell;
        if (program.isEmpty())
            program = QString::fromLocal8Bit(qgetenv("COMSPEC"));
        if (program.isEmpty())
            program = QString::fromUtf8("cmd.exe");
        commandWide = toWide(program);
    }
    std::wstring dirWide = toWide(workDir);

    PROCESS_INFORMATION processInfo;
    ZeroMemory(&processInfo, sizeof(processInfo));
    const BOOL started = CreateProcessW(NULL, &commandWide[0], NULL, NULL, FALSE,
                                        EXTENDED_STARTUPINFO_PRESENT, NULL,
                                        dirWide.empty() ? NULL : &dirWide[0],
                                        &startup.StartupInfo, &processInfo);
    fnDeleteAttributeList(startup.lpAttributeList);
    HeapFree(GetProcessHeap(), 0, startup.lpAttributeList);
    if (!started)
    {
        fnClosePseudoConsole(console);
        CloseHandle(inWrite);
        CloseHandle(outRead);
        emit failedText(QString::fromUtf8("Не удалось запустить оболочку: ошибка %1.")
                        .arg(int(GetLastError())));
        return false;
    }

    _hpc = console;
    _inWrite = inWrite;
    _outRead = outRead;
    _process = processInfo.hProcess;
    CloseHandle(processInfo.hThread);

    _reader = new PtyReaderThread(outRead, this);
    connect(_reader, SIGNAL(dataReady(QByteArray)), this, SLOT(sltReaderData(QByteArray)));
    connect(_reader, SIGNAL(finished()), this, SLOT(sltReaderFinished()));
    _reader->start();
#else
    const int master = ::posix_openpt(O_RDWR | O_NOCTTY);
    if (master < 0)
    {
        emit failedText(QString::fromUtf8("Не удалось открыть псевдотерминал."));
        return false;
    }
    if (::grantpt(master) != 0 || ::unlockpt(master) != 0)
    {
        ::close(master);
        emit failedText(QString::fromUtf8("Не удалось подготовить псевдотерминал."));
        return false;
    }
    const char *slaveName = ::ptsname(master);
    if (!slaveName)
    {
        ::close(master);
        emit failedText(QString::fromUtf8("Не удалось получить имя псевдотерминала."));
        return false;
    }

    const QByteArray shellName = shell.isEmpty()
            ? QByteArray(::getenv("SHELL") ? ::getenv("SHELL") : "/bin/bash")
            : shell.toLocal8Bit();
    const QByteArray dirName = workDir.toLocal8Bit();
    const QByteArray commandBytes = command.toLocal8Bit();
    const bool commandMode = !command.isEmpty();

    const pid_t pid = ::fork();
    if (pid < 0)
    {
        ::close(master);
        emit failedText(QString::fromUtf8("Не удалось создать процесс оболочки."));
        return false;
    }
    if (pid == 0)
    {
        ::setsid();
        const int slave = ::open(slaveName, O_RDWR);
        if (slave < 0)
            ::_exit(126);
        ::ioctl(slave, TIOCSCTTY, 0);
        ::dup2(slave, 0);
        ::dup2(slave, 1);
        ::dup2(slave, 2);
        if (slave > 2)
            ::close(slave);
        ::close(master);
        if (!dirName.isEmpty())
            ::chdir(dirName.constData());
        ::setenv("TERM", "xterm-256color", 1);
        if (commandMode)
        {
            ::execl("/bin/sh", "sh", "-c", commandBytes.constData(), (char *)0);
            ::_exit(127);
        }
        ::execl(shellName.constData(), shellName.constData(), "-i", (char *)0);
        ::_exit(127);
    }

    _master = master;
    _childPid = int(pid);
    _reader = new PtyReaderThread(master, this);
    connect(_reader, SIGNAL(dataReady(QByteArray)), this, SLOT(sltReaderData(QByteArray)));
    connect(_reader, SIGNAL(finished()), this, SLOT(sltReaderFinished()));
    _reader->start();
    resize(cols, rows);
#endif

    // The pseudoconsole output pipe does not always close when the shell
    // process exits, so the exit is also checked on the process handle.
    if (!_exitTimer)
    {
        _exitTimer = new QTimer(this);
        _exitTimer->setInterval(200);
        connect(_exitTimer, SIGNAL(timeout()), this, SLOT(sltCheckExit()));
    }
    _exitTimer->start();
    _running = true;
    emit runningChanged(true);
    return true;
}

//----------------------------------------------

void PtyProcess::sltReaderData(const QByteArray &data)
{
    if (data.isEmpty())
        return;
    emit outputReady(data);
}

//----------------------------------------------

void PtyProcess::sltReaderFinished()
{
    // The reader thread ended: the output pipe closed (the shell exited on its
    // own) or stop() interrupted it. Either way the session is over.
    finishSession();
}

//----------------------------------------------

void PtyProcess::sltCheckExit()
{
    if (!_running)
    {
        if (_exitTimer)
            _exitTimer->stop();
        return;
    }
    bool exited = false;
#ifdef Q_OS_WIN
    if (_process)
        exited = (WaitForSingleObject((HANDLE)_process, 0) == WAIT_OBJECT_0);
#else
    if (_childPid > 0)
    {
        int status = 0;
        const pid_t got = ::waitpid((pid_t)_childPid, &status, WNOHANG);
        if (got != 0)
        {
            _childPid = -1;
            exited = true;
        }
    }
#endif
    if (exited)
        finishSession();
}

//----------------------------------------------

void PtyProcess::finishSession(bool killed)
{
    // The shell process ended (or its output closed) without stop(): release
    // the pseudoconsole and the reader, and report the session as stopped.
    if (!_running)
        return;
    _running = false;
    if (_exitTimer)
        _exitTimer->stop();
    if (!killed)
    {
#ifdef Q_OS_WIN
        if (_process && WaitForSingleObject((HANDLE)_process, 500) == WAIT_OBJECT_0)
        {
            DWORD code = 0;
            if (GetExitCodeProcess((HANDLE)_process, &code))
                _exitCode = (int)code;
        }
#else
        if (_childPid > 0)
        {
            for (int i = 0; i < 25; ++i)
            {
                int status = 0;
                const pid_t got = ::waitpid((pid_t)_childPid, &status, WNOHANG);
                if (got == (pid_t)_childPid)
                {
                    _exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
                    _childPid = -1;
                    break;
                }
                if (got < 0)
                    break;
                QThread::msleep(20);
            }
        }
#endif
    }
#ifdef Q_OS_WIN
    // Closing the pseudoconsole ends the pending ReadFile in the reader thread.
    if (_hpc && fnClosePseudoConsole)
    {
        fnClosePseudoConsole((HPCON_T)_hpc);
        _hpc = 0;
    }
#endif
    if (_reader)
    {
        _reader->requestInterruption();
        _reader->wait(1500);
        _reader->deleteLater();
        _reader = 0;
    }
    closeHandles();
    emit runningChanged(false);
}

//----------------------------------------------

void PtyProcess::writeInput(const QByteArray &data)
{
    if (!_running || data.isEmpty())
        return;
#ifdef Q_OS_WIN
    HANDLE handle = (HANDLE)_inWrite;
    if (!handle)
        return;
    DWORD written = 0;
    WriteFile(handle, data.constData(), (DWORD)data.size(), &written, NULL);
#else
    if (_master < 0)
        return;
    ::write(_master, data.constData(), (size_t)data.size());
#endif
}

//----------------------------------------------

void PtyProcess::resize(int cols, int rows)
{
    if (cols < 2)
        cols = 2;
    if (rows < 2)
        rows = 2;
#ifdef Q_OS_WIN
    if (!_hpc || !fnResizePseudoConsole)
        return;
    COORD size;
    size.X = (SHORT)cols;
    size.Y = (SHORT)rows;
    fnResizePseudoConsole((HPCON_T)_hpc, size);
#else
    if (_master < 0)
        return;
    struct winsize window;
    window.ws_col = (unsigned short)cols;
    window.ws_row = (unsigned short)rows;
    window.ws_xpixel = 0;
    window.ws_ypixel = 0;
    ::ioctl(_master, TIOCSWINSZ, &window);
#endif
}

//----------------------------------------------

void PtyProcess::stop()
{
#ifdef Q_OS_WIN
    // cmd.exe or sh may have started a compiler or a server: terminate the
    // whole tree, not only the shell process that owns the pseudoconsole.
    if (_process)
    {
        const DWORD pid = GetProcessId((HANDLE)_process);
        if (pid > 0)
        {
            QProcess::startDetached(QString::fromUtf8("taskkill"),
                                    QStringList()
                                        << QString::fromUtf8("/F")
                                        << QString::fromUtf8("/T")
                                        << QString::fromUtf8("/PID")
                                        << QString::number(qint64(pid)));
        }
    }
#else
    if (_childPid > 0)
    {
        // The child called setsid(), so its process group id is its pid.
        ::kill(-(pid_t)_childPid, SIGKILL);
    }
#endif
    finishSession(true);
}

//----------------------------------------------

void PtyProcess::closeHandles()
{
#ifdef Q_OS_WIN
    if (_hpc)
    {
        if (fnClosePseudoConsole)
            fnClosePseudoConsole((HPCON_T)_hpc);
        _hpc = 0;
    }
    if (_inWrite)
    {
        CloseHandle((HANDLE)_inWrite);
        _inWrite = 0;
    }
    if (_outRead)
    {
        CloseHandle((HANDLE)_outRead);
        _outRead = 0;
    }
    if (_process)
    {
        TerminateProcess((HANDLE)_process, 0);
        CloseHandle((HANDLE)_process);
        _process = 0;
    }
#else
    if (_master >= 0)
    {
        ::close(_master);
        _master = -1;
    }
    if (_childPid > 0)
    {
        ::kill((pid_t)_childPid, SIGHUP);
        ::kill((pid_t)_childPid, SIGKILL);
        int status = 0;
        ::waitpid((pid_t)_childPid, &status, 0);
        _childPid = -1;
    }
#endif
}

//----------------------------------------------
