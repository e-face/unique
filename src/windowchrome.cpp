#include "windowchrome.h"
//----------------------------------------------
#include "appicons.h"
#include "appsettings.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
//----------------------------------------------

static void captionLog(const QString &line)
{
    QFile f(QDir(QCoreApplication::applicationDirPath())
                .filePath(QString::fromUtf8("terminal_caption.log")));
    if (f.open(QIODevice::Append | QIODevice::Text))
    {
        f.write(line.toUtf8());
        f.close();
    }
}
//----------------------------------------------
#include <QAbstractNativeEventFilter>
#include <QApplication>
#include <QCoreApplication>
#include <QDesktopWidget>
#include <QAbstractButton>
#include <QAction>
#include <QDockWidget>
#include <QDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QToolButton>
#include <QWidget>
#include <functional>
//----------------------------------------------
#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#ifndef SM_CXPADDEDBORDER
#define SM_CXPADDEDBORDER 92
#endif
#endif

//----------------------------------------------

namespace
{

const int kCaptionHeight = 32;

//----------------------------------------------

/** True when a control that needs the mouse sits on the window border. */
bool controlOnBorder(const QWidget *window, const QPoint &globalPos)
{
    if (!window)
        return false;
    const QPoint local = window->mapFromGlobal(globalPos);
    for (QWidget *w = window->childAt(local); w && w != window; w = w->parentWidget())
    {
        if (w->inherits("QScrollBar") || w->inherits("QAbstractButton")
            || w->inherits("QLineEdit") || w->inherits("QComboBox")
            || w->inherits("QAbstractSpinBox") || w->inherits("QAbstractItemView")
            || w->inherits("QSlider")
            || w->property("edgeHot").toBool())
            return true;
    }
    return false;
}

//----------------------------------------------

class CaptionButton : public QToolButton
{
public:
    enum Kind
    {
        Min,
        Max,
        Close
    };

    explicit CaptionButton(Kind kind, QWidget *parent = 0)
        : QToolButton(parent)
        , _kind(kind)
        , _maximized(false)
    {
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setFixedWidth(46);
        setMinimumHeight(kCaptionHeight);
        setAttribute(Qt::WA_Hover, true);
    }

    void setMaximized(bool on)
    {
        if (_maximized == on)
            return;
        _maximized = on;
        update();
    }

    void setAction(const std::function<void()> &action)
    {
        _action = action;
    }

protected:
    virtual void mousePressEvent(QMouseEvent *event)
    {
        captionLog(QString::fromUtf8("CaptionButton press %1 enabled=%2\n")
                       .arg(objectName())
                       .arg(isEnabled() ? 1 : 0));
        if (event->button() != Qt::LeftButton)
        {
            QToolButton::mousePressEvent(event);
            return;
        }
        // Act on the press itself. After a minimize/restore cycle the widget
        // never gets the matching release, so it stays "down" and QAbstractButton
        // stops emitting pressed(): "clicked" and "pressed" both go silent and
        // the button looks dead. Running the action here cannot be lost.
        if (_action)
        {
            event->accept();
            setDown(false);
            _action();
            return;
        }
        QToolButton::mousePressEvent(event);
    }

    virtual void enterEvent(QEvent *event)
    {
        QToolButton::enterEvent(event);
        update();
    }

    virtual void leaveEvent(QEvent *event)
    {
        QToolButton::leaveEvent(event);
        update();
    }

    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const bool hot = underMouse();
        if (hot)
        {
            if (_kind == Close)
                painter.fillRect(rect(), QColor(0xC4, 0x2B, 0x1C));
            else
            {
                const QColor wash = AppSettings::instance()->isLightTheme()
                                    ? QColor(0, 0, 0, 18)
                                    : QColor(255, 255, 255, 28);
                painter.fillRect(rect(), wash);
            }
        }
        QColor ink = AppSettings::instance()->textColor();
        if (_kind == Close && hot)
            ink = QColor(Qt::white);
        painter.setPen(QPen(ink, 1.15));
        const int cx = width() / 2;
        const int cy = height() / 2;
        const int s = 5;
        if (_kind == Min)
        {
            painter.drawLine(cx - s, cy, cx + s, cy);
            return;
        }
        if (_kind == Close)
        {
            painter.drawLine(cx - s, cy - s, cx + s, cy + s);
            painter.drawLine(cx - s, cy + s, cx + s, cy - s);
            return;
        }
        if (_maximized)
        {
            painter.drawRect(cx - s + 2, cy - s, 8, 8);
            painter.drawLine(cx - s, cy - s + 3, cx - s + 2, cy - s + 3);
            painter.drawLine(cx - s, cy - s + 3, cx - s, cy + s);
            painter.drawLine(cx - s, cy + s, cx + s - 2, cy + s);
            return;
        }
        painter.drawRect(cx - s, cy - s, s * 2, s * 2);
    }

private:
    Kind _kind;
    bool _maximized;
    std::function<void()> _action;
};

//----------------------------------------------

