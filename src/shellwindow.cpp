#include "shellwindow.h"
#include <QCoreApplication>
//----------------------------------------------
#include "ptyprocess.h"
#include "terminalscreen.h"
#include "appsettings.h"
//----------------------------------------------
#include <QVBoxLayout>
#include <QDir>
//----------------------------------------------

namespace {
/** Every live terminal window, oldest first. */
QList<ShellWindow *> g_terminals;
}

//----------------------------------------------

ShellWindow::ShellWindow(const QString &workDir, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _screen(0)
    , _pty(0)
    , _workDir(workDir)
    , _started(false)
{
    g_terminals.append(this);
    setAttribute(Qt::WA_DeleteOnClose, true);
    setObjectName(QString::fromUtf8("shellWindow"));
    setWindowTitle(QCoreApplication::translate("UserInterface", "Terminal — %1")
                   .arg(QDir::toNativeSeparators(workDir)));
    resize(900, 520);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    _screen = new TerminalScreen(this);
    root->addWidget(_screen);

    _pty = new PtyProcess(this);
    connect(_pty, SIGNAL(outputReady(QByteArray)), this, SLOT(sltOutput(QByteArray)));
    connect(_pty, SIGNAL(runningChanged(bool)), this, SLOT(sltRunning(bool)));
    connect(_screen, SIGNAL(inputReady(QByteArray)), this, SLOT(sltInput(QByteArray)));
    connect(_screen, SIGNAL(sizeChanged()), this, SLOT(sltSizeChanged()));

    applyTheme();
    // Only a window that is already on screen may take the keyboard focus; a
    // terminal the worker creates stays in the background until the user opens
    // it, and then the screen is the first focusable child anyway.
    if (isVisible())
        _screen->setFocus();
}

//----------------------------------------------

ShellWindow::~ShellWindow()
{
    g_terminals.removeAll(this);
    if (_pty)
        _pty->stop();
}

//----------------------------------------------

ShellWindow *ShellWindow::instance()
{
    return g_terminals.isEmpty() ? 0 : g_terminals.last();
}

//----------------------------------------------

QList<ShellWindow *> ShellWindow::sessions()
{
    return g_terminals;
}

//----------------------------------------------

bool ShellWindow::shellRunning() const
{
    return _pty && _pty->isRunning();
}

//----------------------------------------------

bool ShellWindow::sendText(const QString &text, bool pressEnter)
{
    if (!_pty)
        return false;
    if (!_pty->isRunning())
    {
        _started = true;
        startShell();
    }
    if (!_pty->isRunning())
        return false;
    QByteArray bytes = text.toUtf8();
    if (pressEnter)
        bytes.append('\r');
    _pty->writeInput(bytes);
    return true;
}

//----------------------------------------------

QString ShellWindow::screenTail(int rows) const
{
    if (!_screen)
        return QString();
    const int keep = qMax(1, rows);
    QString text = _screen->toPlainText();
    text.replace(QChar('\r'), QChar('\n'));
    QStringList lines = text.split(QChar('\n'));
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();
    if (lines.size() > keep)
        lines = lines.mid(lines.size() - keep);
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

void ShellWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!_started)
    {
        _started = true;
        startShell();
    }
}

//----------------------------------------------

void ShellWindow::startShell()
{
    if (!_pty || !_screen)
        return;
    if (!PtyProcess::supported())
    {
        _screen->feed(QString::fromUtf8(
                          "Псевдоконсоль недоступна: нужен Windows 10 1809 или новее.\r\n"
                          "Обычные команды выполняются на вкладке команд, как раньше.\r\n")
                      .toUtf8());
        return;
    }
    if (!_pty->start(_workDir, QString(), _screen->columns(), _screen->rows()))
        return;
    // A window the worker opened is not on screen: taking the focus would pull
    // it away from the main window for nothing.
    if (isVisible())
        _screen->setFocus();
}

//----------------------------------------------

void ShellWindow::sltOutput(const QByteArray &chunk)
{
    if (_screen)
        _screen->feed(chunk);
}

//----------------------------------------------

void ShellWindow::sltInput(const QByteArray &data)
{
    if (!_pty)
        return;
    if (!_pty->isRunning() && !_started)
        startShell();
    _pty->writeInput(data);
}

//----------------------------------------------

void ShellWindow::sltSizeChanged()
{
    if (!_pty || !_screen || !_pty->isRunning())
        return;
    _pty->resize(_screen->columns(), _screen->rows());
}

//----------------------------------------------

void ShellWindow::sltRunning(bool running)
{
    if (!running && _screen)
        _screen->feed(QCoreApplication::translate("UserInterface", "\r\n[shell finished]\r\n").toUtf8());
}

//----------------------------------------------

void ShellWindow::applyTheme()
{
    AppSettings *settings = AppSettings::instance();

    // Same colours as the command-output window: one look for both terminals.
    const QColor background = settings->panelColor();
    const QColor foreground = settings->textColor();
    if (_screen)
        _screen->applyTheme(background, foreground);

    setStyleSheet(QString::fromUtf8(
                      "QWidget#shellWindow { background:%1; }"
                      "QPlainTextEdit#terminalScreen { background:%1; color:%2;"
                      "  border:none; selection-background-color:#2d5b8a; }")
                  .arg(background.name(), foreground.name()));
}

//----------------------------------------------
