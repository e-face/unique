#include "terminalscreen.h"
//----------------------------------------------
#include <QFont>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QFocusEvent>
#include <QPainter>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QKeySequence>
#include <QMenu>
#include <QAction>
#include <QStringList>
#include <QMimeData>
#include <string.h>
//----------------------------------------------

namespace
{
// Size the terminal reports while its window has never been on screen. A hidden
// widget gets no resize event, so the console keeps the geometry ShellWindow
// opens with; a worker shell must get a real console, not the tiny default
// geometry of an unshown widget.
const int kUnshownWidth = 900;
const int kUnshownHeight = 520;
const int kMaxScrollback = 5000;
const int kThumbWidth = 8;

VTermScreenCell makeBlankCell()
{
    VTermScreenCell cell;
    memset(&cell, 0, sizeof(cell));
    cell.chars[0] = 0;
    cell.width = 1;
    cell.fg.type = VTERM_COLOR_RGB | VTERM_COLOR_DEFAULT_FG;
    cell.bg.type = VTERM_COLOR_RGB | VTERM_COLOR_DEFAULT_BG;
    return cell;
}

VTermModifier vtermMods(Qt::KeyboardModifiers mods)
{
    int result = 0;
    if (mods & Qt::ShiftModifier)
        result |= VTERM_MOD_SHIFT;
    if (mods & Qt::ControlModifier)
        result |= VTERM_MOD_CTRL;
    if (mods & Qt::AltModifier)
        result |= VTERM_MOD_ALT;
    return (VTermModifier)result;
}

QString normalizedPaste(const QString &text)
{
    QString result = text;
    result.replace(QString::fromUtf8("\r\n"), QString::fromUtf8("\n"));
    result.replace(QChar('\r'), QChar('\n'));
    result.replace(QChar('\n'), QChar('\r'));
    return result;
}

QString chopSpaces(QString text)
{
    while (text.endsWith(QChar(' ')) || text.endsWith(QChar('\t')))
        text.chop(1);
    return text;
}

QString cellToText(const VTermScreenCell &cell)
{
    uint32_t cps[VTERM_MAX_CHARS_PER_CELL];
    int count = 0;
    for (int i = 0; i < VTERM_MAX_CHARS_PER_CELL; ++i)
    {
        const uint32_t cp = cell.chars[i];
        if (cp == 0 || cp == 0xFFFFFFFFu)
            break;
        cps[count++] = cp;
    }
    if (count == 0)
        return QString();
    return QString::fromUcs4(cps, count);
}
} // namespace

//----------------------------------------------

