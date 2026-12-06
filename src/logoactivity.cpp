#include "logoactivity.h"
//----------------------------------------------
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QImage>
#include <QLinearGradient>
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
#include <QTimer>
#include <QTransform>
#include <QVector>
#include <QtGlobal>
#include <QtMath>

//----------------------------------------------

static const int   kTickMs      = 33;
/** One cycle of 7 s: draw the stroke, drop the dot, rest, crumble the letter, fade out. */
static const int   kWriteMs     = 2700;
static const int   kFallMs      = 1800;
static const int   kRestMs      = 600;
/** The letter crumbles here: pieces leave it and spiral into the dot. */
static const int   kSpiralMs    = 4500;
static const int   kFadeMs      = 900;
static const int   kCycleMs     = kWriteMs + kFallMs + kRestMs + kSpiralMs + kFadeMs;
/** One sprite frame: 48 x 48 pixels on a transparent background. */
static const int   kFramePx     = 48;
/** Frames in the prerendered sheet: one cycle at about 57 ms per frame. */
static const int   kSheetFrames = 184;

static const qreal kStrokeWidth = 0.16;
static const qreal kDotRadius   = 0.09;
/** The dot rests a little below the middle of the letter, as in the logo. */
static const qreal kRestY       = 0.57;
/** Where the dot starts above the arms of the "U". */
static const qreal kStartY      = -0.12;
static const qreal kRestitution = 0.58;
static const int   kBounces     = 9;
static const qreal kGrowFrom    = 0.4;
/** Between a circle (1.0) and a flat bottom (0.0): flattens the base of the letter. */
static const qreal kBowlFlatten = 0.77;
/** How far the paint winds around the centre while it collapses. */
static const qreal kGalaxyTurns = 0.9;

static const char kLeftColor[]  = "#6E6BFF";
static const char kRightColor[] = "#24C3F2";
static const char kDotColor[]   = "#22D3EE";

static const qreal kPi = 3.14159265358979323846;

//----------------------------------------------

/**
 * @brief Centreline of the "U" from the left end through the bowl to the right end.
 *        Sampled by arc length, so equal index steps move at equal speed.
 */
static const QVector<QPointF> &centerline()
{
    static QVector<QPointF> points;
    if (!points.isEmpty())
        return points;

    const int kArm = 14;
    for (int i = 0; i < kArm; ++i)
        points.append(QPointF(0.22, 0.14 + (0.60 - 0.14) * i / qreal(kArm - 1)));

    const int kBowl = 26;
    for (int i = 1; i < kBowl; ++i)
    {
        const qreal a = kPi * i / qreal(kBowl - 1);
        const qreal c = qCos(a);
        const qreal s = qSin(a);
        const qreal ex = (c < 0.0 ? -1.0 : 1.0) * qPow(qAbs(c), kBowlFlatten);
        const qreal ey = qPow(qAbs(s), kBowlFlatten);
        points.append(QPointF(0.50 - 0.28 * ex, 0.60 + 0.28 * ey));
    }

    for (int i = 1; i < kArm; ++i)
        points.append(QPointF(0.78, 0.60 - (0.60 - 0.14) * i / qreal(kArm - 1)));
    return points;
}

//----------------------------------------------

struct FallStep
{
    FallStep()
        : startMs(0.0), durationMs(1.0), fromY(0.0), height(0.0), drop(false)
    {
    }

    qreal startMs;
    qreal durationMs;
    qreal fromY;
    qreal height;
    bool  drop;
};

//----------------------------------------------

/**
 * @brief The fall and the bounces as analytic parabolas: no integration in the loop.
 *        Bounce heights fall by the square of the restitution coefficient.
 */
