#ifndef TERMINALSCREEN_H
#define TERMINALSCREEN_H

//----------------------------------------------
#include <QPlainTextEdit>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QColor>
#include <QByteArray>
#include <QString>
#include <QVector>

class QContextMenuEvent;
class QMimeData;

//----------------------------------------------

/**
 * @brief Terminal view: renders the byte stream of a pseudo terminal and
 *        forwards keystrokes back to it.
 *
 *        It understands the escapes a shell really uses: SGR colours (including
 *        256 and truecolor), carriage return, backspace, tab, cursor moves and
 *        line/screen erase. Anything else is swallowed instead of printed.
 */
class TerminalScreen : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit TerminalScreen(QWidget *parent = 0);

    void applyTheme(const QColor &background, const QColor &foreground);
    /** Parse a chunk of output coming from the pty. */
    void feed(const QByteArray &chunk);
    /** Clear the screen and reset formatting. */
    void resetScreen();

    /**
     * @brief Size of the console in characters.
     *
     * While the window is hidden the view has no layout yet, so the size is
     * taken from the geometry the terminal window opens with: a shell started
     * for the worker must get a real console, not the 14x2 of an unshown view.
     */
    int columns() const;
    int rows() const;

signals:
    void inputReady(const QByteArray &data);
    void sizeChanged();

protected:
    virtual void paintEvent(QPaintEvent *event);
    virtual void keyPressEvent(QKeyEvent *event);
    virtual void resizeEvent(QResizeEvent *event);
    virtual void mousePressEvent(QMouseEvent *event);
    virtual void contextMenuEvent(QContextMenuEvent *event);
    virtual void insertFromMimeData(const QMimeData *source);

private:
    void syncCursor();
    void pasteFromClipboard();
    void processChar(const QChar &ch);
    void handleCsi(const QChar &finalChar);
    void applySgr(const QVector<int> &params);
    void putChar(const QChar &ch);
    void carriageReturn();
    void newLine();
    void tab();
    void resetFormat();
    QColor ansiColor(int index) const;

    QTextCursor _cursor;
    QTextCharFormat _format;
    QByteArray _pending;
    QString _csi;
    int _state;
    QColor _background;
    QColor _foreground;
};

#endif // TERMINALSCREEN_H
