#include "animatedwidgets/style/surfaceeffect.h"

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QEvent>
#include <QHoverEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPointer>
#include <QRadialGradient>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <QtMath>

#include <cmath>

namespace animatedwidgets {
namespace {

QColor scaledAlpha(QColor color, qreal factor) {
    if (!color.isValid())
        return {};
    color.setAlpha(qBound(0, qRound(color.alpha() * qBound(0.0, factor, 1.0)), 255));
    return color;
}

QPointF hoverEventPos(const QHoverEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position();
#else
    return event->posF();
#endif
}

SurfaceEffectStyle sanitizedStyle(SurfaceEffectStyle style) {
    style.sheenAngle = qIsFinite(style.sheenAngle) ? qBound(-75.0, style.sheenAngle, 75.0) : 25.0;
    style.sheenWidth = qIsFinite(style.sheenWidth) ? qBound(0.05, style.sheenWidth, 1.0) : 0.35;
    style.sheenDuration = qBound(50, style.sheenDuration, 10000);
    style.sheenInterval = qBound(0, style.sheenInterval, 60000);
    style.spotlightRadius = qIsFinite(style.spotlightRadius) ? qBound(12.0, style.spotlightRadius, 600.0) : 120.0;
    style.spotlightFadeDuration = qBound(0, style.spotlightFadeDuration, 3000);
    return style;
}

} // namespace

struct SurfaceEffect::Private {
    explicit Private(SurfaceEffect* owner, QWidget* target)
        : m_owner(owner)
        , m_target(target)
        , m_sheenAnimation(owner)
        , m_spotlightTransition(owner)
        , m_loopTimer(owner)
    {
        m_sheenAnimation.setEasingCurve(QEasingCurve::InOutSine);
        m_sheenAnimation.setDuration(m_style.sheenDuration);

        m_spotlightTransition.setEasingCurve(QEasingCurve::OutCubic);
        m_spotlightTransition.setDuration(m_style.spotlightFadeDuration);
        m_spotlightTransition.setTarget(0.0, true);

        m_loopTimer.setSingleShot(true);
    }

    void syncTargetHooks() {
        if (!m_target)
            return;

        const bool active = m_style.isActive();
        if (active && !m_filterInstalled) {
            m_target->installEventFilter(m_owner);
            m_filterInstalled = true;
        } else if (!active && m_filterInstalled) {
            m_target->removeEventFilter(m_owner);
            m_filterInstalled = false;
        }

        const bool wantsHover = m_style.spotlightEnabled
            || (m_style.sheenEnabled && m_style.sheenTrigger == SurfaceEffectStyle::SheenTrigger::OnHover);
        if (wantsHover && !m_target->testAttribute(Qt::WA_Hover))
            m_target->setAttribute(Qt::WA_Hover, true);
    }

    void notifyUpdated() {
        if (m_target)
            m_target->update();
        emit m_owner->updated();
    }

    bool canRunSheenLoop() const {
        return m_style.sheenEnabled
            && m_style.sheenTrigger == SurfaceEffectStyle::SheenTrigger::Loop
            && m_target
            && m_target->isVisible()
            && m_target->isEnabled();
    }

    bool isSheenAnimating() const {
        return m_sheenAnimation.state() == QAbstractAnimation::Running;
    }

    void scheduleLoopIfNeeded(bool immediateStart = false) {
        m_loopTimer.stop();
        if (!canRunSheenLoop() || isSheenAnimating())
            return;
        m_loopTimer.start(immediateStart ? 0 : m_style.sheenInterval);
    }

    void startSheen() {
        if (!m_style.sheenEnabled)
            return;
        if (m_target && !m_target->isEnabled())
            return;
        m_loopTimer.stop();
        m_sheenAnimation.stop();
        m_sheenActive = true;
        m_sheenProgress = 0.0;
        m_sheenAnimation.setDuration(m_style.sheenDuration);
        m_sheenAnimation.setStartValue(0.0);
        m_sheenAnimation.setEndValue(1.0);
        m_sheenAnimation.start();
        notifyUpdated();
    }

