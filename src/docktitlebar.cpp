#include "docktitlebar.h"
#include "appsettings.h"
//----------------------------------------------
#include <QDockWidget>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRegion>
#include <QTimer>
#include <QImage>
#include <QPixmap>
#include <QVBoxLayout>

//----------------------------------------------

namespace
{
const int kDockCornerRadius = 10;

QImage loadDockButtonImage(const QString &path)
{
    QImage image(path);
    if (image.isNull())
        return QImage();
    return image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

/**
 * A dock title button painted from two ready-made colour PNG pictures per
 * theme (idle and hovered/pressed). Every picture already contains both the
 * round outline and the glyph in the theme colours; no masks or recolouring
 * are used. The 160 px picture is downsampled with Qt::SmoothTransformation
 * to 20 logical pixels taking devicePixelRatioF() into account. Nothing is
 * painted outside the picture: no square background on hover, press, focus
 * or disabled state.
 */
class DockTitleButton : public QPushButton
{
public:
    explicit DockTitleButton(const QString &iconName, QWidget *parent = 0)
        : QPushButton(parent)
        , _iconName(iconName)
        , _lightTheme(false)
        , _hovered(false)
    {
        setFlat(true);
        setAttribute(Qt::WA_Hover, true);
        setAttribute(Qt::WA_StyledBackground, false);
        setAutoFillBackground(false);
        setAutoDefault(false);
        setDefault(false);
        setFocusPolicy(Qt::NoFocus);
    }

    void setHovered(bool hovered)
    {
        if (_hovered == hovered)
            return;
        _hovered = hovered;
        update();
    }

    void setColors(const QColor &glyph, const QColor &ring, const QColor &accent)
    {
        const bool light = qGray(glyph.rgb()) < 128;
        if (_glyphColor == glyph && _ringColor == ring && _accentColor == accent
                && _lightTheme == light && !_idleImage.isNull())
            return;
        _glyphColor = glyph;
        _ringColor = ring;
        _accentColor = accent;
        _lightTheme = light;
        rebuild();
        update();
    }

protected:
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        qreal dpr = devicePixelRatioF();
        if (dpr <= 0.0)
            dpr = 1.0;
        const bool highlight = isEnabled() && (_hovered || isDown());
        const QImage &source = highlight ? _hoverImage : _idleImage;
        if (source.isNull())
            return;
        const QSize physicalSize(qMax(1, qRound(width() * dpr)),
                                 qMax(1, qRound(height() * dpr)));
        QImage scaled = source.scaled(physicalSize, Qt::IgnoreAspectRatio,
                                      Qt::SmoothTransformation);
        if (scaled.isNull())
            return;
        scaled = scaled.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        scaled.setDevicePixelRatio(dpr);
        painter.drawImage(QRectF(QPointF(0.0, 0.0),
                                 QSizeF(scaled.width() / dpr,
                                        scaled.height() / dpr)),
                          scaled);
    }

private:
    void rebuild()
    {
        const QString base = QString::fromUtf8(":/icons/%1_%2")
                .arg(_iconName, _lightTheme ? QString::fromUtf8("light")
                                            : QString::fromUtf8("dark"));
        _idleImage = loadDockButtonImage(base + QString::fromUtf8(".png"));
        _hoverImage = loadDockButtonImage(base + QString::fromUtf8("_hover.png"));
    }

    QString _iconName;
    QColor  _glyphColor;
    QColor  _ringColor;
    QColor  _accentColor;
    bool    _lightTheme;
    bool    _hovered;
    QImage _idleImage;
    QImage _hoverImage;
};

/** Draws the 1 px border of the whole dock above its children. */
class DockBorderOverlay : public QWidget
{
public:
    explicit DockBorderOverlay(QWidget *parent)
        : QWidget(parent)
    {
        setObjectName(QString::fromUtf8("dockBorderOverlay"));
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAutoFillBackground(false);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(AppSettings::instance()->borderColor(), 1));
        const qreal radius = qMin(qreal(kDockCornerRadius),
                                  qMin(width(), height()) / 2.0);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5),
                                radius - 0.5, radius - 0.5);
    }
};

/**
 * Keeps the shapes of a dock widget consistent: the content widget gets a
 * mask with the bottom corners rounded (so its opaque children cannot square
 * them off), and a transparent overlay draws the 1 px border over the whole
 * contour, title bar and content together, above the children.
 */
class DockRoundClip : public QObject
{
public:
    explicit DockRoundClip(QWidget *dock, QObject *parent = 0)
        : QObject(parent)
        , _dock(dock)
        , _bar(0)
        , _content(0)
        , _overlay(0)
        , _applying(false)
    {
        if (!_dock)
            return;
        _dock->setAttribute(Qt::WA_StyledBackground, true);
        _dock->installEventFilter(this);
        apply();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event)
    {
        if (!event)
            return false;
        const QEvent::Type type = event->type();
        if (type == QEvent::Resize || type == QEvent::Show || type == QEvent::LayoutRequest)
        {
            if (!_applying && (watched == _dock || watched == _bar || watched == _content))
                schedule();
        }
        return false;
    }

private:
    void schedule()
    {
        if (!_dock)
            return;
        // The children are laid out after the dock resize: update them on the
        // next event loop turn as well as right now.
        apply();
        QTimer::singleShot(0, _dock, [this]() { apply(); });
    }

