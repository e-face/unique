#include "composerinput.h"
#include "shellwindow.h"
#include <QCoreApplication>
#include <QAction>
#include <QMenu>
//----------------------------------------------
#include "applocale.h"
#include "appicons.h"
#include "appsettings.h"
#include "autocomplete.h"

#include "speechinput.h"
//----------------------------------------------
#include <QApplication>
#include <QAbstractItemView>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopWidget>
#include <QFontMetrics>
#include <QDir>
#include <QElapsedTimer>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMimeData>
#include <QMessageBox>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QAbstractScrollArea>
#include <QPalette>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStyle>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSplitter>
#include <QStyleOption>
#include <QTextDocument>
#include <QTextBlock>
#include <QTextCursor>
#include <QTimer>
#include <QTextLayout>
#include <QTextLine>
#include <QToolButton>
#include <QRegExp>
#include <QUrl>
#include <QVariant>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtGlobal>
#include <functional>

//----------------------------------------------

/** Text from the clipboard longer than this is attached as a file, not inserted into the query. */
static const int kPasteAsFileChars = 2000;
static const int kPasteAsFileLines = 40;

/** A Tab held this long or longer inserts the whole hint, a shorter one a word. */
static const int kHintWordHoldMs = 500;

/** The mark drawn after the ghost text: what Tab does. It is a label of the
    ghost only and never goes into the field. */
static const char kHintTabMark[] = "[<Tab>, <Tab...>]";

/** The text drawn for a ghost hint: the hint itself plus the Tab mark at its
    end. The hint keeps its own text for every calculation (the accepted part,
    the echo cut, the position of the caret). */
static QString ghostWithMark(const QString &ghost)
{
    if (ghost.isEmpty())
        return ghost;
    if (ghost.endsWith(QChar(' ')))
        return ghost + QLatin1String(kHintTabMark);
    return ghost + QString::fromUtf8(" ") + QLatin1String(kHintTabMark);
}

/** The part of the hint up to the end of its first word plus the blanks right
    after it; @p rest receives what is left of the hint. */
static QString hintFirstWord(const QString &hint, QString *rest)
{
    int i = 0;
    while (i < hint.size() && hint.at(i).isSpace())
        ++i;
    while (i < hint.size() && !hint.at(i).isSpace())
        ++i;
    while (i < hint.size() && hint.at(i).isSpace())
        ++i;
    if (rest)
        *rest = hint.mid(i);
    return hint.left(i);
}

/** The hint broken into the lines it is drawn in: a word that does not fit the
    width goes to the next line whole, a word longer than the line is cut by
    characters. The first line is narrower (it starts at the caret), the rest
    get @p nextWidth. Nothing is wider than its limit. */
static QStringList wrapHint(const QString &hint, const QFontMetrics &metrics,
                            int firstWidth, int nextWidth)
{
    QStringList lines;
    int pos = 0;
    int limit = qMax(16, firstWidth);
    while (pos < hint.size())
    {
        const QString rest = hint.mid(pos);
        if (metrics.width(rest) <= limit)
        {
            lines.append(rest);
            break;
        }
        // The longest piece of the rest that fits the width.
        int fit = 0;
        int low = 1;
        int high = rest.size();
        while (low <= high)
        {
            const int middle = (low + high) / 2;
            if (metrics.width(rest.left(middle)) <= limit)
            {
                fit = middle;
                low = middle + 1;
            }
            else
            {
                high = middle - 1;
            }
        }
        if (fit < 1)
            fit = 1;                    // not even one character fits: take it anyway
        int cut = fit;
        if (fit < rest.size() && !rest.at(fit).isSpace())
        {
            // The cut falls inside a word: end the line before the previous
            // blank. One word longer than the line is cut by characters.
            const int blank = rest.lastIndexOf(QChar(' '), fit - 1);
            if (blank > 0)
                cut = blank;
        }
        QString line = rest.left(cut);
        while (line.endsWith(QChar(' ')))
            line.chop(1);
        lines.append(line);
        pos += cut;
        while (pos < hint.size() && hint.at(pos).isSpace())
            ++pos;
        limit = qMax(16, nextWidth);
    }
    return lines;
}

//----------------------------------------------

static QString writeTempPasteFile(const QString &fileName, const QByteArray &bytes)
{
    const QString path = QDir(QDir::tempPath()).filePath(fileName);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return QString();
    if (file.write(bytes) != bytes.size())
    {
        file.close();
        QFile::remove(path);
        return QString();
    }
    file.close();
    return path;
}

//----------------------------------------------

class ComposerEditor : public QPlainTextEdit
{
public:
    ComposerEditor(ComposerInput *owner, QWidget *parent)
        : QPlainTextEdit(parent)
        , _owner(owner)
        , _hintInserting(false)
        , _tabDown(false)
        , _tabDone(false)
        , _tabConsumedUntilRelease(false)
        , _tabTimer(0)
    {
        // Held Tab puts the whole hint in after the hold time, without waiting for
        // the release of the key.
        _tabTimer = new QTimer(this);
        _tabTimer->setSingleShot(true);
        QObject::connect(_tabTimer, &QTimer::timeout, [this]() { tabHoldElapsed(); });
    }

    /** Ghost text shown in grey after the cursor; empty — nothing is shown. */
    void setGhost(const QString &text)
    {
        const QString next = text.trimmed().isEmpty() ? QString() : text;
        if (_ghost == next)
            return;
        _ghost = next;
        viewport()->update();
    }
    QString ghost() const { return _ghost; }

    /** What is drawn for the hint: the hint itself plus the Tab mark at its end.
        The mark is only a label of the ghost; the hint text stays untouched. */
    QString ghostShown() const { return ghostWithMark(_ghost); }

    /** The natural height stays capped at the old 120 px limit; only the
        splitter can give the editor more height. */
    virtual QSize sizeHint() const
    {
        QSize hint = QPlainTextEdit::sizeHint();
        if (hint.height() > 120)
            hint.setHeight(120);
        return hint;
    }

    /** True while the hint itself is being put into the field by Tab: that text
        is not typing of the user, so the ghost must not be dropped. */
    bool isHintInserting() const { return _hintInserting; }

protected:
    virtual bool canInsertFromMimeData(const QMimeData *source) const
    {
        if (source && (source->hasUrls() || source->hasImage() || source->hasText()))
            return true;
        return QPlainTextEdit::canInsertFromMimeData(source);
    }

    virtual void insertFromMimeData(const QMimeData *source)
    {
        if (_owner && _owner->handlePasteMime(source))
            return;
        QPlainTextEdit::insertFromMimeData(source);
    }

    virtual void keyPressEvent(QKeyEvent *event)
    {
        // The held Tab has already put the whole hint in: the repeats of that same
        // press must add nothing (no tabs, no blanks) until the key is released.
        if (event && event->key() == Qt::Key_Tab && _tabConsumedUntilRelease)
        {
            event->accept();
            return;
        }
        if (!_ghost.isEmpty() && event)
        {
            if (event->key() == Qt::Key_Tab && event->modifiers() == 0)
            {
                // The press only remembers the moment: the word or the whole
                // hint is inserted on the release, so a held Tab is told from a
                // short one. The repeats of a held key change nothing.
                if (!event->isAutoRepeat())
                {
                    _tabDown = true;
                    _tabDone = false;
                    _tabClock.start();
                    _tabTimer->start(kHintWordHoldMs);
                }
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_Escape)
            {
                _ghost.clear();
                viewport()->update();
                event->accept();
                return;
            }
        }
        QPlainTextEdit::keyPressEvent(event);
    }

    virtual void keyReleaseEvent(QKeyEvent *event)
    {
        // The physical release of Tab ends the suppression of its repeats.
        if (event && event->key() == Qt::Key_Tab && !event->isAutoRepeat())
            _tabConsumedUntilRelease = false;
        if (event && event->key() == Qt::Key_Tab && event->modifiers() == 0
            && !event->isAutoRepeat())
        {
            const bool wasDown = _tabDown;
            const qint64 heldMs = _tabClock.isValid() ? _tabClock.elapsed() : 0;
            _tabDown = false;
            _tabTimer->stop();
            if (wasDown && _tabDone)
            {
                // The held Tab has already put the whole hint in: the release
                // adds nothing.
                _tabDone = false;
                event->accept();
                return;
            }
            if (wasDown && !_ghost.isEmpty())
            {
                if (heldMs >= kHintWordHoldMs)
                {
                    // Held Tab: the whole hint goes in and the ghost is gone.
                    insertHint(_ghost);
                    setGhost(QString());
                }
                else
                {
                    // A short Tab: one word of the hint with the blanks after it,
                    // the rest stays in the ghost.
                    QString rest;
                    const QString word = hintFirstWord(_ghost, &rest);
                    insertHint(word);
                    setGhost(rest);
                }
                event->accept();
                return;
            }
        }
        QPlainTextEdit::keyReleaseEvent(event);
    }

    virtual void paintEvent(QPaintEvent *event)
    {
        QPlainTextEdit::paintEvent(event);
        if (_ghost.isEmpty() || isReadOnly())
            return;
        QPainter painter(viewport());
        QColor color = palette().color(QPalette::Text);
        color.setAlpha(110);
        painter.setPen(color);
        painter.setFont(font());
        const QFontMetrics metrics = fontMetrics();
        const QRect caret = cursorRect();
        const int right = viewport()->width() - 4;
        const int firstX = caret.left() + 1;
        if (right - firstX <= 8)
            return;
        // The text of the document begins further left than the caret: the
        // wrapped lines return to that left edge instead of hanging under it.
        const int leftX = qMin(int(contentOffset().x()) + 1, firstX);
        const QString shown = ghostShown();
        const QStringList lines = wrapHint(shown, metrics, right - firstX, right - leftX);
        if (lines.isEmpty())
            return;
        const int lineHeight = metrics.lineSpacing();
        const int bottom = viewport()->height() - 2;
        int baseline = caret.top() + (caret.height() - metrics.height()) / 2
                       + metrics.ascent();
        painter.setClipRect(viewport()->rect());
        for (int i = 0; i < lines.size(); ++i)
        {
            if (baseline + metrics.descent() > bottom)
                break;              // no room for another line: the text stops here
            painter.drawText(i == 0 ? firstX : leftX, baseline, lines.at(i));
            baseline += lineHeight;
        }
    }

private:
    /** Tab is still held after kHintWordHoldMs: the whole hint goes in at once
        and the release (and any repeat) adds nothing. */
    void tabHoldElapsed()
    {
        if (!_tabDown || _ghost.isEmpty())
            return;
        _tabDone = true;
        // The whole hint is in; the key is still held. Every repeat up to the real
        // release is swallowed.
        _tabConsumedUntilRelease = true;
        insertHint(_ghost);
        setGhost(QString());
    }

    /** Puts the text of the hint into the field. The flag tells the contents
        handler that this is not typing: the ghost and the timer stay as they are. */
    void insertHint(const QString &text)
    {
        if (text.isEmpty())
            return;
        _hintInserting = true;
        insertPlainText(text);
        _hintInserting = false;
        viewport()->update();
    }

    ComposerInput *_owner;
    QString       _ghost;
    bool          _hintInserting;
    bool          _tabDown;
    bool          _tabDone;
    bool          _tabConsumedUntilRelease;
    QElapsedTimer _tabClock;
    QTimer       *_tabTimer;
};

//----------------------------------------------