TerminalScreen::TerminalScreen(QWidget *parent)
    : QWidget(parent)
    , _vt(0)
    , _vts(0)
    , _state(0)
    , _scrollOffset(0)
    , _lastCols(2)
    , _lastRows(2)
    , _altScreen(false)
    , _dirty(false)
    , _cursorVisible(true)
    , _cursorBlink(true)
    , _cursorBlinkOn(true)
    , _cursorShape(VTERM_PROP_CURSORSHAPE_BLOCK)
    , _fontAscent(0)
    , _cellH(1)
    , _hasSelection(false)
    , _selecting(false)
    , _scrollDragging(false)
    , _scrollDragStartY(0)
    , _scrollDragStartOffset(0)
{
    _cursorPos.row = 0;
    _cursorPos.col = 0;

    setObjectName(QString::fromUtf8("terminalScreen"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAutoFillBackground(false);
    setCursor(Qt::IBeamCursor);
    setFont(QApplication::font());

    _background = QColor(16, 16, 16);
    _foreground = QColor(220, 220, 220);
    _selectionColor = QColor(45, 91, 138);

    reloadFonts();
    _lastCols = columnsForWidth(kUnshownWidth);
    _lastRows = rowsForHeight(kUnshownHeight);

    _vt = vterm_new(_lastRows, _lastCols);
    vterm_set_utf8(_vt, 1);
    vterm_output_set_callback(_vt, &TerminalScreen::outputCallback, this);
    _state = vterm_obtain_state(_vt);
    _vts = vterm_obtain_screen(_vt);
    vterm_screen_enable_altscreen(_vts, 1);
    vterm_screen_enable_reflow(_vts, 0);

    static const VTermScreenCallbacks callbacks = {
        &TerminalScreen::cbDamage,
        0,
        &TerminalScreen::cbMoveCursor,
        &TerminalScreen::cbSetTermProp,
        &TerminalScreen::cbBell,
        &TerminalScreen::cbResize,
        &TerminalScreen::cbSbPushLine,
        &TerminalScreen::cbSbPopLine,
        &TerminalScreen::cbSbClear,
        0
    };
    vterm_screen_set_callbacks(_vts, &callbacks, this);
    vterm_screen_reset(_vts, 1);
    applyPalette();
    applyDefaultColors();

    connect(&_blinkTimer, SIGNAL(timeout()), this, SLOT(sltCursorBlink()));
    _blinkTimer.setInterval(530);
    _blinkTimer.start();
}

//----------------------------------------------

TerminalScreen::~TerminalScreen()
{
    _blinkTimer.stop();
    if (_vt)
    {
        vterm_free(_vt);
        _vt = 0;
        _vts = 0;
        _state = 0;
    }
}

//----------------------------------------------

int TerminalScreen::cellWidth() const
{
    return qMax(2, fontMetrics().width(QChar('M')));
}

int TerminalScreen::cellHeight() const
{
    return qMax(1, _cellH);
}

int TerminalScreen::columnsForWidth(int width) const
{
    return qMax(2, (width - 2) / cellWidth());
}

int TerminalScreen::rowsForHeight(int height) const
{
    return qMax(2, (height - 2) / cellHeight());
}

void TerminalScreen::reloadFonts()
{
    const QFont base = font();
    const QFontMetrics metrics(base);
    _cellH = qMax(1, metrics.lineSpacing());
    _fontAscent = metrics.ascent();
    for (int i = 0; i < 4; ++i)
    {
        QFont f = base;
        f.setBold((i & 1) != 0);
        f.setItalic((i & 2) != 0);
        _fonts[i] = f;
    }
}

//----------------------------------------------

void TerminalScreen::applyPalette()
{
    if (!_state)
        return;
    static const QRgb base[16] = {
        0xFF1C1C1C, 0xFFCD3131, 0xFF0DBC79, 0xFFE5E510,
        0xFF2472C8, 0xFFBC3FBC, 0xFF11A8CD, 0xFFE5E5E5,
        0xFF666666, 0xFFF14C4C, 0xFF23D18B, 0xFFF5F543,
        0xFF3B8EEA, 0xFFD670D6, 0xFF29B8DB, 0xFFFFFFFF
    };
    for (int i = 0; i < 16; ++i)
    {
        VTermColor col;
        QColor c(base[i]);
        vterm_color_rgb(&col, (uint8_t)c.red(), (uint8_t)c.green(), (uint8_t)c.blue());
        vterm_state_set_palette_color(_state, i, &col);
    }
}

void TerminalScreen::applyDefaultColors()
{
    if (!_vts)
        return;
    VTermColor fg;
    VTermColor bg;
    vterm_color_rgb(&fg, (uint8_t)_foreground.red(), (uint8_t)_foreground.green(), (uint8_t)_foreground.blue());
    vterm_color_rgb(&bg, (uint8_t)_background.red(), (uint8_t)_background.green(), (uint8_t)_background.blue());
    vterm_screen_set_default_colors(_vts, &fg, &bg);
}

void TerminalScreen::applyTheme(const QColor &background, const QColor &foreground,
                                const QColor &selection, const QColor &selectionText)
{
    _background = background;
    _foreground = foreground;
    if (selection.isValid())
        _selectionColor = selection;
    _selectionTextColor = selectionText;

    const QFont appFont = QApplication::font();
    const bool fontChanged = (font() != appFont);
    if (fontChanged)
        setFont(appFont);
    reloadFonts();
    applyDefaultColors();
    if (fontChanged && _vt)
        syncGridSize();
    update();
}

//----------------------------------------------

void TerminalScreen::syncGridSize()
{
    if (!_vt || !_vts)
        return;
    const int width = isVisible() ? this->width() : kUnshownWidth;
    const int height = isVisible() ? this->height() : kUnshownHeight;
    const int cols = columnsForWidth(width);
    const int rws = rowsForHeight(height);
    if (cols == _lastCols && rws == _lastRows)
        return;
    _lastCols = cols;
    _lastRows = rws;
    vterm_set_size(_vt, rws, cols);
    vterm_screen_flush_damage(_vts);
    clampScroll();
    update();
    emit sizeChanged();
}

int TerminalScreen::columns() const
{
    return _lastCols;
}

int TerminalScreen::rows() const
{
    return _lastRows;
}

//----------------------------------------------

void TerminalScreen::feed(const QByteArray &chunk)
{
    if (chunk.isEmpty() || !_vt || !_vts)
        return;
    vterm_input_write(_vt, chunk.constData(), (size_t)chunk.size());
    vterm_screen_flush_damage(_vts);
    _cursorBlinkOn = true;
    if (_blinkTimer.isActive())
        _blinkTimer.start();
    update();
    // A visible terminal paints every chunk right away: a busy GUI thread
    // (run_command polls in a nested event loop) must not delay the picture
    // of an open command window until the command ends.
    if (isVisible())
        repaint();
}

void TerminalScreen::resetScreen()
{
    if (!_vt || !_vts)
        return;
    vterm_screen_reset(_vts, 1);
    applyPalette();
    applyDefaultColors();
    _scrollback.clear();
    _scrollOffset = 0;
    _altScreen = false;
    _hasSelection = false;
    _selecting = false;
    _dirty = false;
    update();
}

//----------------------------------------------

int TerminalScreen::totalLines() const
{
    return _scrollback.size() + _lastRows;
}

int TerminalScreen::screenRowsCount() const
{
    return _lastRows;
}

int TerminalScreen::topVisibleLine() const
{
    return _scrollback.size() - _scrollOffset;
}

void TerminalScreen::clampScroll()
{
    const int maxOffset = _altScreen ? 0 : _scrollback.size();
    if (_scrollOffset < 0)
        _scrollOffset = 0;
    if (_scrollOffset > maxOffset)
        _scrollOffset = maxOffset;
}

void TerminalScreen::scrollToBottom()
{
    if (_scrollOffset != 0)
    {
        _scrollOffset = 0;
        update();
    }
}

void TerminalScreen::scrollBy(int lines)
{
    if (_altScreen)
        return;
    _scrollOffset = qBound(0, _scrollOffset + lines, _scrollback.size());
    update();
}

void TerminalScreen::ensureCursorVisible()
{
    scrollToBottom();
    update();
}

//----------------------------------------------

void TerminalScreen::getCell(int absLine, int col, VTermScreenCell *out) const
{
    if (!out)
        return;
    if (absLine < 0 || absLine >= totalLines() || col < 0)
    {
        *out = makeBlankCell();
        return;
    }
    if (absLine < _scrollback.size())
    {
        const QVector<VTermScreenCell> &row = _scrollback.at(absLine);
        if (col < row.size())
            *out = row.at(col);
        else
            *out = makeBlankCell();
        return;
    }
    const int row = absLine - _scrollback.size();
    if (!_vts || row < 0 || row >= _lastRows || col >= _lastCols)
    {
        *out = makeBlankCell();
        return;
    }
    VTermPos pos;
    pos.row = row;
    pos.col = col;
    if (!vterm_screen_get_cell(_vts, pos, out))
        *out = makeBlankCell();
}

QString TerminalScreen::lineText(int absLine, int fromCol, int toCol) const
{
    if (absLine < 0 || absLine >= totalLines())
        return QString();
    int maxCol = _lastCols;
    if (absLine < _scrollback.size())
        maxCol = _scrollback.at(absLine).size();
    const int start = qMax(0, fromCol);
    const int end = qMin(toCol, maxCol - 1);
    QString result;
    for (int c = start; c <= end; ++c)
    {
        VTermScreenCell cell;
        getCell(absLine, c, &cell);
        const uint32_t cp = cell.chars[0];
        if (cp == 0xFFFFFFFFu)
            continue; // second half of a wide character
        if (cp == 0)
        {
            result.append(QChar(' '));
            continue;
        }
        result.append(cellToText(cell));
    }
    return result;
}

QString TerminalScreen::toPlainText() const
{
    if (!_vts)
        return QString();
    QStringList lines;
    const int history = _scrollback.size();
    for (int i = 0; i < history; ++i)
        lines.append(chopSpaces(lineText(i, 0, _lastCols - 1)));
    for (int r = 0; r < _lastRows; ++r)
        lines.append(chopSpaces(lineText(history + r, 0, _lastCols - 1)));
    while (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();
    while (!lines.isEmpty() && lines.first().isEmpty())
        lines.removeFirst();
    return lines.join(QChar('\n'));
}

//----------------------------------------------

QColor TerminalScreen::colorOf(const VTermColor &color, bool foreground) const
{
    if (foreground && VTERM_COLOR_IS_DEFAULT_FG(&color))
        return _foreground;
    if (!foreground && VTERM_COLOR_IS_DEFAULT_BG(&color))
        return _background;
    VTermColor c = color;
    if (VTERM_COLOR_IS_INDEXED(&c) && _vts)
        vterm_screen_convert_color_to_rgb(_vts, &c);
    return QColor(c.rgb.red, c.rgb.green, c.rgb.blue);
}

//----------------------------------------------

void TerminalScreen::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), _background);
    if (!_vts)
        return;
    painter.setClipRect(rect());
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const int cw = cellWidth();
    const int ch = cellHeight();
    const int cols = _lastCols;
    const int rws = _lastRows;
    const int top = topVisibleLine();

    for (int r = 0; r < rws; ++r)
    {
        const int line = top + r;
        if (line < 0 || line >= totalLines())
            continue;
        const int y = r * ch;
        for (int c = 0; c < cols; ++c)
        {
            VTermScreenCell cell;
            getCell(line, c, &cell);
            const uint32_t cp = cell.chars[0];
            if (cp == 0xFFFFFFFFu)
                continue; // continuation cell of a wide character
            QColor fg = colorOf(cell.fg, true);
            QColor bg = colorOf(cell.bg, false);
            if (cell.attrs.reverse)
                qSwap(fg, bg);
            if (cell.attrs.conceal)
                fg = bg;
            const int width = (cell.width == 2 && c + 1 < cols) ? 2 : 1;
            const QRect cellRect(c * cw, y, width * cw, ch);
            if (bg != _background)
                painter.fillRect(cellRect, bg);
            const bool selected = cellSelected(line, c);
            if (selected)
                painter.fillRect(cellRect, _selectionColor);
            if (cp != 0 && cp != ' ')
            {
                const int fontIndex = (cell.attrs.bold ? 1 : 0) | (cell.attrs.italic ? 2 : 0);
                painter.setFont(_fonts[fontIndex]);
                painter.setPen(selected && _selectionTextColor.isValid()
                                   ? _selectionTextColor
                                   : fg);
                painter.drawText(QPoint(c * cw, y + _fontAscent), cellToText(cell));
                if (cell.attrs.underline)
                {
                    const int uy = y + ch - qMax(1, ch / 12);
                    painter.drawLine(c * cw, uy, c * cw + width * cw - 1, uy);
                }
                if (cell.attrs.strike)
                {
                    const int sy = y + ch / 2;
                    painter.drawLine(c * cw, sy, c * cw + width * cw - 1, sy);
                }
            }
        }
    }

    // Cursor: only on the live screen, at VTerm's reported position.
    const bool blinkOn = !_cursorBlink || _cursorBlinkOn || !hasFocus();
    if (_cursorVisible && blinkOn && _scrollOffset == 0 && _cursorShape != 0 &&
        _cursorPos.row >= 0 && _cursorPos.row < rws &&
        _cursorPos.col >= 0 && _cursorPos.col < cols)
    {
        const int cx = _cursorPos.col * cw;
        const int cy = _cursorPos.row * ch;
        if (_cursorShape == VTERM_PROP_CURSORSHAPE_UNDERLINE)
        {
            painter.fillRect(QRect(cx, cy + ch - 2, cw, 2), _foreground);
        }
        else if (_cursorShape == VTERM_PROP_CURSORSHAPE_BAR_LEFT)
        {
            painter.fillRect(QRect(cx, cy, 2, ch), _foreground);
        }
        else
        {
            painter.fillRect(QRect(cx, cy, cw, ch), _foreground);
            VTermScreenCell cell;
            getCell(_scrollback.size() + _cursorPos.row, _cursorPos.col, &cell);
            const uint32_t cp = cell.chars[0];
            if (cp != 0 && cp != ' ' && cp != 0xFFFFFFFFu)
            {
                const int fontIndex = (cell.attrs.bold ? 1 : 0) | (cell.attrs.italic ? 2 : 0);
                painter.setFont(_fonts[fontIndex]);
                painter.setPen(_background);
                painter.drawText(QPoint(cx, cy + _fontAscent), cellToText(cell));
            }
        }
    }

    // Scrollback thumb, drawn over the right edge so it never reflows text.
    if (!_altScreen && !_scrollback.isEmpty())
    {
        const int vh = height();
        const int trackTop = 2;
        const int trackH = vh - 4;
        if (trackH > 10)
        {
            const int total = _scrollback.size() + _lastRows;
            int thumbH = (int)((qint64)trackH * _lastRows / qMax(1, total));
            thumbH = qBound(20, thumbH, trackH);
            const int freeH = trackH - thumbH;
            const double frac = (double)_scrollOffset / (double)qMax(1, _scrollback.size());
            const int ty = trackTop + (int)((1.0 - frac) * freeH);
            QColor thumbColor = _foreground;
            thumbColor.setAlpha(90);
            painter.fillRect(QRect(width() - kThumbWidth, ty, kThumbWidth - 2, thumbH), thumbColor);
        }
    }
}