class CaptionIconButton : public QToolButton
{
public:
    explicit CaptionIconButton(QWidget *parent = 0)
        : QToolButton(parent)
    {
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setFixedWidth(28);
        setMinimumHeight(kCaptionHeight);
        setIcon(AppIcons::titleIcon());
        setIconSize(QSize(16, 16));
        setObjectName(QString::fromUtf8("captionIcon"));
    }

protected:
    virtual void mousePressEvent(QMouseEvent *event)
    {
        captionLog(QString::fromUtf8("CaptionIconButton press enabled=%1\n")
                       .arg(isEnabled() ? 1 : 0));
        if (event->button() == Qt::LeftButton && _action)
        {
            event->accept();
            setDown(false);
            _action();
            return;
        }
        QToolButton::mousePressEvent(event);
    }

public:
    void setAction(const std::function<void()> &action)
    {
        _action = action;
    }

private:
    std::function<void()> _action;
};

//----------------------------------------------

class CaptionTitle : public QLabel
{
public:
    explicit CaptionTitle(QWidget *parent = 0)
        : QLabel(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        setMinimumWidth(0);
    }

    virtual QSize sizeHint() const
    {
        return QSize(0, QLabel::sizeHint().height());
    }

    virtual QSize minimumSizeHint() const
    {
        return QSize(0, QLabel::minimumSizeHint().height());
    }

protected:
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setPen(AppSettings::instance()->textColor());
        const QString shown = fontMetrics().elidedText(text(), Qt::ElideRight, width());
        painter.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft, shown);
    }
};

//----------------------------------------------

class CaptionBar : public QWidget
{
public:
    explicit CaptionBar(QWidget *parent = 0)
        : QWidget(parent)
        , _drag(false)
    {
        setAttribute(Qt::WA_StyledBackground, true);
        setObjectName(QString::fromUtf8("windowCaption"));
        setFixedHeight(kCaptionHeight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::ArrowCursor);
    }

protected:
    /**
     * @brief The caption band follows the chrome theme itself.
     *
     * The window stylesheet rule covers only the windows that define it (the
     * main window and the terminal); a chromed dialog had no rule and fell back
     * to the palette, so its title looked foreign to the theme. Painting here
     * makes every chromed window use the same caption colour.
     */
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        AppSettings *s = AppSettings::instance();
        const QColor base = s->windowColor();
        const QColor fill = s->isLightTheme() ? base : QColor(base).lighter(118);
        painter.fillRect(rect(), fill);
        painter.setPen(QPen(s->borderColor(), 1));
        painter.drawLine(0, height() - 1, width(), height() - 1);
    }
    virtual void mousePressEvent(QMouseEvent *event)
    {
#ifndef Q_OS_WIN
        QWidget *child = childAt(event->pos());
        if (event->button() == Qt::LeftButton && window() && !child
            && !window()->isMaximized()
            && !window()->property("linuxMaximized").toBool())
        {
            _drag = true;
            _offset = event->globalPos() - window()->frameGeometry().topLeft();
            event->accept();
            return;
        }
#else
        if (event->button() == Qt::LeftButton && window())
        {
            // A press that landed on a caption control must never start the
            // system move loop: the loop takes the mouse release and the button
            // then never sees a click. Act for the control right here.
            const QList<QAbstractButton *> controls =
                findChildren<QAbstractButton *>(QString(), Qt::FindDirectChildrenOnly);
            for (int i = 0; i < controls.size(); ++i)
            {
                QAbstractButton *btn = controls.at(i);
                if (!btn || !btn->isVisible() || !btn->geometry().contains(event->pos()))
                    continue;
                if (btn->isEnabled())
                    btn->click();
                event->accept();
                return;
            }
            {
                // Same path as the main window: the caption answers HTCLIENT,
                // so the press arrives in Qt and the move loop is started here.
                HWND hwnd = reinterpret_cast<HWND>(window()->winId());
                if (hwnd)
                {
                    ReleaseCapture();
                    SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                    event->accept();
                    return;
                }
            }
        }
#endif
        QWidget::mousePressEvent(event);
    }

    virtual void mouseMoveEvent(QMouseEvent *event)
    {
#ifndef Q_OS_WIN
        if (_drag && window() && (event->buttons() & Qt::LeftButton))
        {
            window()->move(event->globalPos() - _offset);
            event->accept();
            return;
        }
#else
        Q_UNUSED(event);
#endif
        QWidget::mouseMoveEvent(event);
    }

    virtual void mouseReleaseEvent(QMouseEvent *event)
    {
        _drag = false;
        QWidget::mouseReleaseEvent(event);
    }

private:
    bool   _drag;
    QPoint _offset;
};

//----------------------------------------------

