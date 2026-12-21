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

namespace {
/** How many bytes at the end of data begin an incomplete UTF-8 sequence. */
int utf8IncompleteTail(const QByteArray &data)
{
    int start = data.size();
    for (int i = data.size() - 1; i >= 0 && i >= data.size() - 4; --i)
    {
        const unsigned char byte = (unsigned char)data.at(i);
        if ((byte & 0xC0) != 0x80)
        {
            start = i;
            break;
        }
    }
    if (start >= data.size())
        return 0;
    const unsigned char lead = (unsigned char)data.at(start);
    int need = 0;
    if ((lead & 0xE0) == 0xC0)
        need = 2;
    else if ((lead & 0xF0) == 0xE0)
        need = 3;
    else if ((lead & 0xF8) == 0xF0)
        need = 4;
    else
        return 0;
    if (data.size() - start >= need)
        return 0;
    return data.size() - start;
}
}

static ShellWindowNotifier *shellNotifier()
{
    static ShellWindowNotifier instance;
    return &instance;
}

QObject *ShellWindow::notifier()
{
    return shellNotifier();
}

//----------------------------------------------

ShellWindow::ShellWindow(const QString &workDir, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _screen(0)
    , _pty(0)
    , _workDir(workDir)
    , _started(false)
    , _sessionCursor(0)
    , _frameActive(false)
    , _frameCursor(0)
    , _frameSuppress(0)
    , _sessionState(0)
{
    g_terminals.append(this);
    emit shellNotifier()->sessionsChanged();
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
    setFocusProxy(_screen);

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
    emit shellNotifier()->sessionsChanged();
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

QString ShellWindow::screenText() const
{
    if (!_screen)
        return QString();
    return cleanLines(_screen->toPlainText());
}

//----------------------------------------------

QString ShellWindow::sessionText() const
{
    if (_frameActive && !_frameText.isEmpty())
        return cleanLines(_sessionText + _frameText.mid(_frameSuppress));
    return cleanLines(_sessionText);
}

//----------------------------------------------

bool ShellWindow::promptReady() const
{
    return _pty && _pty->isRunning() && !sessionText().trimmed().isEmpty();
}

//----------------------------------------------

void ShellWindow::openTerminal()
{
    if (!_pty)
        return;
    if (!_pty->isRunning())
    {
        _started = true;
        startShell();
    }
    show();
    raise();
    activateWindow();
    if (_screen)
    {
        _screen->setFocus(Qt::OtherFocusReason);
        _screen->ensureCursorVisible();
    }
}

//----------------------------------------------

QString ShellWindow::cleanLines(const QString &text) const
{
    // ConPTY pads some rendered lines with trailing spaces (for example when
    // it updates the console title while printing output). They are terminal
    // cells, not command output; strip them so line-anchored filters see the
    // same lines the command wrote.
    QStringList lines = text.split(QChar('\n'));
    for (int i = 0; i < lines.size(); ++i)
    {
        QString &line = lines[i];
        while (line.endsWith(QChar(' ')) || line.endsWith(QChar('\t')))
            line.chop(1);
    }
    return lines.join(QChar('\n'));
}

//----------------------------------------------

void ShellWindow::stopShell()
{
    if (_pty)
        _pty->stop();
}

//----------------------------------------------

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
    QString text = screenText();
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
    if (_screen)
    {
        _screen->setFocus(Qt::OtherFocusReason);
        _screen->ensureCursorVisible();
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
                          "Псевдоконсоль недоступна: нужен Windows 10 1809 или новее.\r\n")
                      .toUtf8());
        return;
    }
    if (!_pty->start(_workDir, QString(), _screen->columns(), _screen->rows()))
        return;
    _sessionText.clear();
    _sessionPending.clear();
    _sessionState = 0;
    _sessionCursor = 0;
    _frameActive = false;
    _frameText.clear();
    _frameCursor = 0;
    _frameSuppress = 0;
    _csi.clear();
    // A window the worker opened is not on screen: taking the focus would pull
    // it away from the main window for nothing.
    if (isVisible())
    {
        _screen->setFocus(Qt::OtherFocusReason);
        _screen->ensureCursorVisible();
    }
}