//----------------------------------------------

void TerminalScreen::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    syncGridSize();
}

void TerminalScreen::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    syncGridSize();
    // Paint the accumulated output immediately (even when the grid size did
    // not change, so syncGridSize() returned early) and keep the cursor in view.
    ensureCursorVisible();
    update();
}

//----------------------------------------------

TerminalScreen::SelPos TerminalScreen::posFromPoint(const QPoint &pt) const
{
    const int cw = cellWidth();
    const int ch = cellHeight();
    int col = pt.x() / qMax(1, cw);
    int row = pt.y() / qMax(1, ch);
    col = qBound(0, col, qMax(0, _lastCols - 1));
    row = qBound(0, row, qMax(0, _lastRows - 1));
    return SelPos(topVisibleLine() + row, col);
}

void TerminalScreen::normalizeSelection()
{
    if (_selStart.line > _selEnd.line ||
        (_selStart.line == _selEnd.line && _selStart.col > _selEnd.col))
    {
        SelPos tmp = _selStart;
        _selStart = _selEnd;
        _selEnd = tmp;
    }
}

bool TerminalScreen::cellSelected(int absLine, int col) const
{
    if (!_hasSelection)
        return false;
    const SelPos a = _selStart;
    const SelPos b = _selEnd;
    if (absLine < a.line || absLine > b.line)
        return false;
    if (absLine == a.line && absLine == b.line)
        return col >= a.col && col <= b.col;
    if (absLine == a.line)
        return col >= a.col;
    if (absLine == b.line)
        return col <= b.col;
    return true;
}

