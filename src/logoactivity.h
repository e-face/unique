#ifndef LOGOACTIVITY_H
#define LOGOACTIVITY_H

//----------------------------------------------
#include <QWidget>

//----------------------------------------------
class QPainter;
class QImage;
class QTimer;

//----------------------------------------------

/**
 * @brief Waiting mark built from the Unique logo: the stroke of the "U" and its dot.
 *
 * One cycle for every kind of work. The stroke draws itself, the dot grows, falls
 * into the bowl and bounces with a damping amplitude, the mark rests, then the
 * stroke winds along a spiral into the dot and everything fades out. No background
 * is painted; the colours are the logo's own.
 */
class LogoActivity : public QWidget
{
    Q_OBJECT
public:
    explicit LogoActivity(QWidget *parent = 0);

    void setActive(bool active);
    bool isActive() const;

    virtual QSize sizeHint() const;
    virtual QSize minimumSizeHint() const;

    /**
     * @brief Draw the mark for a cycle phase (0..1) at the given alpha (0..1).
     *        Shared by every place that shows the mark, at any size.
     */
    static void paintMark(QPainter *painter, const QRectF &rect, qreal phase, qreal alpha);

    /**
     * @brief The whole cycle prerendered once into one image on a transparent
     *        background: frameCount() frames of framePx() x framePx() side by side.
     *        The widget only blits a frame from it; nothing is drawn per tick.
     */
    static const QImage &spriteSheet();
    static int framePx();
    static int frameCount();

    /** @brief Length of one full cycle in milliseconds. */
    static int cycleMs();

protected:
    virtual void paintEvent(QPaintEvent *event);

private slots:
    void sltTick();

private:
    qreal  phase() const;

    QTimer *_timer;
    qint64  _startedMs;
    /** Phase kept between runs: the next one starts where the previous one stopped. */
    qreal   _phaseBase;
};

#endif // LOGOACTIVITY_H