static const QVector<FallStep> &fallSteps()
{
    static QVector<FallStep> steps;
    if (!steps.isEmpty())
        return steps;

    const qreal drop = kRestY - kStartY;
    // Total time of the drop plus N bounces, in units of the drop time.
    qreal units = 1.0;
    qreal height = drop * kRestitution * kRestitution;
    for (int i = 0; i < kBounces; ++i)
    {
        units += 2.0 * qSqrt(height / drop);
        height *= kRestitution * kRestitution;
    }
    const qreal dropMs = qreal(kFallMs) / units;

    FallStep first;
    first.startMs = 0.0;
    first.durationMs = dropMs;
    first.fromY = kStartY;
    first.height = drop;
    first.drop = true;
    steps.append(first);

    qreal time = dropMs;
    height = drop * kRestitution * kRestitution;
    for (int i = 0; i < kBounces; ++i)
    {
        FallStep step;
        step.startMs = time;
        step.durationMs = 2.0 * qSqrt(height / drop) * dropMs;
        step.fromY = kRestY;
        step.height = height;
        step.drop = false;
        steps.append(step);
        time += step.durationMs;
        height *= kRestitution * kRestitution;
    }
    return steps;
}

//----------------------------------------------

/** @brief Dot centre for the given time inside the fall phase. */
static QPointF dotCentreAt(qreal ms, qreal *radiusScale)
{
    const QVector<FallStep> &steps = fallSteps();
    if (radiusScale)
        *radiusScale = 1.0;
    if (ms <= 0.0)
    {
        if (radiusScale)
            *radiusScale = kGrowFrom;
        return QPointF(0.50, kStartY);
    }
    for (int i = 0; i < steps.size(); ++i)
    {
        const FallStep &step = steps.at(i);
        if (ms > step.durationMs + step.startMs && i + 1 < steps.size())
            continue;
        qreal p = (ms - step.startMs) / step.durationMs;
        if (p < 0.0)
            p = 0.0;
        if (p > 1.0)
            p = 1.0;
        if (radiusScale)
        {
            // The dot is still growing while it approaches the bowl.
            const qreal grow = qMin(1.0, ms / (kFallMs * 0.6));
            *radiusScale = kGrowFrom + (1.0 - kGrowFrom) * grow;
        }
        if (step.drop)
            return QPointF(0.50, step.fromY + step.height * p * p);
        return QPointF(0.50, step.fromY - step.height * 4.0 * p * (1.0 - p));
    }
    return QPointF(0.50, kRestY);
}

//----------------------------------------------

/** @brief Map the unit square into the given rect, keeping the mark square. */
static QTransform markTransform(const QRectF &rect)
{
    const qreal side = qMin(rect.width(), rect.height());
    QTransform transform;
    transform.translate(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0);
    transform.scale(side, side);
    return transform;
}

//----------------------------------------------

/** @brief A point on the centreline at the given progress (0..1). */
static QPointF pointAt(qreal progress)
{
    const QVector<QPointF> &points = centerline();
    if (points.isEmpty())
        return QPointF(0.5, 0.5);
    const int last = points.size() - 1;
    const qreal exact = qBound(0.0, progress, 1.0) * last;
    int full = int(exact);
    if (full >= last)
        return points.last();
    if (full < 0)
        full = 0;
    const qreal frac = exact - full;
    const QPointF a = points.at(full);
    const QPointF b = points.at(full + 1);
    return QPointF(a.x() + (b.x() - a.x()) * frac, a.y() + (b.y() - a.y()) * frac);
}

//----------------------------------------------

/** @brief Stroke path from the start up to the given progress (0..1). */
struct Particle
{
    Particle()
        : position(0.0, 0.0), along(0.0), radius(0.0), detach(0.0), arrive(1.0)
    {
    }

    QPointF position;
    qreal   along;
    qreal   radius;
    qreal   detach;
    // The moment the dot reaches the centre: the particle exists until then and dies
    // only by flying into the dot, never in mid air.
    qreal   arrive;
};

//----------------------------------------------

/** @brief A stable pseudo-random value in 0..1 for the given index. */
static qreal noiseValue(int index, qreal seed)
{
    qreal value = qSin(index * 12.9898 + seed) * 43758.5453;
    value -= qFloor(value);
    return value;
}

//----------------------------------------------

/**
 * @brief The mark itself: paint dots spread over the whole thickness of the letter.
 *        Every phase draws the mark from these dots, so a dot that leaves leaves a
 *        hole exactly where it sat, and a dot that stays keeps its own colour.
 */