void TerminalScreen::copySelection() const
{
    if (!_hasSelection)
        return;
    SelPos a = _selStart;
    SelPos b = _selEnd;
    if (a.line > b.line || (a.line == b.line && a.col > b.col))
    {
        SelPos tmp = a;
        a = b;
        b = tmp;
    }
    QStringList lines;
    for (int line = a.line; line <= b.line; ++line)
    {
        const int from = (line == a.line) ? a.col : 0;
        const int to = (line == b.line) ? b.col : _lastCols - 1;
        lines.append(chopSpaces(lineText(line, from, to)));
    }
    const QString text = lines.join(QString::fromUtf8("\r\n"));
    if (!text.isEmpty())
        QApplication::clipboard()->setText(text);
}

void TerminalScreen::selectWordAt(const SelPos &pos)
{
    const int line = pos.line;
    int maxCol = _lastCols;
    if (line >= 0 && line < _scrollback.size())
        maxCol = _scrollback.at(line).size();
    if (maxCol <= 0)
        return;
    const int startCol = qBound(0, pos.col, maxCol - 1);
    const auto isWordChar = [this, line](int col) -> bool {
        VTermScreenCell cell;
        getCell(line, col, &cell);
        const uint32_t cp = cell.chars[0];
        return cp != 0 && cp != ' ' && cp != '\t' && cp != 0xFFFFFFFFu;
    };
    if (!isWordChar(startCol))
        return;
    int left = startCol;
    while (left > 0 && isWordChar(left - 1))
        --left;
    int right = startCol;
    while (right + 1 < maxCol && isWordChar(right + 1))
        ++right;
    _hasSelection = true;
    _selecting = false;
    _selStart = SelPos(line, left);
    _selEnd = SelPos(line, right);
    copySelection();
    update();
}

