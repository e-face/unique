#include "terminalwindow.h"
#include <QCoreApplication>
//----------------------------------------------
#include "commandsession.h"
#include "appsettings.h"
#include "projectworkspace.h"
//----------------------------------------------
#include <QByteArray>
#include <QFont>
#include <QFontDatabase>
#include <QPlainTextEdit>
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
    resize(780, 440);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    _view = new QPlainTextEdit(this);
    _view->setObjectName(QString::fromUtf8("terminalView"));
    _view->setReadOnly(true);
    _view->setLineWrapMode(QPlainTextEdit::NoWrap);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(9);
    _view->setFont(mono);
    root->addWidget(_view);

    applyTheme();

    if (session)
    {
        const QString text = expectedText();
        if (!text.isEmpty())
            _view->appendPlainText(text);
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
    _view->moveCursor(QTextCursor::End);
    _view->insertPlainText(ProjectWorkspace::decodeConsoleOutput(chunk));
    _view->moveCursor(QTextCursor::End);
}

//----------------------------------------------

void TerminalWindow::sltFinished()
{
    if (!_view)
        return;
    const int code = _session ? _session->exitCode() : -1;
    _view->appendPlainText(QString::fromUtf8("\n[command finished, code %1]").arg(code));
}

//----------------------------------------------

void TerminalWindow::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    setStyleSheet(QString::fromUtf8(
                      "QWidget#terminalWindow { background:%1; }"
                      "QPlainTextEdit#terminalView { background:%2; color:%3; border:none;"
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
        _view->moveCursor(QTextCursor::End);
        _view->insertPlainText(full.mid(shown.size()));
        _view->moveCursor(QTextCursor::End);
        return;
    }
    _view->setPlainText(full);
    _view->moveCursor(QTextCursor::End);
    // The completion note lives only in the view, not in the session buffer:
    // put it back so a re-shown window does not lose the exit code.
    if (_session->startedOk() && !_session->isRunning()
        && !_view->toPlainText().contains(QString::fromUtf8("[команда завершена")))
        _view->appendPlainText(QString::fromUtf8("\n[command finished, code %1]")
                                   .arg(_session->exitCode()));
}
