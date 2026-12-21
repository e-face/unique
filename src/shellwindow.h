#ifndef SHELLWINDOW_H
#define SHELLWINDOW_H

//----------------------------------------------
#include <QWidget>
#include <QList>
#include <QString>

class TerminalScreen;
class PtyProcess;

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

    /** The most recently created terminal window, or 0 when there is none. */
    static ShellWindow *instance();

    /** Every live terminal window, oldest first. */
    static QList<ShellWindow *> sessions();
    /** Notifier with sessionsChanged() when a terminal is added or removed. */
    static QObject *notifier();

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
    bool _started;
    /** Every byte the shell printed, rendered as plain text (full scrollback). */
    QString _sessionText;
    /** Write position in _sessionText: \r returns to the start of the line and
     *  the next characters overwrite it instead of adding a new line. */
    int _sessionCursor;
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