void TerminalScreen::handleScrollDrag(const QPoint &pt)
{
    const int trackH = height() - 4;
    if (trackH <= 10)
        return;
    const int total = _scrollback.size() + _lastRows;
    int thumbH = (int)((qint64)trackH * _lastRows / qMax(1, total));
    thumbH = qBound(20, thumbH, trackH);
    const int freeH = trackH - thumbH;
    if (freeH <= 0)
        return;
    const int deltaY = _scrollDragStartY - pt.y();
    const int newOffset = _scrollDragStartOffset +
                          (int)((qint64)deltaY * _scrollback.size() / freeH);
    _scrollOffset = qBound(0, newOffset, _scrollback.size());
    update();
}

//----------------------------------------------

void TerminalScreen::mousePressEvent(QMouseEvent *event)
{
    setFocus(Qt::MouseFocusReason);
    if (event->button() == Qt::LeftButton)
    {
        if (!_altScreen && !_scrollback.isEmpty() &&
            event->pos().x() >= width() - kThumbWidth)
        {
            _scrollDragging = true;
            _scrollDragStartY = event->pos().y();
            _scrollDragStartOffset = _scrollOffset;
            event->accept();
            return;
        }
        _selecting = true;
        _hasSelection = false;
        _selAnchor = posFromPoint(event->pos());
        _selStart = _selAnchor;
        _selEnd = _selAnchor;
        update();
    }
    event->accept();
}