static const QVector<Particle> &particles()
{
    static QVector<Particle> list;
    if (!list.isEmpty())
        return list;

    const int alongCount = 280;
    const int rowCount = 7;
    const qreal rowStep = 0.020;
    const qreal middleRow = (rowCount - 1) / 2.0;
    int index = 0;
    for (int i = 0; i < alongCount; ++i)
    {
        const qreal along = (i + 0.5) / qreal(alongCount);
        const QPointF base = pointAt(along);
        QPointF tangent = pointAt(qMin(1.0, along + 0.004)) - pointAt(qMax(0.0, along - 0.004));
        const qreal length = qSqrt(tangent.x() * tangent.x() + tangent.y() * tangent.y());
        if (length > 0.0)
            tangent /= length;
        const QPointF normal(-tangent.y(), tangent.x());
        for (int r = 0; r < rowCount; ++r)
        {
            Particle dot;
            const qreal offset = (r - middleRow) * rowStep;
            dot.position = base
                           + normal * (offset + (noiseValue(index, 4.2) - 0.5) * 0.012)
                           + tangent * ((noiseValue(index, 8.9) - 0.5) * 0.006);
            dot.along = along;
            dot.radius = kStrokeWidth * 0.115 + 0.008 * noiseValue(index, 12.5);
            dot.detach = 0.02 + 0.72 * noiseValue(index, 19.7);
            dot.arrive = qMin(0.96, dot.detach + 0.28 + 0.55 * noiseValue(index, 27.3));
            list.append(dot);
            ++index;
        }
    }
    return list;
}

//----------------------------------------------

/**
 * @brief Draw the mark as dots and pull the left ones into the centre.
 *        writeProgress 1 shows the whole letter, dissolve 0 keeps every dot in place.
 */
#if 0 // removed: the mark is drawn from dots, see paintLetter() below
{
    static QVector<QPointF> line;
    if (!line.isEmpty())
        return line;
    const int count = 320;
    for (int i = 0; i <= count; ++i)
        line.append(pointAt(qreal(i) / qreal(count)));
    return line;
}

//----------------------------------------------

/** @brief Detach times of the pieces that sit on each dense segment. */
static const QVector<QVector<qreal> > &segmentPieces()
{
    static QVector<QVector<qreal> > buckets;
    if (!buckets.isEmpty())
        return buckets;
    const int segments = denseLine().size() - 1;
    if (segments <= 0)
        return buckets;
    buckets.resize(segments);
    const QVector<Fragment> &list = fragments();
    for (int i = 0; i < list.size(); ++i)
    {
        int segment = int(list.at(i).along * segments);
        if (segment >= segments)
            segment = segments - 1;
        if (segment < 0)
            segment = 0;
        buckets[segment].append(list.at(i).detach);
    }
    return buckets;
}

//----------------------------------------------