    void resetSheen() {
        m_loopTimer.stop();
        const bool wasActive = m_sheenActive || isSheenAnimating();
        m_sheenActive = false;
        m_sheenProgress = -1.0;
        m_sheenAnimation.stop();
        if (wasActive)
            notifyUpdated();
    }

    void paintSpotlight(QPainter& painter, const QPainterPath& clipPath) const {
        if (!m_style.spotlightEnabled || !m_style.spotlightColor.isValid() || m_style.spotlightColor.alpha() == 0)
            return;
        const qreal opacity = qBound(0.0, m_spotlightTransition.current().toDouble(), 1.0);
        if (opacity <= 1e-3 || m_style.spotlightRadius <= 1.0)
            return;

        QRadialGradient glow(m_spotlightPos, m_style.spotlightRadius);
        glow.setColorAt(0.0, scaledAlpha(m_style.spotlightColor, opacity));
        glow.setColorAt(0.32, scaledAlpha(m_style.spotlightColor, opacity * 0.72));
        glow.setColorAt(0.64, scaledAlpha(m_style.spotlightColor, opacity * 0.28));
        glow.setColorAt(0.86, scaledAlpha(m_style.spotlightColor, opacity * 0.08));
        glow.setColorAt(1.0, scaledAlpha(m_style.spotlightColor, 0.0));

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillPath(clipPath, glow);
        painter.restore();
    }

    void paintSheen(QPainter& painter, const QPainterPath& clipPath, const QRectF& bounds) const {
        if (!m_style.sheenEnabled || !m_sheenActive || !m_style.sheenColor.isValid() || m_style.sheenColor.alpha() == 0)
            return;
        const qreal progress = m_sheenProgress;
        if (progress < 0.0 || progress > 1.0 || bounds.isEmpty())
            return;

        const qreal rad = qDegreesToRadians(m_style.sheenAngle);
        const qreal nx = std::cos(rad);
        const qreal ny = std::sin(rad);
        const qreal halfExtent = 0.5 * (bounds.width() * std::abs(nx) + bounds.height() * std::abs(ny));
        const qreal bandHalfWidth = qMax(10.0, bounds.width() * m_style.sheenWidth * 0.5);
        const qreal travel = halfExtent + bandHalfWidth + 4.0;
        const qreal offset = -travel + 2.0 * travel * progress;

        const QPointF center = bounds.center() + QPointF(nx * offset, ny * offset);
        const QPointF start = center - QPointF(nx * bandHalfWidth, ny * bandHalfWidth);
        const QPointF end = center + QPointF(nx * bandHalfWidth, ny * bandHalfWidth);

        QLinearGradient band(start, end);
        band.setColorAt(0.0, scaledAlpha(m_style.sheenColor, 0.0));
        band.setColorAt(0.28, scaledAlpha(m_style.sheenColor, 0.30));
        band.setColorAt(0.50, m_style.sheenColor);
        band.setColorAt(0.72, scaledAlpha(m_style.sheenColor, 0.30));
        band.setColorAt(1.0, scaledAlpha(m_style.sheenColor, 0.0));

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillPath(clipPath, band);
        painter.restore();
    }

    SurfaceEffect* m_owner = nullptr;
    QPointer<QWidget> m_target;
    SurfaceEffectStyle m_style;
    QVariantAnimation m_sheenAnimation;
    ValueTransition m_spotlightTransition;
    QTimer m_loopTimer;
    QPointF m_spotlightPos;
    qreal m_sheenProgress = -1.0;
    bool m_filterInstalled = false;
    bool m_hovered = false;
    bool m_sheenActive = false;
};

SurfaceEffect::SurfaceEffect(QWidget* target, QObject* parent)
    : QObject(parent ? parent : target)
    , d(new Private(this, target))
{
    connect(&d->m_sheenAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        d->m_sheenProgress = value.toDouble();
        d->notifyUpdated();
    });

    connect(&d->m_sheenAnimation, &QVariantAnimation::finished, this, [this] {
        d->m_sheenActive = false;
        d->m_sheenProgress = -1.0;
        d->scheduleLoopIfNeeded(false);
        d->notifyUpdated();
    });

