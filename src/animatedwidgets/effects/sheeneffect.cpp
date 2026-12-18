#include "animatedwidgets/effects/sheeneffect.h"

#include <QEvent>
#include <QLinearGradient>
#include <QPainter>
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

} // namespace

struct SheenEffect::Private {
    explicit Private(SheenEffect* owner)
        : m_owner(owner)
        , m_animation(owner)
        , m_loopTimer(owner)
    {
        m_animation.setEasingCurve(QEasingCurve::InOutSine);
        m_animation.setDuration(m_duration);
        m_loopTimer.setSingleShot(true);
    }

    bool isAnimating() const {
        return m_animation.state() == QAbstractAnimation::Running;
    }

    bool canRunLoop() const {
        QWidget* host = m_owner->hostWidget();
        return m_owner->isEnabled()
            && m_trigger == Trigger::Loop
            && host
            && host->isVisible()
            && host->isEnabled();
    }

    void scheduleLoopIfNeeded(bool immediateStart = false) {
        m_loopTimer.stop();
        if (!canRunLoop() || isAnimating())
            return;
        m_loopTimer.start(immediateStart ? 0 : m_interval);
    }

    void startSweep() {
        if (!m_owner->isEnabled())
            return;
        if (QWidget* host = m_owner->hostWidget(); host && !host->isEnabled())
            return;

        m_loopTimer.stop();
        m_animation.stop();
        m_active = true;
        m_progress = 0.0;
        m_animation.setDuration(m_duration);
        m_animation.setStartValue(0.0);
        m_animation.setEndValue(1.0);
        m_animation.start();
        m_owner->requestRepaint();
    }

    void resetSweep() {
        m_loopTimer.stop();
        const bool wasActive = m_active || isAnimating();
        m_active = false;
        m_progress = -1.0;
        m_animation.stop();
        if (wasActive)
            m_owner->requestRepaint();
    }

    SheenEffect* m_owner = nullptr;
    QVariantAnimation m_animation;
    QTimer m_loopTimer;
    Trigger m_trigger = SheenEffect::defaultTrigger();
    QColor m_color = SheenEffect::defaultColor();
    qreal m_angle = SheenEffect::defaultAngle();
    qreal m_width = SheenEffect::defaultWidth();
    int m_duration = SheenEffect::defaultDuration();
    int m_interval = SheenEffect::defaultInterval();
    qreal m_progress = -1.0;
    bool m_active = false;
};

SheenEffect::SheenEffect(QObject* parent)
    : VisualEffect(parent)
    , d(new Private(this))
{
    setZOrder(20);

    connect(&d->m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        d->m_progress = value.toDouble();
        requestRepaint();
    });

    connect(&d->m_animation, &QVariantAnimation::finished, this, [this] {
        d->m_active = false;
        d->m_progress = -1.0;
        d->scheduleLoopIfNeeded(false);
        requestRepaint();
    });

    connect(&d->m_loopTimer, &QTimer::timeout, this, [this] {
        if (d->canRunLoop())
            d->startSweep();
    });
}

SheenEffect::~SheenEffect() = default;

QString SheenEffect::staticEffectId() {
    return QStringLiteral("sheen");
}

SheenEffect::Trigger SheenEffect::defaultTrigger() {
    return Trigger::OnHover;
}

QColor SheenEffect::defaultColor() {
    return QColor(255, 255, 255, 115);
}

qreal SheenEffect::defaultAngle() {
    return 25.0;
}

qreal SheenEffect::defaultWidth() {
    return 0.35;
}

int SheenEffect::defaultDuration() {
    return 750;
}

int SheenEffect::defaultInterval() {
    return 2200;
}

QString SheenEffect::effectId() const {
    return staticEffectId();
}

VisualEffect::RenderPasses SheenEffect::renderPasses() const {
    return RenderPass::FillOverlay;
}

bool SheenEffect::wantsHoverEvents() const {
    return isEnabled() && d->m_trigger == Trigger::OnHover;
}

bool SheenEffect::isActive() const {
    return isEnabled() && d->m_active && d->m_progress >= 0.0 && d->m_progress <= 1.0;
}

SheenEffect::Trigger SheenEffect::trigger() const {
    return d->m_trigger;
}

void SheenEffect::setTrigger(Trigger trigger) {
    if (d->m_trigger == trigger)
        return;

    const auto prev = d->m_trigger;
    d->m_trigger = trigger;
    if (isEnabled() && trigger == Trigger::Loop)
        d->scheduleLoopIfNeeded(prev != Trigger::Loop);
    else
        d->m_loopTimer.stop();
    notifyPropertyChanged();
}

QColor SheenEffect::color() const {
    return d->m_color;
}

void SheenEffect::setColor(const QColor& color) {
    if (d->m_color == color)
        return;

    d->m_color = color;
    notifyPropertyChanged();
}

qreal SheenEffect::angle() const {
    return d->m_angle;
}

void SheenEffect::setAngle(qreal degrees) {
    const qreal clamped = qIsFinite(degrees) ? qBound(-75.0, degrees, 75.0) : 25.0;
    if (qFuzzyCompare(d->m_angle + 1.0, clamped + 1.0))
        return;

    d->m_angle = clamped;
    notifyPropertyChanged();
}

