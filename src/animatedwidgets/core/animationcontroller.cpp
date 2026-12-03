#include "animatedwidgets/core/animationcontroller.h"

#include <QPropertyAnimation>

namespace animatedwidgets {

struct AnimationController::Private {
    explicit Private(AnimationController* owner)
        : m_animation(new QPropertyAnimation(owner))
    {
    }

    AnimationSpec m_spec;
    QPropertyAnimation* m_animation = nullptr;
};

AnimationController::AnimationController(QObject* parent)
    : QObject(parent)
    , d(new Private(this))
{
    connect(d->m_animation, &QPropertyAnimation::finished, this, &AnimationController::finished);
}

AnimationController::~AnimationController() = default;

AnimationSpec AnimationController::spec() const {
    return d->m_spec;
}

void AnimationController::setSpec(const AnimationSpec& spec) {
    d->m_spec = spec;
}

void AnimationController::animate(QObject* target, const QByteArray& property, const QVariant& endValue, const QVariant& startValue) {
    if (!target || property.isEmpty()) {
        return;
    }

    const QVariant currentValue =
            d->m_animation->state() == QAbstractAnimation::Running && d->m_animation->targetObject() == target && d->m_animation->propertyName() == property
            ? d->m_animation->currentValue()
            : QVariant();
    d->m_animation->stop();
    if (d->m_spec.duration <= 0) {
        target->setProperty(property.constData(), endValue);
        emit finished();
        return;
    }
    d->m_animation->setTargetObject(target);
    d->m_animation->setPropertyName(property);
    d->m_animation->setDuration(qMax(0, d->m_spec.duration));
    d->m_animation->setEasingCurve(d->m_spec.easing);

    const QVariant resolvedStart = currentValue.isValid() ? currentValue : startValue.isValid() ? startValue : target->property(property.constData());
    if (resolvedStart.isValid()) {
        d->m_animation->setStartValue(resolvedStart);
    }
    d->m_animation->setEndValue(endValue);
    d->m_animation->start();
}

void AnimationController::stop() {
    d->m_animation->stop();
}

bool AnimationController::isRunning() const {
    return d->m_animation->state() == QAbstractAnimation::Running;
}

} // namespace animatedwidgets