//----------------------------------------------

void ShellWindow::sltOutput(const QByteArray &chunk)
{
    appendSessionText(chunk);
    if (_screen)
        _screen->feed(chunk);
}

//----------------------------------------------

void ShellWindow::writeSessionChar(QString &buf, int &cursor, QChar ch) const
{
    if (cursor < 0)
        cursor = 0;
    if (cursor > buf.size())
        cursor = buf.size();
    if (cursor < buf.size())
    {
        if (buf.at(cursor) == QChar('\n'))
            buf.insert(cursor, ch);
        else
            buf[cursor] = ch; // overwrite the cell under the cursor
    }
    else
    {
        buf.append(ch);
    }
    ++cursor;
}

//----------------------------------------------

void ShellWindow::checkFrameDuplicate()
{
    // A ConPTY repaint resends the whole screen from its first line. While the
    // staged frame grows it is compared with the tail of the committed buffer:
    // when the staged text fills the same number of characters and equals the
    // tail, this frame is a redraw of what is already there. The remaining
    // characters beyond that length are new output and go to the buffer.
    if (!_frameActive || _frameSuppress > 0)
        return;
    const int n = _frameText.size();
    if (n < 16)
        return;
    const int size = _sessionText.size();
    if (n <= size && _sessionText.at(size - n) == _frameText.at(0)
        && _sessionText.endsWith(_frameText))
    {
        _frameSuppress = n;
        return;
    }
    // The committed copy already got its line feed while this frame has not
    // reached the CRLF yet.
    if (n + 1 <= size && _sessionText.at(size - n - 1) == _frameText.at(0)
        && _sessionText.endsWith(_frameText + QChar('\n')))
        _frameSuppress = n + 1;
}

//----------------------------------------------

void ShellWindow::beginScreenFrame()
{
    // ConPTY clears the screen and homes the cursor when it starts a whole
    // screen redraw (ESC[2J, ESC[H).
    closeScreenFrame();
    _frameActive = true;
    _frameText.clear();
    _frameCursor = 0;
    _frameSuppress = 0;
}

//----------------------------------------------

void ShellWindow::closeScreenFrame()
{
    if (!_frameActive)
        return;
    const int extra = _frameText.size() - _frameSuppress;
    if (extra > 0)
    {
        // Keep the frame, or only the part after the repeated screen.
        const QString tail = _frameText.mid(_frameSuppress);
        if (!_sessionText.isEmpty() && !_sessionText.endsWith(QChar('\n')))
            _sessionText.append(QChar('\n'));
        _sessionText.append(tail);
        _sessionCursor = _sessionText.size();
    }
    _frameActive = false;
    _frameText.clear();
    _frameCursor = 0;
    _frameSuppress = 0;
}

//----------------------------------------------