/** @brief The letter crumbles: the stroke erodes and the pieces spiral into the dot. */
static void paintCrumble(QPainter *painter, qreal progress, qreal alpha)
{
    const QVector<QPointF> &line = denseLine();
    const QVector<QVector<qreal> > &buckets = segmentPieces();
    const QColor baseLeft(QString::fromLatin1(kLeftColor));
    const QColor baseRight(QString::fromLatin1(kRightColor));
    const int segments = line.size() - 1;

    const QVector<Fragment> &list = fragments();

    painter->setBrush(Qt::NoBrush);
    for (int i = 0; i < segments && i < buckets.size(); ++i)
    {
        const QVector<qreal> &pieceTimes = buckets.at(i);
        if (pieceTimes.isEmpty())
            continue;
        int left = 0;
        for (int k = 0; k < pieceTimes.size(); ++k)
        {
            if (pieceTimes.at(k) > progress)
                ++left;
        }
        if (left == 0)
            continue;
        const qreal along = qreal(i) / qreal(segments > 0 ? segments : 1);
        QColor colour(int(baseLeft.red() + (baseRight.red() - baseLeft.red()) * along),
                      int(baseLeft.green() + (baseRight.green() - baseLeft.green()) * along),
                      int(baseLeft.blue() + (baseRight.blue() - baseLeft.blue()) * along));
        const qreal share = qreal(left) / qreal(pieceTimes.size());
        colour.setAlphaF(qBound(0.0, share * alpha, 1.0));
        painter->setPen(QPen(colour, kStrokeWidth * (0.25 + 0.75 * share),
                             Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawLine(line.at(i), line.at(i + 1));
    }

    const QPointF centre(0.50, kRestY);
    painter->setPen(Qt::NoPen);
    for (int i = 0; i < list.size(); ++i)
    {
        const Fragment &piece = list.at(i);
        if (progress < piece.detach)
            continue;
        const qreal flight = (progress - piece.detach) / qMax(1.0 - piece.detach, 0.01);
        const QPointF start = pointAt(piece.along) + QPointF(piece.dx, piece.dy);
        const QPointF vector = start - centre;
        const qreal radius = qSqrt(vector.x() * vector.x() + vector.y() * vector.y());
        const qreal baseAngle = qAtan2(vector.y(), vector.x());
        // Inner paint runs faster: that is what bends the pieces into a spiral.
        const qreal spin = 0.35 + 0.30 / qMax(radius, 0.12);
        const qreal angle = baseAngle + 2.0 * kPi * kGalaxyTurns * qPow(flight, 1.25) * spin;
        const qreal shrink = qPow(1.0 - flight, 0.85);
        const QPointF position(centre.x() + qCos(angle) * radius * shrink,
                               centre.y() + qSin(angle) * radius * shrink);
        const qreal along = piece.along;
        QColor colour(int(baseLeft.red() + (baseRight.red() - baseLeft.red()) * along),
                      int(baseLeft.green() + (baseRight.green() - baseLeft.green()) * along),
                      int(baseLeft.blue() + (baseRight.blue() - baseLeft.blue()) * along));
        // A piece keeps its colour and brightness and simply shrinks into the dot.
        colour.setAlphaF(alpha);
        painter->setBrush(colour);
        const qreal size = piece.grain * (1.0 - flight * flight);
        painter->drawEllipse(position, size, size);
    }
}

//----------------------------------------------

#endif

//----------------------------------------------

/**
 * @brief Draw the mark as dots and pull the left ones into the centre.
 *        writeProgress 1 shows the whole letter, dissolve 0 keeps every dot in place.
 */
static qreal paintLetter(QPainter *painter, qreal writeProgress, qreal dissolve, qreal alpha)
{
    const QVector<Particle> &list = particles();
    const QColor baseLeft(QString::fromLatin1(kLeftColor));
    const QColor baseRight(QString::fromLatin1(kRightColor));
    const QPointF centre(0.50, kRestY);
    int aliveCount = 0;

    painter->setPen(Qt::NoPen);
    for (int i = 0; i < list.size(); ++i)
    {
        const Particle &part = list.at(i);
        if (part.along > writeProgress + 0.02)
            continue;
        // A particle lives until it flies into the dot and dies only there.
        if (dissolve > 0.0 && part.arrive <= dissolve)
            continue;
        ++aliveCount;

        QColor colour(int(baseLeft.red() + (baseRight.red() - baseLeft.red()) * part.along),
                      int(baseLeft.green() + (baseRight.green() - baseLeft.green()) * part.along),
                      int(baseLeft.blue() + (baseRight.blue() - baseLeft.blue()) * part.along));

        // The head of the mark is lighter while the letter is being written.
        if (writeProgress < 1.0)
        {
            const qreal head = qBound(0.0, 1.0 - (writeProgress - part.along) / 0.05, 1.0);
            if (head > 0.0)
            {
                const qreal k = head * 0.45;
                colour = QColor(int(colour.red() + (255 - colour.red()) * k),
                                int(colour.green() + (255 - colour.green()) * k),
                                int(colour.blue() + (255 - colour.blue()) * k));
            }
        }

        colour.setAlphaF(alpha);
        painter->setBrush(colour);

        if (dissolve > 0.0 && part.detach <= dissolve)
        {
            const qreal flight = qBound(0.0, (dissolve - part.detach)
                                             / qMax(part.arrive - part.detach, 0.01), 1.0);
            const QPointF vector = part.position - centre;
            const qreal distance = qSqrt(vector.x() * vector.x() + vector.y() * vector.y());
            const qreal baseAngle = qAtan2(vector.y(), vector.x());
            // Inner dots run faster: that is what winds the dots into a spiral.
            const qreal spin = 0.35 + 0.30 / qMax(distance, 0.12);
            // A small drift at the start, then the dot rushes in: the pull is weakest
            // at the letter and strongest near the centre.
            // The dots wind around the centre, and the angle is fixed at 80% of the
            // flight: from there the dot dives straight in instead of circling the dot.
            const qreal wind = qPow(qMin(flight / 0.80, 1.0), 3.0);
            const qreal angle = baseAngle + 2.0 * kPi * kGalaxyTurns * wind * spin;
            const qreal shrink = 1.0 - (0.15 * flight + 0.85 * qPow(flight, 2.2));
            // A short pull away from the letter first, so the contour stays readable.
            const qreal puff = 0.020 * qMin(1.0, flight * 8.0) * (1.0 - flight);
            const QPointF position(centre.x() + qCos(angle) * (distance * shrink + puff),
                                   centre.y() + qSin(angle) * (distance * shrink + puff));
            const qreal size = part.radius * (1.0 - 0.45 * flight);
            painter->drawEllipse(position, size, size);
            continue;
        }

        painter->drawEllipse(part.position, part.radius, part.radius);
    }

    return list.isEmpty() ? 1.0 : qreal(aliveCount) / qreal(list.size());
}

//----------------------------------------------

LogoActivity::LogoActivity(QWidget *parent)
    : QWidget(parent)
    , _timer(new QTimer(this))
    , _startedMs(0)
    , _phaseBase(0.0)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(sizeHint());
    hide();
    // The frames are prerendered once, at startup, and only blitted afterwards.
    spriteSheet();
    _timer->setInterval(kTickMs);
    connect(_timer, SIGNAL(timeout()), this, SLOT(sltTick()));
}

//----------------------------------------------

QSize LogoActivity::sizeHint() const
{
    return QSize(32, 32);
}

//----------------------------------------------

QSize LogoActivity::minimumSizeHint() const
{
    return QSize(32, 32);
}

//----------------------------------------------

int LogoActivity::cycleMs()
{
    return kCycleMs;
}

//----------------------------------------------

int LogoActivity::framePx()
{
    return kFramePx;
}

//----------------------------------------------

int LogoActivity::frameCount()
{
    return kSheetFrames;
}

//----------------------------------------------

const QImage &LogoActivity::spriteSheet()
{
    static QImage sheet;
    if (!sheet.isNull())
        return sheet;

    sheet = QImage(kSheetFrames * kFramePx, kFramePx, QImage::Format_ARGB32_Premultiplied);
    sheet.fill(Qt::transparent);
    for (int i = 0; i < kSheetFrames; ++i)
    {
        QPainter painter(&sheet);
        painter.setRenderHint(QPainter::Antialiasing, true);
        paintMark(&painter, QRectF(i * kFramePx, 0, kFramePx, kFramePx),
                  qreal(i) / qreal(kSheetFrames), 1.0);
    }

    // The same sheet next to the settings, so the frames can be looked at outside
    // the program.
    const QString dir = QCoreApplication::applicationDirPath()
                        + QString::fromLatin1("/config");
    QDir().mkpath(dir);
    sheet.save(dir + QString::fromLatin1("/activity_sheet.png"), "PNG");
    return sheet;
}

//----------------------------------------------

bool LogoActivity::isActive() const
{
    return _timer && _timer->isActive();
}

//----------------------------------------------

void LogoActivity::setActive(bool active)
{
    if (active)
    {
        // The live text refreshes its alpha many times per second and calls this on
        // every refresh: the cycle must start once, not restart on each call.
        if (!_timer->isActive())
        {
            _startedMs = QDateTime::currentMSecsSinceEpoch();
            _timer->start();
        }
        show();
        update();
        return;
    }
    // Keep the phase, so the next run continues from where this one stopped.
    _phaseBase = phase();
    if (_timer->isActive())
        _timer->stop();
    hide();
}

//----------------------------------------------

void LogoActivity::sltTick()
{
    // Nothing to animate while the window is hidden or minimised.
    if (!isVisible())
        return;
    update();
}

//----------------------------------------------

qreal LogoActivity::phase() const
{
    if (_startedMs <= 0)
        return _phaseBase;
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - _startedMs;
    const qint64 cycle = qint64(kCycleMs) > 0 ? qint64(kCycleMs) : 1;
    qreal value = _phaseBase + qreal(elapsed % cycle) / qreal(cycle);
    return value - qFloor(value);
}

//----------------------------------------------

void LogoActivity::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    const QImage &sheet = spriteSheet();
    if (sheet.isNull())
        return;

    int index = int(phase() * kSheetFrames);
    index %= kSheetFrames;
    if (index < 0)
        index = 0;

    const int side = qMin(width(), height());
    if (side <= 0)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const QRect target((width() - side) / 2, (height() - side) / 2, side, side);
    painter.drawImage(target, sheet, QRect(index * kFramePx, 0, kFramePx, kFramePx));
}

