#include "animatedwidgets/effects/spotlighteffect.h"

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QEvent>
#include <QHoverEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QWidget>
#include <QtMath>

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

} // namespace

struct SpotlightEffect::Private {
    explicit Private(SpotlightEffect* owner)
        : m_transition(owner)
    {
        m_transition.setEasingCurve(QEasingCurve::OutCubic);
        m_transition.setDuration(m_fadeDuration);
        m_transition.setTarget(0.0, true);
    }

    ValueTransition m_transition;
    QColor m_color = SpotlightEffect::defaultColor();
    qreal m_radius = SpotlightEffect::defaultRadius();
    bool m_borderHighlight = SpotlightEffect::defaultBorderHighlight();
    QColor m_borderColor = SpotlightEffect::defaultBorderColor();
    int m_fadeDuration = SpotlightEffect::defaultFadeDuration();
    QPointF m_position;
    bool m_hovered = false;
};

SpotlightEffect::SpotlightEffect(QObject* parent)
    : VisualEffect(parent)
    , d(new Private(this))
{
    setZOrder(10);
    connect(&d->m_transition, &ValueTransition::valueChanged, this, [this] {
        requestRepaint();
    });
}

SpotlightEffect::~SpotlightEffect() = default;

QString SpotlightEffect::staticEffectId() {
    return QStringLiteral("spotlight");
}

QColor SpotlightEffect::defaultColor() {
    return QColor(147, 197, 253, 105);
}

qreal SpotlightEffect::defaultRadius() {
    return 120.0;
}

bool SpotlightEffect::defaultBorderHighlight() {
    return true;
}

QColor SpotlightEffect::defaultBorderColor() {
    return QColor(191, 219, 254, 185);
}

int SpotlightEffect::defaultFadeDuration() {
    return 220;
}

QString SpotlightEffect::effectId() const {
    return staticEffectId();
}

VisualEffect::RenderPasses SpotlightEffect::renderPasses() const {
    return RenderPass::FillOverlay | RenderPass::Border;
}

bool SpotlightEffect::wantsHoverEvents() const {
    return isEnabled();
}

bool SpotlightEffect::isActive() const {
    return isEnabled() && opacity() > 1e-3 && d->m_radius > 1.0;
}

QColor SpotlightEffect::color() const {
    return d->m_color;
}

void SpotlightEffect::setColor(const QColor& color) {
    if (d->m_color == color)
        return;

    d->m_color = color;
    notifyPropertyChanged();
}

qreal SpotlightEffect::radius() const {
    return d->m_radius;
}

void SpotlightEffect::setRadius(qreal radius) {
    const qreal clamped = qIsFinite(radius) ? qBound(12.0, radius, 600.0) : 120.0;
    if (qFuzzyCompare(d->m_radius + 1.0, clamped + 1.0))
        return;

    d->m_radius = clamped;
    notifyPropertyChanged();
}

bool SpotlightEffect::borderHighlight() const {
    return d->m_borderHighlight;
}

void SpotlightEffect::setBorderHighlight(bool enabled) {
    if (d->m_borderHighlight == enabled)
        return;

    d->m_borderHighlight = enabled;
    notifyPropertyChanged();
}

QColor SpotlightEffect::borderColor() const {
    return d->m_borderColor;
}

void SpotlightEffect::setBorderColor(const QColor& color) {
    if (d->m_borderColor == color)
        return;

    d->m_borderColor = color;
    notifyPropertyChanged();
}

int SpotlightEffect::fadeDuration() const {
    return d->m_fadeDuration;
}

void SpotlightEffect::setFadeDuration(int milliseconds) {
    const int clamped = qBound(0, milliseconds, 3000);
    if (d->m_fadeDuration == clamped)
        return;

    d->m_fadeDuration = clamped;
    d->m_transition.setDuration(clamped);
    notifyPropertyChanged();
}

QPointF SpotlightEffect::position() const {
    return d->m_position;
}

qreal SpotlightEffect::opacity() const {
    return qBound(0.0, d->m_transition.current().toDouble(), 1.0);
}

void SpotlightEffect::setState(const QPointF& position, qreal opacity) {
    d->m_position = position;
    const qreal clamped = qBound(0.0, opacity, 1.0);
    d->m_hovered = clamped > 0.0;
    d->m_transition.setTarget(clamped, true);
    requestRepaint();
}

void SpotlightEffect::detachHost(QWidget* host) {
    d->m_hovered = false;
    d->m_transition.setTarget(0.0, true);
    VisualEffect::detachHost(host);
}