namespace {

class AttachmentChip : public QFrame
{
public:
    AttachmentChip(ComposerInput *owner, int index, QString path, QPixmap thumb,
                   QWidget *parent)
        : QFrame(parent)
        , _owner(owner)
        , _index(index)
    {
        setFixedSize(64, 64);
        setObjectName(QString::fromUtf8("composerChip"));
        setToolTip(path);
        setCursor(Qt::PointingHandCursor);

        _preview = new QLabel(this);
        _preview->setGeometry(4, 4, 56, 56);
        _preview->setAlignment(Qt::AlignCenter);
        _preview->setScaledContents(false);
        _preview->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        if (!thumb.isNull())
        {
            QPixmap scaled = thumb.scaled(56, 56, Qt::KeepAspectRatioByExpanding,
                                          Qt::SmoothTransformation);
            if (scaled.width() > 56 || scaled.height() > 56)
            {
                const int x = qMax(0, (scaled.width() - 56) / 2);
                const int y = qMax(0, (scaled.height() - 56) / 2);
                scaled = scaled.copy(x, y, 56, 56);
            }
            _preview->setPixmap(scaled);
        }
        else
        {
            const QString name = QFileInfo(path).fileName();
            QString shortName = name;
            if (shortName.size() > 10)
                shortName = shortName.left(8) + QString::fromUtf8("…");
            _preview->setText(shortName);
            _preview->setWordWrap(true);
            _preview->setStyleSheet(QString::fromUtf8(
                "QLabel { color:#666; font-size:9px; padding:4px; }"));
        }

        _remove = new QToolButton(this);
        _remove->setText(QString::fromUtf8("×"));
        _remove->setFixedSize(18, 18);
        _remove->move(42, 2);
        _remove->setCursor(Qt::PointingHandCursor);
        _remove->setAutoRaise(true);
        _remove->setObjectName(QString::fromUtf8("composerChipRemove"));
        _remove->setStyleSheet(QString::fromUtf8(
            "QToolButton#composerChipRemove {"
            "  background:rgba(40,40,40,200); color:white; border:none;"
            "  border-radius:9px; font-size:12px; font-weight:bold; padding:0; }"
            "QToolButton#composerChipRemove:hover { background:rgba(0,0,0,230); }"));
        _remove->setProperty("chipIndex", index);
    }

    QToolButton *removeButton() const { return _remove; }
    int index() const { return _index; }

protected:
    virtual void mouseReleaseEvent(QMouseEvent *event)
    {
        if (_owner && event && event->button() == Qt::LeftButton
            && rect().contains(event->pos()) && childAt(event->pos()) != _remove)
            _owner->activateAttachment(_index);
        QFrame::mouseReleaseEvent(event);
    }

    virtual void paintEvent(QPaintEvent *)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath path;
        path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
        QColor fill = QColor(245, 245, 245);
        QWidget *bar = parentWidget();
        while (bar && bar->objectName() != QString::fromUtf8("composerInput"))
            bar = bar->parentWidget();
        if (bar)
        {
            const QVariant v = bar->property("chipFill");
            if (v.isValid())
                fill = QColor(v.toString());
        }
        p.fillPath(path, fill);
        p.setPen(QPen(QColor(210, 210, 210), 1));
        p.drawPath(path);
    }

private:
    ComposerInput *_owner;
    int            _index;
    QLabel        *_preview;
    QToolButton   *_remove;
};

//----------------------------------------------

// Colours shared with the Unique logo (kept in sync with src/logoactivity.cpp).
static const char kThinkingLogoLeft[]  = "#6E6BFF";
static const char kThinkingLogoRight[] = "#24C3F2";
static const char kThinkingLogoDot[]   = "#22D3EE";

class ThinkingSlider : public QWidget
{
public:
    explicit ThinkingSlider(QWidget *parent,
                            std::function<void(int)> changed,
                            std::function<void()> cancelled)
        : QWidget(parent)
        , _capsuleWidth(kCapsuleMinWidth)
        , _value(0)
        , _thumbPos(0.0)
        , _dragPos(0.0)
        , _nearest(0)
        , _dragging(false)
        , _dragMoved(false)
        , _pressOnThumb(false)
        , _changed(changed)
        , _cancelled(cancelled)
        , _panel()
        , _border()
        , _accent()
        , _muted()
        , _moveAnim(new QVariantAnimation(this))
    {
        setObjectName(QString::fromUtf8("thinkingTrack"));
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
        setProperty("levelCount", 5);
        setProperty("selectedIndex", 0);
        setProperty("passedLevelCount", 0);
        setProperty("isCustomTrack", true);
        setProperty("isCapsuleRow", true);
        _labels << QString::fromLatin1("Off")
                << QString::fromLatin1("Low")
                << QString::fromLatin1("Medium")
                << QString::fromLatin1("High")
                << QString::fromLatin1("Max");
        updateMetrics();

        _moveAnim->setObjectName(QString::fromUtf8("thinkingMoveAnim"));
        _moveAnim->setDuration(140);
        _moveAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(_moveAnim, &QVariantAnimation::valueChanged, this,
                [this](const QVariant &value) {
            _thumbPos = value.toReal();
            update();
        });
    }

    void setColors(const QString &panel, const QString &border,
                   const QString &accent, const QString &muted)
    {
        _panel = panel;
        _border = border;
        _accent = accent;
        _muted = muted;
        update();
    }

    void setLabels(const QStringList &labels)
    {
        _labels = labels;
        while (_labels.size() < 5)
            _labels << QString();
        if (_labels.size() > 5)
            _labels = _labels.mid(0, 5);
        updateMetrics();
        update();
    }

    QStringList labels() const { return _labels; }
    int value() const { return _value; }

    void setValue(int index, bool animate = true)
    {
        index = qBound(0, index, 4);
        const bool changed = (index != _value);
        _value = index;
        _nearest = index;
        setProperty("selectedIndex", _value);
        setProperty("passedLevelCount", _value);
        if (animate && !(_dragging && _dragMoved))
            startMoveTo(qreal(index));
        else if (!_dragging)
        {
            _moveAnim->stop();
            _thumbPos = qreal(index);
        }
        if (changed && _changed)
            _changed(index);
        update();
    }

    QSize sizeHint() const
    {
        return QSize(5 * _capsuleWidth + 4 * kCapsuleGap + 2 * kGlowPad,
                     kCapsuleHeight + 2 * kGlowPad);
    }
    QSize minimumSizeHint() const { return sizeHint(); }

protected:
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        const QColor logoLeft(QString::fromLatin1(kThinkingLogoLeft));
        const QColor logoRight(QString::fromLatin1(kThinkingLogoRight));
        const QColor logoDot(QString::fromLatin1(kThinkingLogoDot));
        QColor panel = QColor(_panel);
        if (!panel.isValid())
            panel = palette().color(QPalette::Window);
        QColor border = QColor(_border);
        if (!border.isValid())
            border = palette().color(QPalette::Mid);
        QColor accent = QColor(_accent);
        if (!accent.isValid())
            accent = palette().color(QPalette::Highlight);
        QColor muted = QColor(_muted);
        if (!muted.isValid())
            muted = palette().color(QPalette::Text);
        const bool darkTheme = panel.lightness() < 128;

        QFont normalFont = font();
        QFont boldFont = normalFont;
        boldFont.setBold(true);

        // The active capsule eases in over 140 ms; no timers or frame ticks.
        const qreal motion = 1.0 - qBound<qreal>(0.0, qAbs(_thumbPos - qreal(_value)), 1.0);
        const qreal glowFactor = 0.40 + 0.60 * motion;

        // Soft glow behind the current capsule: a white halo plus accent rings.
        if (_value >= 0 && _value < 5)
        {
            const QRectF activeRect = capsuleRect(_value);
            const qreal radius = activeRect.height() / 2.0;
            for (int k = 3; k >= 1; --k)
            {
                const qreal grow = 1.0 + k * 1.15;
                QPainterPath halo;
                halo.addRoundedRect(activeRect.adjusted(-grow, -grow, grow, grow),
                                    radius + grow, radius + grow);
                QColor c(255, 255, 255);
                c.setAlpha(int((k == 3 ? 42 : k == 2 ? 68 : 98) * glowFactor));
                painter.setPen(QPen(c, 2.0));
                painter.setBrush(Qt::NoBrush);
                painter.drawPath(halo);
            }
            for (int k = 3; k >= 1; --k)
            {
                const qreal grow = 0.4 + k * 0.6;
                QPainterPath ring;
                ring.addRoundedRect(activeRect.adjusted(-grow, -grow, grow, grow),
                                    radius + grow, radius + grow);
                QColor c = accent;
                c.setAlpha(int((k == 3 ? 35 : k == 2 ? 65 : 100) * glowFactor));
                painter.setPen(QPen(c, 1.8));
                painter.setBrush(Qt::NoBrush);
                painter.drawPath(ring);
            }
        }

        for (int i = 0; i < 5; ++i)
        {
            const QRectF r = capsuleRect(i);
            const qreal radius = r.height() / 2.0;
            QPainterPath path;
            path.addRoundedRect(r, radius, radius);
            const QString label = (i < _labels.size()) ? _labels.at(i) : QString();

            if (i <= _value)
            {
                QLinearGradient gradient(r.left(), 0.0, r.right(), 0.0);
                gradient.setColorAt(0.0, logoLeft);
                gradient.setColorAt(0.5, logoRight);
                gradient.setColorAt(1.0, logoDot);
                painter.fillPath(path, gradient);

                if (i == _value)
                {
                    painter.setBrush(Qt::NoBrush);
                    painter.setPen(QPen(QColor(255, 255, 255, 220), 1.6));
                    painter.drawPath(path);
                    painter.setFont(boldFont);
                    painter.setPen(QColor(255, 255, 255));
                    painter.drawText(r, Qt::AlignCenter, label);
                }
                else
                {
                    const QPointF c = r.center();
                    QPainterPath check;
                    check.moveTo(c.x() - 6.5, c.y() + 0.5);
                    check.lineTo(c.x() - 1.8, c.y() + 5.2);
                    check.lineTo(c.x() + 7.0, c.y() - 5.0);
                    QPen checkPen(QColor(255, 255, 255), 2.2,
                                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                    painter.setBrush(Qt::NoBrush);
                    painter.setPen(checkPen);
                    painter.drawPath(check);
                }
            }
            else
            {
                QColor fill = panel.lighter(darkTheme ? 122 : 108);
                painter.fillPath(path, fill);
                QColor edge = border;
                edge.setAlpha(185);
                painter.setBrush(Qt::NoBrush);
                painter.setPen(QPen(edge, 1.0));
                painter.drawPath(path);

                QColor textColor = muted;
                textColor.setAlpha(220);
                painter.setFont(normalFont);
                painter.setPen(textColor);
                painter.drawText(r, Qt::AlignCenter, label);
            }
        }
    }

    virtual void mousePressEvent(QMouseEvent *event)
    {
        if (!event || event->button() != Qt::LeftButton)
        {
            QWidget::mousePressEvent(event);
            return;
        }
        setFocus(Qt::MouseFocusReason);
        _dragging = true;
        _dragMoved = false;
        const qreal pos = positionAtX(event->pos().x());
        const int index = qBound(0, qRound(pos), 4);
        _pressOnThumb = (index == _value);
        if (_pressOnThumb)
        {
            _dragPos = _thumbPos;
        }
        else
        {
            _dragPos = pos;
            setValue(index);
        }
        update();
        event->accept();
    }

