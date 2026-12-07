#include "animatedwidgets/utils/colortransitionutils.h"

#include "animatedwidgets/core/valuetransition.h"

#include <QMetaType>

namespace animatedwidgets {

QColor ColorTransitionUtils::interpolate(const QColor& start, const QColor& end, qreal progress) {
    progress = qBound<qreal>(0.0, progress, 1.0);

    const qreal a1 = start.isValid() ? start.alphaF() : 0.0;
    const qreal a2 = end.isValid() ? end.alphaF() : 0.0;
    const qreal alpha = a1 + (a2 - a1) * progress;
    constexpr qreal epsilon = 1e-6;
    if (alpha <= epsilon)
        return QColor(0, 0, 0, 0);

    const qreal r1 = start.isValid() ? start.redF() : 0.0;
    const qreal g1 = start.isValid() ? start.greenF() : 0.0;
    const qreal b1 = start.isValid() ? start.blueF() : 0.0;
    const qreal r2 = end.isValid() ? end.redF() : 0.0;
    const qreal g2 = end.isValid() ? end.greenF() : 0.0;
    const qreal b2 = end.isValid() ? end.blueF() : 0.0;

    // Interpolate in premultiplied alpha so transparent endpoints do not bleed hidden RGB channels.
    const qreal r = qBound<qreal>(0.0, (r1 * a1 + (r2 * a2 - r1 * a1) * progress) / alpha, 1.0);
    const qreal g = qBound<qreal>(0.0, (g1 * a1 + (g2 * a2 - g1 * a1) * progress) / alpha, 1.0);
    const qreal b = qBound<qreal>(0.0, (b1 * a1 + (b2 * a2 - b1 * a1) * progress) / alpha, 1.0);
    const qreal clampedAlpha = qBound<qreal>(0.0, alpha, 1.0);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return QColor::fromRgbF(static_cast<float>(r), static_cast<float>(g), static_cast<float>(b), static_cast<float>(clampedAlpha));
#else
    return QColor::fromRgbF(r, g, b, clampedAlpha);
#endif
}

void ColorTransitionUtils::configure(ValueTransition& transition) {
    transition.setInterpolator([](const QVariant& from, const QVariant& to, qreal progress) -> QVariant {
        if (from.userType() != QMetaType::QColor || to.userType() != QMetaType::QColor)
            return {};
        return interpolate(from.value<QColor>(), to.value<QColor>(), progress);
    });
}

void ColorTransitionUtils::setTarget(ValueTransition& transition, const QColor& target, bool immediate) {
    const QColor previous = transition.current().value<QColor>();
    const bool invisible = (!previous.isValid() || previous.alpha() == 0)
        && (!target.isValid() || target.alpha() == 0);
    transition.setTarget(target, immediate || invisible);
}

} // namespace animatedwidgets