//----------------------------------------------

void LogoActivity::paintMark(QPainter *painter, const QRectF &rect, qreal phase, qreal alpha)
{
    if (!painter || rect.width() <= 0.0 || rect.height() <= 0.0)
        return;
    qreal value = phase - qFloor(phase);
    if (value < 0.0)
        value += 1.0;
    const qreal ms = value * kCycleMs;
    qreal fadeAlpha = qBound(0.0, alpha, 1.0);
    if (fadeAlpha <= 0.0)
        return;

    painter->save();
    painter->setTransform(markTransform(rect), true);

    qreal writeProgress = 1.0;
    bool dotVisible = false;
    QPointF dot(0.50, kRestY);
    qreal dotScale = 1.0;
    qreal dissolve = 0.0;

    if (ms < kWriteMs)
    {
        writeProgress = ms / qreal(kWriteMs);
    }
    else if (ms < kWriteMs + kFallMs)
    {
        dotVisible = true;
        dot = dotCentreAt(ms - kWriteMs, &dotScale);
    }
    else if (ms < kWriteMs + kFallMs + kRestMs)
    {
        dotVisible = true;
    }
    else if (ms < kWriteMs + kFallMs + kRestMs + kSpiralMs)
    {
        // The letter stays where it is and crumbles: pieces leave it, and the stroke
        // loses exactly those pieces while the rest of the letter holds its shape.
        dissolve = qBound(0.0, (ms - kWriteMs - kFallMs - kRestMs) / qreal(kSpiralMs + kFadeMs), 1.0);

        dotVisible = true;
    }
    else
    {
        // Only the dot is left, and it shrinks away.
        dotVisible = true;
        dissolve = qBound(0.0, (ms - kWriteMs - kFallMs - kRestMs) / qreal(kSpiralMs + kFadeMs), 1.0);
    }

    const qreal aliveShare = paintLetter(painter, writeProgress, dissolve, fadeAlpha);

    if (dissolve > 0.0)
    {
        // The dot gives up size exactly in step with the particles that have died in
        // it, and finishes fading a little after the last one is gone.
        const qreal deathScale = 0.30 + 0.70 * aliveShare;
        const qreal tailScale = qBound(0.0, (1.0 - dissolve) / 0.15, 1.0);
        dotScale = qMin(deathScale, tailScale);
    }

    if (dotVisible)
    {
        QColor colour(QString::fromLatin1(kDotColor));
        colour.setAlphaF(fadeAlpha);
        painter->setPen(Qt::NoPen);
        painter->setBrush(colour);
        painter->drawEllipse(dot, kDotRadius * dotScale, kDotRadius * dotScale);
    }

    painter->restore();
}
