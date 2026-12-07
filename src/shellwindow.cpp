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

ShellWindow::ShellWindow(const QString &workDir, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _screen(0)
    , _pty(0)
    , _workDir(workDir)
    , _started(false)
{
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
    _screen->setFocus();
}

//----------------------------------------------

ShellWindow::~ShellWindow()
{
    if (_pty)
        _pty->stop();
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
    Q_UNUSED(settings);

    const QColor background(16, 16, 16);
    const QColor foreground(220, 220, 220);
    if (_screen)
        _screen->applyTheme(background, foreground);

    setStyleSheet(QString::fromUtf8(
                      "QWidget#shellWindow { background:%1; }"
                      "QPlainTextEdit#terminalScreen { background:%1; color:%2;"
                      "  border:none; selection-background-color:#2d5b8a; }")
                  .arg(background.name(), foreground.name()));
}

//----------------------------------------------
