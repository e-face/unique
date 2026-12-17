#include "terminalscreen.h"
//----------------------------------------------
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QApplication>
#include <QClipboard>
//----------------------------------------------

namespace
{
// Size the terminal reports while its window has never been on screen. A hidden
// widget gets no resize event, so QAbstractScrollArea never updates its viewport
// and the view keeps the geometry it had at creation (about 100x30 here). The
// shell would then be started for a 14x2 console: every line wraps at 14 columns
// and the scrollback is cut, which is why terminal_read returned a frozen
// screen. These values are the geometry ShellWindow opens with, so the console
// keeps the same columns and rows when the user finally shows the window.
const int kUnshownWidth = 900;
const int kUnshownHeight = 520;

// How many bytes at the start of data form complete UTF-8 sequences.
int utf8CompletePrefix(const QByteArray &data)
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
        return data.size();
    const unsigned char lead = (unsigned char)data.at(start);
    int need = 0;
    if ((lead & 0xE0) == 0xC0)
        need = 2;
    else if ((lead & 0xF0) == 0xE0)
        need = 3;
    else if ((lead & 0xF8) == 0xF0)
        need = 4;
    else
        return data.size();
    if (data.size() - start >= need)
        return data.size();
    return start;
}
}

//----------------------------------------------

TerminalScreen::TerminalScreen(QWidget *parent)
    : QPlainTextEdit(parent)
    , _state(0)
{
    setObjectName(QString::fromUtf8("terminalScreen"));
    setReadOnly(true);
    setUndoRedoEnabled(false);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setFrameShape(QFrame::NoFrame);
    setCursorWidth(8);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setFocusPolicy(Qt::StrongFocus);

    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(9);
    setFont(mono);

    _background = QColor(16, 16, 16);
    _foreground = QColor(220, 220, 220);
    _cursor = textCursor();
    _cursor.movePosition(QTextCursor::End);
    resetFormat();
    applyTheme(_background, _foreground);
}

//----------------------------------------------

void TerminalScreen::applyTheme(const QColor &background, const QColor &foreground)
{
    _background = background;
    _foreground = foreground;
    QPalette pal = palette();
    pal.setColor(QPalette::Base, background);
    pal.setColor(QPalette::Text, foreground);
    setPalette(pal);
    resetFormat();
}

//----------------------------------------------

void TerminalScreen::resetFormat()
{
    _format = QTextCharFormat();
    _format.setForeground(_foreground);
    _format.setBackground(QBrush(Qt::NoBrush));
}

//----------------------------------------------

void TerminalScreen::resetScreen()
{
    clear();
    _cursor = textCursor();
    _cursor.movePosition(QTextCursor::Start);
    _pending.clear();
    _csi.clear();
    _state = 0;
    resetFormat();
}

//----------------------------------------------

void TerminalScreen::feed(const QByteArray &chunk)
{
    if (chunk.isEmpty())
        return;
    _pending.append(chunk);
    const int usable = utf8CompletePrefix(_pending);
    if (usable <= 0)
        return;
    const QString text = QString::fromUtf8(_pending.left(usable));
    _pending.remove(0, usable);
    for (int i = 0; i < text.size(); ++i)
        processChar(text.at(i));
}

//----------------------------------------------

void TerminalScreen::processChar(const QChar &ch)
{
    const ushort code = ch.unicode();

    if (_state == 0)
    {
        if (code == 0x1B)
        {
            _state = 1;
            return;
        }
        if (code == '\r')
        {
            carriageReturn();
            return;
        }
        if (code == '\n')
        {
            newLine();
            return;
        }
        if (code == '\b')
        {
            _cursor.deletePreviousChar();
            return;
        }
        if (code == '\t')
        {
            tab();
            return;
        }
        if (code == 0x07 || code == 0x00)
            return;
        putChar(ch);
        return;
    }

    if (_state == 1)
    {
        if (ch == '[')
        {
            _state = 2;
            _csi.clear();
            return;
        }
        if (ch == ']')
        {
            _state = 3;
            return;
        }
        _state = 0;
        return;
    }

    if (_state == 2)
    {
        if ((code >= '0' && code <= '9') || ch == ';' || ch == '?' || ch == '>' || ch == '<')
        {
            _csi.append(ch);
            return;
        }
        _state = 0;
        handleCsi(ch);
        return;
    }

    if (_state == 3)
    {
        if (code == 0x07)
            _state = 0;
        else if (code == 0x1B)
            _state = 4;
        return;
    }

    // state 4: ESC inside an OSC string terminates it.
    _state = 0;
}

//----------------------------------------------

void TerminalScreen::putChar(const QChar &ch)
{
    _cursor.setCharFormat(_format);
    _cursor.insertText(QString(ch), _format);
}

//----------------------------------------------

void TerminalScreen::carriageReturn()
{
    _cursor.movePosition(QTextCursor::StartOfBlock);
}

//----------------------------------------------