    void watch(QWidget *widget)
    {
        if (widget == _content)
            return;
        if (_content)
            _content->removeEventFilter(this);
        _content = widget;
        if (_content)
            _content->installEventFilter(this);
    }

    void watchBar(QWidget *widget)
    {
        if (widget == _bar)
            return;
        if (_bar)
            _bar->removeEventFilter(this);
        _bar = widget;
        if (_bar)
            _bar->installEventFilter(this);
    }

    void apply()
    {
        if (!_dock || _applying)
            return;
        _applying = true;
        QWidget *bar = 0;
        QWidget *content = 0;
        if (QDockWidget *dock = qobject_cast<QDockWidget *>(_dock))
        {
            bar = dock->titleBarWidget();
            content = dock->widget();
        }
        watchBar(bar);
        watch(content);

        // QDockWidgetLayout keeps the title bar flush with the dock edges and
        // ignores contentsMargins for it. Place the title bar inside the same
        // margins as the content so the gap from the window edge stays even,
        // then move the content below the shifted title bar.
        const QMargins margins = _dock->contentsMargins();
        const QRect panel(_dock->rect().adjusted(margins.left(), margins.top(),
                                                 -margins.right(), -margins.bottom()));
        if (_bar)
        {
            int barHeight = _bar->height();
            if (barHeight <= 0 || barHeight > panel.height())
                barHeight = qMax(1, _bar->sizeHint().height());
            const QRect barRect(panel.left(), panel.top(), panel.width(), barHeight);
            if (_bar->geometry() != barRect)
                _bar->setGeometry(barRect);
            if (_content)
            {
                QRect contentRect = _content->geometry();
                const int neededTop = barRect.top() + barHeight;
                if (contentRect.top() < neededTop)
                {
                    contentRect.setTop(neededTop);
                    if (contentRect.height() > 2)
                        _content->setGeometry(contentRect);
                }
            }
        }
        if (_content)
            roundBottom(_content, _content->rect());
        if (!_overlay)
            _overlay = new DockBorderOverlay(_dock);
        if (_overlay)
        {
            // The dock may reserve outer margins (contentsMargins): the panel
            // and its border live inside them, so the overlay and the rounded
            // contour follow contentsRect(), not the whole dock rectangle.
            _overlay->setGeometry(panel);
            _overlay->raise();
            _overlay->update();
        }
        _applying = false;
    }

    static void roundBottom(QWidget *widget, const QRect &rect)
    {
        if (!widget)
            return;
        if (rect.width() < 4 || rect.height() < 4)
            return;
        const qreal radius = qMin(qreal(kDockCornerRadius),
                                  qMin(rect.width(), rect.height()) / 2.0);
        QPainterPath path;
        path.addRoundedRect(QRectF(rect), radius, radius);
        QPainterPath square;
        square.addRect(QRectF(rect.left(), rect.top(),
                              rect.width(), rect.height() / 2.0 + 1.0));
        path = path.united(square);
        widget->setMask(QRegion(path.toFillPolygon().toPolygon()));
    }

    QWidget *_dock;
    QWidget *_bar;
    QWidget *_content;
    QWidget *_overlay;
    bool     _applying;
};
}

//----------------------------------------------

DockContentHost::DockContentHost(QWidget *parent)
    : QWidget(parent)
    , _layout(new QVBoxLayout(this))
{
    setAttribute(Qt::WA_StyledBackground, true);
    _layout->setContentsMargins(DockPanel::ContentPadding, DockPanel::ContentPadding,
                                DockPanel::ContentPadding, DockPanel::ContentPadding);
    _layout->setSpacing(DockPanel::ContentSpacing);
}

//----------------------------------------------

QVBoxLayout *DockContentHost::contentLayout() const
{
    return _layout;
}

//----------------------------------------------

void DockContentHost::applyTheme(const QString &panel, const QString &border)
{
    Q_UNUSED(border);
    setStyleSheet(QString::fromUtf8(
        "QWidget#%1 {"
        "  background:%2; border:none;"
        "  border-bottom-left-radius:%3px; border-bottom-right-radius:%3px; }")
                  .arg(objectName(), panel).arg(kDockCornerRadius));
}

//----------------------------------------------

void DockPanel::configureFrame(QDockWidget *dock)
{
    if (!dock)
        return;
    dock->setContentsMargins(FrameMargin, FrameMargin, 0, FrameMargin);
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    dock->setFeatures(QDockWidget::DockWidgetMovable
                      | QDockWidget::DockWidgetFloatable);
}

//----------------------------------------------

