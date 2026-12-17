#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/surfaceeffect.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QEvent>
#include <QStyleOptionButton>

#include <array>
#include <memory>

namespace animatedwidgets {
namespace {

int stateIndex(ButtonState state) {
    switch (state) {
    case ButtonState::Normal:
        return 0;
    case ButtonState::Hover:
        return 1;
    case ButtonState::Pressed:
        return 2;
    case ButtonState::Checked:
        return 3;
    case ButtonState::Disabled:
        return 4;
    }
    return 0;
}

} // namespace

struct AnimatedButtonBase::Private {
    explicit Private(AnimatedButtonBase* owner)
        : m_backgroundTransition(owner)
        , m_borderTransition(owner)
        , m_contentTransition(owner)
        , m_backgroundFillTransition(owner)
        , m_glass(std::make_unique<GlassSurface>(owner))
        , m_surfaceEffect(std::make_unique<SurfaceEffect>(owner))
    {
    }

    bool hasAnyBackgroundFill() const {
        for (const SurfaceFill& fill : m_backgroundFills) {
            if (!fill.isEmpty())
                return true;
        }
        return false;
    }

    SurfaceFill resolveBackgroundFill(ButtonState state, const QColor& fallbackColor) const {
        if (!hasAnyBackgroundFill())
            return SurfaceFill::none();

        const SurfaceFill& explicitFill = m_backgroundFills[stateIndex(state)];
        if (!explicitFill.isEmpty())
            return explicitFill;

        const SurfaceFill fallbackFill = (fallbackColor.isValid() && fallbackColor.alpha() > 0)
            ? SurfaceFill::solid(fallbackColor)
            : SurfaceFill::none();
        const SurfaceFill& normalFill = m_backgroundFills[stateIndex(ButtonState::Normal)];
        const SurfaceFill& hoverFill = m_backgroundFills[stateIndex(ButtonState::Hover)];
        const SurfaceFill& pressedFill = m_backgroundFills[stateIndex(ButtonState::Pressed)];
        switch (state) {
        case ButtonState::Normal:
            return fallbackFill;
        case ButtonState::Hover:
            if (!normalFill.isEmpty())
                return normalFill.adjusted(100 + m_darkerStep);
            return fallbackFill;
        case ButtonState::Pressed:
            if (!hoverFill.isEmpty())
                return hoverFill.adjusted(100 + m_darkerStep);
            if (!normalFill.isEmpty())
                return normalFill.adjusted(100 + m_darkerStep * 2);
            return fallbackFill;
        case ButtonState::Checked:
            if (!pressedFill.isEmpty())
                return pressedFill;
            if (!hoverFill.isEmpty())
                return hoverFill.adjusted(100 + m_darkerStep);
            if (!normalFill.isEmpty())
                return normalFill.adjusted(100 + m_darkerStep * 2);
            return fallbackFill;
        case ButtonState::Disabled:
            if (!normalFill.isEmpty())
                return normalFill.adjusted(100, 0.45);
            return fallbackFill;
        }
        return SurfaceFill::none();
    }

    ValueTransition m_backgroundTransition;
    ValueTransition m_borderTransition;
    ValueTransition m_contentTransition;
    SurfaceFillTransition m_backgroundFillTransition;
    std::array<SurfaceFill, 5> m_backgroundFills;
    std::unique_ptr<GlassSurface> m_glass;
    std::unique_ptr<SurfaceEffect> m_surfaceEffect;
    int m_animationDuration = 300;
    int m_darkerStep = 15;
    bool m_animateContentColor = false;
    bool m_iconHint = false;
    bool m_backgroundFillUpdatedInRefresh = false;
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
    d->m_backgroundFillTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFillTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_backgroundFillTransition, &SurfaceFillTransition::updated, this, [this] { update(); });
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
    d->m_backgroundFillTransition.setDuration(d->m_animationDuration);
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

SurfaceFill AnimatedButtonBase::backgroundFill(ButtonState state) const {
    return d->m_backgroundFills[stateIndex(state)];
}

void AnimatedButtonBase::setBackgroundFill(ButtonState state, const SurfaceFill& fill) {
    SurfaceFill& slot = d->m_backgroundFills[stateIndex(state)];
    if (slot == fill)
        return;
    slot = fill;
    refreshButtonState(!isVisible());
    update();
}

void AnimatedButtonBase::setBackgroundFill(const SurfaceFill& fill) {
    setBackgroundFill(ButtonState::Normal, fill);
}

void AnimatedButtonBase::clearBackgroundFill(ButtonState state) {
    setBackgroundFill(state, SurfaceFill::none());
}

void AnimatedButtonBase::clearBackgroundFills() {
    bool changed = false;
    for (SurfaceFill& fill : d->m_backgroundFills) {
        if (!fill.isEmpty()) {
            fill = SurfaceFill::none();
            changed = true;
        }
    }
    if (!changed)
        return;
    d->m_backgroundFillTransition.setTarget(SurfaceFill::none(), true);
    refreshButtonState(true);
    update();
}

bool AnimatedButtonBase::hasBackgroundFill() const {
    return d->hasAnyBackgroundFill();
}

QColor AnimatedButtonBase::backgroundColor(ButtonState state) const {
    return solidBackgroundColor(state);
}

QString AnimatedButtonBase::backgroundNormal() const {
    return backgroundFill(ButtonState::Normal).toCssString();
}

void AnimatedButtonBase::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFill(ButtonState::Normal, fill);
}

