#include "checkstyle.h"

#include <QColor>
#include <QMenu>
#include <QPainter>
#include <QPen>
#include <QStyleOption>
#include <QPixmap>
#include <QStyleOptionButton>
#include <QStyleOptionMenuItem>

#include "appsettings.h"

//----------------------------------------------

namespace {

const int kSide = 18;          // 18 px: inner 12 px = 2/3, gap 3 px = 1/6 on whole pixels
const int kBorderWidth = 1;

/** Mixes two colours: 0 keeps @p a, 1 gives @p b. */
QColor blended(const QColor &a, const QColor &b, qreal amount)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * amount,
                            a.greenF() + (b.greenF() - a.greenF()) * amount,
                            a.blueF() + (b.blueF() - a.blueF()) * amount,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * amount);
}

} // namespace

//----------------------------------------------

CheckStyle::CheckStyle(QStyle *base)
    : QProxyStyle(base)
{
}

//----------------------------------------------

int CheckStyle::indicatorSide()
{
    return kSide;
}

//----------------------------------------------

QIcon CheckStyle::checkboxIcon(bool checked)
{
    const int side = indicatorSide();
    QPixmap pixmap(side, side);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    QStyleOptionButton option;
    option.rect = QRect(0, 0, side, side);
    option.state = QStyle::State_Enabled
            | (checked ? QStyle::State_On : QStyle::State_Off);
    CheckStyle style;
    style.drawPrimitive(QStyle::PE_IndicatorCheckBox, &option, &painter);
    painter.end();
    return QIcon(pixmap);
}

//----------------------------------------------

QString CheckStyle::checkboxMenuStyleSheet()
{
    // 41 px instead of 38 px moves the label 3 px right; QMenu::icon left: 3px
    // moves the square icon by the same 3 px, so the gap between them stays.
    return QString::fromUtf8("QMenu::item { padding-left: 41px; } QMenu::icon { left: 3px; }");
}

//----------------------------------------------

void CheckStyle::styleCheckboxMenu(QMenu *menu)
{
    if (menu)
        menu->setStyleSheet(checkboxMenuStyleSheet());
}

//----------------------------------------------

void CheckStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                               QPainter *painter, const QWidget *widget) const
{
    if (element != PE_IndicatorCheckBox && element != PE_IndicatorMenuCheckMark)
    {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
    if (!option || !painter)
        return;

    // A checkable menu item gets the very same square as a checkbox: keep the
    // QStyleOptionMenuItem checked flag when the style passes that option.
    QStyleOption opt(*option);
    if (element == PE_IndicatorMenuCheckMark)
    {
        bool on = (option->state & State_On) != 0;
        if (const QStyleOptionMenuItem *item =
                qstyleoption_cast<const QStyleOptionMenuItem *>(option))
            on = item->checked != 0;
        opt.state &= ~(State_On | State_NoChange);
        if (on)
            opt.state |= State_On;
    }

    const AppSettings *settings = AppSettings::instance();
    const bool enabled = (opt.state & State_Enabled) != 0;
    const bool hovered = (opt.state & State_MouseOver) != 0;
    const bool checked = (opt.state & State_On) != 0;
    const bool partial = (opt.state & State_NoChange) != 0;

    QColor fill = settings->inputColor();
    QColor border = settings->borderColor();
    QColor accent = settings->accentColor();
    if (hovered && enabled)
        fill = blended(fill, border, 0.12);
    if (!enabled)
    {
        // A disabled box keeps the shape and loses the colour.
        border = settings->mutedTextColor();
        accent = blended(settings->inputColor(), settings->mutedTextColor(), 0.7);
    }

    // The square is always the same size and sits in the middle of the area.
    QRect square(0, 0, kSide, kSide);
    square.moveCenter(opt.rect.center());

    const qreal radius = (kSide * 3 + 7) / 15;      // about 1/5 of the side: 4 px at 18
    const qreal innerRadius = radius * 2.0 / 3.0;   // keeps the inner square soft

    QPainter &p = *painter;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    QRectF outer(square.left(), square.top(), square.width(), square.height());
    outer.adjust(kBorderWidth / 2.0, kBorderWidth / 2.0,
                 -kBorderWidth / 2.0, -kBorderWidth / 2.0);
    p.setPen(QPen(border, kBorderWidth));
    p.setBrush(fill);
    p.drawRoundedRect(outer, radius, radius);

    if (checked || partial)
    {
        // Exactly 2/3 of the side, centered: the gap is 1/6 of the side.
        const int inner = kSide * 2 / 3;            // 12 px at 18
        const int gap = (kSide - inner) / 2;        // 3 px at 18
        const QRectF box(square.left() + gap, square.top() + gap, inner, inner);
        p.setPen(Qt::NoPen);
        p.setBrush(accent);
        if (partial)
        {
            // A tristate box shows a bar, not a full square.
            const qreal barHeight = inner / 3.0;
            p.drawRoundedRect(QRectF(box.left(), box.center().y() - barHeight / 2.0,
                                     box.width(), barHeight),
                              barHeight / 2.0, barHeight / 2.0);
        }
        else
        {
            p.drawRoundedRect(box, innerRadius, innerRadius);
        }
    }
    p.restore();
}

//----------------------------------------------

int CheckStyle::pixelMetric(PixelMetric metric, const QStyleOption *option,
                            const QWidget *widget) const
{
    switch (metric)
    {
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
        return kSide;
    case PM_CheckBoxLabelSpacing:
        return 6;
    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}
