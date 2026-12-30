#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QPainter>
#include <QWidget>

#include <utility>

namespace animatedwidgets {

InputSurfaceFillState::InputSurfaceFillState(QWidget* owner, std::function<void()> onUpdated)
    : m_owner(owner)
    , m_transition(owner)
    , m_fills{
          SurfaceFill::solid(Qt::white),
          SurfaceFill::none(),
          SurfaceFill::solid(Qt::white),
          SurfaceFill::solid(QColor(QStringLiteral("#fff8f8"))),
          SurfaceFill::solid(QColor(QStringLiteral("#f3f5f7")))
      }
{
    m_transition.setDuration(300);
    m_transition.setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(&m_transition, &SurfaceFillTransition::updated, owner, [owner, cb = std::move(onUpdated)] {
        if (cb)
            cb();
        else if (owner)
            owner->update();
    });
}

QString InputSurfaceFillState::css(State state) const {
    return m_fills[indexOf(state)].toCssString();
}

QColor InputSurfaceFillState::color(State state) const {
    const SurfaceFill& current = m_fills[indexOf(state)];
    return current.type() == SurfaceFill::Type::Solid ? current.solidColor() : QColor();
}

SurfaceFill InputSurfaceFillState::fill(State state) const {
    return m_fills[indexOf(state)];
}

bool InputSurfaceFillState::setCss(State state, const QString& css) {
    bool ok = false;
    const SurfaceFill parsed = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return false;
    return setFill(state, parsed);
}

bool InputSurfaceFillState::setColor(State state, const QColor& color) {
    return setFill(state, color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

bool InputSurfaceFillState::setFill(State state, const SurfaceFill& fill) {
    SurfaceFill& slot = m_fills[indexOf(state)];
    if (slot == fill)
        return false;
    slot = fill;
    return true;
}

void InputSurfaceFillState::setAnimationDuration(int duration) {
    m_transition.setDuration(qMax(0, duration));
}

void InputSurfaceFillState::setEasingCurve(QEasingCurve::Type curve) {
    m_transition.setEasingCurve(curve);
}

SurfaceFill InputSurfaceFillState::resolve(bool enabled, bool hasError, bool focused, bool hovered) const {
    const SurfaceFill& normal = m_fills[indexOf(State::Normal)];
    const auto fallback = [&](State state) -> SurfaceFill {
        const SurfaceFill& candidate = m_fills[indexOf(state)];
        return !candidate.isEmpty() ? candidate : normal;
    };

    if (!enabled) {
        const SurfaceFill& disabled = m_fills[indexOf(State::Disabled)];
        if (!disabled.isEmpty())
            return disabled;
        return !normal.isEmpty() ? normal.adjusted(100, 0.45) : normal;
    }
    if (hasError)
        return fallback(State::Error);
    if (focused)
        return fallback(State::Focus);
    if (hovered) {
        const SurfaceFill& hover = m_fills[indexOf(State::Hover)];
        if (!hover.isEmpty())
            return hover;
        return !normal.isEmpty() ? normal.adjusted(110) : normal;
    }
    return normal;
}

void InputSurfaceFillState::refresh(bool enabled, bool hasError, bool focused, bool hovered, bool immediate) {
    setTargetFill(resolve(enabled, hasError, focused, hovered), immediate);
}

void InputSurfaceFillState::setTargetFill(const SurfaceFill& fill, bool immediate) {
    const bool instant = immediate || !m_owner || !m_owner->isVisible();
    const QSizeF size = m_owner ? QSizeF(m_owner->size()) : QSizeF();
    const qreal dpr = m_owner ? m_owner->devicePixelRatioF() : 1.0;
    m_transition.setTarget(fill, instant, size, dpr);
}

void InputSurfaceFillState::paint(QPainter& painter, const QRectF& rect, qreal cornerRadius) {
    if (!m_transition.isActive() || rect.isEmpty())
        return;
    m_transition.paint(painter, rect, cornerRadius, false);
}

void InputSurfaceFillState::paint(QPainter& painter, const QPainterPath& shapePath, const QRectF& bounds) {
    if (!m_transition.isActive() || shapePath.isEmpty() || bounds.isEmpty())
        return;
    m_transition.paint(painter, shapePath, bounds);
}

QColor InputSurfaceFillState::currentSolidColor() const {
    const SurfaceFill active = m_transition.currentFill();
    if (active.type() != SurfaceFill::Type::Solid)
        return Qt::transparent;
    QColor color = active.solidColor();
    if (color.isValid() && active.opacity() < 1.0 - 1e-4)
        color.setAlpha(qBound(0, qRound(color.alpha() * active.opacity()), 255));
    return color;
}

bool InputSurfaceFillState::isOpaqueSolid() const {
    if (m_transition.isRunning())
        return false;
    const SurfaceFill active = m_transition.currentFill();
    return active.type() == SurfaceFill::Type::Solid && active.isOpaque();
}

} // namespace animatedwidgets