void AnimatedButtonBase::setBackgroundNormal(const QColor& color) {
    setSolidBackgroundColor(ButtonState::Normal, color);
}

QString AnimatedButtonBase::backgroundHover() const {
    return backgroundFill(ButtonState::Hover).toCssString();
}

void AnimatedButtonBase::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFill(ButtonState::Hover, fill);
}

void AnimatedButtonBase::setBackgroundHover(const QColor& color) {
    setSolidBackgroundColor(ButtonState::Hover, color);
}

QString AnimatedButtonBase::backgroundPressed() const {
    return backgroundFill(ButtonState::Pressed).toCssString();
}

void AnimatedButtonBase::setBackgroundPressed(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFill(ButtonState::Pressed, fill);
}

void AnimatedButtonBase::setBackgroundPressed(const QColor& color) {
    setSolidBackgroundColor(ButtonState::Pressed, color);
}

QString AnimatedButtonBase::backgroundDisabled() const {
    return backgroundFill(ButtonState::Disabled).toCssString();
}

void AnimatedButtonBase::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFill(ButtonState::Disabled, fill);
}

void AnimatedButtonBase::setBackgroundDisabled(const QColor& color) {
    setSolidBackgroundColor(ButtonState::Disabled, color);
}

QString AnimatedButtonBase::backgroundChecked() const {
    return backgroundFill(ButtonState::Checked).toCssString();
}

void AnimatedButtonBase::setBackgroundChecked(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFill(ButtonState::Checked, fill);
}