DockTitleBar::DockTitleBar(QString title, QWidget *parent)
    : QWidget(parent)
    , _label(new QLabel(title, this))
    , _list(new DockTitleButton(QString::fromUtf8("dock_list"), this))
    , _help(new DockTitleButton(QString::fromUtf8("dock_help"), this))
    , _textColor(160, 160, 160)
    , _accentColor(160, 160, 160)
    , _borderColor(160, 160, 160)
    , _listHovered(false)
    , _helpHovered(false)
{
    setObjectName(QString::fromUtf8("dockTitleBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    _label->setObjectName(QString::fromUtf8("dockTitleLabel"));
    _label->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    _list->setObjectName(QString::fromUtf8("dockListButton"));
    _list->setFixedSize(20, 20);
    _list->setFlat(true);
    _list->setFocusPolicy(Qt::NoFocus);
    _list->setCursor(Qt::PointingHandCursor);
    _list->setToolTip(tr("Other panels"));
    _list->installEventFilter(this);
    _list->hide();
    connect(_list, SIGNAL(clicked()), this, SIGNAL(panelsRequested()));

    _help->setObjectName(QString::fromUtf8("dockHelpButton"));
    _help->setFixedSize(20, 20);
    _help->setFlat(true);
    _help->setFocusPolicy(Qt::NoFocus);
    _help->setCursor(Qt::PointingHandCursor);
    _help->setToolTip(tr("Open help for this panel"));
    _help->installEventFilter(this);
    _help->hide();
    connect(_help, SIGNAL(clicked()), this, SIGNAL(helpRequested()));
    updateButtonIcons();

    QHBoxLayout *lay = new QHBoxLayout(this);
    lay->setContentsMargins(12, 8, 12, 8);
    lay->setSpacing(6);
    lay->addWidget(_label, 1);
    lay->addWidget(_list, 0, Qt::AlignVCenter);
    lay->addWidget(_help, 0, Qt::AlignVCenter);
    if (QWidget *dock = parentWidget())
        new DockRoundClip(dock, this);
}

//----------------------------------------------

void DockTitleBar::updateButtonIcons()
{
    if (_list)
    {
        DockTitleButton *button = static_cast<DockTitleButton *>(_list);
        button->setColors(_textColor, _borderColor, _accentColor);
        button->setHovered(_listHovered);
    }
    if (_help)
    {
        DockTitleButton *button = static_cast<DockTitleButton *>(_help);
        button->setColors(_textColor, _borderColor, _accentColor);
        button->setHovered(_helpHovered);
    }
}

//----------------------------------------------

bool DockTitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (event && (watched == _list || watched == _help)
            && (event->type() == QEvent::Enter || event->type() == QEvent::Leave))
    {
        const bool hovered = event->type() == QEvent::Enter;
        if (watched == _list)
            _listHovered = hovered;
        else
            _helpHovered = hovered;
        updateButtonIcons();
    }
    return QWidget::eventFilter(watched, event);
}

//----------------------------------------------

void DockTitleBar::setHelpEnabled(bool enabled)
{
    if (!_help)
        return;
    _help->setVisible(enabled);
}

//----------------------------------------------

bool DockTitleBar::helpEnabled() const
{
    return _help && !_help->isHidden();
}

//----------------------------------------------

void DockTitleBar::setListEnabled(bool enabled)
{
    if (!_list)
        return;
    _list->setVisible(enabled);
}

//----------------------------------------------

bool DockTitleBar::listEnabled() const
{
    return _list && !_list->isHidden();
}

//----------------------------------------------

QPoint DockTitleBar::panelsMenuAnchor() const
{
    if (!_list)
        return mapToGlobal(QPoint(width(), height()));
    return _list->mapToGlobal(QPoint(_list->width(), _list->height()));
}

//----------------------------------------------

void DockTitleBar::retranslateUi()
{
    if (_help)
        _help->setToolTip(tr("Open help for this panel"));
    if (_list)
        _list->setToolTip(tr("Other panels"));
}

//----------------------------------------------

void DockTitleBar::setTitle(QString title)
{
    if (_label)
        _label->setText(title);
}

//----------------------------------------------

void DockTitleBar::applyTheme(QString panel, QString text, QString border, QString muted)
{
    Q_UNUSED(muted);
    _textColor = QColor(text);
    _borderColor = QColor(border);
    _accentColor = AppSettings::instance()->accentColor();
    updateButtonIcons();
    setStyleSheet(QString::fromUtf8(
        "DockTitleBar {"
        "  background:%1; border:none; border-bottom:1px solid %3;"
        "  border-top-left-radius:10px; border-top-right-radius:10px; }"
        "QLabel#dockTitleLabel {"
        "  background:transparent; color:%2; border:none;"
        "  font-size:12px; font-weight:600; }")
                      .arg(panel, text, border));
    if (QWidget *dock = parentWidget())
    {
        if (QWidget *overlay = dock->findChild<QWidget *>(
                QString::fromUtf8("dockBorderOverlay")))
            overlay->update();
    }
}

//----------------------------------------------

QSize DockTitleBar::sizeHint() const
{
    return QSize(160, 34);
}

//----------------------------------------------

QSize DockTitleBar::minimumSizeHint() const
{
    return QSize(80, 34);
}
