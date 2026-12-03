#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/core/valuetransition.h"

#include <QEvent>
#include <QStyleOptionButton>

namespace animatedwidgets {

struct AnimatedButtonBase::Private {
    explicit Private(AnimatedButtonBase* owner)
        : m_backgroundTransition(owner)
        , m_borderTransition(owner)
        , m_contentTransition(owner)
    {
    }

    ValueTransition m_backgroundTransition;
    ValueTransition m_borderTransition;
    ValueTransition m_contentTransition;
    int m_animationDuration = 300;
    int m_darkerStep = 15;
    bool m_animateContentColor = false;
    bool m_iconHint = false;
};

AnimatedButtonBase::AnimatedButtonBase(QWidget* parent)
    : QPushButton(parent)
    , d(new Private(this))
{
    setAutoDefault(false);
    setAttribute(Qt::WA_Hover, true);
    for (auto* transition : {&d->m_backgroundTransition, &d->m_borderTransition, &d->m_contentTransition}) {
        transition->setDuration(d->m_animationDuration);
        transition->setEasingCurve(QEasingCurve::OutCubic);
        connect(transition, &ValueTransition::valueChanged, this, [this] { update(); });
    }
    connect(this, &QPushButton::toggled, this, [this] { refreshButtonState(); });
}

AnimatedButtonBase::~AnimatedButtonBase() = default;

int AnimatedButtonBase::animationDuration() const {
    return d->m_animationDuration;
}

void AnimatedButtonBase::setAnimationDuration(int duration) {
    d->m_animationDuration = qMax(0, duration);
    for (auto* transition : {&d->m_backgroundTransition, &d->m_borderTransition, &d->m_contentTransition}) {
        transition->setDuration(d->m_animationDuration);
    }
    refreshButtonState(d->m_animationDuration == 0);
}

int AnimatedButtonBase::darkerStep() const {
    return d->m_darkerStep;
}

void AnimatedButtonBase::setDarkerStep(int step) {
    d->m_darkerStep = qMax(0, step);
    refreshButtonState();
}

bool AnimatedButtonBase::animateContentColor() const {
    return d->m_animateContentColor;
}

void AnimatedButtonBase::setAnimateContentColor(bool enabled) {
    d->m_animateContentColor = enabled;
    refreshButtonState();
}

bool AnimatedButtonBase::iconHint() const {
    return d->m_iconHint;
}

void AnimatedButtonBase::setIconHint(bool enabled) {
    if (d->m_iconHint == enabled)
        return;
    d->m_iconHint = enabled;
    update();
}

ButtonState AnimatedButtonBase::buttonState() const {
    QStyleOptionButton option;
    initStyleOption(&option);
    if (!(option.state & QStyle::State_Enabled))
        return ButtonState::Disabled;
    if (option.state & QStyle::State_Sunken)
        return ButtonState::Pressed;
    if (option.state & QStyle::State_On)
        return ButtonState::Checked;
    if (option.state & QStyle::State_MouseOver)
        return ButtonState::Hover;
    return ButtonState::Normal;
}

void AnimatedButtonBase::refreshButtonState(bool immediate) {
    updateAnimationTargets(immediate);
}

void AnimatedButtonBase::animateBackgroundColor(const QColor& target, bool immediate) {
    d->m_backgroundTransition.setTarget(target, immediate || !isVisible());
}

void AnimatedButtonBase::animateBorderColor(const QColor& target, bool immediate) {
    d->m_borderTransition.setTarget(target, immediate || !isVisible());
}

void AnimatedButtonBase::animateContentColor(const QColor& target, bool immediate) {
    d->m_contentTransition.setTarget(target, immediate || !isVisible());
}

QColor AnimatedButtonBase::animatedBackgroundColor() const {
    return d->m_backgroundTransition.current().value<QColor>();
}

QColor AnimatedButtonBase::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor AnimatedButtonBase::animatedContentColor() const {
    return d->m_contentTransition.current().value<QColor>();
}

ButtonContentOptions::Placement AnimatedButtonBase::contentPlacement(IconPlacement placement) {
    switch (placement) {
        case IconPlacement::AfterText:
            return ButtonContentOptions::Placement::AfterText;
        case IconPlacement::AboveText:
            return ButtonContentOptions::Placement::AboveText;
        case IconPlacement::BelowText:
            return ButtonContentOptions::Placement::BelowText;
        case IconPlacement::BeforeText:
            break;
    }
    return ButtonContentOptions::Placement::BeforeText;
}

bool AnimatedButtonBase::event(QEvent* event) {
    const bool handled = QPushButton::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::MouseButtonRelease:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
        case QEvent::StyleChange:
        case QEvent::PaletteChange:
            refreshButtonState();
            break;
        default:
            break;
    }
    return handled;
}

} // namespace animatedwidgets