    virtual void mouseMoveEvent(QMouseEvent *event)
    {
        if (!_dragging || !event)
        {
            QWidget::mouseMoveEvent(event);
            return;
        }
        _dragPos = positionAtX(event->pos().x());
        if (!_dragMoved)
        {
            if (_pressOnThumb
                && qAbs(event->pos().x() - capsuleCenterX(_value)) < 2.0) {
                event->accept();
                return;
            }
            _dragMoved = true;
            _moveAnim->stop();
        }
        _thumbPos = _dragPos;
        const int index = qBound(0, qRound(_dragPos), 4);
        if (index != _value)
            setValue(index, false);
        update();
        event->accept();
    }

    virtual void mouseReleaseEvent(QMouseEvent *event)
    {
        if (!_dragging || !event || event->button() != Qt::LeftButton)
        {
            QWidget::mouseReleaseEvent(event);
            return;
        }
        const int index = qBound(0, qRound(_dragMoved ? _dragPos : qreal(_value)), 4);
        _dragging = false;
        _dragMoved = false;
        _pressOnThumb = false;
        setValue(index);
        event->accept();
    }

    virtual void wheelEvent(QWheelEvent *event)
    {
        if (!event)
            return;
        int steps = 0;
        if (!event->angleDelta().isNull())
            steps = event->angleDelta().y() / 120;
        else
            steps = event->delta() / 120;
        if (steps == 0)
        {
            event->ignore();
            return;
        }
        setValue(_value + (steps > 0 ? 1 : -1));
        event->accept();
    }

    virtual void keyPressEvent(QKeyEvent *event)
    {
        if (!event)
            return;
        switch (event->key())
        {
        case Qt::Key_Escape:
            if (_cancelled)
                _cancelled();
            event->accept();
            return;
        case Qt::Key_Left:
        case Qt::Key_Down:
            setValue(_value - 1);
            event->accept();
            return;
        case Qt::Key_Right:
        case Qt::Key_Up:
            setValue(_value + 1);
            event->accept();
            return;
        case Qt::Key_Home:
            setValue(0);
            event->accept();
            return;
        case Qt::Key_End:
            setValue(4);
            event->accept();
            return;
        default:
            break;
        }
        QWidget::keyPressEvent(event);
    }

    virtual void changeEvent(QEvent *event)
    {
        if (event && event->type() == QEvent::FontChange)
            updateMetrics();
        QWidget::changeEvent(event);
    }

private:
    static const int kCapsuleHeight = 46;
    static const int kCapsuleMinWidth = 46;
    static const int kCapsuleTextPad = 7;
    static const int kCapsuleGap = 5;
    static const int kGlowPad = 6;

    void updateMetrics()
    {
        QFont normalFont = font();
        QFont boldFont = normalFont;
        boldFont.setBold(true);
        QFontMetrics fmNormal(normalFont);
        QFontMetrics fmBold(boldFont);
        int maxText = 0;
        for (int i = 0; i < _labels.size(); ++i)
        {
            const QString text = _labels.at(i);
            maxText = qMax(maxText, fmNormal.width(text));
            maxText = qMax(maxText, fmBold.width(text));
        }
        _capsuleWidth = qMax(kCapsuleMinWidth, maxText + 2 * kCapsuleTextPad);
        setProperty("capsuleWidth", _capsuleWidth);
        setProperty("capsuleHeight", kCapsuleHeight);
        setProperty("capsuleSpacing", kCapsuleGap);
        setProperty("glowPadding", kGlowPad);
        setProperty("labels", _labels);
        setFixedSize(sizeHint());
    }

    QRectF capsuleRect(int i) const
    {
        return QRectF(kGlowPad + i * (_capsuleWidth + kCapsuleGap), kGlowPad,
                      _capsuleWidth, kCapsuleHeight);
    }

    qreal capsuleCenterX(int i) const
    {
        return kGlowPad + i * (_capsuleWidth + kCapsuleGap) + _capsuleWidth / 2.0;
    }

    qreal positionAtX(int x) const
    {
        const qreal first = capsuleCenterX(0);
        const qreal step = qMax<qreal>(1.0, _capsuleWidth + kCapsuleGap);
        return qBound(0.0, (qreal(x) - first) / step, 4.0);
    }

    void startMoveTo(qreal target)
    {
        if (!_moveAnim)
            return;
        _moveAnim->stop();
        _moveAnim->setStartValue(_thumbPos);
        _moveAnim->setEndValue(target);
        _moveAnim->start();
    }

    int             _capsuleWidth;
    QStringList     _labels;
    int             _value;
    qreal           _thumbPos;
    qreal           _dragPos;
    int             _nearest;
    bool            _dragging;
    bool            _dragMoved;
    bool            _pressOnThumb;
    std::function<void(int)> _changed;
    std::function<void()>    _cancelled;
    QString         _panel;
    QString         _border;
    QString         _accent;
    QString         _muted;
    QVariantAnimation *_moveAnim;
};

//----------------------------------------------

class ThinkingPopup : public QFrame
{
public:
    ThinkingPopup(QWidget *parent, int initial,
                  const QString &panel, const QString &border,
                  const QString &accent, const QString &muted,
                  const QStringList &levelNames,
                  std::function<void(int)> changed,
                  std::function<void()> cancelled)
        : QFrame(parent)
        , _slider(0)
        , _panel(panel)
        , _border(border)
        , _accent(accent)
        , _muted(muted)
        , _changed(changed)
        , _cancelled(cancelled)
    {
        setObjectName(QString::fromUtf8("thinkingPopup"));
        setWindowFlags(Qt::Popup);
        setFrameShape(QFrame::StyledPanel);
        applyTheme();

        QVBoxLayout *root = new QVBoxLayout(this);
        root->setContentsMargins(8, 8, 8, 8);
        root->setSpacing(0);

        _slider = new ThinkingSlider(this,
            [this](int value) {
                if (_changed)
                    _changed(value);
            },
            [this]() {
                if (_cancelled)
                    _cancelled();
            });
        _slider->setColors(_panel, _border, _accent, _muted);
        _slider->setLabels(levelNames);
        _slider->setValue(qBound(0, initial, 4), false);
        root->addWidget(_slider);

        // Short fade-in without any heavy effect; the track itself carries the motion.
        setWindowOpacity(0.0);
        QPropertyAnimation *fade = new QPropertyAnimation(this, "windowOpacity", this);
        fade->setDuration(120);
        fade->setStartValue(0.0);
        fade->setEndValue(1.0);
        fade->start(QAbstractAnimation::DeleteWhenStopped);
    }

    void setTheme(const QString &panel, const QString &border,
                  const QString &accent, const QString &muted)
    {
        _panel = panel;
        _border = border;
        _accent = accent;
        _muted = muted;
        applyTheme();
        if (_slider)
            _slider->setColors(_panel, _border, _accent, _muted);
    }

    void focusSlider()
    {
        if (_slider)
            _slider->setFocus(Qt::PopupFocusReason);
    }

protected:
    virtual void keyPressEvent(QKeyEvent *event)
    {
        if (event && event->key() == Qt::Key_Escape)
        {
            if (_cancelled)
                _cancelled();
            event->accept();
            return;
        }
        if (event && _slider
            && (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right
                || event->key() == Qt::Key_Home || event->key() == Qt::Key_End)) {
            QApplication::sendEvent(_slider, event);
            event->accept();
            return;
        }
        QFrame::keyPressEvent(event);
    }

private:
    void applyTheme()
    {
        setStyleSheet(QString::fromUtf8(
            "QFrame#thinkingPopup {"
            "  background:%1; border:1px solid %2; border-radius:10px; }")
            .arg(_panel, _border));
    }

    ThinkingSlider        *_slider;
    QString                _panel;
    QString                _border;
    QString                _accent;
    QString                _muted;
    std::function<void(int)> _changed;
    std::function<void()>    _cancelled;
};

} // namespace

//----------------------------------------------