void ShellWindow::appendSessionText(const QByteArray &chunk)
{
    if (chunk.isEmpty())
        return;
    _sessionPending.append(chunk);
    // Drop an incomplete UTF-8 sequence at the end; it stays for the next chunk.
    const int usable = _sessionPending.size() - utf8IncompleteTail(_sessionPending);
    if (usable <= 0)
        return;
    const QString text = QString::fromUtf8(_sessionPending.left(usable));
    _sessionPending.remove(0, usable);
    for (int i = 0; i < text.size(); ++i)
    {
        const QChar ch = text.at(i);
        const ushort code = ch.unicode();
        if (_sessionState == 0)
        {
            if (code == 0x1B)
            {
                _sessionState = 1;
                _csi.clear();
                continue;
            }
            // Printable text goes to the staged screen frame or straight to
            // the committed buffer when no frame is open.
            if (code >= 0x20 && code != 0x7F)
            {
                if (_frameActive)
                {
                    writeSessionChar(_frameText, _frameCursor, ch);
                    checkFrameDuplicate();
                    continue;
                }
                writeSessionChar(_sessionText, _sessionCursor, ch);
                continue;
            }
            if (code == '\t')
            {
                for (int k = 0; k < 8; ++k)
                {
                    if (_frameActive)
                        writeSessionChar(_frameText, _frameCursor, QChar(' '));
                    else
                        writeSessionChar(_sessionText, _sessionCursor, QChar(' '));
                }
                if (_frameActive)
                    checkFrameDuplicate();
                continue;
            }
            // Control characters act on the line of the buffer they arrive in:
            // the staged frame while it is being received, the committed text
            // when no frame is open.
            QString *buf = &_sessionText;
            int *cur = &_sessionCursor;
            if (_frameActive)
            {
                buf = &_frameText;
                cur = &_frameCursor;
            }
            if (code == '\r')
            {
                // Carriage return: back to the start of the line. The next
                // characters overwrite it (progress like "Enumerating 12%\r").
                int lineStart = 0;
                if (*cur > 0)
                    lineStart = buf->lastIndexOf(QChar('\n'), *cur - 1) + 1;
                *cur = lineStart;
                continue;
            }
            if (code == '\n')
            {
                *cur = buf->size();
                if (buf->isEmpty() || buf->endsWith(QChar('\n')))
                    continue; // CR/LF pairs and the leading newline add nothing
                buf->append(QChar('\n'));
                *cur = buf->size();
                if (_frameActive)
                    checkFrameDuplicate();
                continue;
            }
            if (code == '\b')
            {
                int lineStart = 0;
                if (*cur > 0)
                    lineStart = buf->lastIndexOf(QChar('\n'), *cur - 1) + 1;
                if (*cur > lineStart)
                {
                    buf->remove(*cur - 1, 1);
                    --(*cur);
                }
                continue;
            }
            if (code == 0x07 || code == 0x00)
                continue;
            if (code < 0x20)
                continue; // cursor moves, shift-in/shift-out: control, not text
            continue;
        }
        if (_sessionState == 1)
        {
            if (ch == '[')
            {
                _sessionState = 2;
                _csi.clear();
                continue;
            }
            if (ch == ']')
            {
                _sessionState = 3;
                continue;
            }
            _sessionState = 0;
            continue;
        }
        if (_sessionState == 2)
        {
            if ((code >= '0' && code <= '9') || ch == ';' || ch == '?' || ch == '>'
                || ch == '<')
            {
                _csi.append(ch);
                continue;
            }
            const QString csi = _csi;
            _csi.clear();
            _sessionState = 0;
            // Erase display (ESC[2J, ESC[3J) or cursor home (ESC[H, ESC[1;1H):
            // ConPTY sends the screen from the top after this, which is a new
            // frame for the session buffer.
            const bool eraseDisplay = (ch == 'J' && (csi == QString::fromUtf8("2")
                                                     || csi == QString::fromUtf8("3")));
            const bool home = ((ch == 'H' || ch == 'f')
                               && (csi.isEmpty() || csi == QString::fromUtf8("1;1")
                                   || csi == QString::fromUtf8("0;0")));
            if (eraseDisplay || home)
                beginScreenFrame();
            continue;
        }
        if (_sessionState == 3)
        {
            if (code == 0x07)
                _sessionState = 0;
            else if (code == 0x1B)
                _sessionState = 4;
            continue;
        }
        // state 4: ESC inside an OSC string terminates it.
        _sessionState = 0;
    }
}

//----------------------------------------------

void ShellWindow::finishSessionText()
{
    // The shell ended: whatever is left in the buffer is output too.
    if (!_sessionPending.isEmpty())
    {
        const QByteArray rest = _sessionPending;
        _sessionPending.clear();
        appendSessionText(rest);
        _sessionPending.clear();
    }
    closeScreenFrame();
    _sessionState = 0;
    _csi.clear();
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
    if (!running)
        finishSessionText();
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
