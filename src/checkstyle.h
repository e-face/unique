#ifndef CHECKSTYLE_H
#define CHECKSTYLE_H

#include <QProxyStyle>

/**
 * @brief One checkbox look for the whole program.
 *
 * Sits on top of the current application style and paints the indicator itself:
 * a rounded square with a thin border of the theme. A checked box keeps that
 * square and adds an accent square inside it, exactly two thirds of its side
 * and centered (one sixth of the side as a gap on every side). There is no
 * tick mark. Colours come from the application theme (AppSettings: input
 * fill, border and accent), so light and dark themes and a theme change work
 * without a restart.
 *
 * The side is 18 px: the inner square is 12 px and the gap is 3 px, which is
 * exactly 2/3 and 1/6 on whole pixels (15 px would give 10 px and 2.5 px).
 */
class CheckStyle : public QProxyStyle
{
public:
    explicit CheckStyle(QStyle *base = 0);

    /** Side of the checkbox square in pixels. */
    static int indicatorSide();

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget = 0) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option = 0,
                    const QWidget *widget = 0) const override;
};

#endif // CHECKSTYLE_H
