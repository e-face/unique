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

    int columns() const;
    int rows() const;

signals:
    void inputReady(const QByteArray &data);
    void sizeChanged();

protected:
    virtual void keyPressEvent(QKeyEvent *event);
    virtual void resizeEvent(QResizeEvent *event);
    virtual void mousePressEvent(QMouseEvent *event);

private:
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