ComposerInput::ComposerInput(QWidget *parent)
    : QFrame(parent)
    , _attachHost(0)
    , _attachLayout(0)
    , _toolbarLayout(0)
    , _attachScroll(0)
    , _editor(0)
    , _contextMeter(0)
    , _contextUsed(0)
    , _contextLimit(0)
    , _contextVisible(false)
    , _capsHint(0)
    , _plusButton(0)
    , _commandsButton(0)
    , _schemaButton(0)
    , _vcsBranch(0)
    , _vcsActions(0)
    , _autoApproveBox(0)
    , _thinkingButton(0)
    , _thinkingPopup(0)
    , _thinkingSupported(true)
    , _composerEnabled(true)
    , _stopButton(0)
    , _micButton(0)
    , _sendButton(0)
    , _speech(0)
    , _micIdleColor(QString::fromUtf8("#222222"))
    , _micLiveColor(QString::fromUtf8("#ffffff"))
    , _dropHighlight(false)
    , _historyPanel(0)
    , _historyIndex(-1)
    , _historyRowHeight(0)
    , _settingDraft(false)
{
    setObjectName(QString::fromUtf8("composerInput"));
    setAcceptDrops(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    // The minimum height is computed from the visible contents (see
    // updateMinimumHeightFromContents), not a fixed number.

    _attachScroll = new QScrollArea(this);
    _attachScroll->setWidgetResizable(true);
    _attachScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    _attachScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _attachScroll->setFixedHeight(76);
    _attachScroll->setFrameShape(QFrame::NoFrame);
    _attachScroll->setAcceptDrops(false);
    _attachScroll->setObjectName(QString::fromUtf8("composerAttachScroll"));
    if (_attachScroll->viewport())
        _attachScroll->viewport()->setAutoFillBackground(true);

    _attachHost = new QWidget(_attachScroll);
    _attachHost->setObjectName(QString::fromUtf8("composerAttachHost"));
    _attachHost->setAcceptDrops(false);
    _attachHost->setAutoFillBackground(true);
    _attachLayout = new QHBoxLayout(_attachHost);
    _attachLayout->setContentsMargins(4, 4, 4, 0);
    _attachLayout->setSpacing(8);
    _attachLayout->addStretch();
    _attachScroll->setWidget(_attachHost);
    _attachScroll->hide();

    _editor = new ComposerEditor(this, this);
    _editor->setObjectName(QString::fromUtf8("composerEditor"));
    _editor->setFrameShape(QFrame::NoFrame);
    // No hard maximum height: the splitter stretches the editor and pushes the
    // context meter and the toolbar to the bottom. The natural sizeHint stays
    // at 120 px (ComposerEditor::sizeHint), as before.
    _editor->setMinimumHeight(36);
    _editor->setTabChangesFocus(false);
    _editor->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    _editor->viewport()->setAutoFillBackground(false);
    // Otherwise Qt inserts file paths as text instead of our chips.
    _editor->setAcceptDrops(false);
    _editor->viewport()->setAcceptDrops(false);
    _editor->installEventFilter(this);
    _editor->viewport()->installEventFilter(this);
    connect(_editor->document(), SIGNAL(contentsChanged()),
            this, SLOT(sltComposerContentsChanged()));
    connect(_editor, SIGNAL(cursorPositionChanged()),
            this, SLOT(sltComposerCursorMoved()));

    _autoTimer = new QTimer(this);
    _autoTimer->setSingleShot(true);
    connect(_autoTimer, SIGNAL(timeout()), this, SLOT(sltAutoTimeout()));
    connect(AutocompleteProvider::instance(), SIGNAL(completed(QString)),
            this, SLOT(sltAutoCompleted(QString)));
    connect(AppSettings::instance(), SIGNAL(autocompleteSettingsChanged()),
            this, SLOT(refreshAutocompleteSettings()));

    _contextMeter = new QProgressBar(this);
    _contextMeter->setObjectName(QString::fromUtf8("composerContext"));
    _contextMeter->setTextVisible(false);
    _contextMeter->setFixedHeight(4);
    _contextMeter->setRange(0, 1000);
    _contextMeter->setValue(0);
    _contextMeter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _contextMeter->hide();

    _plusButton = new QToolButton(this);
    _plusButton->setObjectName(QString::fromUtf8("composerPlus"));
    _plusButton->setText(QString::fromUtf8("+"));
    _plusButton->setFixedSize(32, 32);
    _plusButton->setCursor(Qt::PointingHandCursor);
    connect(_plusButton, SIGNAL(clicked()), this, SIGNAL(plusClicked()));

    _commandsButton = new QToolButton(this);
    _commandsButton->setObjectName(QString::fromUtf8("composerCommands"));
    _commandsButton->setCursor(Qt::PointingHandCursor);
    _commandsButton->setFixedHeight(32);
    _commandsButton->setToolTip(QCoreApplication::translate("UserInterface", "Running commands"));
    _commandsButton->setIcon(AppIcons::terminal());
    _commandsButton->setIconSize(QSize(20, 20));
    _commandsButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    _commandsButton->hide();
    connect(_commandsButton, SIGNAL(clicked()), this, SLOT(sltCommandsClicked()));
    connect(ShellWindow::notifier(), SIGNAL(sessionsChanged()),
            this, SLOT(sltUpdateCommandsButton()));
    sltUpdateCommandsButton();

    _schemaButton = new QPushButton(this);
    _schemaButton->setObjectName(QString::fromUtf8("composerSchema"));
    _schemaButton->setCursor(Qt::PointingHandCursor);
    connect(_schemaButton, SIGNAL(clicked()), this, SIGNAL(schemaClicked()));

    _vcsBranch = new QLabel(this);
    _vcsBranch->setObjectName(QString::fromUtf8("composerVcsBranch"));
    _vcsBranch->hide();

    _vcsActions = new QComboBox(this);
    _vcsActions->setObjectName(QString::fromUtf8("composerVcsActions"));
    _vcsActions->setCursor(Qt::PointingHandCursor);
    _vcsActions->setMinimumWidth(148);
    _vcsActions->setFixedHeight(32);
    _vcsActions->hide();
    connect(_vcsActions, SIGNAL(activated(int)), this, SLOT(sltVcsActivated(int)));
    _vcsActions->installEventFilter(this);

    _capsHint = new QLabel(this);
    _capsHint->setObjectName(QString::fromUtf8("composerCapsHint"));
    _capsHint->hide();

    _autoApproveBox = new QCheckBox(this);
    _autoApproveBox->setObjectName(QString::fromUtf8("composerAutoApprove"));
    _autoApproveBox->setCursor(Qt::PointingHandCursor);
    _autoApproveBox->setChecked(AppSettings::instance()->autoApprovePermissions());
    connect(_autoApproveBox, SIGNAL(toggled(bool)),
            this, SLOT(sltAutoApproveToggled(bool)));
    connect(AppSettings::instance(), SIGNAL(displayOptionsChanged()),
            this, SLOT(sltDisplayOptionsChanged()));

    _thinkingButton = new QPushButton(this);
    _thinkingButton->setObjectName(QString::fromUtf8("composerThinking"));
    _thinkingButton->setCursor(Qt::PointingHandCursor);
    connect(_thinkingButton, SIGNAL(clicked()), this, SLOT(sltThinkingClicked()));

    _stopButton = new QPushButton(this);
    _stopButton->setObjectName(QString::fromUtf8("composerStop"));
    _stopButton->setCursor(Qt::PointingHandCursor);
    _stopButton->setEnabled(false);
    connect(_stopButton, SIGNAL(clicked()), this, SIGNAL(stopClicked()));

    _micButton = new QPushButton(this);
    _micButton->setObjectName(QString::fromUtf8("composerMic"));
    _micButton->setFixedSize(36, 36);
    _micButton->setIconSize(QSize(22, 22));
    _micButton->setCursor(Qt::PointingHandCursor);
    connect(_micButton, SIGNAL(clicked()), this, SLOT(sltMicClicked()));

    _sendButton = new QPushButton(this);
    _sendButton->setObjectName(QString::fromUtf8("composerSend"));
    _sendButton->setFixedSize(36, 36);
    _sendButton->setCursor(Qt::PointingHandCursor);
    _sendButton->setText(QString::fromUtf8("↑"));
    connect(_sendButton, SIGNAL(clicked()), this, SIGNAL(sendClicked()));

    retranslateUi();

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setContentsMargins(4, 0, 4, 2);
    toolbar->setSpacing(8);
    toolbar->addWidget(_plusButton, 0, Qt::AlignVCenter);
    toolbar->addWidget(_schemaButton, 0, Qt::AlignVCenter);
    toolbar->addWidget(_vcsBranch, 0, Qt::AlignVCenter);
    toolbar->addWidget(_vcsActions, 0, Qt::AlignVCenter);
    toolbar->addWidget(_commandsButton, 0, Qt::AlignVCenter);
    toolbar->addStretch(1);
    toolbar->addWidget(_thinkingButton, 0, Qt::AlignVCenter);
    toolbar->addWidget(_autoApproveBox, 0, Qt::AlignVCenter);
    toolbar->addWidget(_stopButton, 0, Qt::AlignVCenter);
    toolbar->addWidget(_micButton, 0, Qt::AlignVCenter);
    toolbar->addWidget(_sendButton, 0, Qt::AlignVCenter);
    _toolbarLayout = toolbar;

    QVBoxLayout *field = new QVBoxLayout();
    field->setContentsMargins(0, 0, 0, 0);
    field->setSpacing(0);
    field->addWidget(_editor, 1);
    field->addWidget(_contextMeter);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 10);
    root->setSpacing(6);
    root->addWidget(_attachScroll);
    root->addLayout(field, 1);
    root->addLayout(toolbar);

    applyTheme(QString::fromUtf8("#f3f3f3"), QString::fromUtf8("#f3f3f3"),
               QString::fromUtf8("#222222"), QString::fromUtf8("#d0d0d0"),
               QString::fromUtf8("#888888"), QString::fromUtf8("#222222"));
}

//----------------------------------------------

void ComposerInput::sltCommandsClicked()
{
    QMenu menu(this);
    const QList<ShellWindow *> shells = ShellWindow::sessions();
    foreach (ShellWindow *shell, shells)
    {
        if (!shell)
            continue;
        QAction *act = menu.addAction(shell->windowTitle());
        act->setData(QString::fromUtf8("shell:%1")
                         .arg(QString::number(reinterpret_cast<qulonglong>(shell))));
    }
    if (shells.isEmpty())
        return;
    QAction *chosen = menu.exec(_commandsButton->mapToGlobal(QPoint(0, -menu.sizeHint().height())));
    if (!chosen)
        return;
    const QString actionData = chosen->data().toString();
    if (actionData.startsWith(QString::fromUtf8("shell:")))
    {
        ShellWindow *shell = reinterpret_cast<ShellWindow *>(
            actionData.mid(6).toULongLong());
        if (shell && shell->isLive())
        {
            shell->openTerminal();
        }
    }
}

//----------------------------------------------

void ComposerInput::sltUpdateCommandsButton()
{
    const QList<ShellWindow *> shells = ShellWindow::sessions();
    _commandsButton->setText(QString::fromUtf8("%1").arg(shells.size()));
    _commandsButton->setVisible(!shells.isEmpty());
}

//----------------------------------------------

QPlainTextEdit *ComposerInput::editor() const
{
    return _editor;
}

//----------------------------------------------

QString ComposerInput::text() const
{
    return _editor ? _editor->toPlainText() : QString();
}

//----------------------------------------------

void ComposerInput::clearText()
{
    if (_editor)
        _editor->clear();
}

//----------------------------------------------

void ComposerInput::setDraftText(const QString &text)
{
    if (!_editor)
        return;
    if (_autoTimer)
        _autoTimer->stop();
    AutocompleteProvider::instance()->cancel();
    ComposerEditor *editor = static_cast<ComposerEditor *>(_editor);
    if (editor)
        editor->setGhost(QString());
    hideHistoryList();
    if (_editor->toPlainText() == text)
        return;
    // The switch of the project must not look like typing: the deferred
    // completion, history and cursor handlers stay quiet while the text is
    // replaced, and the caret goes to the end of the restored draft.
    _settingDraft = true;
    const bool signalsWereBlocked = _editor->blockSignals(true);
    _editor->setPlainText(text);
    QTextCursor cursor = _editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    _editor->setTextCursor(cursor);
    _editor->blockSignals(signalsWereBlocked);
    _settingDraft = false;
    updateMinimumHeightFromContents();
}

//----------------------------------------------

void ComposerInput::setPlaceholder(QString text)
{
    if (_editor)
        _editor->setPlaceholderText(text);
}

//----------------------------------------------

void ComposerInput::retranslateUi()
{
    // The placeholder is set by MainWindow::updateComposerState() from the session state.
    if (_plusButton)
        _plusButton->setToolTip(tr("Attach file"));
    if (_schemaButton)
    {
        _schemaButton->setText(tr("Create schema"));
        _schemaButton->setToolTip(tr("Build the required command schema and insert it at the start of the request"));
    }
    if (_vcsBranch)
        _vcsBranch->setToolTip(tr("Current branch"));
    if (_vcsActions)
    {
        _vcsActions->blockSignals(true);
        _vcsActions->clear();
        _vcsActions->addItem(tr("Actions"), QString());
        _vcsActions->addItem(tr("Commit…"), QString::fromUtf8("commit"));
        _vcsActions->addItem(tr("Push"), QString::fromUtf8("push"));
        _vcsActions->addItem(tr("Pull"), QString::fromUtf8("pull"));
        _vcsActions->addItem(tr("Create branch…"), QString::fromUtf8("new_branch"));
        _vcsActions->addItem(tr("Switch branch…"), QString::fromUtf8("switch_branch"));
        _vcsActions->setCurrentIndex(0);
        _vcsActions->blockSignals(false);
        _vcsActions->setToolTip(tr("Repository actions"));
        styleVcsActions();
    }
    if (_autoApproveBox)
    {
        _autoApproveBox->setText(tr("Auto-approve"));
        _autoApproveBox->setToolTip(tr("Approve confirmation requests from models without asking"));
    }
    if (_thinkingButton)
        refreshThinkingButton();
    if (_stopButton)
    {
        _stopButton->setText(tr("Stop"));
        _stopButton->setToolTip(tr("Stop work in all chats"));
    }
    if (_sendButton)
    {
        // The arrow is visual; the accessible name is the localized Send.
        _sendButton->setToolTip(tr("Send"));
        _sendButton->setAccessibleName(tr("Send"));
    }
    updateMicAppearance();
    if (_capsHint)
    {
        const QString cur = _capsHint->text().trimmed();
        if (cur.isEmpty()
            || cur == QString::fromUtf8("Auto")
            || cur == QString::fromUtf8("Auto")
            || cur == QString::fromUtf8("自动"))
            _capsHint->setText(tr("Auto"));
    }
}

//----------------------------------------------

void ComposerInput::setCapsHint(QString text, QString toolTip)
{
    Q_UNUSED(text);
    Q_UNUSED(toolTip);
    if (!_capsHint)
        return;
    _capsHint->clear();
    _capsHint->hide();
}

//----------------------------------------------

void ComposerInput::setAttachments(const QStringList &relativePaths,
                                   const QList<QPixmap> &thumbs)
{
    rebuildChips(relativePaths, thumbs);
}

//----------------------------------------------

void ComposerInput::setSendEnabled(bool on)
{
    if (_sendButton)
        _sendButton->setEnabled(on);
}

