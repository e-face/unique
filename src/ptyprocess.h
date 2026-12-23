#ifndef PTYPROCESS_H
#define PTYPROCESS_H

//----------------------------------------------
#include <QObject>
#include <QByteArray>
#include <QString>
#include <QThread>

//----------------------------------------------

class QTimer;

/**
 * @brief Reader thread: pulls bytes out of the pseudo console.
 *        Windows reads the ConPTY output pipe; POSIX reads the pty master fd.
 */
class PtyReaderThread : public QThread
{
    Q_OBJECT
public:
#ifdef Q_OS_WIN
    explicit PtyReaderThread(void *outRead, QObject *parent = 0);
#else
    explicit PtyReaderThread(int master, QObject *parent = 0);
#endif

signals:
    void dataReady(const QByteArray &data);

protected:
    virtual void run();

private:
#ifdef Q_OS_WIN
    void *_outRead;
#else
    int _master;
#endif
};

//----------------------------------------------

/**
 * @brief A real terminal session: a shell attached to a pseudo terminal.
 *
 *        Windows: ConPTY (Windows 10 1809 and newer), loaded from kernel32 at
 *        run time so the same binary still starts on older systems.
 *        POSIX: posix_openpt + fork + exec of the shell with a controlling tty.
 */
class PtyProcess : public QObject
{
    Q_OBJECT
public:
    explicit PtyProcess(QObject *parent = 0);
    ~PtyProcess();

    /** True when this system can provide a pseudo terminal (ConPTY present). */
    static bool supported();
    bool isRunning() const { return _running; }

    /** Start the shell in workDir. On failure failedText() explains why. */
    bool start(const QString &workDir, const QString &shell, int cols, int rows);
    /**
     * @brief Run one command line directly in the pseudo console.
     *
     * Windows: cmd.exe /d /s /c "<command>", POSIX: /bin/sh -c <command>.
     * The command is the console's root process: no interactive shell, no
     * echoed command line; the session ends when that process exits.
     */
    bool startCommand(const QString &workDir, const QString &command, int cols, int rows);
    /** Exit code of the finished process, -1 while running or unknown. */
    int exitCode() const { return _exitCode; }
    /** Send keystrokes to the shell. */
    void writeInput(const QByteArray &data);
    /** Tell the shell the window changed size. */
    void resize(int cols, int rows);
    /** End the session and release every handle. */
    void stop();

signals:
    void outputReady(const QByteArray &data);
    void runningChanged(bool running);
    void failedText(const QString &text);

private slots:
    void sltReaderData(const QByteArray &data);
    void sltReaderFinished();
    void sltCheckExit();

private:
    bool startProcess(const QString &workDir, const QString &shell, const QString &command,
                      int cols, int rows);
    void finishSession(bool killed = false);
    void closeHandles();

    bool _running;
    PtyReaderThread *_reader;
    QTimer *_exitTimer;
    int _exitCode;
#ifdef Q_OS_WIN
    void *_hpc;
    void *_inWrite;
    void *_outRead;
    void *_process;
#else
    int _master;
    int _childPid;
#endif
};

#endif // PTYPROCESS_H