void TerminalScreen::mouseMoveEvent(QMouseEvent *event)
{
    if (_scrollDragging)
    {
        handleScrollDrag(event->pos());
        event->accept();
        return;
    }
    if (_selecting && (event->buttons() & Qt::LeftButton))
    {
        // The anchor stays fixed; the moving end is normalised into an
        // ordered (start <= end) pair in absolute line/column coordinates,
        // so dragging right-to-left or bottom-to-top extends the same range.
        QPoint pt = event->pos();
        if (!_altScreen && !_scrollback.isEmpty())
        {
            if (pt.y() < 0 && _scrollOffset < _scrollback.size())
            {
                scrollBy(1);
                pt.setY(0);
            }
            else if (pt.y() >= height() && _scrollOffset > 0)
            {
                scrollBy(-1);
                pt.setY(qMax(0, height() - 1));
            }
        }
        _selStart = _selAnchor;
        _selEnd = posFromPoint(pt);
        _hasSelection = true;
        normalizeSelection();
        update();
        event->accept();
    }
}

void TerminalScreen::mouseReleaseEvent(QMouseEvent *event)
{
    if (_scrollDragging)
    {
        _scrollDragging = false;
        event->accept();
        return;
    }
    if (_selecting && event->button() == Qt::LeftButton)
    {
        _selStart = _selAnchor;
        _selEnd = posFromPoint(event->pos());
        normalizeSelection();
        _selecting = false;
        if (_hasSelection)
            copySelection();
        update();
    }
    event->accept();
}

void TerminalScreen::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        selectWordAt(posFromPoint(event->pos()));
    event->accept();
}

void TerminalScreen::wheelEvent(QWheelEvent *event)
{
    if (_altScreen || _scrollback.isEmpty())
    {
        event->accept();
        return;
    }
    int delta = event->angleDelta().y();
    if (delta == 0)
        delta = event->delta();
    if (delta == 0)
    {
        event->accept();
        return;
    }
    int steps = delta / 120;
    if (steps == 0)
        steps = (delta > 0) ? 1 : -1;
    scrollBy(steps * 3);
    event->accept();
}

//----------------------------------------------

void TerminalScreen::pasteFromClipboard()
{
    if (!_vt)
        return;
    const QString text = normalizedPaste(QApplication::clipboard()->text());
    if (text.isEmpty())
        return;
    scrollToBottom();
    vterm_keyboard_start_paste(_vt);
    const QVector<uint> ucs = text.toUcs4();
    for (int i = 0; i < ucs.size(); ++i)
    {
        const uint cp = ucs.at(i);
        if (cp == '\r' || cp == '\n')
            vterm_keyboard_key(_vt, VTERM_KEY_ENTER, VTERM_MOD_NONE);
        else if (cp == '\t')
            vterm_keyboard_key(_vt, VTERM_KEY_TAB, VTERM_MOD_NONE);
        else if (cp == 0x1b)
            vterm_keyboard_key(_vt, VTERM_KEY_ESCAPE, VTERM_MOD_NONE);
        else if (cp == 0x7f || cp == 0x08)
            vterm_keyboard_key(_vt, VTERM_KEY_BACKSPACE, VTERM_MOD_NONE);
        else if (cp >= 0x20)
            vterm_keyboard_unichar(_vt, (uint32_t)cp, VTERM_MOD_NONE);
    }
    vterm_keyboard_end_paste(_vt);
}

void TerminalScreen::contextMenuEvent(QContextMenuEvent *event)
{
    if (!event)
        return;
    QMenu menu(this);
    QAction *copyAction = menu.addAction(
        QCoreApplication::translate("QWidgetTextControl", "&Copy"));
    copyAction->setShortcut(QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_C));
    copyAction->setEnabled(_hasSelection);
    connect(copyAction, &QAction::triggered, this, [this]() { copySelection(); });

    QAction *pasteAction = menu.addAction(
        QCoreApplication::translate("QWidgetTextControl", "&Paste"));
    pasteAction->setShortcut(QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_V));
    pasteAction->setEnabled(!QApplication::clipboard()->text().isEmpty());
    connect(pasteAction, &QAction::triggered, this, [this]() { pasteFromClipboard(); });

    menu.exec(event->globalPos());
    event->accept();
}

//----------------------------------------------