//----------------------------------------------

void ComposerInput::setStopEnabled(bool on)
{
    if (_stopButton)
        _stopButton->setEnabled(on);
}

//----------------------------------------------

bool ComposerInput::isSendEnabled() const
{
    return _sendButton && _sendButton->isEnabled();
}

//----------------------------------------------

void ComposerInput::setComposerEnabled(bool on)
{
    if (!on)
        commitSpeech();
    _composerEnabled = on;
    setEnabled(on);
    if (_editor)
        _editor->setEnabled(on);
    if (_plusButton)
        _plusButton->setEnabled(on);
    if (!on)
        closeThinkingPopup();
    if (_thinkingButton)
        _thinkingButton->setEnabled(on && _thinkingSupported);
}

//----------------------------------------------

void ComposerInput::setSchemaAvailable(bool on)
{
    if (_schemaButton)
        _schemaButton->setVisible(on);
}

//----------------------------------------------

void ComposerInput::setThinkingAvailable(bool on)
{
    _thinkingSupported = on;
    if (!on)
        closeThinkingPopup();
    refreshThinkingButton();
}

//----------------------------------------------

void ComposerInput::setVersionControl(bool visible, QString branch, bool enabled)
{
    if (_vcsBranch)
    {
        QString shown = branch.trimmed();
        if (shown.isEmpty())
            shown = QString::fromUtf8("HEAD");
        const QFontMetrics metrics(_vcsBranch->font());
        _vcsBranch->setText(metrics.elidedText(shown, Qt::ElideMiddle, 160));
        _vcsBranch->setToolTip(tr("Current branch") + QLatin1Char('\n') + shown);
        _vcsBranch->setVisible(visible);
    }
    if (_vcsActions)
    {
        _vcsActions->setVisible(visible);
        _vcsActions->setEnabled(enabled);
    }
}

//----------------------------------------------

void ComposerInput::sltVcsActivated(int index)
{
    if (!_vcsActions || index <= 0)
        return;
    const QString id = _vcsActions->itemData(index).toString();
    _vcsActions->blockSignals(true);
    _vcsActions->setCurrentIndex(0);
    _vcsActions->blockSignals(false);
    if (!id.isEmpty())
        emit vcsActionRequested(id);
}

//----------------------------------------------

void ComposerInput::setReadOnly(bool on)
{
    if (_editor)
        _editor->setReadOnly(on);
}

//----------------------------------------------

void ComposerInput::setContextUsage(int usedTokens, int limitTokens, bool visible)
{
    _contextUsed = qMax(0, usedTokens);
    _contextLimit = qMax(0, limitTokens);
    _contextVisible = visible;
    refreshContextMeter();
}

//----------------------------------------------

void ComposerInput::refreshContextMeter()
{
    if (!_contextMeter)
        return;
    _contextMeter->setVisible(_contextVisible);
    updateMinimumHeightFromContents();
    if (!_contextVisible)
        return;

    int percent = 0;
    if (_contextLimit <= 0)
        _contextMeter->setValue(0);
    else
    {
        const int permille = (int)qBound(qint64(0),
                                        qint64(_contextUsed) * 1000 / qint64(_contextLimit),
                                        qint64(1000));
        percent = (permille + 5) / 10;
        _contextMeter->setValue(permille);
    }

    QString chunk = QString::fromUtf8("#26a69a");
    if (percent >= 90)
        chunk = QString::fromUtf8("#e53935");
    else if (percent >= 75)
        chunk = QString::fromUtf8("#fb8c00");
    else if (percent >= 60)
        chunk = QString::fromUtf8("#fdd835");
    const QString track = AppSettings::instance()->isLightTheme()
                          ? QString::fromUtf8("#dadada")
                          : QString::fromUtf8("#5a5a5a");
    _contextMeter->setStyleSheet(
        QString::fromUtf8("QProgressBar#composerContext { background:%2; border:none;"
                          " border-radius:2px; min-height:4px; max-height:4px; }"
                          "QProgressBar#composerContext::chunk { background:%1;"
                          " border-radius:2px; }")
        .arg(chunk, track));
}

//----------------------------------------------

static void composerApplySelectionPalette(QWidget *widget, const QColor &background,
                                          const QColor &foreground);
static QColor composerSelectionText(const QColor &background);

void ComposerInput::applyTheme(QString panel, QString input, QString text, QString border,
                               QString muted, QString accent)
{
    // The list of the history is a child of the window, not of this frame, so
    // it carries its own copy of the colors and is painted from them.
    _themePanel = panel;
    _themeInput = input;
    _themeText = text;
    _themeBorder = border;
    _themeMuted = muted;
    _themeAccent = accent;
    // hover is derived below
    // hover is derived from the fill color below
    // A hover built from the muted text color turns almost white on a dark
    // theme and washes the button out; derive it from the fill instead.
    const QString hover = AppSettings::instance()->isLightTheme()
                              ? QColor(muted).lighter(170).darker(105).name()
                              : QColor(input).lighter(155).name();
    const QString accentHover = QColor(accent).lighter(115).name();
    // The editor and the history list select with the accent of the theme in
    // both themes; the text on it follows the contrast rule below.
    const QColor selectionBackground(accent);
    const QColor selectionForeground = composerSelectionText(selectionBackground);
    const QString editorSelection =
        QString::fromUtf8("selection-background-color:%1; selection-color:%2;")
            .arg(selectionBackground.name(), selectionForeground.name());
    setStyleSheet(QString::fromUtf8(
        "QFrame#composerInput {"
        "  background:%1; border:1px solid %2; border-radius:16px; }"
        "QScrollArea#composerAttachScroll,"
        "QScrollArea#composerAttachScroll > QWidget > QWidget,"
        "QWidget#composerAttachHost {"
        "  background:%1; border:none; }"
        "QPlainTextEdit#composerEditor {"
        "  background:%1; color:%3; border:none; padding:4px 6px;"
        "  %EDITORSEL% }"
        "QLabel#composerCapsHint { color:%5; background:transparent; border:none; }"
        "QToolButton#composerPlus {"
        "  background:%1; color:%3; border:1px solid %2; border-radius:16px;"
        "  font-size:18px; font-weight:bold; padding:0; }"
        "QToolButton#composerPlus:hover { background:%6; }"
        "QToolButton#composerPlus:disabled { color:%5; }"
        "QPushButton#composerSchema {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:4px 10px; }"
        "QPushButton#composerSchema:hover { background:%6; }"
        "QPushButton#composerSchema:disabled { color:%5; border-color:%5; }"
        "QToolButton#composerCommands {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:0 8px; }"
        "QToolButton#composerCommands:hover { background:%6; }"
        "QToolButton#composerCommands:disabled { color:%5; border-color:%5; }"
        "QLabel#composerVcsBranch {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:4px 10px; }"
        "QComboBox#composerVcsActions {"
        "  background:%1; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:2px 8px; }"
        "QComboBox#composerVcsActions:hover { background:%6; }"
        "QComboBox#composerVcsActions:disabled { color:%5; }"
        "QComboBox#composerVcsActions::drop-down { border:none; width:16px; }"
        "QPushButton#composerSend {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:18px;"
        "  font-size:16px; font-weight:bold; padding:0; }"
        "QPushButton#composerSend:hover { background:%6; }"
        "QPushButton#composerSend:disabled { color:%5; border-color:%5; }"
        "QPushButton#composerMic {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:18px;"
        "  padding:0; }"
        "QPushButton#composerMic:hover { background:%6; }"
        "QPushButton#composerMic:disabled { color:%5; border-color:%5; }"
        "QPushButton#composerMic[listening=\"true\"] {"
        "  background:%4; border:none; }"
        "QCheckBox#composerAutoApprove {"
        "  background:transparent; color:%3; spacing:6px; }"
        "QPushButton#composerThinking {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:3px 10px; }"
        "QPushButton#composerThinking:hover { background:%6; }"
        "QPushButton#composerThinking:disabled { color:%5; border-color:%5; }"
        "QPushButton#composerStop {"
        "  background:transparent; color:%3; border:1px solid %2; border-radius:12px;"
        "  padding:4px 10px; }"
        "QPushButton#composerStop:hover { background:%6; }"
        "QPushButton#composerStop:disabled { color:%5; border-color:%5; }"
        "QFrame#composerChip { background:transparent; border:none; }")
                      .arg(input, border, text, accent, muted, hover, accentHover)
                      .replace(QString::fromUtf8("%EDITORSEL%"), editorSelection));
    composerApplySelectionPalette(_editor, selectionBackground,
                                  selectionForeground);
    composerApplySelectionPalette(this, selectionBackground,
                                  selectionForeground);
    _micIdleColor = text;
    _micLiveColor = input;
    updateMicAppearance();
    refreshContextMeter();
    // Chips use the input-field fill so the attachment strip does not stand out.
    setProperty("chipFill", input);
    if (_thinkingPopup)
        static_cast<ThinkingPopup *>(_thinkingPopup)->setTheme(_themePanel, _themeBorder,
                                                              _themeAccent, _themeMuted);
    styleHistoryPanel();
    styleVcsActions();
    updateMinimumHeightFromContents();
    update();
}

//----------------------------------------------

void ComposerInput::sltAutoApproveToggled(bool checked)
{
    AppSettings::instance()->setAutoApprovePermissions(checked);
}

//----------------------------------------------

void ComposerInput::sltThinkingClicked()
{
    if (!_thinkingSupported || !_composerEnabled)
        return;
    if (_thinkingPopup)
    {
        const bool visible = _thinkingPopup->isVisible();
        closeThinkingPopup();
        if (visible)
            return;
    }
    const ThinkingLevel level = AppSettings::instance()->thinkingLevel();
    QStringList levelNames;
    for (int i = 0; i < 5; ++i)
        levelNames << thinkingLevelName((ThinkingLevel)i);
    ThinkingPopup *popup = new ThinkingPopup(
        this, (int)level, _themePanel, _themeBorder, _themeAccent, _themeMuted,
        levelNames,
        [this](int value) { applyThinkingLevel((ThinkingLevel)value); },
        [this]() { closeThinkingPopup(); });
    _thinkingPopup = popup;
    popup->adjustSize();
    const QPoint pos = _thinkingButton->mapToGlobal(QPoint(0, 0));
    int x = pos.x() + _thinkingButton->width() / 2 - popup->width() / 2;
    int y = pos.y() - popup->height() - 6;
    const QRect screen = QApplication::desktop()->availableGeometry(_thinkingButton);
    if (y < screen.top())
        y = pos.y() + _thinkingButton->height() + 6;
    x = qBound(screen.left(), x, qMax(screen.left(), screen.right() - popup->width()));
    popup->move(x, y);
    popup->show();
    popup->raise();
    popup->focusSlider();
}

//----------------------------------------------

void ComposerInput::closeThinkingPopup()
{
    if (!_thinkingPopup)
        return;
    QWidget *popup = _thinkingPopup;
    _thinkingPopup = 0;
    popup->hide();
    popup->deleteLater();
}

//----------------------------------------------

QString ComposerInput::thinkingLevelName(ThinkingLevel level) const
{
    switch (level)
    {
    case ThinkingOff:    return tr("Off");
    case ThinkingLow:    return tr("Low");
    case ThinkingMedium: return tr("Medium");
    case ThinkingHigh:   return tr("High");
    case ThinkingMax:    return tr("Max");
    }
    return tr("Medium");
}

//----------------------------------------------

void ComposerInput::applyThinkingLevel(ThinkingLevel level)
{
    AppSettings::instance()->setThinkingLevel(level);
    refreshThinkingButton();
}

