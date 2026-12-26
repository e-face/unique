#ifndef TERMINALSCREEN_H
#define TERMINALSCREEN_H

//----------------------------------------------
#include <QWidget>
#include <QColor>
#include <QByteArray>
#include <QString>
#include <QVector>
#include <QPoint>
#include <QTimer>
#include <QFont>
#include "vterm.h"
//----------------------------------------------

class QKeyEvent;
class QMouseEvent;
class QWheelEvent;
class QPaintEvent;
class QResizeEvent;
class QContextMenuEvent;
class QMimeData;
class QFocusEvent;
class QShowEvent;

//----------------------------------------------

/**
 * @brief Terminal view backed by the vendored libvterm (MIT) VT emulator.
 *
 *        All escape sequences are interpreted by libvterm (SGR colours 16/256/
 *        truecolor, attributes, cursor addressing, erase, scroll regions, wide
 *        characters, alternate screen, ...). This widget only renders the
 *        VTermScreen cells with QPainter and forwards keyboard input through
 *        vterm_keyboard_*.
 */
class TerminalScreen : public QWidget
{
    Q_OBJECT
public:
    explicit TerminalScreen(QWidget *parent = 0);
    ~TerminalScreen();

    void applyTheme(const QColor &background, const QColor &foreground,
                    const QColor &selection = QColor(),
                    const QColor &selectionText = QColor());
    /** Parse a chunk of output coming from the pty. */
    void feed(const QByteArray &chunk);
    /** Clear the screen and reset the emulator state. */
    void resetScreen();

    /** Size of the console in characters (VTerm's current grid). */
    int columns() const;
    int rows() const;

    /** Full text: scrollback lines followed by the visible screen rows. */
    QString toPlainText() const;

    bool hasSelection() const { return _hasSelection; }
    void copySelection() const;
    void pasteFromClipboard();
    void ensureCursorVisible();

signals:
    void inputReady(const QByteArray &data);
    void sizeChanged();

protected:
    virtual void paintEvent(QPaintEvent *event);
    virtual void keyPressEvent(QKeyEvent *event);
    virtual void resizeEvent(QResizeEvent *event);
    virtual void showEvent(QShowEvent *event);
    virtual void mousePressEvent(QMouseEvent *event);
    virtual void mouseMoveEvent(QMouseEvent *event);
    virtual void mouseReleaseEvent(QMouseEvent *event);
    virtual void mouseDoubleClickEvent(QMouseEvent *event);
    virtual void wheelEvent(QWheelEvent *event);
    virtual void contextMenuEvent(QContextMenuEvent *event);
    virtual void focusInEvent(QFocusEvent *event);
    virtual void focusOutEvent(QFocusEvent *event);
    virtual bool focusNextPrevChild(bool next);

private slots:
    void sltCursorBlink();

private:
    struct SelPos
    {
        int line;
        int col;
        SelPos() : line(-1), col(-1) {}
        SelPos(int l, int c) : line(l), col(c) {}
    };

    static int cbDamage(VTermRect rect, void *user);
    static int cbMoveCursor(VTermPos pos, VTermPos oldpos, int visible, void *user);
    static int cbSetTermProp(VTermProp prop, VTermValue *val, void *user);
    static int cbBell(void *user);
    static int cbResize(int rows, int cols, void *user);
    static int cbSbPushLine(int cols, const VTermScreenCell *cells, void *user);
    static int cbSbPopLine(int cols, VTermScreenCell *cells, void *user);
    static int cbSbClear(void *user);
    static void outputCallback(const char *s, size_t len, void *user);

    int columnsForWidth(int width) const;
    int rowsForHeight(int height) const;
    int cellWidth() const;
    int cellHeight() const;
    void syncGridSize();
    void applyDefaultColors();
    void applyPalette();
    void reloadFonts();

    QColor colorOf(const VTermColor &col, bool foreground) const;
    void getCell(int absLine, int col, VTermScreenCell *out) const;
    int totalLines() const;
    int topVisibleLine() const;
    int screenRowsCount() const;
    void clampScroll();
    void scrollToBottom();
    void scrollBy(int lines);

    QString lineText(int absLine, int fromCol, int toCol) const;
    SelPos posFromPoint(const QPoint &pt) const;
    void normalizeSelection();
    bool cellSelected(int absLine, int col) const;
    void selectWordAt(const SelPos &pos);
    void handleScrollDrag(const QPoint &pt);
    int thumbWidth() const { return 8; }

    // libvterm
    VTerm *_vt;
    VTermScreen *_vts;
    VTermState *_state;

    // screen grid and history
    QVector<QVector<VTermScreenCell> > _scrollback;
    int _scrollOffset;
    int _lastCols;
    int _lastRows;
    bool _altScreen;
    bool _dirty;

    // cursor
    VTermPos _cursorPos;
    bool _cursorVisible;
    bool _cursorBlink;
    bool _cursorBlinkOn;
    int _cursorShape;
    QTimer _blinkTimer;

    // colours and fonts
    QColor _background;
    QColor _foreground;
    QColor _selectionColor;
    QColor _selectionTextColor;
    QFont _fonts[4];
    int _fontAscent;
    int _cellH;

    // selection and scrollbar
    bool _hasSelection;
    bool _selecting;
    SelPos _selAnchor;
    SelPos _selStart;
    SelPos _selEnd;
    bool _scrollDragging;
    int _scrollDragStartY;
    int _scrollDragStartOffset;
};

#endif // TERMINALSCREEN_H