    connect(&d->m_spotlightTransition, &ValueTransition::valueChanged, this, [this] {
        d->notifyUpdated();
    });

    connect(&d->m_loopTimer, &QTimer::timeout, this, [this] {
        if (d->canRunSheenLoop())
            d->startSheen();
    });
}

SurfaceEffect::~SurfaceEffect() {
    if (d && d->m_target && d->m_filterInstalled)
        d->m_target->removeEventFilter(this);
}

const SurfaceEffectStyle& SurfaceEffect::effectStyle() const {
    return d->m_style;
}

void SurfaceEffect::setEffectStyle(const SurfaceEffectStyle& style) {
    const SurfaceEffectStyle next = sanitizedStyle(style);
    if (d->m_style == next)
        return;

    const bool sheenWasEnabled = d->m_style.sheenEnabled;
    const auto prevTrigger = d->m_style.sheenTrigger;
    const int prevInterval = d->m_style.sheenInterval;
    d->m_style = next;
    d->m_sheenAnimation.setDuration(next.sheenDuration);
    d->m_spotlightTransition.setDuration(next.spotlightFadeDuration);
    d->syncTargetHooks();

    if (!next.spotlightEnabled) {
        d->m_hovered = false;
        d->m_spotlightTransition.setTarget(0.0, true);
    }

    if (!next.sheenEnabled) {
        d->resetSheen();
    } else if (next.sheenTrigger == SurfaceEffectStyle::SheenTrigger::Loop) {
        const bool startNow = !sheenWasEnabled || prevTrigger != SurfaceEffectStyle::SheenTrigger::Loop;
        if (startNow || prevInterval != next.sheenInterval || (!d->isSheenAnimating() && !d->m_loopTimer.isActive()))
            d->scheduleLoopIfNeeded(startNow);
    } else {
        d->m_loopTimer.stop();
    }

    d->notifyUpdated();
}

bool SurfaceEffect::isActive() const {
    return d->m_style.isActive();
}

bool SurfaceEffect::isSheenEnabled() const {
    return d->m_style.sheenEnabled;
}

void SurfaceEffect::setSheenEnabled(bool enabled) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenEnabled = enabled;
    setEffectStyle(style);
}

SurfaceEffectStyle::SheenTrigger SurfaceEffect::sheenTrigger() const {
    return d->m_style.sheenTrigger;
}

void SurfaceEffect::setSheenTrigger(SurfaceEffectStyle::SheenTrigger trigger) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenTrigger = trigger;
    setEffectStyle(style);
}

QColor SurfaceEffect::sheenColor() const {
    return d->m_style.sheenColor;
}

void SurfaceEffect::setSheenColor(const QColor& color) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenColor = color;
    setEffectStyle(style);
}

qreal SurfaceEffect::sheenAngle() const {
    return d->m_style.sheenAngle;
}

void SurfaceEffect::setSheenAngle(qreal degrees) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenAngle = degrees;
    setEffectStyle(style);
}

qreal SurfaceEffect::sheenWidth() const {
    return d->m_style.sheenWidth;
}

void SurfaceEffect::setSheenWidth(qreal normalizedWidth) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenWidth = normalizedWidth;
    setEffectStyle(style);
}

int SurfaceEffect::sheenDuration() const {
    return d->m_style.sheenDuration;
}

void SurfaceEffect::setSheenDuration(int milliseconds) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenDuration = milliseconds;
    setEffectStyle(style);
}

int SurfaceEffect::sheenInterval() const {
    return d->m_style.sheenInterval;
}

void SurfaceEffect::setSheenInterval(int milliseconds) {
    SurfaceEffectStyle style = d->m_style;
    style.sheenInterval = milliseconds;
    setEffectStyle(style);
}

bool SurfaceEffect::isSpotlightEnabled() const {
    return d->m_style.spotlightEnabled;
}

void SurfaceEffect::setSpotlightEnabled(bool enabled) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightEnabled = enabled;
    setEffectStyle(style);
}