//----------------------------------------------

void ComposerInput::refreshThinkingButton()
{
    if (!_thinkingButton)
        return;
    const ThinkingLevel level = AppSettings::instance()->thinkingLevel();
    const QString name = _thinkingSupported ? thinkingLevelName(level)
                                           : thinkingLevelName(ThinkingOff);
    _thinkingButton->setText(name);
    _thinkingButton->setAccessibleName(name);
    _thinkingButton->setEnabled(_composerEnabled && _thinkingSupported);
    if (_thinkingSupported)
        _thinkingButton->setToolTip(tr("Thinking level: %1").arg(name));
    else
        _thinkingButton->setToolTip(tr("This model does not support thinking level control"));
}

//----------------------------------------------

void ComposerInput::sltDisplayOptionsChanged()
{
    if (_autoApproveBox)
    {
        const bool on = AppSettings::instance()->autoApprovePermissions();
        if (_autoApproveBox->isChecked() != on)
        {
            _autoApproveBox->blockSignals(true);
            _autoApproveBox->setChecked(on);
            _autoApproveBox->blockSignals(false);
        }
    }
    refreshThinkingButton();
}

//----------------------------------------------

void ComposerInput::rebuildChips(const QStringList &relativePaths,
                                 const QList<QPixmap> &thumbs)
{
    if (!_attachLayout || !_attachHost)
        return;

    while (QLayoutItem *item = _attachLayout->takeAt(0))
    {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    for (int i = 0; i < relativePaths.size(); ++i)
    {
        QPixmap thumb;
        if (i < thumbs.size())
            thumb = thumbs.at(i);
        AttachmentChip *chip = new AttachmentChip(this, i, relativePaths.at(i), thumb,
                                                  _attachHost);
        connect(chip->removeButton(), SIGNAL(clicked()), this, SLOT(sltRemoveChip()));
        _attachLayout->addWidget(chip, 0, Qt::AlignLeft | Qt::AlignVCenter);
    }
    _attachLayout->addStretch();
    _attachmentPaths = relativePaths;
    // The attachments changed: the list of the history is no longer in place.
    hideHistoryList();
    updateAttachStripVisible();
}

//----------------------------------------------

void ComposerInput::activateAttachment(int index)
{
    if (index < 0 || index >= _attachmentPaths.size())
        return;
    emit attachmentOpenRequested(_attachmentPaths.at(index));
}

//----------------------------------------------

void ComposerInput::updateAttachStripVisible()
{
    if (!_attachScroll || !_attachLayout)
        return;
    const bool has = _attachLayout->count() > 1; // the stretch is always there
    _attachScroll->setVisible(has);
    updateMinimumHeightFromContents();
}

//----------------------------------------------

int ComposerInput::editorMinimumHeight() const
{
    if (!_editor)
        return 36;
    // One visual line of text: the line spacing of the editor font, the
    // document margins around the text and the padding of the
    // "QPlainTextEdit#composerEditor" rule in applyTheme (4 px top and bottom).
    int height = _editor->fontMetrics().lineSpacing();
    if (_editor->document())
        height += qRound(_editor->document()->documentMargin() * 2.0);
    height += 8; // applyTheme: padding:4px 6px
    height += _editor->frameWidth() * 2;
    return qMax(36, height);
}

//----------------------------------------------

int ComposerInput::computedMinimumHeight() const
{
    int height = 0;
    QLayout *root = layout();
    int spacing = 6;
    if (root)
    {
        const QMargins margins = root->contentsMargins();
        height += margins.top() + margins.bottom();
        if (root->spacing() >= 0)
            spacing = root->spacing();
    }
    else
        height += 12 + 10;

    int sections = 2; // the field (editor + optional context meter) and the toolbar
    if (_attachScroll && !_attachScroll->isHidden())
    {
        height += qMax(_attachScroll->minimumHeight(),
                       _attachScroll->sizeHint().height());
        ++sections;
    }

    height += editorMinimumHeight();
    if (_contextMeter && !_contextMeter->isHidden())
        height += qMax(0, _contextMeter->minimumHeight());

    int toolbarHeight = 38;
    if (_toolbarLayout)
        toolbarHeight = _toolbarLayout->minimumSize().height();
    height += qMax(0, toolbarHeight);
    height += spacing * (sections - 1);
    return qMax(0, height);
}

//----------------------------------------------

QSize ComposerInput::minimumSizeHint() const
{
    QSize hint = QFrame::minimumSizeHint();
    const int wanted = computedMinimumHeight();
    if (hint.height() < wanted)
        hint.setHeight(wanted);
    return hint;
}

//----------------------------------------------

void ComposerInput::updateMinimumHeightFromContents()
{
    if (_editor)
    {
        const int editorMin = editorMinimumHeight();
        if (_editor->minimumHeight() != editorMin)
            _editor->setMinimumHeight(editorMin);
    }
    const int wanted = computedMinimumHeight();
    if (minimumHeight() != wanted)
        setMinimumHeight(wanted);
    updateGeometry();
}

//----------------------------------------------

void ComposerInput::sltRemoveChip()
{
    QToolButton *btn = qobject_cast<QToolButton *>(sender());
    if (!btn)
        return;
    const int index = btn->property("chipIndex").toInt();
    emit removeAttachmentRequested(index);
}

//----------------------------------------------

bool ComposerInput::handlePasteMime(const QMimeData *mime)
{
    if (!mime || !isEnabled() || (_editor && _editor->isReadOnly()))
        return false;
    // Anything pasted into the field closes the list of the history.
    hideHistoryList();

    QStringList files;
    if (mime->hasUrls())
    {
        foreach (const QUrl &url, mime->urls())
        {
            if (!url.isLocalFile())
                continue;
            const QString path = QFileInfo(url.toLocalFile()).absoluteFilePath();
            if (QFileInfo(path).isFile() && !files.contains(path))
                files.append(path);
        }
    }
    if (!files.isEmpty())
    {
        emit filesDropped(files);
        return true;
    }

    QImage image;
    if (mime->hasImage())
    {
        image = qvariant_cast<QImage>(mime->imageData());
        if (image.isNull())
        {
            const QClipboard *clip = QApplication::clipboard();
            if (clip)
                image = clip->image();
        }
    }
    const bool hasImage = !image.isNull() && image.width() > 0 && image.height() > 0;

    QString text;
    if (mime->hasText())
        text = mime->text();
    const QString trimmed = text.trimmed();
    const int lines = trimmed.isEmpty() ? 0 : trimmed.count(QChar('\n')) + 1;
    const bool longText = !trimmed.isEmpty()
                           && (trimmed.size() >= kPasteAsFileChars
                               || lines >= kPasteAsFileLines);

    QString imagePath;
    QString textPath;
    if (hasImage)
    {
        const QString path = QDir(QDir::tempPath()).filePath(
            QString::fromUtf8("screenshot.png"));
        if (image.save(path, "PNG"))
            imagePath = path;
    }
    if (longText)
        textPath = writeTempPasteFile(QString::fromUtf8("pasted.txt"), text.toUtf8());

    if (imagePath.isEmpty() && textPath.isEmpty())
    {
        if (hasImage)
        {
            emit pasteHint(tr("Failed to save the clipboard attachment."), true);
            return true;
        }
        return false;
    }

    QStringList temps;
    if (!imagePath.isEmpty())
        temps.append(imagePath);
    if (!textPath.isEmpty())
        temps.append(textPath);
    emit filesDropped(temps);
    if (!imagePath.isEmpty() && !textPath.isEmpty())
        emit pasteHint(tr("The screenshot and the long text were attached as files."), false);
    else if (!imagePath.isEmpty())
        emit pasteHint(tr("The clipboard screenshot was attached."), false);
    else
        emit pasteHint(tr("The long text was attached as a file."), false);
    foreach (const QString &path, temps)
        QFile::remove(path);

    if (!imagePath.isEmpty() && textPath.isEmpty() && !trimmed.isEmpty() && _editor)
        _editor->insertPlainText(text);
    return true;
}

//----------------------------------------------

bool ComposerInput::acceptDrop(const QMimeData *mime) const
{
    if (!mime || !isEnabled())
        return false;
    return !absolutePathsFromMime(mime).isEmpty();
}

//----------------------------------------------

QStringList ComposerInput::absolutePathsFromMime(const QMimeData *mime) const
{
    QStringList out;
    if (!mime)
        return out;
    if (mime->hasUrls())
    {
        foreach (const QUrl &url, mime->urls())
        {
            if (!url.isLocalFile())
                continue;
            const QString path = QFileInfo(url.toLocalFile()).absoluteFilePath();
            if (QFileInfo(path).isFile() && !out.contains(path))
                out.append(path);
        }
    }
    // Some sources, including text from Explorer, provide only paths as a string.
    if (out.isEmpty() && mime->hasText())
    {
        const QStringList lines = mime->text().split(QRegExp(QString::fromUtf8("[\\r\\n]+")),
                                                     QString::SkipEmptyParts);
        foreach (QString line, lines)
        {
            line = line.trimmed();
            if (line.startsWith(QString::fromUtf8("file:///"), Qt::CaseInsensitive))
                line = QUrl(line).toLocalFile();
            line.replace(QChar('"'), QString());
            const QString path = QFileInfo(line).absoluteFilePath();
            if (QFileInfo(path).isFile() && !out.contains(path))
                out.append(path);
        }
    }
    return out;
}

//----------------------------------------------

void ComposerInput::setDropHighlight(bool on)
{
    if (_dropHighlight == on)
        return;
    _dropHighlight = on;
    update();
}

//----------------------------------------------

bool ComposerInput::handleChildDrag(QEvent *event)
{
    if (!event)
        return false;
    if (event->type() == QEvent::DragEnter)
    {
        QDragEnterEvent *e = static_cast<QDragEnterEvent *>(event);
        if (acceptDrop(e->mimeData()))
        {
            e->acceptProposedAction();
            setDropHighlight(true);
            return true;
        }
    }
    else if (event->type() == QEvent::DragMove)
    {
        QDragMoveEvent *e = static_cast<QDragMoveEvent *>(event);
        if (acceptDrop(e->mimeData()))
        {
            e->acceptProposedAction();
            setDropHighlight(true);
            return true;
        }
    }
    else if (event->type() == QEvent::DragLeave)
    {
        setDropHighlight(false);
        event->accept();
        return true;
    }
    else if (event->type() == QEvent::Drop)
    {
        QDropEvent *e = static_cast<QDropEvent *>(event);
        setDropHighlight(false);
        if (acceptDrop(e->mimeData()))
        {
            const QStringList paths = absolutePathsFromMime(e->mimeData());
            e->acceptProposedAction();
            if (!paths.isEmpty())
                emit filesDropped(paths);
            return true;
        }
    }
    return false;
}

//----------------------------------------------

bool ComposerInput::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == _vcsActions && event && event->type() == QEvent::Wheel)
        return true;
    if (watched == _editor || (_editor && watched == _editor->viewport()))
    {
        if (handleChildDrag(event))
            return true;
        if (event && event->type() == QEvent::KeyPress && watched == _editor
            && historyKeyPressed(static_cast<QKeyEvent *>(event)))
            return true;
        if (event && event->type() == QEvent::MouseButtonPress)
            hideHistoryList();   // a click in the field drops the list
    }
    return QFrame::eventFilter(watched, event);
}

//----------------------------------------------

void ComposerInput::mousePressEvent(QMouseEvent *event)
{
    hideHistoryList();
    QFrame::mousePressEvent(event);
}

//----------------------------------------------