void TerminalScreen::newLine()
{
    _cursor.movePosition(QTextCursor::EndOfBlock);
    _cursor.insertBlock(QTextBlockFormat(), _format);
    setTextCursor(_cursor);
    ensureCursorVisible();
}

//----------------------------------------------

void TerminalScreen::tab()
{
    _cursor.setCharFormat(_format);
    _cursor.insertText(QString::fromUtf8("        "), _format);
}

//----------------------------------------------

void TerminalScreen::handleCsi(const QChar &finalChar)
{
    QString raw = _csi;
    while (raw.startsWith('?'))
        raw.remove(0, 1);
    QVector<int> params;
    const QStringList parts = raw.split(';');
    for (int i = 0; i < parts.size(); ++i)
    {
        bool ok = false;
        const int value = parts.at(i).toInt(&ok);
        params.append(ok ? value : 0);
    }

    const ushort code = finalChar.unicode();
    switch (code)
    {
    case 'm':
        if (params.isEmpty())
            params.append(0);
        applySgr(params);
        break;
    case 'K':
    {
        const int mode = params.isEmpty() ? 0 : params.at(0);
        if (mode == 2)
        {
            _cursor.movePosition(QTextCursor::StartOfBlock);
            _cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            _cursor.removeSelectedText();
        }
        else if (mode == 1)
        {
            _cursor.movePosition(QTextCursor::StartOfBlock, QTextCursor::KeepAnchor);
            _cursor.removeSelectedText();
        }
        else
        {
            _cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            _cursor.removeSelectedText();
        }
        break;
    }
    case 'J':
    {
        const int mode = params.isEmpty() ? 0 : params.at(0);
        if (mode == 2 || mode == 3)
            resetScreen();
        else
        {
            _cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
            _cursor.removeSelectedText();
        }
        break;
    }
    case 'A':
    case 'B':
    case 'C':
    case 'D':
    {
        int count = params.isEmpty() || params.at(0) <= 0 ? 1 : params.at(0);
        QTextCursor::MoveOperation step = QTextCursor::Right;
        if (code == 'A')
            step = QTextCursor::Up;
        else if (code == 'B')
            step = QTextCursor::Down;
        else if (code == 'D')
            step = QTextCursor::Left;
        while (count-- > 0)
            _cursor.movePosition(step);
        break;
    }
    case 'G':
        _cursor.movePosition(QTextCursor::StartOfBlock);
        _cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor,
                             params.isEmpty() ? 0 : qMax(0, params.at(0) - 1));
        break;
    case 'H':
    case 'f':
    {
        const int row = params.size() > 0 && params.at(0) > 0 ? params.at(0) - 1 : 0;
        const int column = params.size() > 1 && params.at(1) > 0 ? params.at(1) - 1 : 0;
        _cursor.movePosition(QTextCursor::Start);
        if (row > 0)
            _cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, row);
        _cursor.movePosition(QTextCursor::StartOfBlock);
        if (column > 0)
            _cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, column);
        break;
    }
    default:
        break;
    }
    setTextCursor(_cursor);
}

//----------------------------------------------

void TerminalScreen::applySgr(const QVector<int> &params)
{
    for (int i = 0; i < params.size(); ++i)
    {
        const int value = params.at(i);
        if (value == 0)
        {
            resetFormat();
        }
        else if (value == 1)
        {
            _format.setFontWeight(QFont::Bold);
        }
        else if (value == 22)
        {
            _format.setFontWeight(QFont::Normal);
        }
        else if (value == 4)
        {
            _format.setFontUnderline(true);
        }
        else if (value == 24)
        {
            _format.setFontUnderline(false);
        }
        else if (value == 7)
        {
            const QBrush current = _format.foreground();
            const QBrush back = _format.background();
            _format.setForeground(back.style() == Qt::NoBrush ? QBrush(_background) : back);
            _format.setBackground(current.style() == Qt::NoBrush ? QBrush(_foreground) : current);
        }
        else if (value == 27)
        {
            _format.setForeground(QBrush(_foreground));
            _format.setBackground(QBrush(Qt::NoBrush));
        }
        else if (value >= 30 && value <= 37)
        {
            _format.setForeground(ansiColor(value - 30));
        }
        else if (value == 39)
        {
            _format.setForeground(QBrush(_foreground));
        }
        else if (value >= 40 && value <= 47)
        {
            _format.setBackground(ansiColor(value - 40));
        }
        else if (value == 49)
        {
            _format.setBackground(QBrush(Qt::NoBrush));
        }
        else if (value >= 90 && value <= 97)
        {
            _format.setForeground(ansiColor(value - 90 + 8));
        }
        else if (value >= 100 && value <= 107)
        {
            _format.setBackground(ansiColor(value - 100 + 8));
        }
        else if ((value == 38 || value == 48) && i + 1 < params.size())
        {
            QColor color;
            const int mode = params.at(i + 1);
            if (mode == 5 && i + 2 < params.size())
            {
                color = ansiColor(params.at(i + 2));
                i += 2;
            }
            else if (mode == 2 && i + 4 < params.size())
            {
                color = QColor(params.at(i + 2), params.at(i + 3), params.at(i + 4));
                i += 4;
            }
            if (color.isValid())
            {
                if (value == 38)
                    _format.setForeground(color);
                else
                    _format.setBackground(color);
            }
        }
    }
}

