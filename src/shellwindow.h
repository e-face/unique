#ifndef SHELLWINDOW_H
#define SHELLWINDOW_H

//----------------------------------------------
#include <QWidget>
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