void TerminalScreen::keyPressEvent(QKeyEvent *event)
{
    if (!_vt)
    {
        QWidget::keyPressEvent(event);
        return;
    }
    const int key = event->key();
    const Qt::KeyboardModifiers qtMods = event->modifiers();
    const VTermModifier mod = vtermMods(qtMods);

    // Clipboard: Ctrl+Shift+C / Ctrl+Insert copy, Ctrl+V / Ctrl+Shift+V /
    // Shift+Insert paste. Plain Ctrl+C stays the shell control key (Ctrl+V
    // keeps the old paste shortcut of this terminal).
    if ((key == Qt::Key_C && (qtMods & Qt::ControlModifier) && (qtMods & Qt::ShiftModifier)) ||
        (key == Qt::Key_Insert && (qtMods & Qt::ControlModifier)))
    {
        copySelection();
        event->accept();
        return;
    }
    if ((key == Qt::Key_V && (qtMods & Qt::ControlModifier) && !(qtMods & Qt::AltModifier)) ||
        (key == Qt::Key_Insert && (qtMods & Qt::ShiftModifier)))
    {
        pasteFromClipboard();
        event->accept();
        return;
    }

    // Local scrollback paging with Shift.
    if (key == Qt::Key_PageUp && (qtMods & Qt::ShiftModifier))
    {
        scrollBy(_lastRows);
        event->accept();
        return;
    }
    if (key == Qt::Key_PageDown && (qtMods & Qt::ShiftModifier))
    {
        scrollBy(-_lastRows);
        event->accept();
        return;
    }

    scrollToBottom();
    _cursorBlinkOn = true;
    if (_blinkTimer.isActive())
        _blinkTimer.start();

    // Ctrl+letter -> control code (^A..^Z) through VTerm.
    if ((qtMods & Qt::ControlModifier) && !(qtMods & Qt::AltModifier) &&
        key >= Qt::Key_A && key <= Qt::Key_Z)
    {
        const uint32_t letter = (uint32_t)('a' + (key - Qt::Key_A));
        vterm_keyboard_unichar(_vt, letter, VTERM_MOD_CTRL);
        event->accept();
        return;
    }

    VTermKey vkey = VTERM_KEY_NONE;
    switch (key)
    {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        vkey = VTERM_KEY_ENTER;
        break;
    case Qt::Key_Backspace:
        vkey = VTERM_KEY_BACKSPACE;
        break;
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        vkey = VTERM_KEY_TAB;
        break;
    case Qt::Key_Escape:
        vkey = VTERM_KEY_ESCAPE;
        break;
    case Qt::Key_Up:
        vkey = VTERM_KEY_UP;
        break;
    case Qt::Key_Down:
        vkey = VTERM_KEY_DOWN;
        break;
    case Qt::Key_Left:
        vkey = VTERM_KEY_LEFT;
        break;
    case Qt::Key_Right:
        vkey = VTERM_KEY_RIGHT;
        break;
    case Qt::Key_Insert:
        vkey = VTERM_KEY_INS;
        break;
    case Qt::Key_Delete:
        vkey = VTERM_KEY_DEL;
        break;
    case Qt::Key_Home:
        vkey = VTERM_KEY_HOME;
        break;
    case Qt::Key_End:
        vkey = VTERM_KEY_END;
        break;
    case Qt::Key_PageUp:
        vkey = VTERM_KEY_PAGEUP;
        break;
    case Qt::Key_PageDown:
        vkey = VTERM_KEY_PAGEDOWN;
        break;
    default:
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
        {
            const int n = key - Qt::Key_F1 + 1;
            vkey = (VTermKey)(VTERM_KEY_FUNCTION_0 + n);
        }
        break;
    }
    if (vkey != VTERM_KEY_NONE)
    {
        vterm_keyboard_key(_vt, vkey, mod);
        event->accept();
        return;
    }

    QString text = event->text();
    if (text.isEmpty() && (qtMods & Qt::AltModifier) && key >= Qt::Key_A && key <= Qt::Key_Z)
        text = QString(QChar('a' + (key - Qt::Key_A)));
    if (!text.isEmpty())
    {
        const QVector<uint> ucs = text.toUcs4();
        for (int i = 0; i < ucs.size(); ++i)
        {
            const uint cp = ucs.at(i);
            if (cp == '\r' || cp == '\n')
                vterm_keyboard_key(_vt, VTERM_KEY_ENTER, VTERM_MOD_NONE);
            else if (cp == '\t')
                vterm_keyboard_key(_vt, VTERM_KEY_TAB, VTERM_MOD_NONE);
            else if (cp == 0x1b)
                vterm_keyboard_key(_vt, VTERM_KEY_ESCAPE, VTERM_MOD_NONE);
            else if (cp == 0x7f || cp == 0x08)
                vterm_keyboard_key(_vt, VTERM_KEY_BACKSPACE, VTERM_MOD_NONE);
            else if (cp >= 0x20)
                vterm_keyboard_unichar(_vt, (uint32_t)cp, mod);
        }
        event->accept();
        return;
    }

    event->ignore();
}

//----------------------------------------------