void SpotlightEffect::onEnabledChanged(bool enabled) {
    if (!enabled) {
        d->m_hovered = false;
        d->m_transition.setTarget(0.0, true);
    }
}

void SpotlightEffect::handleHostEvent(QWidget* host, QEvent* event) {
    if (!isEnabled() || !host)
        return;

    switch (event->type()) {
    case QEvent::HoverEnter:
        if (host->isEnabled()) {
            const auto* hover = static_cast<const QHoverEvent*>(event);
            d->m_hovered = true;
            d->m_position = hoverEventPos(hover);
            d->m_transition.setDuration(d->m_fadeDuration);
            d->m_transition.setTarget(1.0, d->m_fadeDuration <= 0);
            requestRepaint();
        }
        break;
    case QEvent::HoverMove:
        if (host->isEnabled()) {
            const auto* hover = static_cast<const QHoverEvent*>(event);
            d->m_position = hoverEventPos(hover);
            if (!d->m_hovered) {
                d->m_hovered = true;
                d->m_transition.setDuration(d->m_fadeDuration);
                d->m_transition.setTarget(1.0, d->m_fadeDuration <= 0);
            }
            requestRepaint();
        }
        break;
    case QEvent::HoverLeave:
    case QEvent::Leave:
        if (d->m_hovered) {
            d->m_hovered = false;
            d->m_transition.setDuration(d->m_fadeDuration);
            d->m_transition.setTarget(0.0, d->m_fadeDuration <= 0);
            requestRepaint();
        }
        break;
    case QEvent::Hide:
        d->m_hovered = false;
        d->m_transition.setTarget(0.0, true);
        break;
    case QEvent::EnabledChange:
        if (!host->isEnabled()) {
            d->m_hovered = false;
            d->m_transition.setTarget(0.0, true);
        }
        break;
    default:
        break;
    }
}

void SpotlightEffect::paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const {
    if (!isEnabled() || geometry.isEmpty())
        return;

    const qreal currentOpacity = opacity();
    if (currentOpacity <= 1e-3 || d->m_radius <= 1.0)
        return;

    if (pass == RenderPass::FillOverlay) {
        if (!d->m_color.isValid() || d->m_color.alpha() == 0)
            return;

        const QPainterPath clipPath = geometry.fillClipPath();
        if (clipPath.isEmpty())
            return;

        QRadialGradient glow(d->m_position, d->m_radius);
        glow.setColorAt(0.0, scaledAlpha(d->m_color, currentOpacity));
        glow.setColorAt(0.32, scaledAlpha(d->m_color, currentOpacity * 0.72));
        glow.setColorAt(0.64, scaledAlpha(d->m_color, currentOpacity * 0.28));
        glow.setColorAt(0.86, scaledAlpha(d->m_color, currentOpacity * 0.08));
        glow.setColorAt(1.0, scaledAlpha(d->m_color, 0.0));

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillPath(clipPath, glow);
        painter.restore();
        return;
    }

    if (pass == RenderPass::Border) {
        if (!d->m_borderHighlight || !d->m_borderColor.isValid() || d->m_borderColor.alpha() == 0)
            return;

        const QRectF rect = geometry.outerRect();
        if (rect.isEmpty())
            return;

        const qreal width = geometry.borderWidth > 0.0 ? geometry.borderWidth : 1.0;
        const auto border = PaintUtils::borderStroke(painter, rect, d->m_borderColor, width);
        if (border.pen.style() == Qt::NoPen)
            return;

        QRadialGradient glow(d->m_position, d->m_radius * 0.9);
        glow.setColorAt(0.0, scaledAlpha(d->m_borderColor, currentOpacity));
        glow.setColorAt(0.55, scaledAlpha(d->m_borderColor, currentOpacity * 0.45));
        glow.setColorAt(1.0, scaledAlpha(d->m_borderColor, 0.0));

        QPen pen(QBrush(glow), border.pen.widthF(), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(pen);
        if (!geometry.customPath.isEmpty()) {
            painter.drawPath(geometry.customPath);
        } else if (geometry.circle) {
            const qreal side = qMin(border.rect.width(), border.rect.height());
            painter.drawEllipse(QRectF(border.rect.center().x() - side / 2.0,
                                       border.rect.center().y() - side / 2.0, side, side));
        } else {
            const qreal radius = qBound(0.0, geometry.cornerRadius, qMin(border.rect.width(), border.rect.height()) / 2.0);
            painter.drawRoundedRect(border.rect, radius, radius);
        }
        painter.restore();
    }
}

} // namespace animatedwidgets