void ComposerInput::hideEvent(QHideEvent *event)
{
    hideHistoryList();
    QFrame::hideEvent(event);
}

//----------------------------------------------

void ComposerInput::changeEvent(QEvent *event)
{
    QFrame::changeEvent(event);
    if (event && (event->type() == QEvent::FontChange
                  || event->type() == QEvent::StyleChange))
        updateMinimumHeightFromContents();
}

//----------------------------------------------

void ComposerInput::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    positionHistoryPanel();
    if (isHistoryListVisible())
        fillHistoryPanel();
}

//----------------------------------------------

void ComposerInput::moveEvent(QMoveEvent *event)
{
    QFrame::moveEvent(event);
    positionHistoryPanel();
}

//----------------------------------------------

void ComposerInput::sltComposerContentsChanged()
{
    if (_settingDraft)
        return;
    // The hint moved into the field by Tab is not typing: the ghost and the
    // delay timer must stay as they are.
    ComposerEditor *hintEditor = static_cast<ComposerEditor *>(_editor);
    if (hintEditor && hintEditor->isHintInserting())
        return;
    // Typing, pasting, dropping and voice input all end here.
    hideHistoryList();
    scheduleAutocomplete();
}

void ComposerInput::sltComposerCursorMoved()
{
    if (_settingDraft)
        return;
    // The hint follows the caret: a moved caret (arrows, Home, End, a click)
    // leaves it behind. The insert of the hint moves the caret itself, so that
    // one is skipped.
    ComposerEditor *editor = static_cast<ComposerEditor *>(_editor);
    if (!editor || editor->isHintInserting())
        return;
    if (!editor->ghost().isEmpty())
        editor->setGhost(QString());
}

//----------------------------------------------
// Autocomplete: a ghost continuation of the request after the cursor.

void ComposerInput::setAutocompleteContext(const QString &context)
{
    _autoContext = context.trimmed();
}

void ComposerInput::refreshAutocompleteSettings()
{
    scheduleAutocomplete();
}

void ComposerInput::scheduleAutocomplete()
{
    ComposerEditor *editor = static_cast<ComposerEditor *>(_editor);
    if (editor)
        editor->setGhost(QString());
    AutocompleteProvider *provider = AutocompleteProvider::instance();
    provider->cancel();
    if (!_autoTimer)
        return;
    _autoTimer->stop();
    if (!editor || editor->isReadOnly())
        return;
    if (!provider->enabled())
        return;
    // The server of a local profile starts on the first key press rather than on
    // the first request: the weights load while the user is still typing.
    provider->warmUp();
    const QString typed = _editor->toPlainText();
    if (typed.trimmed().isEmpty())
        return;
    // The hint follows the caret: only the text before it is continued.
    const QTextCursor cursor = _editor->textCursor();
    if (!cursor.atEnd())
        return;
    _autoTimer->start(AppSettings::instance()->autocompleteDelayMs());
}

void ComposerInput::sltAutoTimeout()
{
    ComposerEditor *editor = static_cast<ComposerEditor *>(_editor);
    if (!editor || editor->isReadOnly())
        return;
    const QString typed = _editor->toPlainText();
    if (typed.trimmed().isEmpty())
        return;
    AutocompleteProvider *provider = AutocompleteProvider::instance();
    if (!provider->enabled())
        return;
    // The text before the cursor completes: a long draft keeps only its tail.
    QString before = typed;
    if (before.size() > 1500)
        before = before.right(1500);
    provider->request(_autoContext, before, AppSettings::instance()->autocompleteMaxTokens());
}

void ComposerInput::sltAutoCompleted(QString suggestion)
{
    ComposerEditor *editor = static_cast<ComposerEditor *>(_editor);
    if (!editor || editor->isReadOnly())
        return;
    editor->setGhost(suggestion);
}

//----------------------------------------------
// History of the sent requests: a panel above the field.

QWidget *ComposerInput::historyHost() const
{
    // The composer can live inside a QSplitter now. A QSplitter adopts every
    // direct child widget as one of its panes, so the list cannot be a child of
    // the splitter (or of one of its panes): climb to the first ancestor
    // outside the splitter and keep the list there, above the field.
    QWidget *host = parentWidget();
    while (host && (qobject_cast<QSplitter *>(host)
                    || qobject_cast<QSplitter *>(host->parentWidget())))
        host = host->parentWidget();
    if (!host)
    {
        QWidget *w = window();
        if (w && !qobject_cast<QSplitter *>(w))
            host = w;
    }
    if (!host)
        host = const_cast<ComposerInput *>(this);
    return host;
}

//----------------------------------------------

void ComposerInput::ensureHistoryPanel()
{
    QWidget *host = historyHost();
    if (_historyPanel && _historyPanel->parentWidget() != host)
        _historyPanel->setParent(host);
    if (_historyPanel)
        return;
    _historyPanel = new QListWidget(host);
    _historyPanel->setObjectName(QString::fromUtf8("composerHistory"));
    _historyPanel->setFrameShape(QFrame::NoFrame);
    _historyPanel->setSelectionMode(QAbstractItemView::SingleSelection);
    _historyPanel->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _historyPanel->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _historyPanel->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    // The keyboard belongs to the field: the panel only shows and moves its row.
    _historyPanel->setFocusPolicy(Qt::NoFocus);
    _historyPanel->hide();
    connect(_historyPanel, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
                if (item)
                    applyHistoryEntry(_historyPanel->row(item));
            });
    styleHistoryPanel();
}

//----------------------------------------------

/**
 * Text colour on the selection background of the history list: the theme colour
 * that contrasts with it. A light background takes the darker of the two theme
 * colours, a dark one the lighter — the same rule the lists of the help window
 * use, so the highlighted request stays readable in any theme.
 */
static QColor composerSelectionText(const QColor &background)
{
    AppSettings *s = AppSettings::instance();
    const QColor text = s->textColor();
    const QColor window = s->windowColor();
    return background.lightness() >= 128
               ? (text.lightness() <= window.lightness() ? text : window)
               : (text.lightness() >= window.lightness() ? text : window);
}

//----------------------------------------------

static void composerApplySelectionPalette(QWidget *widget, const QColor &background,
                                          const QColor &foreground)
{
    if (!widget)
        return;
    QPalette palette = widget->palette();
    palette.setColor(QPalette::Highlight, background);
    palette.setColor(QPalette::HighlightedText, foreground);
    palette.setColor(QPalette::Inactive, QPalette::Highlight, background);
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText, foreground);
    widget->setPalette(palette);
    if (QAbstractScrollArea *area = qobject_cast<QAbstractScrollArea *>(widget))
    {
        if (area->viewport())
            area->viewport()->setPalette(palette);
    }
}

//----------------------------------------------

/**
 * The list that drops down from the "Actions" combo of the field.
 *
 * The list is a child of the combo and has no rules of its own: the height of
 * its rows is measured with the font of the combo, while the rows themselves
 * are painted with the font the list got when it was created. After the
 * interface font was changed those two fonts differ, and the rows become
 * shorter than the text in them — the items touch and the text is clipped.
 * Here both fonts are made equal, a row takes the height of the font of the
 * menu plus 6 px above and below, and the chosen row takes the accent of the
 * theme with a contrasting text — the same colours the other lists of the
 * program have.
 */
void ComposerInput::styleVcsActions()
{
    if (!_vcsActions)
        return;
    QAbstractItemView *view = _vcsActions->view();
    if (!view)
        return;
    if (view->font() != _vcsActions->font())
        view->setFont(_vcsActions->font());
    const QFontMetrics metrics(view->font());
    // A row of the dropped list is only as high as the font itself, and the
    // padding of "::item" in a style sheet does not change that (checked on
    // Qt 5.9: the row stays fontMetrics().height()). So the height of a row is
    // given to every item as its size hint: the height of the font plus 6 px
    // above and below the text, and a glyph with a descender never reaches the
    // row below it.
    const int rowHeight = metrics.height() + 12;
    for (int i = 0; i < _vcsActions->count(); ++i)
        _vcsActions->setItemData(i, QSize(0, rowHeight), Qt::SizeHintRole);
    const QString hover = AppSettings::instance()->isLightTheme()
                              ? QColor(_themeMuted).lighter(170).darker(105).name()
                              : QColor(_themeInput).lighter(155).name();
    AppSettings *settings = AppSettings::instance();
    const QColor selBg = _themeAccent.isEmpty() ? settings->accentColor()
                                                : QColor(_themeAccent);
    const QColor selText = composerSelectionText(selBg);
    view->setStyleSheet(QString::fromUtf8(
        "QAbstractItemView {"
        "  background:%1; color:%3; border:1px solid %2; border-radius:8px;"
        "  padding:4px; outline:none; }"
        "QAbstractItemView::item { border-radius:6px; }"
        "QAbstractItemView::item:selected { background:%4; color:%5; }"
        "QAbstractItemView::item:hover { background:%6; }")
        .arg(_themePanel, _themeBorder, _themeText, selBg.name(),
             selText.name(), hover));
    // The palette carries the same selection colours: even a path that ignores
    // the style sheet cannot fall back to the system highlight.
    QPalette viewPalette = view->palette();
    viewPalette.setColor(QPalette::Highlight, selBg);
    viewPalette.setColor(QPalette::HighlightedText, selText);
    viewPalette.setColor(QPalette::Inactive, QPalette::Highlight, selBg);
    viewPalette.setColor(QPalette::Inactive, QPalette::HighlightedText, selText);
    view->setPalette(viewPalette);
    if (view->viewport())
        view->viewport()->setPalette(viewPalette);
}

//----------------------------------------------

void ComposerInput::styleHistoryPanel()
{
    if (!_historyPanel)
        return;
    const QString hover = AppSettings::instance()->isLightTheme()
                              ? QColor(_themeMuted).lighter(170).darker(105).name()
                              : QColor(_themeInput).lighter(155).name();
    // The selected row is the accent of the theme with a contrasting text: the
    // same colours go into the style sheet and into the palette, so the row is
    // readable in a dark and in a light theme and does not depend on the
    // selection colours inherited from the main window.
    AppSettings *settings = AppSettings::instance();
    const QColor selBg = _themeAccent.isEmpty() ? settings->accentColor()
                                                : QColor(_themeAccent);
    const QColor selText = composerSelectionText(selBg);
    _historyPanel->setStyleSheet(QString::fromUtf8(
        "QListWidget#composerHistory {"
        "  background:%1; color:%3; border:1px solid %2; border-radius:10px;"
        "  padding:4px; outline:none; }"
        "QListWidget#composerHistory::item { padding:5px 8px; border-radius:6px; }"
        // The two-part selector keeps this rule above the inherited
        // "QListWidget::item:selected" of the main window (selectionColor).
        "QMainWindow QListWidget#composerHistory::item:selected {"
        "  background:%4; color:%6; }"
        "QListWidget#composerHistory::item:hover { background:%5; }")
        .arg(_themePanel, _themeBorder, _themeText, selBg.name(), hover,
             selText.name()));
    // The palette carries the same selection colours: even a path that ignores
    // the style sheet cannot fall back to the system highlight.
    QPalette panelPalette = _historyPanel->palette();
    panelPalette.setColor(QPalette::Highlight, selBg);
    panelPalette.setColor(QPalette::HighlightedText, selText);
    panelPalette.setColor(QPalette::Inactive, QPalette::Highlight, selBg);
    panelPalette.setColor(QPalette::Inactive, QPalette::HighlightedText, selText);
    _historyPanel->setPalette(panelPalette);
    if (_historyPanel->viewport())
        _historyPanel->viewport()->setPalette(panelPalette);
}