void TerminalScreen::sltCursorBlink()
{
    _cursorBlinkOn = !_cursorBlinkOn;
    if (_cursorVisible)
        update();
}

void TerminalScreen::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    _cursorBlinkOn = true;
    if (_blinkTimer.isActive())
        _blinkTimer.start();
    update();
}

void TerminalScreen::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
    update();
}

bool TerminalScreen::focusNextPrevChild(bool next)
{
    Q_UNUSED(next);
    return false; // Tab belongs to the shell
}

//----------------------------------------------

int TerminalScreen::cbDamage(VTermRect rect, void *user)
{
    Q_UNUSED(rect);
    TerminalScreen *self = (TerminalScreen *)user;
    if (self)
        self->_dirty = true;
    return 1;
}

int TerminalScreen::cbMoveCursor(VTermPos pos, VTermPos oldpos, int visible, void *user)
{
    Q_UNUSED(oldpos);
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self)
        return 0;
    self->_cursorPos = pos;
    self->_cursorVisible = (visible != 0);
    self->_cursorBlinkOn = true;
    if (self->_blinkTimer.isActive())
        self->_blinkTimer.start();
    self->update();
    return 1;
}

int TerminalScreen::cbSetTermProp(VTermProp prop, VTermValue *val, void *user)
{
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self || !val)
        return 0;
    switch (prop)
    {
    case VTERM_PROP_CURSORVISIBLE:
        self->_cursorVisible = (val->boolean != 0);
        break;
    case VTERM_PROP_CURSORBLINK:
        self->_cursorBlink = (val->boolean != 0);
        break;
    case VTERM_PROP_CURSORSHAPE:
        self->_cursorShape = val->number;
        break;
    case VTERM_PROP_ALTSCREEN:
        self->_altScreen = (val->boolean != 0);
        if (self->_altScreen)
        {
            self->_scrollOffset = 0;
            self->_hasSelection = false;
            self->_selecting = false;
        }
        break;
    default:
        break;
    }
    self->update();
    return 1;
}

int TerminalScreen::cbBell(void *user)
{
    Q_UNUSED(user);
    QApplication::beep();
    return 1;
}

int TerminalScreen::cbResize(int rows, int cols, void *user)
{
    Q_UNUSED(rows);
    Q_UNUSED(cols);
    Q_UNUSED(user);
    return 1;
}

int TerminalScreen::cbSbPushLine(int cols, const VTermScreenCell *cells, void *user)
{
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self || cols <= 0 || !cells)
        return 0;
    QVector<VTermScreenCell> row;
    row.resize(cols);
    for (int i = 0; i < cols; ++i)
        row[i] = cells[i];
    const int oldSize = self->_scrollback.size();
    self->_scrollback.append(row);

    // Screen rows move one absolute line down; keep the selection attached.
    if (self->_hasSelection)
    {
        if (self->_selStart.line >= oldSize)
            self->_selStart.line++;
        if (self->_selEnd.line >= oldSize)
            self->_selEnd.line++;
    }
    if (self->_selecting && self->_selAnchor.line >= oldSize)
        self->_selAnchor.line++;

    // Keep the visible history window stable while the user scrolls back.
    if (!self->_altScreen && self->_scrollOffset > 0)
        self->_scrollOffset++;

    while (self->_scrollback.size() > kMaxScrollback)
    {
        self->_scrollback.removeFirst();
        if (self->_hasSelection)
        {
            self->_selStart.line--;
            self->_selEnd.line--;
        }
        if (self->_selecting)
            self->_selAnchor.line--;
    }
    self->clampScroll();
    return 1;
}

int TerminalScreen::cbSbPopLine(int cols, VTermScreenCell *cells, void *user)
{
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self || cols <= 0 || !cells)
        return 0;
    if (self->_scrollback.isEmpty())
        return 0;
    const QVector<VTermScreenCell> row = self->_scrollback.takeLast();
    for (int i = 0; i < cols; ++i)
    {
        if (i < row.size())
            cells[i] = row.at(i);
        else
            cells[i] = makeBlankCell();
    }
    self->_hasSelection = false;
    self->_selecting = false;
    self->clampScroll();
    return 1;
}

int TerminalScreen::cbSbClear(void *user)
{
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self)
        return 0;
    self->_scrollback.clear();
    self->_scrollOffset = 0;
    self->_hasSelection = false;
    self->_selecting = false;
    return 1;
}

void TerminalScreen::outputCallback(const char *s, size_t len, void *user)
{
    TerminalScreen *self = (TerminalScreen *)user;
    if (!self || !s || len == 0)
        return;
    emit self->inputReady(QByteArray(s, (int)len));
}
