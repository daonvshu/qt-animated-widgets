#include "animatedwidgets/core/valuetransition.h"

#include <QVariantAnimation>
#include <utility>

namespace animatedwidgets {

namespace {

class TransitionAnimation final : public QVariantAnimation {
public:
    void setInterpolator(ValueTransition::Interpolator interpolator) {
        m_interpolator = std::move(interpolator);
    }

protected:
    QVariant interpolated(const QVariant& from, const QVariant& to, qreal progress) const override {
        if (m_interpolator) {
            const QVariant value = m_interpolator(from, to, progress);
            if (value.isValid())
                return value;
        }
        return QVariantAnimation::interpolated(from, to, progress);
    }

private:
    ValueTransition::Interpolator m_interpolator;
};

} // namespace

struct ValueTransition::Private {
    TransitionAnimation m_animation;
    QVariant m_target;
};

ValueTransition::ValueTransition(QObject* parent)
    : QObject(parent)
    , d(new Private)
{
    d->m_animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_animation, &QVariantAnimation::valueChanged, this, &ValueTransition::valueChanged);
}

ValueTransition::~ValueTransition() = default;

int ValueTransition::duration() const {
    return d->m_animation.duration();
}

void ValueTransition::setDuration(int duration) {
    d->m_animation.setDuration(qMax(0, duration));
}

QEasingCurve ValueTransition::easingCurve() const {
    return d->m_animation.easingCurve();
}

void ValueTransition::setEasingCurve(const QEasingCurve& easingCurve) {
    d->m_animation.setEasingCurve(easingCurve);
}

void ValueTransition::setInterpolator(Interpolator interpolator) {
    d->m_animation.setInterpolator(std::move(interpolator));
}

QVariant ValueTransition::current() const {
    return d->m_animation.state() == QAbstractAnimation::Running ? d->m_animation.currentValue() : d->m_target;
}

QVariant ValueTransition::target() const {
    return d->m_target;
}

bool ValueTransition::isRunning() const {
    return d->m_animation.state() == QAbstractAnimation::Running;
}

void ValueTransition::setTarget(const QVariant& target, bool immediate) {
    if (!immediate && d->m_target == target) {
        return;
    }

    const QVariant previous = current();
    d->m_animation.stop();
    d->m_target = target;

    const bool animate = !immediate && d->m_animation.duration() > 0 && previous.isValid() && previous != target;
    d->m_animation.setStartValue(animate ? previous : target);
    d->m_animation.setEndValue(target);
    if (animate) {
        d->m_animation.start();
    } else {
        emit valueChanged();
    }
}

} // namespace animatedwidgets