class DialogCaption : public QObject
{
public:
    explicit DialogCaption(QWidget *window)
        : QObject(window)
        , _window(window)
        , _bar(0)
        , _icon(0)
        , _title(0)
        , _min(0)
        , _max(0)
        , _close(0)
        , _marginAdded(0)
        , _frameReady(false)
        , _resizeEdge(0)
        , _hoverEdge(0)
        , _edgeCursorOn(false)
    {
        _bar = new CaptionBar(window);
        _icon = new CaptionIconButton(_bar);
        _title = new CaptionTitle(_bar);
        _title->setObjectName(QString::fromUtf8("captionTitle"));
        _title->setText(window->windowTitle());
        _min = new CaptionButton(CaptionButton::Min, _bar);
        _max = new CaptionButton(CaptionButton::Max, _bar);
        _close = new CaptionButton(CaptionButton::Close, _bar);
        _min->setObjectName(QString::fromUtf8("captionMin"));
        _max->setObjectName(QString::fromUtf8("captionMax"));
        _close->setObjectName(QString::fromUtf8("captionClose"));
        _min->setToolTip(QCoreApplication::translate("MainWindow", "Minimize window"));
        _max->setToolTip(QCoreApplication::translate("MainWindow", "Maximize window"));
        _close->setToolTip(QCoreApplication::translate("MainWindow", "Close"));
        _min->hide();
        _max->hide();

        QHBoxLayout *layout = new QHBoxLayout(_bar);
        layout->setContentsMargins(8, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(_icon);
        layout->addSpacing(8);
        layout->addWidget(_title, 1);
        layout->addWidget(_min);
        layout->addWidget(_max);
        layout->addWidget(_close);

        // On a restored dialog the release can be taken by the window manager,
        // so "clicked" never fires. Act on "pressed" instead: it is emitted the
        // moment the button receives the press.
        QObject::connect(_icon, &QAbstractButton::pressed, this, [this]() {
            captionLog(QString::fromUtf8("icon pressed\n"));
            showSystemMenu();
        });
        QObject::connect(_min, &QAbstractButton::pressed, this, [this]() {
            captionLog(QString::fromUtf8("min pressed\n"));
            minimize();
        });
        QObject::connect(_max, &QAbstractButton::pressed, this, [this]() {
            captionLog(QString::fromUtf8("max pressed\n"));
            toggleMaximized();
        });
        QObject::connect(_close, &QAbstractButton::pressed, this, [this]() {
            captionLog(QString::fromUtf8("close pressed\n"));
            closeWindow();
        });
        _icon->installEventFilter(this);
        _bar->installEventFilter(this);

        // Same actions, taken straight from the press: the caption buttons are
        // handled even when Qt no longer delivers press/release pairs to them.
        _icon->setAction([this]() { showSystemMenu(); });
        _min->setAction([this]() { minimize(); });
        _max->setAction([this]() { toggleMaximized(); });
        _close->setAction([this]() { closeWindow(); });

#ifndef Q_OS_WIN
        if (!_window->testAttribute(Qt::WA_WState_Created))
            _window->overrideWindowFlags(_window->windowFlags() | Qt::FramelessWindowHint);
        else if (!_window->windowFlags().testFlag(Qt::FramelessWindowHint))
            _window->setWindowFlags(_window->windowFlags() | Qt::FramelessWindowHint);
#endif
        reserveCaptionBand();
        _window->installEventFilter(this);
        syncGeometry();
    }

    void prepareShow()
    {
        reserveCaptionBand();
        ensureSize();
        polishFrame();
        syncGeometry();
        QTimer::singleShot(0, _window, [this]() {
            if (!_window)
                return;
            updateButtons();
            updateMaximizeStyle();
            syncGeometry();
        });
    }

    void syncGeometry()
    {
        if (!_window || !_bar)
            return;
        _bar->setGeometry(0, 0, _window->width(), kCaptionHeight);
        _bar->raise();
    }

    bool isResizable() const
    {
        if (!_window)
            return false;
        if (_window->windowFlags().testFlag(Qt::MSWindowsFixedSizeDialogHint))
            return false;
        return _window->minimumWidth() < _window->maximumWidth()
            || _window->minimumHeight() < _window->maximumHeight();
    }

#ifdef Q_OS_WIN
    /** Caption button under a point given in window coordinates, or 0. */
    QAbstractButton *captionButtonAt(const QPoint &p) const
    {
        if (!_bar || !_window)
            return 0;
        const QList<QAbstractButton *> buttons =
            _bar->findChildren<QAbstractButton *>(QString(), Qt::FindDirectChildrenOnly);
        for (int i = 0; i < buttons.size(); ++i)
        {
            QAbstractButton *btn = buttons.at(i);
            if (!btn || !btn->isVisible())
                continue;
            const QRect rect(btn->mapTo(_window, QPoint(0, 0)), btn->size());
            if (rect.contains(p))
                return btn;
        }
        return 0;
    }

    int hitTest(int x, int y) const
    {
        if (!_window || !_bar)
            return HTCLIENT;
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        RECT bounds;
        if (!GetWindowRect(hwnd, &bounds))
            return HTCLIENT;

        const bool zoomed = IsZoomed(hwnd) || _window->isMaximized();
        const bool resize = isResizable();
        int border = GetSystemMetrics(SM_CXSIZEFRAME);
        if (border < 4)
            border = 4;
        if (const int pad = GetSystemMetrics(SM_CXPADDEDBORDER))
            border += pad;

        // Same rule as the main window: thin edge that always resizes, wider
        // band only where no control wants the mouse.
        const qreal ratio = _window->devicePixelRatioF() > 0.0
                                ? _window->devicePixelRatioF() : 1.0;
        const int hardSide = qBound(4, qRound(4 * ratio), 8);
        const int softSide = qMax(hardSide + 2, qMax(border, qRound(8 * ratio)));
        const bool leftHard = x >= bounds.left && x < bounds.left + hardSide;
        const bool rightHard = x < bounds.right && x >= bounds.right - hardSide;
        const bool topHard = y >= bounds.top && y < bounds.top + hardSide;
        const bool bottomHard = y < bounds.bottom && y >= bounds.bottom - hardSide;
        const bool leftSoft = x >= bounds.left && x < bounds.left + softSide;
        const bool rightSoft = x < bounds.right && x >= bounds.right - softSide;
        const bool topSoft = y >= bounds.top && y < bounds.top + softSide;
        const bool bottomSoft = y < bounds.bottom && y >= bounds.bottom - softSide;

        const auto edgeOf = [](bool left, bool right, bool top, bool bottom) -> int
        {
            if (top && left)
                return HTTOPLEFT;
            if (top && right)
                return HTTOPRIGHT;
            if (bottom && left)
                return HTBOTTOMLEFT;
            if (bottom && right)
                return HTBOTTOMRIGHT;
            if (left)
                return HTLEFT;
            if (right)
                return HTRIGHT;
            if (top)
                return HTTOP;
            if (bottom)
                return HTBOTTOM;
            return HTCLIENT;
        };

        if (resize && !zoomed)
        {
            int hit = edgeOf(leftHard, rightHard, topHard, bottomHard);
            if (!hit && !controlOnBorder(_window, QPoint(x, y)))
                hit = edgeOf(leftSoft, rightSoft, false, bottomSoft);
            if (hit)
                return hit;
        }

        const QPoint local = _window->mapFromGlobal(QPoint(x, y));
        const QRect cap(_bar->mapTo(_window, QPoint(0, 0)), _bar->size());
        if (cap.contains(local))
        {
            for (QWidget *w = _window->childAt(local); w && w != _bar;
                 w = w->parentWidget())
            {
                if (w->inherits("QAbstractButton") || w->inherits("QMenu"))
                    return HTCLIENT;
            }
            return HTCLIENT;
        }
        if (resize && !zoomed && (topHard || topSoft))
            return HTTOP;
        return HTCLIENT;
    }
#endif

    bool handleLinuxMouse(QObject *watched, QEvent *event)
    {
#ifndef Q_OS_WIN
        if (!_window)
            return false;
        const QEvent::Type type = event->type();
        if (type != QEvent::MouseMove && type != QEvent::MouseButtonPress
            && type != QEvent::MouseButtonRelease && type != QEvent::Leave)
            return false;
        if (QApplication::activePopupWidget())
            return false;
        QWidget *widget = qobject_cast<QWidget *>(watched);
        if (!widget)
            return false;
        if (widget != _window && !_window->isAncestorOf(widget))
            return false;

        if (type == QEvent::Leave)
        {
            if (widget == _window && !_resizeEdge)
                updateEdgeCursor(0);
            return false;
        }
        if (!isResizable() && !_resizeEdge)
            return false;

        QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
        if (_resizeEdge)
        {
            if (type == QEvent::MouseMove)
            {
                applyEdgeResize(mouse->globalPos());
                return true;
            }
            if (type == QEvent::MouseButtonRelease && mouse->button() == Qt::LeftButton)
            {
                _resizeEdge = 0;
                _window->releaseMouse();
                updateEdgeCursor(frameEdgeAt(mouse->globalPos()));
                return true;
            }
            return false;
        }

        const int edge = frameEdgeAt(mouse->globalPos());
        if (type == QEvent::MouseMove)
        {
            updateEdgeCursor(edge);
            return false;
        }
        if (type == QEvent::MouseButtonPress && edge && mouse->button() == Qt::LeftButton)
        {
            _resizeEdge = edge;
            _edgeAnchor = mouse->globalPos();
            _edgeGeom = _window->geometry();
            updateEdgeCursor(edge);
            _window->grabMouse();
            return true;
        }
        return false;
#else
        Q_UNUSED(watched);
        Q_UNUSED(event);
        return false;
#endif
    }

    void toggleMaximized()
    {
        if (!_window)
            return;
#ifdef Q_OS_WIN
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        if (hwnd)
        {
            ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE);
            updateButtons();
            return;
        }
#endif
        if (_window->isMaximized())
            _window->showNormal();
        else if (isResizable() || _window->windowFlags().testFlag(Qt::WindowMaximizeButtonHint))
            _window->showMaximized();
    }

protected:
    virtual bool eventFilter(QObject *watched, QEvent *event)
    {
        if (watched == _bar && event->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
            if (mouse && mouse->button() == Qt::LeftButton)
            {
                const QPoint p = mouse->pos();
                QWidget *target = 0;
                if (_close && _close->isVisible() && _close->geometry().contains(p))
                    target = _close;
                else if (_max && _max->isVisible() && _max->geometry().contains(p))
                    target = _max;
                else if (_min && _min->isVisible() && _min->geometry().contains(p))
                    target = _min;
                else if (_icon && _icon->isVisible() && _icon->geometry().contains(p))
                    target = _icon;
                captionLog(QString::fromUtf8("press on bar at %1,%2 target=%3 enabled=%4\n")
                               .arg(p.x())
                               .arg(p.y())
                               .arg(target ? target->objectName() : QString::fromUtf8("-"))
                               .arg(target ? (target->isEnabled() ? 1 : 0) : -1));
                if (target)
                {
                    if (target == _close)
                    {
                        if (_window)
                            _window->close();
                    }
                    else if (target == _max)
                        toggleMaximized();
                    else if (target == _min)
                        minimize();
                    else if (target == _icon)
                        showSystemMenu();
                    return true;
                }
            }
        }
        if (watched == _bar && event->type() == QEvent::MouseButtonDblClick)
        {
#ifndef Q_OS_WIN
            QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton)
            {
                toggleMaximized();
                return true;
            }
#else
            Q_UNUSED(event);
#endif
        }
        if (watched == _icon && event->type() == QEvent::MouseButtonDblClick)
        {
            QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton && _window)
            {
                _window->close();
                return true;
            }
        }
        if (watched != _window || !event)
            return false;
        const QEvent::Type type = event->type();
        if (type == QEvent::Resize || type == QEvent::Show || type == QEvent::LayoutRequest)
        {
            updateButtons();
            syncGeometry();
        }
        else if (type == QEvent::WindowTitleChange)
            _title->setText(_window->windowTitle());
        else if (type == QEvent::WindowStateChange)
        {
            updateButtons();
            // The caption bar is a child of the window: after coming back from
            // the minimized state its children kept the squeezed geometry and
            // the bar was left as a flat fill without the title and buttons.
            syncGeometry();
            if (_bar)
            {
                if (QLayout *barLayout = _bar->layout())
                {
                    barLayout->invalidate();
                    barLayout->activate();
                }
                _bar->updateGeometry();
                _bar->update();
            }
            // Windows delivers the state change before the restored geometry is
            // in place, and restoring does not resize the window, so no Resize
            // event follows. Repeat the caption refresh on the next turn, when
            // the real size is known.
            QTimer::singleShot(0, _window, [this]() {
                if (!_window)
                    return;
                updateButtons();
                syncGeometry();
                if (_bar)
                {
                    _bar->show();
                    if (QLayout *barLayout = _bar->layout())
                    {
                        barLayout->invalidate();
                        barLayout->activate();
                    }
                        _bar->updateGeometry();
                    _bar->raise();
                    // A minimized window can leave the caption controls
                    // disabled or transparent to the mouse; a stale state there
                    // shows the buttons but swallows the click.
                    _bar->setEnabled(true);
                    _bar->setAttribute(Qt::WA_TransparentForMouseEvents, false);
                    QWidget *controls[4] = { _icon, _min, _max, _close };
                    for (int i = 0; i < 4; ++i)
                    {
                        if (!controls[i])
                            continue;
                        controls[i]->setEnabled(true);
                        controls[i]->setAttribute(Qt::WA_TransparentForMouseEvents, false);
                    }
                    _bar->update();
                }
            });
        }
        else if (type == QEvent::WinIdChange)
            _frameReady = false;
        return false;
    }