//----------------------------------------------

void ComposerInput::positionHistoryPanel()
{
    if (!_historyPanel || !_historyPanel->isVisible())
        return;
    QWidget *host = historyHost();
    if (!host)
        return;
    if (_historyPanel->parentWidget() != host)
    {
        _historyPanel->setParent(host);
        _historyPanel->show();
    }
    const QPoint corner = mapTo(host, QPoint(0, 0));
    const int margin = 12;
    const int panelWidth = qMax(160, width() - 2 * margin);
    const int rowHeight = qMax(16, _historyRowHeight);
    const int wanted = _historyPanel->count() * rowHeight + 12;
    // The list opens above the field and never moves below it. If there is less
    // room above than the list wants, its height is limited to the free space
    // between the top of the parent and the composer.
    const int freeAbove = qMax(0, corner.y() - 8);
    const int panelHeight = qMin(wanted, freeAbove);
    const int panelY = qMax(0, corner.y() - panelHeight - 4);
    _historyPanel->setGeometry(corner.x() + margin, panelY,
                               panelWidth, panelHeight);
    _historyPanel->raise();
}

//----------------------------------------------

void ComposerInput::fillHistoryPanel()
{
    if (!_historyPanel)
        return;
    const QFontMetrics metrics(_historyPanel->font());
    const int textWidth = qMax(80, _historyPanel->width() - 30);
    for (int i = 0; i < _historyPanel->count() && i < _historyItems.size(); ++i)
    {
        QListWidgetItem *item = _historyPanel->item(i);
        if (!item)
            continue;
        const RequestHistoryItem &entry = _historyItems.at(i);
        QString shown = entry.text.simplified();
        if (shown.isEmpty())
            shown = tr("Request with attachments");
        else if (!entry.attachments.isEmpty())
            shown += QString::fromUtf8("  ·  ") + tr("%1 files").arg(entry.attachments.size());
        item->setText(metrics.elidedText(shown, Qt::ElideRight, textWidth));
    }
}

//----------------------------------------------

bool ComposerInput::isHistoryListVisible() const
{
    return _historyPanel && _historyPanel->isVisible();
}

//----------------------------------------------

bool ComposerInput::isHistoryListShown() const
{
    return isHistoryListVisible();
}

//----------------------------------------------

bool ComposerInput::showHistoryList()
{
    if (!_editor)
        return false;
    _historyItems = RequestHistory::items();
    if (_historyItems.isEmpty())
        return false;
    ensureHistoryPanel();
    if (!_historyPanel)
        return false;
    _historyRowHeight = _historyPanel->fontMetrics().height() + 12;
    _historyPanel->clear();
    for (int i = 0; i < _historyItems.size(); ++i)
    {
        QListWidgetItem *item = new QListWidgetItem(_historyPanel);
        item->setSizeHint(QSize(0, _historyRowHeight));
        item->setToolTip(_historyItems.at(i).text);
    }
    // The newest request is the last row and is selected at once.
    _historyIndex = _historyItems.size() - 1;
    _historyPanel->show();
    positionHistoryPanel();
    fillHistoryPanel();
    _historyPanel->raise();
    _historyPanel->setCurrentRow(_historyIndex);
    return true;
}

//----------------------------------------------

void ComposerInput::hideHistoryList()
{
    if (_historyPanel)
        _historyPanel->hide();
    _historyIndex = -1;
}

//----------------------------------------------

void ComposerInput::moveHistorySelection(int delta)
{
    if (!_historyPanel)
        return;
    const int count = _historyItems.size();
    if (count <= 0)
        return;
    const int next = qBound(0, _historyIndex + delta, count - 1);
    if (next == _historyIndex)
        return;
    _historyIndex = next;
    _historyPanel->setCurrentRow(_historyIndex);
    if (QListWidgetItem *item = _historyPanel->item(_historyIndex))
        _historyPanel->scrollToItem(item);
}

//----------------------------------------------

void ComposerInput::applyHistoryEntry(int index)
{
    if (!_editor || index < 0 || index >= _historyItems.size())
        return;
    const RequestHistoryItem entry = _historyItems.at(index);
    hideHistoryList();
    _editor->setPlainText(entry.text);
    QTextCursor cursor = _editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    _editor->setTextCursor(cursor);
    _editor->setFocus();
    // The files of the request replace the attached ones; the window owns them.
    emit historyAttachmentsChosen(entry.attachments);
}

//----------------------------------------------

bool ComposerInput::isCursorOnFirstLine() const
{
    if (!_editor)
        return false;
    const QTextCursor cursor = _editor->textCursor();
    // A selection is work with the text: the editor moves its own cursor then.
    if (cursor.hasSelection())
        return false;
    const QTextBlock block = cursor.block();
    // Any block but the first one is another line of the request.
    if (!block.isValid() || block.blockNumber() != 0)
        return false;
    // A long first line is wrapped into several visual lines. The editor lays
    // the block out into lines, so the line of the cursor inside the block says
    // whether it stands on the first visual line or on a wrapped part below it.
    const QTextLayout *layout = block.layout();
    if (!layout)
        return true;
    const QTextLine line = layout->lineForTextPosition(cursor.positionInBlock());
    return !line.isValid() || line.lineNumber() == 0;
}

//----------------------------------------------

bool ComposerInput::historyKeyPressed(QKeyEvent *key)
{
    if (!key || !_editor)
        return false;
    const int code = key->key();
    const bool modifierKey = (code == Qt::Key_Shift || code == Qt::Key_Control
                              || code == Qt::Key_Alt || code == Qt::Key_AltGr
                              || code == Qt::Key_Meta || code == Qt::Key_CapsLock
                              || code == Qt::Key_NumLock || code == Qt::Key_ScrollLock);
    // A combination with a modifier (Shift+Up, Ctrl+Up, Alt+Up ...) belongs to
    // the editor: it neither opens the list nor moves its row.
    const Qt::KeyboardModifiers mods =
            key->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier
                                | Qt::AltModifier | Qt::MetaModifier);
    if (!isHistoryListVisible())
    {
        if (code != Qt::Key_Up || mods != 0 || _editor->isReadOnly()
            || !_editor->isEnabled())
            return false;
        // Only the first line of the request opens the history; everywhere else
        // the key moves the cursor of the editor as usual.
        if (!isCursorOnFirstLine())
            return false;
        return showHistoryList();
    }
    // A modifier alone changes nothing in the field, the list stays.
    if (modifierKey)
        return false;
    if (mods != 0)
    {
        // The user goes back to working with the text: the list goes away and
        // the key does what it always does in the editor.
        hideHistoryList();
        return false;
    }
    if (code == Qt::Key_Up)
    {
        moveHistorySelection(-1);
        return true;
    }
    if (code == Qt::Key_Down)
    {
        // Down below the oldest shown row closes the list.
        if (_historyIndex >= _historyItems.size() - 1)
        {
            hideHistoryList();
            return true;
        }
        moveHistorySelection(1);
        return true;
    }
    if (code == Qt::Key_Return || code == Qt::Key_Enter)
    {
        applyHistoryEntry(_historyIndex);
        return true;
    }
    if (code == Qt::Key_Escape)
    {
        hideHistoryList();
        return true;
    }
    // Any other key means work with the field: the list goes away and the key
    // is handled by the editor as usual.
    hideHistoryList();
    return false;
}

//----------------------------------------------

void ComposerInput::dragEnterEvent(QDragEnterEvent *event)
{
    if (event && acceptDrop(event->mimeData()))
    {
        event->acceptProposedAction();
        setDropHighlight(true);
        return;
    }
    QFrame::dragEnterEvent(event);
}

//----------------------------------------------

void ComposerInput::dragMoveEvent(QDragMoveEvent *event)
{
    if (event && acceptDrop(event->mimeData()))
    {
        event->acceptProposedAction();
        setDropHighlight(true);
        return;
    }
    QFrame::dragMoveEvent(event);
}

//----------------------------------------------

void ComposerInput::dragLeaveEvent(QDragLeaveEvent *event)
{
    setDropHighlight(false);
    QFrame::dragLeaveEvent(event);
}

//----------------------------------------------

void ComposerInput::dropEvent(QDropEvent *event)
{
    setDropHighlight(false);
    if (!event || !acceptDrop(event->mimeData()))
    {
        QFrame::dropEvent(event);
        return;
    }
    const QStringList paths = absolutePathsFromMime(event->mimeData());
    event->acceptProposedAction();
    if (!paths.isEmpty())
        emit filesDropped(paths);
}

//----------------------------------------------

void ComposerInput::paintEvent(QPaintEvent *event)
{
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
    if (_dropHighlight)
    {
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor(80, 140, 255), 2, Qt::DashLine));
        p.setBrush(QColor(80, 140, 255, 28));
        p.drawRoundedRect(rect().adjusted(2, 2, -2, -2), 16, 16);
    }
    Q_UNUSED(event);
}

//----------------------------------------------

void ComposerInput::commitSpeech()
{
    if (!_speech || !_speech->isListening())
        return;
    const QString said = _speech->stop();
    applySpeechText(said);
}

//----------------------------------------------

void ComposerInput::applySpeechText(const QString &said)
{
    if (!_editor)
        return;
    QString text = _speechPrefix;
    const QString body = said.trimmed();
    if (!text.isEmpty() && !body.isEmpty()
        && !text.endsWith(QLatin1Char(' '))
        && !text.endsWith(QLatin1Char('\n')))
        text += QLatin1Char(' ');
    text += body;
    _editor->setPlainText(text);
    QTextCursor cursor = _editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    _editor->setTextCursor(cursor);
}

//----------------------------------------------

void ComposerInput::updateMicAppearance()
{
    if (!_micButton)
        return;
    const bool listening = _speech && _speech->isListening();
    _micButton->setProperty("listening", listening);
    const QColor color(listening ? _micLiveColor : _micIdleColor);
    _micButton->setIcon(microphoneIcon(color));
    _micButton->setToolTip(listening ? tr("Stop voice input") : tr("Voice input"));
    _micButton->setAccessibleName(tr("Voice input"));
    _micButton->style()->unpolish(_micButton);
    _micButton->style()->polish(_micButton);
}

//----------------------------------------------

void ComposerInput::sltMicClicked()
{
    if (!_speech)
    {
        _speech = new SpeechInput(this);
        connect(_speech, SIGNAL(transcriptChanged(QString)),
                this, SLOT(sltSpeechTranscript(QString)));
        connect(_speech, SIGNAL(failed(QString)),
                this, SLOT(sltSpeechFailed(QString)));
        connect(_speech, SIGNAL(listeningChanged(bool)),
                this, SLOT(sltSpeechListening(bool)));
    }
    if (_speech->isListening())
    {
        commitSpeech();
        return;
    }
    _speechPrefix = _editor ? _editor->toPlainText() : QString();
    QString error;
    if (!_speech->start(&error))
    {
        updateMicAppearance();
        if (!error.isEmpty())
            QMessageBox::warning(this, tr("Voice input"), error);
        return;
    }
    updateMicAppearance();
}

//----------------------------------------------

void ComposerInput::sltSpeechTranscript(QString text)
{
    if (!_speech || !_speech->isListening())
        return;
    applySpeechText(text);
}

//----------------------------------------------

void ComposerInput::sltSpeechFailed(QString message)
{
    updateMicAppearance();
    if (!message.isEmpty())
        QMessageBox::warning(this, tr("Voice input"), message);
}

//----------------------------------------------

void ComposerInput::sltSpeechListening(bool on)
{
    Q_UNUSED(on);
    updateMicAppearance();
}