QColor SurfaceEffect::spotlightColor() const {
    return d->m_style.spotlightColor;
}

void SurfaceEffect::setSpotlightColor(const QColor& color) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightColor = color;
    setEffectStyle(style);
}

qreal SurfaceEffect::spotlightRadius() const {
    return d->m_style.spotlightRadius;
}

void SurfaceEffect::setSpotlightRadius(qreal radius) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightRadius = radius;
    setEffectStyle(style);
}

bool SurfaceEffect::spotlightBorderHighlight() const {
    return d->m_style.spotlightBorderHighlight;
}

void SurfaceEffect::setSpotlightBorderHighlight(bool enabled) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightBorderHighlight = enabled;
    setEffectStyle(style);
}

QColor SurfaceEffect::spotlightBorderColor() const {
    return d->m_style.spotlightBorderColor;
}

void SurfaceEffect::setSpotlightBorderColor(const QColor& color) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightBorderColor = color;
    setEffectStyle(style);
}

int SurfaceEffect::spotlightFadeDuration() const {
    return d->m_style.spotlightFadeDuration;
}

void SurfaceEffect::setSpotlightFadeDuration(int milliseconds) {
    SurfaceEffectStyle style = d->m_style;
    style.spotlightFadeDuration = milliseconds;
    setEffectStyle(style);
}

qreal SurfaceEffect::sheenProgress() const {
    return d->m_sheenActive ? qBound(0.0, d->m_sheenProgress, 1.0) : -1.0;
}

bool SurfaceEffect::isSheenRunning() const {
    return d->m_sheenActive && d->isSheenAnimating();
}

QPointF SurfaceEffect::spotlightPosition() const {
    return d->m_spotlightPos;
}

qreal SurfaceEffect::spotlightOpacity() const {
    return qBound(0.0, d->m_spotlightTransition.current().toDouble(), 1.0);
}

void SurfaceEffect::setSheenProgress(qreal progress) {
    d->m_loopTimer.stop();
    d->m_sheenAnimation.stop();
    if (progress < 0.0 || progress > 1.0) {
        d->m_sheenActive = false;
        d->m_sheenProgress = -1.0;
    } else {
        d->m_sheenActive = true;
        d->m_sheenProgress = progress;
    }
    d->notifyUpdated();
}

void SurfaceEffect::setSpotlightState(const QPointF& position, qreal opacity) {
    d->m_spotlightPos = position;
    const qreal clamped = qBound(0.0, opacity, 1.0);
    d->m_hovered = clamped > 0.0;
    d->m_spotlightTransition.setTarget(clamped, true);
    d->notifyUpdated();
}

void SurfaceEffect::playSheen() {
    d->startSheen();
}

void SurfaceEffect::stopSheen() {
    d->resetSheen();
}

void SurfaceEffect::paintOverlay(QPainter& painter, const QRectF& rect, qreal cornerRadius, bool circle) const {
    if (!d->m_style.isActive() || rect.isEmpty())
        return;
    const QPainterPath clip = SurfaceFillPainter::shapePath(rect, cornerRadius, circle);
    if (!clip.isEmpty())
        paintOverlay(painter, clip, rect);
}

void SurfaceEffect::paintOverlay(QPainter& painter, const QPainterPath& clipPath, const QRectF& bounds) const {
    if (!d->m_style.isActive() || clipPath.isEmpty() || bounds.isEmpty())
        return;
    d->paintSpotlight(painter, clipPath);
    d->paintSheen(painter, clipPath, bounds);
}

