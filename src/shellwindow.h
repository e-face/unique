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

    /** True when the shell process is alive. */
    bool shellRunning() const;

    /**
     * @brief Send text to the shell.
     *
     * Starts the shell if it was never started. pressEnter appends a carriage
     * return, which is what an interactive program expects from a keyboard.
     */
    bool sendText(const QString &text, bool pressEnter);

    /** Last rows of the terminal screen, trailing blank lines dropped. */
    QString screenTail(int rows) const;

private slots:
    void sltOutput(const QByteArray &chunk);
    void sltInput(const QByteArray &data);
    void sltSizeChanged();
    void sltRunning(bool running);

protected:
    virtual void showEvent(QShowEvent *event);

private:
    void startShell();

    TerminalScreen *_screen;
    PtyProcess *_pty;
    QString _workDir;
    bool _started;
};

#endif // SHELLWINDOW_H
