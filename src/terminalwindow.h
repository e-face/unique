#ifndef TERMINALWINDOW_H
#define TERMINALWINDOW_H

//----------------------------------------------
#include <QWidget>

class TerminalScreen;
class CommandSession;

//----------------------------------------------

/**
 * @brief A window that shows the live output of one running command.
 *        Closing it releases the session; a finished command is then dropped.
 */
class TerminalWindow : public QWidget
{
    Q_OBJECT
public:
    explicit TerminalWindow(CommandSession *session, QWidget *parent = 0);
    /** Re-apply window, view and caption colors from the current theme. */
    void applyTheme();

private slots:
    void sltOutput(const QByteArray &chunk);
    void sltFinished();

protected:
    virtual void showEvent(QShowEvent *event);

private:
    /** Bring the view in line with the whole session buffer. */
    void syncFromSession();
    /** Command line followed by the whole session output. */
    QString expectedText() const;

    CommandSession *_session;
    TerminalScreen *_view;
};

#endif // TERMINALWINDOW_H