//----------------------------------------------

QColor TerminalScreen::ansiColor(int index) const
{
    static const QRgb base[16] = {
        0xFF1C1C1C, 0xFFCD3131, 0xFF0DBC79, 0xFFE5E510,
        0xFF2472C8, 0xFFBC3FBC, 0xFF11A8CD, 0xFFE5E5E5,
        0xFF666666, 0xFFF14C4C, 0xFF23D18B, 0xFFF5F543,
        0xFF3B8EEA, 0xFFD670D6, 0xFF29B8DB, 0xFFFFFFFF
    };
    if (index < 0)
        return _foreground;
    if (index < 16)
        return QColor(base[index]);
    if (index < 232)
    {
        const int steps = index - 16;
        const int red = steps / 36;
        const int green = (steps % 36) / 6;
        const int blue = steps % 6;
        const int levels[6] = {0, 95, 135, 175, 215, 255};
        return QColor(levels[red], levels[green], levels[blue]);
    }
    if (index < 256)
    {
        const int gray = 8 + (index - 232) * 10;
        return QColor(gray, gray, gray);
    }
    return _foreground;
}

//----------------------------------------------

int TerminalScreen::columns() const
{
    const QFontMetrics metrics(font());
    const int charWidth = qMax(1, metrics.width(QChar('M')));
    const int width = isVisible() ? viewport()->width() : kUnshownWidth;
    return qMax(2, (width - 2) / charWidth);
}

//----------------------------------------------

int TerminalScreen::rows() const
{
    const QFontMetrics metrics(font());
    const int lineHeight = qMax(1, metrics.lineSpacing());
    const int height = isVisible() ? viewport()->height() : kUnshownHeight;
    return qMax(2, (height - 2) / lineHeight);
}

//----------------------------------------------

void TerminalScreen::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    emit sizeChanged();
}

//----------------------------------------------

void TerminalScreen::mousePressEvent(QMouseEvent *event)
{
    QPlainTextEdit::mousePressEvent(event);
    _cursor = textCursor();
}

//----------------------------------------------

void TerminalScreen::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    const Qt::KeyboardModifiers modifiers = event->modifiers();

    if (key == Qt::Key_C && (modifiers & Qt::ControlModifier) && (modifiers & Qt::ShiftModifier))
    {
        QPlainTextEdit::keyPressEvent(event);
        return;
    }
    if (key == Qt::Key_V && (modifiers & Qt::ControlModifier) && (modifiers & Qt::ShiftModifier))
    {
        const QString text = QApplication::clipboard()->text();
        if (!text.isEmpty())
            emit inputReady(text.toUtf8());
        return;
    }

    if (modifiers & Qt::ControlModifier)
    {
        if (key >= Qt::Key_A && key <= Qt::Key_Z)
        {
            const char code = char(key - Qt::Key_A + 1);
            emit inputReady(QByteArray(1, code));
            return;
        }
    }

    switch (key)
    {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        emit inputReady(QByteArray("\r", 1));
        return;
    case Qt::Key_Backspace:
        emit inputReady(QByteArray("\x7f", 1));
        return;
    case Qt::Key_Tab:
        emit inputReady(QByteArray("\t", 1));
        return;
    case Qt::Key_Escape:
        emit inputReady(QByteArray("\x1b", 1));
        return;
    case Qt::Key_Up:
        emit inputReady(QByteArray("\x1b[A", 3));
        return;
    case Qt::Key_Down:
        emit inputReady(QByteArray("\x1b[B", 3));
        return;
    case Qt::Key_Right:
        emit inputReady(QByteArray("\x1b[C", 3));
        return;
    case Qt::Key_Left:
        emit inputReady(QByteArray("\x1b[D", 3));
        return;
    case Qt::Key_Home:
        emit inputReady(QByteArray("\x1b[H", 3));
        return;
    case Qt::Key_End:
        emit inputReady(QByteArray("\x1b[F", 3));
        return;
    case Qt::Key_Delete:
        emit inputReady(QByteArray("\x1b[3~", 4));
        return;
    case Qt::Key_PageUp:
        emit inputReady(QByteArray("\x1b[5~", 4));
        return;
    case Qt::Key_PageDown:
        emit inputReady(QByteArray("\x1b[6~", 4));
        return;
    default:
        break;
    }

    const QString text = event->text();
    if (!text.isEmpty())
    {
        emit inputReady(text.toUtf8());
        return;
    }
    QPlainTextEdit::keyPressEvent(event);
}

//----------------------------------------------