void AnimatedButtonBase::setBackgroundChecked(const QColor& color) {
    setSolidBackgroundColor(ButtonState::Checked, color);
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

SurfaceEffectStyle AnimatedButtonBase::surfaceEffectStyle() const {
    return d->m_surfaceEffect->effectStyle();
}

void AnimatedButtonBase::setSurfaceEffectStyle(const SurfaceEffectStyle& style) {
    d->m_surfaceEffect->setEffectStyle(style);
}

bool AnimatedButtonBase::isSheenEnabled() const {
    return d->m_surfaceEffect->isSheenEnabled();
}

void AnimatedButtonBase::setSheenEnabled(bool enabled) {
    d->m_surfaceEffect->setSheenEnabled(enabled);
}

SurfaceEffectStyle::SheenTrigger AnimatedButtonBase::sheenTrigger() const {
    return d->m_surfaceEffect->sheenTrigger();
}

void AnimatedButtonBase::setSheenTrigger(SurfaceEffectStyle::SheenTrigger trigger) {
    d->m_surfaceEffect->setSheenTrigger(trigger);
}

QColor AnimatedButtonBase::sheenColor() const {
    return d->m_surfaceEffect->sheenColor();
}

void AnimatedButtonBase::setSheenColor(const QColor& color) {
    d->m_surfaceEffect->setSheenColor(color);
}

double AnimatedButtonBase::sheenAngle() const {
    return d->m_surfaceEffect->sheenAngle();
}

void AnimatedButtonBase::setSheenAngle(double degrees) {
    d->m_surfaceEffect->setSheenAngle(degrees);
}

double AnimatedButtonBase::sheenWidth() const {
    return d->m_surfaceEffect->sheenWidth();
}

void AnimatedButtonBase::setSheenWidth(double normalizedWidth) {
    d->m_surfaceEffect->setSheenWidth(normalizedWidth);
}

int AnimatedButtonBase::sheenDuration() const {
    return d->m_surfaceEffect->sheenDuration();
}

void AnimatedButtonBase::setSheenDuration(int milliseconds) {
    d->m_surfaceEffect->setSheenDuration(milliseconds);
}

int AnimatedButtonBase::sheenInterval() const {
    return d->m_surfaceEffect->sheenInterval();
}

void AnimatedButtonBase::setSheenInterval(int milliseconds) {
    d->m_surfaceEffect->setSheenInterval(milliseconds);
}

bool AnimatedButtonBase::isSpotlightEnabled() const {
    return d->m_surfaceEffect->isSpotlightEnabled();
}

void AnimatedButtonBase::setSpotlightEnabled(bool enabled) {
    d->m_surfaceEffect->setSpotlightEnabled(enabled);
}

QColor AnimatedButtonBase::spotlightColor() const {
    return d->m_surfaceEffect->spotlightColor();
}

void AnimatedButtonBase::setSpotlightColor(const QColor& color) {
    d->m_surfaceEffect->setSpotlightColor(color);
}

double AnimatedButtonBase::spotlightRadius() const {
    return d->m_surfaceEffect->spotlightRadius();
}

void AnimatedButtonBase::setSpotlightRadius(double radius) {
    d->m_surfaceEffect->setSpotlightRadius(radius);
}

bool AnimatedButtonBase::spotlightBorderHighlight() const {
    return d->m_surfaceEffect->spotlightBorderHighlight();
}

void AnimatedButtonBase::setSpotlightBorderHighlight(bool enabled) {
    d->m_surfaceEffect->setSpotlightBorderHighlight(enabled);
}

QColor AnimatedButtonBase::spotlightBorderColor() const {
    return d->m_surfaceEffect->spotlightBorderColor();
}

void AnimatedButtonBase::setSpotlightBorderColor(const QColor& color) {
    d->m_surfaceEffect->setSpotlightBorderColor(color);
}

int AnimatedButtonBase::spotlightFadeDuration() const {
    return d->m_surfaceEffect->spotlightFadeDuration();
}

void AnimatedButtonBase::setSpotlightFadeDuration(int milliseconds) {
    d->m_surfaceEffect->setSpotlightFadeDuration(milliseconds);
}

SurfaceEffect* AnimatedButtonBase::surfaceEffect() const {
    return d->m_surfaceEffect.get();
}

void AnimatedButtonBase::playSheen() {
    d->m_surfaceEffect->playSheen();
}

void AnimatedButtonBase::stopSheen() {
    d->m_surfaceEffect->stopSheen();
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
    d->m_backgroundFillUpdatedInRefresh = false;
    updateAnimationTargets(immediate);
    if (!d->m_backgroundFillUpdatedInRefresh) {
        const SurfaceFill resolved = d->resolveBackgroundFill(buttonState(), Qt::transparent);
        d->m_backgroundFillTransition.setTarget(resolved, immediate || !isVisible() || !d->hasAnyBackgroundFill(),
                                                QSizeF(size()), devicePixelRatioF());
    }
}

void AnimatedButtonBase::animateBackgroundColor(const QColor& target, bool immediate) {
    ColorTransitionUtils::setTarget(d->m_backgroundTransition, target, immediate || !isVisible());
    d->m_backgroundFillUpdatedInRefresh = true;
    const SurfaceFill resolved = d->resolveBackgroundFill(buttonState(), target);
    d->m_backgroundFillTransition.setTarget(resolved, immediate || !isVisible() || !d->hasAnyBackgroundFill(),
                                            QSizeF(size()), devicePixelRatioF());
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

QColor AnimatedButtonBase::solidBackgroundColor(ButtonState state) const {
    const SurfaceFill& fill = d->m_backgroundFills[stateIndex(state)];
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void AnimatedButtonBase::setSolidBackgroundColor(ButtonState state, const QColor& color) {
    setBackgroundFill(state, color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFillTransition* AnimatedButtonBase::backgroundFillTransition() const {
    return &d->m_backgroundFillTransition;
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
