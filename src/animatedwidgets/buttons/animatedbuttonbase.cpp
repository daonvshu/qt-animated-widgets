#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QEvent>
#include <QStyleOptionButton>

#include <memory>

namespace animatedwidgets {

struct AnimatedButtonBase::Private {
    explicit Private(AnimatedButtonBase* owner)
        : m_backgroundTransition(owner)
        , m_borderTransition(owner)
        , m_contentTransition(owner)
        , m_glass(std::make_unique<GlassSurface>(owner))
    {
    }

    ValueTransition m_backgroundTransition;
    ValueTransition m_borderTransition;
    ValueTransition m_contentTransition;
    std::unique_ptr<GlassSurface> m_glass;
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
        ColorTransitionUtils::configure(*transition);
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

GlassStyle AnimatedButtonBase::glassStyle() const {
    return d->m_glass->glassStyle();
}

void AnimatedButtonBase::setGlassStyle(const GlassStyle& style) {
    d->m_glass->setGlassStyle(style);
}

bool AnimatedButtonBase::isGlassEnabled() const {
    return d->m_glass->isEnabled();
}

void AnimatedButtonBase::setGlassEnabled(bool enabled) {
    d->m_glass->setEnabled(enabled);
}

double AnimatedButtonBase::glassBlurRadius() const {
    return d->m_glass->blurRadius();
}

void AnimatedButtonBase::setGlassBlurRadius(double radius) {
    d->m_glass->setBlurRadius(radius);
}

double AnimatedButtonBase::glassDownsampleRatio() const {
    return d->m_glass->downsampleRatio();
}

void AnimatedButtonBase::setGlassDownsampleRatio(double ratio) {
    d->m_glass->setDownsampleRatio(ratio);
}

QColor AnimatedButtonBase::glassTint() const {
    return d->m_glass->tint();
}

void AnimatedButtonBase::setGlassTint(const QColor& color) {
    d->m_glass->setTint(color);
}

double AnimatedButtonBase::glassSaturation() const {
    return d->m_glass->saturation();
}

void AnimatedButtonBase::setGlassSaturation(double saturation) {
    d->m_glass->setSaturation(saturation);
}

double AnimatedButtonBase::glassBrightness() const {
    return d->m_glass->brightness();
}

void AnimatedButtonBase::setGlassBrightness(double brightness) {
    d->m_glass->setBrightness(brightness);
}

double AnimatedButtonBase::glassHue() const {
    return d->m_glass->hueDegrees();
}

void AnimatedButtonBase::setGlassHue(double degrees) {
    d->m_glass->setHueDegrees(degrees);
}

bool AnimatedButtonBase::glassEdgeHighlight() const {
    return d->m_glass->edgeHighlight();
}

void AnimatedButtonBase::setGlassEdgeHighlight(bool enabled) {
    d->m_glass->setEdgeHighlight(enabled);
}

QColor AnimatedButtonBase::glassEdgeHighlightColor() const {
    return d->m_glass->edgeHighlightColor();
}

void AnimatedButtonBase::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_glass->setEdgeHighlightColor(color);
}

bool AnimatedButtonBase::isGlassRealtime() const {
    return d->m_glass->isRealtime();
}

void AnimatedButtonBase::setGlassRealtime(bool realtime) {
    d->m_glass->setRealtime(realtime);
}

GlassSurface* AnimatedButtonBase::glassSurface() const {
    return d->m_glass.get();
}

void AnimatedButtonBase::refreshGlassBackdrop() {
    d->m_glass->refreshBackdrop();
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
    ColorTransitionUtils::setTarget(d->m_backgroundTransition, target, immediate || !isVisible());
}

void AnimatedButtonBase::animateBorderColor(const QColor& target, bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, target, immediate || !isVisible());
}

void AnimatedButtonBase::animateContentColor(const QColor& target, bool immediate) {
    ColorTransitionUtils::setTarget(d->m_contentTransition, target, immediate || !isVisible());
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
        case QEvent::PaletteChange:
            refreshButtonState();
            break;
        case QEvent::ContentsRectChange:
            updateGeometry();
            update();
            break;
        case QEvent::StyleChange:
            updateGeometry();
            refreshButtonState();
            break;
        default:
            break;
    }
    return handled;
}

} // namespace animatedwidgets