public:
    /** The widget is no longer a top-level window: take the bar and the band away. */
    void detach()
    {
        if (_bar)
            _bar->hide();
        if (_marginAdded)
        {
            if (QLayout *layout = _window ? _window->layout() : 0)
            {
                QMargins margins = layout->contentsMargins();
                margins.setTop(qMax(0, margins.top() - _marginAdded));
                layout->setContentsMargins(margins);
            }
            else if (_window)
            {
                QMargins margins = _window->contentsMargins();
                margins.setTop(qMax(0, margins.top() - _marginAdded));
                _window->setContentsMargins(margins);
            }
            _marginAdded = 0;
        }
    }

private:
    void reserveCaptionBand()
    {
        if (!_window || _marginAdded)
            return;
        if (QLayout *layout = _window->layout())
        {
            QMargins margins = layout->contentsMargins();
            margins.setTop(margins.top() + kCaptionHeight);
            layout->setContentsMargins(margins);
            _marginAdded = kCaptionHeight;
            return;
        }
        QMargins margins = _window->contentsMargins();
        margins.setTop(margins.top() + kCaptionHeight);
        _window->setContentsMargins(margins);
        _marginAdded = kCaptionHeight;
    }

    void ensureSize()
    {
        if (!_window)
            return;
        int needW = _bar ? _bar->minimumSizeHint().width() : kCaptionHeight * 4;
        int needH = kCaptionHeight;
        if (QLayout *layout = _window->layout())
        {
            const QSize hint = layout->totalMinimumSize();
            needW = qMax(needW, hint.width());
            needH = qMax(needH, hint.height());
        }
        const QMargins margins = _window->contentsMargins();
        needW += margins.left() + margins.right();
        needH += margins.top() + margins.bottom();
        // Leave QWIDGETSIZE_MAX alone. Raising a locked fixed size is enough
        // for a box that was sized before the caption band existed.
        if (_window->maximumWidth() < needW)
            _window->setMaximumWidth(needW);
        if (_window->maximumHeight() < needH)
            _window->setMaximumHeight(needH);
        if (_window->width() < needW || _window->height() < needH)
            _window->resize(qMax(_window->width(), needW), qMax(_window->height(), needH));
    }

    void updateButtons()
    {
        if (!_window || !_min || !_max)
            return;
        const Qt::WindowFlags flags = _window->windowFlags();
        const bool showMin = flags.testFlag(Qt::WindowMinimizeButtonHint);
        const bool showMax = flags.testFlag(Qt::WindowMaximizeButtonHint) || isResizable();
        if (_min->isVisible() != showMin)
            _min->setVisible(showMin);
        if (_max->isVisible() != showMax)
            _max->setVisible(showMax);
        const bool maxed = _window->isMaximized() || _window->property("linuxMaximized").toBool();
        _max->setMaximized(maxed);
        _max->setToolTip(QCoreApplication::translate(
            "MainWindow", maxed ? "Restore window" : "Maximize window"));
    }

    void updateMaximizeStyle()
    {
#ifdef Q_OS_WIN
        if (!_frameReady || !_window)
            return;
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        if (!hwnd)
            return;
        LONG style = GetWindowLong(hwnd, GWL_STYLE);
        const bool want = _window->windowFlags().testFlag(Qt::WindowMaximizeButtonHint)
                          || isResizable();
        const bool has = (style & WS_MAXIMIZEBOX) != 0;
        if (want == has)
            return;
        if (want)
            style |= WS_MAXIMIZEBOX;
        else
            style &= ~WS_MAXIMIZEBOX;
        SetWindowLong(hwnd, GWL_STYLE, style);
        SetWindowPos(hwnd, 0, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
#else
#endif
    }

    void closeWindow()
    {
        if (!_window)
            return;
        // A dialog is closed the way Esc closes it. QMessageBox ignores both
        // QWidget::close() and WM_CLOSE (its buttons must be answered), so the
        // caption cross of the license box did nothing; reject() really ends it.
        if (QDialog *dialog = qobject_cast<QDialog *>(_window))
        {
            dialog->reject();
            return;
        }
#ifdef Q_OS_WIN
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        if (hwnd)
        {
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            return;
        }
#endif
        _window->close();
    }

    void minimize()
    {
        if (!_window)
            return;
#ifdef Q_OS_WIN
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        if (hwnd)
        {
            ShowWindow(hwnd, SW_MINIMIZE);
            return;
        }
#endif
        _window->showMinimized();
    }

    void showSystemMenu()
    {
        if (!_window || !_icon)
            return;
        const QPoint pos = _icon->mapToGlobal(QPoint(0, _icon->height()));
#ifdef Q_OS_WIN
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        HMENU menu = GetSystemMenu(hwnd, FALSE);
        if (!menu)
            return;
        const bool maxed = IsZoomed(hwnd) || _window->isMaximized();
        const bool resize = isResizable() || maxed;
        EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | (maxed ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(menu, SC_MOVE, MF_BYCOMMAND | (maxed ? MF_GRAYED : MF_ENABLED));
        EnableMenuItem(menu, SC_SIZE, MF_BYCOMMAND | (resize && !maxed ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(menu, SC_MAXIMIZE, MF_BYCOMMAND | (!maxed && resize ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(menu, SC_MINIMIZE,
                       MF_BYCOMMAND | (_min->isVisible() ? MF_ENABLED : MF_GRAYED));
        SetForegroundWindow(hwnd);
        const int command = TrackPopupMenu(menu,
                                           TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                           pos.x(), pos.y(), 0, hwnd, 0);
        if (command)
            SendMessage(hwnd, WM_SYSCOMMAND, command, 0);
#else
        QMenu menu(_window);
        typedef void (QAction::*TriggerSignal)(bool);
        const TriggerSignal triggered = static_cast<TriggerSignal>(&QAction::triggered);
        if (_min->isVisible())
        {
            QAction *action = menu.addAction(
                QCoreApplication::translate("MainWindow", "Minimize window"));
            QObject::connect(action, triggered, this, [this](bool) { minimize(); });
        }
        if (_max->isVisible())
        {
            const bool maxed = _window->property("linuxMaximized").toBool();
            QAction *action = menu.addAction(QCoreApplication::translate(
                "MainWindow", maxed ? "Restore window" : "Maximize window"));
            QObject::connect(action, triggered, this, [this](bool) { toggleMaximized(); });
        }
        menu.addSeparator();
        QAction *closeAction = menu.addAction(
            QCoreApplication::translate("MainWindow", "Close"));
        QObject::connect(closeAction, triggered, this, [this](bool) {
            if (_window)
                _window->close();
        });
        menu.exec(pos);
#endif
    }

    void polishFrame()
    {
#ifdef Q_OS_WIN
        if (_frameReady || !_window)
            return;
        HWND hwnd = reinterpret_cast<HWND>(_window->winId());
        if (!hwnd)
            return;
        LONG style = GetWindowLong(hwnd, GWL_STYLE);
        style |= WS_THICKFRAME | WS_CAPTION | WS_SYSMENU;
        if (_window->windowFlags().testFlag(Qt::WindowMinimizeButtonHint))
            style |= WS_MINIMIZEBOX;
        else
            style &= ~WS_MINIMIZEBOX;
        // Maximize is applied after the dialog settles its fixed size.
        // A message box is still resizable at the moment the window is shown.
        style &= ~WS_MAXIMIZEBOX;
        SetWindowLong(hwnd, GWL_STYLE, style);
        const MARGINS margins = {0, 0, 0, 1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
        SetWindowPos(hwnd, 0, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        _frameReady = true;
#else
        _frameReady = true;
#endif
    }

#ifndef Q_OS_WIN
    int frameEdgeAt(const QPoint &global) const
    {
        if (!_window || _window->isMaximized() || _window->property("linuxMaximized").toBool()
            || _window->isFullScreen() || !isResizable())
            return 0;
        const int margin = 6;
        const QRect frame = _window->frameGeometry();
        if (!frame.adjusted(-margin, -margin, margin, margin).contains(global))
            return 0;
        int edge = 0;
        if (global.x() <= frame.left() + margin)
            edge |= 1;
        else if (global.x() >= frame.right() - margin)
            edge |= 2;
        if (global.y() <= frame.top() + margin)
            edge |= 4;
        else if (global.y() >= frame.bottom() - margin)
            edge |= 8;
        return edge;
    }

    void updateEdgeCursor(int edge)
    {
        if (edge == _hoverEdge)
            return;
        if (_edgeCursorOn)
        {
            QApplication::restoreOverrideCursor();
            _edgeCursorOn = false;
        }
        _hoverEdge = edge;
        if (!edge)
            return;
        Qt::CursorShape shape = Qt::ArrowCursor;
        if (edge == (1 | 4) || edge == (2 | 8))
            shape = Qt::SizeFDiagCursor;
        else if (edge == (2 | 4) || edge == (1 | 8))
            shape = Qt::SizeBDiagCursor;
        else if (edge == 1 || edge == 2)
            shape = Qt::SizeHorCursor;
        else
            shape = Qt::SizeVerCursor;
        QApplication::setOverrideCursor(shape);
        _edgeCursorOn = true;
    }

    void applyEdgeResize(const QPoint &global)
    {
        if (!_window)
            return;
        const QPoint delta = global - _edgeAnchor;
        QRect next = _edgeGeom;
        const int minW = qMax(_window->minimumWidth(), _bar ? _bar->minimumSizeHint().width() : 160);
        const int minH = qMax(_window->minimumHeight(), kCaptionHeight + 40);
        if (_resizeEdge & 1)
        {
            const int right = next.right();
            int left = next.left() + delta.x();
            if (right - left + 1 < minW)
                left = right - minW + 1;
            next.setLeft(left);
        }
        if (_resizeEdge & 2)
        {
            int right = next.right() + delta.x();
            if (right - next.left() + 1 < minW)
                right = next.left() + minW - 1;
            next.setRight(right);
        }
        if (_resizeEdge & 4)
        {
            const int bottom = next.bottom();
            int top = next.top() + delta.y();
            if (bottom - top + 1 < minH)
                top = bottom - minH + 1;
            next.setTop(top);
        }
        if (_resizeEdge & 8)
        {
            int bottom = next.bottom() + delta.y();
            if (bottom - next.top() + 1 < minH)
                bottom = next.top() + minH - 1;
            next.setBottom(bottom);
        }
        _window->setGeometry(next);
    }
#endif

    QWidget           *_window;
    CaptionBar        *_bar;
    CaptionIconButton *_icon;
    QLabel            *_title;
    CaptionButton     *_min;
    CaptionButton     *_max;
    CaptionButton     *_close;
    int                _marginAdded;
    bool               _frameReady;
    int                _resizeEdge;
    int                _hoverEdge;
    bool               _edgeCursorOn;
    QPoint             _edgeAnchor;
    QRect              _linuxRestore;
    QRect              _edgeGeom;
};

//----------------------------------------------

bool shouldChrome(QWidget *widget)
{
    if (!widget || !widget->isWindow())
        return false;
    if (widget->property("uniqueChrome").toBool())
        return false;
    if (widget->inherits("MainWindow"))
        return false;
    if (qobject_cast<QDockWidget *>(widget) || qobject_cast<QMenu *>(widget))
        return false;
    // Popup, Tool and the rest include the Window bit. A bitwise AND with
    // those values matches every window, so dialogs were skipped.
    const Qt::WindowType type = widget->windowType();
    if (type != Qt::Window && type != Qt::Dialog)
        return false;
    const Qt::WindowFlags flags = widget->windowFlags();
    if (flags.testFlag(Qt::FramelessWindowHint)
        || flags.testFlag(Qt::BypassWindowManagerHint))
        return false;
    if (widget->testAttribute(Qt::WA_DontShowOnScreen))
        return false;
    return true;
}

//----------------------------------------------

class ChromeController : public QObject, public QAbstractNativeEventFilter
{
public:
    explicit ChromeController(QObject *parent = 0)
        : QObject(parent)
    {
        qApp->installEventFilter(this);
        qApp->installNativeEventFilter(this);
#ifdef Q_OS_WIN
        DisableProcessWindowsGhosting();
#endif
    }

    virtual bool eventFilter(QObject *watched, QEvent *event)
    {
        QWidget *widget = qobject_cast<QWidget *>(watched);
        if (!widget || !event)
            return false;
        const QEvent::Type type = event->type();
        if (type == QEvent::Polish || type == QEvent::Show)
            tryAttach(widget, type == QEvent::Show);
        // A page can stop being a window: a chat opened in its own window is later
        // put back into a tab. The caption is a child widget, so without this it
        // stays as a window-like header with a close button inside the page.
        if (type == QEvent::ParentChange || type == QEvent::Hide)
            detachIfWindowless(widget);
        DialogCaption *caption = _captions.value(widget->window(), 0);
        if (!caption)
            return false;
        if (widget->window() == widget && type == QEvent::Show)
            caption->prepareShow();
#ifndef Q_OS_WIN
        if (caption->handleLinuxMouse(watched, event))
            return true;
        if (type == QEvent::MetaCall)
            return false;
#endif
        return false;
    }

    virtual bool nativeEventFilter(const QByteArray &eventType, void *message, long *result)
    {
#ifdef Q_OS_WIN
        if (eventType != QByteArrayLiteral("windows_generic_MSG") || !message)
            return false;
        MSG *msg = static_cast<MSG *>(message);
        QWidget *widget = QWidget::find(reinterpret_cast<WId>(msg->hwnd));
        if (!widget)
            return false;
        DialogCaption *caption = _captions.value(widget->window(), 0);
        if (!caption || widget->window() != widget)
            return false;
        if (msg->message == WM_NCCALCSIZE && msg->wParam)
        {
            NCCALCSIZE_PARAMS *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
            if (params && IsZoomed(msg->hwnd))
            {
                MONITORINFO info;
                info.cbSize = sizeof(info);
                if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &info))
                    params->rgrc[0] = info.rcWork;
            }
            if (result)
                *result = 0;
            return true;
        }
        if (msg->message == WM_NCHITTEST)
        {
            const int hit = caption->hitTest(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
            if (result)
                *result = hit;
            return true;
        }
        if (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONUP)
        {
            // The caption is drawn inside the client area, so these are client
            // coordinates of this window. After a minimize/restore cycle Qt no
            // longer delivers mouse events to the caption children of a plain
            // QWidget top level, so the press is resolved here and the button
            // is clicked directly: the result does not depend on widget state.
            const QPoint p(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
            if (QAbstractButton *btn = caption->captionButtonAt(p))
            {
                if (msg->message == WM_LBUTTONDOWN)
                {
                    captionLog(QString::fromUtf8("native press %1 enabled=%2\n")
                                   .arg(btn->objectName())
                                   .arg(btn->isEnabled() ? 1 : 0));
                }
                else
                {
                    captionLog(QString::fromUtf8("native release %1 -> click\n")
                                   .arg(btn->objectName()));
                    btn->setEnabled(true);
                    btn->click();
                }
                return true;
            }
        }
#else
        Q_UNUSED(eventType);
        Q_UNUSED(message);
        Q_UNUSED(result);
#endif
        return false;
    }

private:
    void detachIfWindowless(QWidget *widget)
    {
        if (!widget)
            return;
        // A widget that is still a top-level window keeps its caption for its
        // whole life. Hiding the bar (minimize, close of a tab) and building a
        // new one on the next Show left two caption bars over the same
        // rectangle, and the clicks landed on the dead one.
        if (widget->isWindow())
            return;
        DialogCaption *caption = _captions.value(widget, 0);
        if (!caption)
            return;
        _captions.remove(widget);
        widget->setProperty("uniqueChrome", false);
        caption->detach();
        caption->deleteLater();
    }

    void tryAttach(QWidget *widget, bool fromShow)
    {
        // One caption per window, ever: reuse it instead of stacking a second
        // bar and a second set of buttons on the same rectangle.
        if (DialogCaption *existing = _captions.value(widget, 0))
        {
            if (fromShow)
                existing->prepareShow();
            return;
        }
        if (!shouldChrome(widget))
            return;
        // Polish can run before the dialog builds its layout. Show is late enough.
        if (!fromShow && !widget->layout() && widget->children().isEmpty())
            return;
        widget->setProperty("uniqueChrome", true);
        DialogCaption *caption = new DialogCaption(widget);
        _captions.insert(widget, caption);
        QObject::connect(widget, &QObject::destroyed, this, [this, widget]() {
            _captions.remove(widget);
        });
    }

    QHash<QWidget *, DialogCaption *> _captions;
};

} // namespace

//----------------------------------------------

void WindowChrome::install()
{
    static bool installed = false;
    if (installed)
        return;
    installed = true;
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    new ChromeController(qApp);
}