void SurfaceEffect::paintBorderOverlay(QPainter& painter, const QRectF& rect, qreal cornerRadius,
                                       qreal borderWidth, bool circle) const {
    if (!d->m_style.spotlightEnabled || !d->m_style.spotlightBorderHighlight || rect.isEmpty())
        return;
    if (!d->m_style.spotlightBorderColor.isValid() || d->m_style.spotlightBorderColor.alpha() == 0)
        return;

    const qreal opacity = qBound(0.0, d->m_spotlightTransition.current().toDouble(), 1.0);
    if (opacity <= 1e-3 || d->m_style.spotlightRadius <= 1.0)
        return;

    const qreal width = qMax<qreal>(1.0, borderWidth);
    const auto border = PaintUtils::borderStroke(painter, rect, d->m_style.spotlightBorderColor, width);
    if (border.pen.style() == Qt::NoPen)
        return;

    QRadialGradient glow(d->m_spotlightPos, d->m_style.spotlightRadius * 0.9);
    glow.setColorAt(0.0, scaledAlpha(d->m_style.spotlightBorderColor, opacity));
    glow.setColorAt(0.55, scaledAlpha(d->m_style.spotlightBorderColor, opacity * 0.45));
    glow.setColorAt(1.0, scaledAlpha(d->m_style.spotlightBorderColor, 0.0));

    QPen pen(QBrush(glow), border.pen.widthF(), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(pen);
    if (circle) {
        const qreal side = qMin(border.rect.width(), border.rect.height());
        painter.drawEllipse(QRectF(border.rect.center().x() - side / 2.0, border.rect.center().y() - side / 2.0, side, side));
    } else {
        const qreal radius = qBound(0.0, cornerRadius, qMin(border.rect.width(), border.rect.height()) / 2.0);
        painter.drawRoundedRect(border.rect, radius, radius);
    }
    painter.restore();
}

bool SurfaceEffect::eventFilter(QObject* watched, QEvent* event) {
    if (watched != d->m_target || !d->m_style.isActive())
        return QObject::eventFilter(watched, event);

    switch (event->type()) {
    case QEvent::HoverEnter: {
        const auto* hover = static_cast<const QHoverEvent*>(event);
        d->m_hovered = true;
        if (d->m_style.spotlightEnabled && d->m_target->isEnabled()) {
            d->m_spotlightPos = hoverEventPos(hover);
            d->m_spotlightTransition.setDuration(d->m_style.spotlightFadeDuration);
            d->m_spotlightTransition.setTarget(1.0, d->m_style.spotlightFadeDuration <= 0);
            d->notifyUpdated();
        }
        if (d->m_style.sheenEnabled
            && d->m_style.sheenTrigger == SurfaceEffectStyle::SheenTrigger::OnHover
            && d->m_target->isEnabled()
            && !d->isSheenAnimating()) {
            d->startSheen();
        }
        break;
    }
    case QEvent::HoverMove: {
        if (d->m_style.spotlightEnabled && d->m_target->isEnabled()) {
            const auto* hover = static_cast<const QHoverEvent*>(event);
            d->m_spotlightPos = hoverEventPos(hover);
            if (!d->m_hovered) {
                d->m_hovered = true;
                d->m_spotlightTransition.setDuration(d->m_style.spotlightFadeDuration);
                d->m_spotlightTransition.setTarget(1.0, d->m_style.spotlightFadeDuration <= 0);
            }
            d->notifyUpdated();
        }
        break;
    }
    case QEvent::HoverLeave:
    case QEvent::Leave: {
        if (d->m_hovered) {
            d->m_hovered = false;
            if (d->m_style.spotlightEnabled) {
                d->m_spotlightTransition.setDuration(d->m_style.spotlightFadeDuration);
                d->m_spotlightTransition.setTarget(0.0, d->m_style.spotlightFadeDuration <= 0);
                d->notifyUpdated();
            }
        }
        break;
    }
    case QEvent::Show: {
        d->scheduleLoopIfNeeded(true);
        break;
    }
    case QEvent::Hide: {
        d->m_hovered = false;
        d->m_spotlightTransition.setTarget(0.0, true);
        d->resetSheen();
        break;
    }
    case QEvent::EnabledChange: {
        if (!d->m_target->isEnabled()) {
            d->m_hovered = false;
            d->m_spotlightTransition.setTarget(0.0, true);
            d->resetSheen();
        } else {
            d->scheduleLoopIfNeeded(true);
        }
        break;
    }
    default:
        break;
    }

    return QObject::eventFilter(watched, event);
}

} // namespace animatedwidgets