qreal SheenEffect::width() const {
    return d->m_width;
}

void SheenEffect::setWidth(qreal normalizedWidth) {
    const qreal clamped = qIsFinite(normalizedWidth) ? qBound(0.05, normalizedWidth, 1.0) : 0.35;
    if (qFuzzyCompare(d->m_width + 1.0, clamped + 1.0))
        return;

    d->m_width = clamped;
    notifyPropertyChanged();
}

int SheenEffect::duration() const {
    return d->m_duration;
}

void SheenEffect::setDuration(int milliseconds) {
    const int clamped = qBound(50, milliseconds, 10000);
    if (d->m_duration == clamped)
        return;

    d->m_duration = clamped;
    d->m_animation.setDuration(clamped);
    notifyPropertyChanged();
}

int SheenEffect::interval() const {
    return d->m_interval;
}

void SheenEffect::setInterval(int milliseconds) {
    const int clamped = qBound(0, milliseconds, 60000);
    if (d->m_interval == clamped)
        return;

    d->m_interval = clamped;
    if (isEnabled() && d->m_trigger == Trigger::Loop)
        d->scheduleLoopIfNeeded(false);
    notifyPropertyChanged();
}

qreal SheenEffect::progress() const {
    return d->m_active ? qBound(0.0, d->m_progress, 1.0) : -1.0;
}

bool SheenEffect::isRunning() const {
    return d->m_active && d->isAnimating();
}

void SheenEffect::setProgress(qreal progress) {
    d->m_loopTimer.stop();
    d->m_animation.stop();
    if (progress < 0.0 || progress > 1.0) {
        d->m_active = false;
        d->m_progress = -1.0;
    } else {
        d->m_active = true;
        d->m_progress = progress;
    }
    requestRepaint();
}

void SheenEffect::play() {
    d->startSweep();
}

void SheenEffect::stop() {
    d->resetSweep();
}

void SheenEffect::attachHost(QWidget* host) {
    VisualEffect::attachHost(host);
    if (isEnabled() && d->m_trigger == Trigger::Loop)
        d->scheduleLoopIfNeeded(true);
}

void SheenEffect::detachHost(QWidget* host) {
    d->resetSweep();
    VisualEffect::detachHost(host);
}

void SheenEffect::handleHostEvent(QWidget* host, QEvent* event) {
    if (!isEnabled() || !host)
        return;

    switch (event->type()) {
    case QEvent::HoverEnter:
        if (d->m_trigger == Trigger::OnHover && host->isEnabled() && !d->isAnimating())
            d->startSweep();
        break;
    case QEvent::Show:
        d->scheduleLoopIfNeeded(true);
        break;
    case QEvent::Hide:
        d->resetSweep();
        break;
    case QEvent::EnabledChange:
        if (!host->isEnabled())
            d->resetSweep();
        else
            d->scheduleLoopIfNeeded(true);
        break;
    default:
        break;
    }
}

void SheenEffect::onEnabledChanged(bool enabled) {
    if (!enabled)
        d->resetSweep();
    else if (d->m_trigger == Trigger::Loop)
        d->scheduleLoopIfNeeded(true);
}

void SheenEffect::paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const {
    if (pass != RenderPass::FillOverlay || !isEnabled() || !d->m_active)
        return;
    if (!d->m_color.isValid() || d->m_color.alpha() == 0)
        return;

    const QRectF bounds = geometry.effectiveFillRect();
    if (d->m_progress < 0.0 || d->m_progress > 1.0 || bounds.isEmpty())
        return;

    const QPainterPath clipPath = geometry.fillClipPath();
    if (clipPath.isEmpty())
        return;

    const qreal rad = qDegreesToRadians(d->m_angle);
    const qreal nx = std::cos(rad);
    const qreal ny = std::sin(rad);
    const qreal halfExtent = 0.5 * (bounds.width() * std::abs(nx) + bounds.height() * std::abs(ny));
    const qreal bandHalfWidth = qMax(10.0, bounds.width() * d->m_width * 0.5);
    const qreal travel = halfExtent + bandHalfWidth + 4.0;
    const qreal offset = -travel + 2.0 * travel * d->m_progress;

    const QPointF center = bounds.center() + QPointF(nx * offset, ny * offset);
    const QPointF start = center - QPointF(nx * bandHalfWidth, ny * bandHalfWidth);
    const QPointF end = center + QPointF(nx * bandHalfWidth, ny * bandHalfWidth);

    QLinearGradient band(start, end);
    band.setColorAt(0.0, scaledAlpha(d->m_color, 0.0));
    band.setColorAt(0.28, scaledAlpha(d->m_color, 0.30));
    band.setColorAt(0.50, d->m_color);
    band.setColorAt(0.72, scaledAlpha(d->m_color, 0.30));
    band.setColorAt(1.0, scaledAlpha(d->m_color, 0.0));

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillPath(clipPath, band);
    painter.restore();
}

} // namespace animatedwidgets
