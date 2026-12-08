#include "terminalwindow.h"
#include <QCoreApplication>
//----------------------------------------------
#include "commandsession.h"
#include "appsettings.h"
#include "projectworkspace.h"
//----------------------------------------------
#include <QByteArray>
#include <terminalscreen.h>
#include <QVBoxLayout>
//----------------------------------------------

TerminalWindow::TerminalWindow(CommandSession *session, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _session(session)
    , _view(0)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setObjectName(QString::fromUtf8("terminalWindow"));
    setWindowTitle(QCoreApplication::translate("UserInterface", "Terminal — %1").arg(session ? session->label() : QString()));
    resize(900, 520);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Same widget as the shell window: one look for both kinds of terminal.
    _view = new TerminalScreen(this);
    _view->setObjectName(QString::fromUtf8("terminalScreen"));
    _view->setReadOnly(true);
    _view->setLineWrapMode(QPlainTextEdit::NoWrap);
    // The terminal screen sets its own fixed font and colours.
    root->addWidget(_view);

    applyTheme();

    if (session)
    {
        const QString text = expectedText();
        if (!text.isEmpty())
            _view->feed(text.toUtf8());
        connect(session, SIGNAL(outputAppended(QByteArray)),
                this, SLOT(sltOutput(QByteArray)));
        connect(session, SIGNAL(finishedSignal()), this, SLOT(sltFinished()));
    }
}

//----------------------------------------------

void TerminalWindow::sltOutput(const QByteArray &chunk)
{
    if (!_view || chunk.isEmpty())
        return;
    // The stream goes through the same parser as the shell window, so colours
    // and line breaks look identical.
    _view->feed(chunk);
}

//----------------------------------------------

void TerminalWindow::sltFinished()
{
    if (!_view)
        return;
    const int code = _session ? _session->exitCode() : -1;
    _view->feed(QString::fromUtf8("\r\n[command finished, code %1]\r\n")
                    .arg(code).toUtf8());
}

//----------------------------------------------

void TerminalWindow::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    setStyleSheet(QString::fromUtf8(
                      "QWidget#terminalWindow { background:%1; }"
                      "QPlainTextEdit#terminalScreen { background:%2; color:%3; border:none;"
                      "  selection-background-color:%4; }"
                      "QWidget#windowCaption { background:%1;"
                      "  border-bottom:1px solid %5; }"
                      // Same scrollbars as the widgets of the main window.
                      "QScrollBar:vertical { background:transparent; width:10px;"
                      "  margin:2px; }"
                      "QScrollBar::handle:vertical { background:%6; min-height:24px;"
                      "  border-radius:5px; }"
                      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical"
                      "  { height:0; }"
                      "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical"
                      "  { background:none; }"
                      "QScrollBar:horizontal { background:transparent; height:10px;"
                      "  margin:2px; }"
                      "QScrollBar::handle:horizontal { background:%6; min-width:24px;"
                      "  border-radius:5px; }"
                      "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal"
                      "  { width:0; }")
                      .arg(s->windowColor().name(), s->panelColor().name(),
                           s->textColor().name(), s->selectionColor().name(),
                           s->borderColor().name(), s->scrollbarColor().name()));
}

//----------------------------------------------

QString TerminalWindow::expectedText() const
{
    if (!_session)
        return QString();
    QString body = ProjectWorkspace::decodeConsoleOutput(_session->output());
    const QString command = _session->commandLine();
    if (command.isEmpty())
        return body;
    return QString::fromUtf8("> ") + command + QString::fromUtf8("\n") + body;
}

//----------------------------------------------

void TerminalWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // The window may be created before the command produced anything, or a
    // chunk may have been missed while it was closed. The session keeps the
    // whole buffer, so re-sync on every show instead of trusting the view.
    syncFromSession();
}

//----------------------------------------------

void TerminalWindow::syncFromSession()
{
    if (!_view || !_session)
        return;
    const QString full = expectedText();
    if (full.isEmpty())
        return;
    const QString shown = _view->toPlainText();
    if (shown == full)
        return;
    if (full.startsWith(shown))
    {
        // Only the tail is missing: append it, keeping the scroll position.
        _view->feed(full.mid(shown.size()).toUtf8());
        return;
    }
    _view->resetScreen();
    _view->feed(full.toUtf8());
    // The completion note lives only in the view, not in the session buffer:
    // put it back so a re-shown window does not lose the exit code.
    if (_session->startedOk() && !_session->isRunning()
        && !_view->toPlainText().contains(QString::fromUtf8("[команда завершена")))
        _view->feed(QString::fromUtf8("\r\n[command finished, code %1]\r\n")
                        .arg(_session->exitCode()).toUtf8());
}
