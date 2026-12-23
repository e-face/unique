#ifndef SHELLWINDOW_H
#define SHELLWINDOW_H

//----------------------------------------------
#include <QWidget>
#include <QList>
#include <QString>

class TerminalScreen;
class PtyProcess;
class QCloseEvent;

//----------------------------------------------

/**
 * @brief A real terminal window: a shell attached to a pseudo terminal.
 *        Works like a normal console — colours, interactive programs, Ctrl+C.
 */
class ShellWindowNotifier : public QObject
{
    Q_OBJECT
public:
    explicit ShellWindowNotifier(QObject *parent = 0) : QObject(parent) {}
signals:
    void sessionsChanged();
};

class ShellWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ShellWindow(const QString &workDir, QWidget *parent = 0);
    ~ShellWindow();

    /** Re-apply the colours of the current theme. */
    void applyTheme();

    /** The most recently created live terminal window, or 0 when there is none. */
    static ShellWindow *instance();

    /**
     * @brief Show the newest live terminal, or create a new one in workDir.
     *
     * Closing a terminal window only hides it, so the session (shell process
     * and its output) stays alive in the background. Reopening returns that
     * same session; hidden terminals whose shell has finished are dropped
     * first, and only when no live terminal is left a new window is created.
     */
    static ShellWindow *open(const QString &workDir);

    /** Every live terminal window, oldest first (hidden ones included). */
    static QList<ShellWindow *> sessions();
    /** Notifier with sessionsChanged() when a terminal is added or removed. */
    static QObject *notifier();

    /** True while the shell is alive or has not been started yet. */
    bool isLive() const;
    /** True when the shell process is alive. */
    bool shellRunning() const;
    /** Whole rendered terminal screen as plain text. */
    QString screenText() const;
    /**
     * @brief Everything the shell printed since it started, as plain text.
     *
     * The screen widget only keeps what is rendered; long output scrolls up
     * and leaves the screen. This buffer is independent of the widget and of
     * the repaint, so a completion marker stays findable after any length of
     * output and while the window is hidden.
     */
    QString sessionText() const;
    /** Cheap change counter: bumped on every chunk of output, so a poller can
     *  skip rebuilding the full clean transcript while nothing arrived. */
    quint64 sessionRevision() const { return _sessionRevision; }
    /**
     * @brief True when the shell holds enough output to be used.
     *
     * A hidden terminal has no repaint at all, so waiters cannot rely on the
     * widget; they watch this flag instead. It becomes true when the shell is
     * running and has sent its first bytes (the prompt).
     */
    bool promptReady() const;
    /** Stop the shell and the whole process tree it started. */
    void stopShell();
    /**
     * @brief Start this window with a command line run directly (cmd /c, sh -c).
     *
     * Unlike the interactive shell, the command is the root process of the
     * pseudo console: no prompt and no echoed command line. The window ends
     * when the process exits; exitCode() then tells how it ended.
     */
    bool startCommand(const QString &command);
    /** True when this terminal runs a one-shot command instead of a shell. */
    bool isCommandSession() const { return !_commandLine.isEmpty(); }
    /** Exit code of the finished process/shell, -1 while running or unknown. */
    int exitCode() const;
    /**
     * @brief Release a command session after its tool call has finished.
     *
     * A hidden command window is deleted at once and 0 is returned: the user
     * never sees it. A window the user opened from the session list is left
     * on screen with the final output until he closes it himself; this returns
     * the window. The process is stopped first when it still runs (timeout or
     * interruption).
     */
    ShellWindow *finishCommandSession();

    /**
     * @brief Send text to the shell.
     *
     * Starts the shell if it was never started. pressEnter appends a carriage
     * return, which is what an interactive program expects from a keyboard.
     */
    bool sendText(const QString &text, bool pressEnter);

    /** Last rows of the terminal screen, trailing blank lines dropped. */
    QString screenTail(int rows) const;
    /** Show the window and start the shell if needed (user opened it). */
    void openTerminal();

private slots:
    void sltOutput(const QByteArray &chunk);
    void sltInput(const QByteArray &data);
    void sltSizeChanged();
    void sltRunning(bool running);

protected:
    virtual void showEvent(QShowEvent *event);
    virtual void closeEvent(QCloseEvent *event);

private:
    void startShell();
    void appendSessionText(const QByteArray &chunk);
    void finishSessionText();
    void writeSessionChar(QString &buf, int &cursor, QChar ch) const;
    void checkFrameDuplicate();
    void beginScreenFrame();
    void closeScreenFrame();
    QString cleanLines(const QString &text) const;

    TerminalScreen *_screen;
    PtyProcess *_pty;
    QString _workDir;
    /** Non-empty for a one-shot command terminal (startCommand). */
    QString _commandLine;
    bool _started;
    /** Every byte the shell printed, rendered as plain text (full scrollback). */
    QString _sessionText;
    /** Write position in _sessionText: \r returns to the start of the line and
     *  the next characters overwrite it instead of adding a new line. */
    int _sessionCursor;
    quint64 _sessionRevision;
    /** The screen frame ConPTY is currently sending (between screen resets).
     *  A hidden terminal gets whole-screen repaints from ConPTY while the
     *  command is quiet; a frame that repeats the committed tail is dropped. */
    bool _frameActive;
    QString _frameText;
    int _frameCursor;
    /** Leading characters of _frameText that repeat the committed tail. */
    int _frameSuppress;
    QByteArray _sessionPending;
    QString _csi; /**< parameters of the CSI sequence being read */
    int _sessionState; /**< 0 text, 1 ESC, 2 CSI, 3 OSC, 4 ESC in OSC */
};

#endif // SHELLWINDOW_H
