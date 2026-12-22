#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/internal/buttonstylepainter.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineeffectutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>

#include <array>
#include <memory>

namespace animatedwidgets {
namespace {

class ButtonStateMapUtils final {
public:
    static int stateIndex(ButtonState state) {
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

    static StateSlot toStateSlot(ButtonState state) {
        switch (state) {
            case ButtonState::Hover:
                return StateSlot::Hover;
            case ButtonState::Pressed:
                return StateSlot::Pressed;
            case ButtonState::Checked:
                return StateSlot::Checked;
            case ButtonState::Disabled:
                return StateSlot::Disabled;
            case ButtonState::Normal:
                break;
        }
        return StateSlot::Normal;
    }

    static ButtonState toButtonState(StateSlot slot) {
        switch (slot) {
            case StateSlot::Hover:
                return ButtonState::Hover;
            case StateSlot::Pressed:
                return ButtonState::Pressed;
            case StateSlot::Checked:
                return ButtonState::Checked;
            case StateSlot::Disabled:
                return ButtonState::Disabled;
            case StateSlot::Normal:
                break;
        }
        return ButtonState::Normal;
    }
};

int stateIndex(ButtonState state) {
    return ButtonStateMapUtils::stateIndex(state);
}

} // namespace

struct AnimatedButtonBase::Private : public IThemeStyleAdapter {
    explicit Private(AnimatedButtonBase* owner)
        : m_owner(owner)
        , m_backgroundTransition(owner)
        , m_borderTransition(owner)
        , m_contentTransition(owner)
        , m_backgroundFillTransition(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
    }

    ResolvedStyle captureThemeDefaults() const override {
        ResolvedStyle defaults;
        for (const StateSlot slot : kAllStateSlots) {
            const ButtonState state = ButtonStateMapUtils::toButtonState(slot);
            defaults.surface.background.at(slot) = m_backgroundFills[stateIndex(state)];
        }
        defaults.surface.animationDuration = m_animationDuration;
        defaults.renderer = RendererSpec::defaultRenderer();
        m_owner->captureButtonThemeDefaults(defaults);
        return defaults;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool immediate, bool forceFullSync,
                                          bool forceRendererRebind, QString* errorOut) override {
        // Resolve renderer up front before mutating any widget properties so precheck failure preserves live state.
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (forceFullSync || forceRendererRebind || diff.renderer.has_value()) {
            if (target.renderer.isDefault()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (target.renderer.runtimeIdentity != 0) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == target.renderer.runtimeIdentity) {
                    nextRenderer = m_explicitRenderer;
                    rendererUpdated = true;
                } else {
                    if (errorOut)
                        *errorOut = QStringLiteral("Runtime button renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<AnimatedButtonBase> ownerGuard(m_owner);
                bool ok = false;
                const RendererPtr created = ctx->rendererRegistry().createButtonRenderer(
                    target.renderer, &ok, errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        bool geometryChanged = false;
        bool visualChanged = false;
        bool stateRefreshNeeded = false;

        if (forceFullSync || diff.animationDuration.has_value()) {
            const int clamped = qMax(0, target.surface.animationDuration);
            if (m_animationDuration != clamped) {
                m_animationDuration = clamped;
                for (auto* transition : {&m_backgroundTransition, &m_borderTransition, &m_contentTransition})
                    transition->setDuration(m_animationDuration);
                m_backgroundFillTransition.setDuration(m_animationDuration);
                stateRefreshNeeded = true;
            }
        }

        if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
            for (const StateSlot slot : kAllStateSlots) {
                const int idx = stateIndex(ButtonStateMapUtils::toButtonState(slot));
                if (!ResolvedSurface::fillsEqual(m_backgroundFills[idx], target.surface.background.at(slot))) {
                    m_backgroundFills[idx] = target.surface.background.at(slot);
                    stateRefreshNeeded = true;
                    visualChanged = true;
                }
            }
        }

        const bool prevColorDiff = diff.categories.testFlag(StyleChangeCategory::Color);
        m_owner->applyButtonThemeSurface(target, diff, geometryChanged, visualChanged);
        if (forceFullSync || prevColorDiff)
            stateRefreshNeeded = true;

        if (rendererUpdated) {
            const RendererPtr previousRenderer = m_owner->buttonRenderer();
            m_renderer = nextRenderer;
            if (previousRenderer != m_owner->buttonRenderer()) {
                geometryChanged = true;
                visualChanged = true;
            }
        }

        if (geometryChanged)
            m_owner->updateGeometry();
        if (stateRefreshNeeded)
            m_owner->refreshButtonState(immediate || !m_owner->isVisible() || m_animationDuration == 0);
        if (visualChanged || geometryChanged)
            m_owner->update();

        return (geometryChanged || visualChanged || stateRefreshNeeded)
            ? AdapterApplyResult::Applied
            : AdapterApplyResult::Unchanged;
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

    AnimatedButtonBase* m_owner = nullptr;
    ValueTransition m_backgroundTransition;
    ValueTransition m_borderTransition;
    ValueTransition m_contentTransition;
    SurfaceFillTransition m_backgroundFillTransition;
    std::array<SurfaceFill, 5> m_backgroundFills;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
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

AnimatedButtonBase::~AnimatedButtonBase() {
    if (d && d->m_themeBinding) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
}

int AnimatedButtonBase::animationDuration() const {
    return d->m_animationDuration;
}

void AnimatedButtonBase::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().animationDuration = clamped; }, false);
    }
    d->m_animationDuration = clamped;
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
        d->m_themeBinding->editExplicitOverrides(
            [slot, &fill](StyleRulePatch& patch) { patch.surface().background.at(slot) = fill; }, false);
    }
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) {
                for (const StateSlot slot : kAllStateSlots)
                    patch.surface().background.at(slot) = SurfaceFill::none();
            },
            false);
    }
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
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->glassStyle() : GlassStyle{};
}

void AnimatedButtonBase::setGlassStyle(const GlassStyle& style) {
    if (!d->m_pipeline->hasGlass() && style == GlassStyle{})
        return;
    d->m_pipeline->glass(true)->setGlassStyle(style);
}

bool AnimatedButtonBase::isGlassEnabled() const {
    return d->m_pipeline->isGlassEnabled();
}

void AnimatedButtonBase::setGlassEnabled(bool enabled) {
    if (!enabled && !d->m_pipeline->hasGlass())
        return;
    d->m_pipeline->glass(true)->setEnabled(enabled);
}

double AnimatedButtonBase::glassBlurRadius() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->blurRadius() : GlassStyle{}.blurRadius;
}

void AnimatedButtonBase::setGlassBlurRadius(double radius) {
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(radius + 1.0, GlassStyle{}.blurRadius + 1.0))
        return;
    d->m_pipeline->glass(true)->setBlurRadius(radius);
}

double AnimatedButtonBase::glassDownsampleRatio() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->downsampleRatio() : GlassStyle{}.downsampleRatio;
}

void AnimatedButtonBase::setGlassDownsampleRatio(double ratio) {
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(ratio + 1.0, GlassStyle{}.downsampleRatio + 1.0))
        return;
    d->m_pipeline->glass(true)->setDownsampleRatio(ratio);
}

QColor AnimatedButtonBase::glassTint() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->tint() : GlassStyle{}.tint;
}

void AnimatedButtonBase::setGlassTint(const QColor& color) {
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.tint)
        return;
    d->m_pipeline->glass(true)->setTint(color);
}

double AnimatedButtonBase::glassSaturation() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->saturation() : GlassStyle{}.saturation;
}

void AnimatedButtonBase::setGlassSaturation(double saturation) {
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(saturation + 1.0, GlassStyle{}.saturation + 1.0))
        return;
    d->m_pipeline->glass(true)->setSaturation(saturation);
}

double AnimatedButtonBase::glassBrightness() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->brightness() : GlassStyle{}.brightness;
}

void AnimatedButtonBase::setGlassBrightness(double brightness) {
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(brightness + 1.0, GlassStyle{}.brightness + 1.0))
        return;
    d->m_pipeline->glass(true)->setBrightness(brightness);
}

double AnimatedButtonBase::glassHue() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->hueDegrees() : GlassStyle{}.hueDegrees;
}

void AnimatedButtonBase::setGlassHue(double degrees) {
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(degrees + 1.0, GlassStyle{}.hueDegrees + 1.0))
        return;
    d->m_pipeline->glass(true)->setHueDegrees(degrees);
}

bool AnimatedButtonBase::glassEdgeHighlight() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlight() : GlassStyle{}.edgeHighlight;
}

void AnimatedButtonBase::setGlassEdgeHighlight(bool enabled) {
    if (!d->m_pipeline->hasGlass() && enabled == GlassStyle{}.edgeHighlight)
        return;
    d->m_pipeline->glass(true)->setEdgeHighlight(enabled);
}

QColor AnimatedButtonBase::glassEdgeHighlightColor() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlightColor() : GlassStyle{}.edgeHighlightColor;
}

void AnimatedButtonBase::setGlassEdgeHighlightColor(const QColor& color) {
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.edgeHighlightColor)
        return;
    d->m_pipeline->glass(true)->setEdgeHighlightColor(color);
}

bool AnimatedButtonBase::isGlassRealtime() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->isRealtime() : GlassStyle{}.realtime;
}

void AnimatedButtonBase::setGlassRealtime(bool realtime) {
    if (!d->m_pipeline->hasGlass() && realtime == GlassStyle{}.realtime)
        return;
    d->m_pipeline->glass(true)->setRealtime(realtime);
}

GlassSurface* AnimatedButtonBase::glassSurface() const {
    return d->m_pipeline->glass(true);
}

void AnimatedButtonBase::refreshGlassBackdrop() {
    if (GlassSurface* glass = d->m_pipeline->glass(false))
        glass->refreshBackdrop();
}

bool AnimatedButtonBase::isSheenEnabled() const {
    return PipelineEffectUtils::isSheenEnabled(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenEnabled(bool enabled) {
    PipelineEffectUtils::setSheenEnabled(d->m_pipeline.get(), enabled);
}

SheenEffect::Trigger AnimatedButtonBase::sheenTrigger() const {
    return PipelineEffectUtils::sheenTrigger(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenTrigger(SheenEffect::Trigger trigger) {
    PipelineEffectUtils::setSheenTrigger(d->m_pipeline.get(), trigger);
}

QColor AnimatedButtonBase::sheenColor() const {
    return PipelineEffectUtils::sheenColor(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenColor(const QColor& color) {
    PipelineEffectUtils::setSheenColor(d->m_pipeline.get(), color);
}

double AnimatedButtonBase::sheenAngle() const {
    return PipelineEffectUtils::sheenAngle(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenAngle(double degrees) {
    PipelineEffectUtils::setSheenAngle(d->m_pipeline.get(), degrees);
}

double AnimatedButtonBase::sheenWidth() const {
    return PipelineEffectUtils::sheenWidth(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenWidth(double normalizedWidth) {
    PipelineEffectUtils::setSheenWidth(d->m_pipeline.get(), normalizedWidth);
}

int AnimatedButtonBase::sheenDuration() const {
    return PipelineEffectUtils::sheenDuration(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenDuration(int milliseconds) {
    PipelineEffectUtils::setSheenDuration(d->m_pipeline.get(), milliseconds);
}

int AnimatedButtonBase::sheenInterval() const {
    return PipelineEffectUtils::sheenInterval(d->m_pipeline.get());
}

void AnimatedButtonBase::setSheenInterval(int milliseconds) {
    PipelineEffectUtils::setSheenInterval(d->m_pipeline.get(), milliseconds);
}

bool AnimatedButtonBase::isSpotlightEnabled() const {
    return PipelineEffectUtils::isSpotlightEnabled(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightEnabled(bool enabled) {
    PipelineEffectUtils::setSpotlightEnabled(d->m_pipeline.get(), enabled);
}

QColor AnimatedButtonBase::spotlightColor() const {
    return PipelineEffectUtils::spotlightColor(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightColor(const QColor& color) {
    PipelineEffectUtils::setSpotlightColor(d->m_pipeline.get(), color);
}

double AnimatedButtonBase::spotlightRadius() const {
    return PipelineEffectUtils::spotlightRadius(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightRadius(double radius) {
    PipelineEffectUtils::setSpotlightRadius(d->m_pipeline.get(), radius);
}

bool AnimatedButtonBase::spotlightBorderHighlight() const {
    return PipelineEffectUtils::spotlightBorderHighlight(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightBorderHighlight(bool enabled) {
    PipelineEffectUtils::setSpotlightBorderHighlight(d->m_pipeline.get(), enabled);
}

QColor AnimatedButtonBase::spotlightBorderColor() const {
    return PipelineEffectUtils::spotlightBorderColor(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightBorderColor(const QColor& color) {
    PipelineEffectUtils::setSpotlightBorderColor(d->m_pipeline.get(), color);
}

int AnimatedButtonBase::spotlightFadeDuration() const {
    return PipelineEffectUtils::spotlightFadeDuration(d->m_pipeline.get());
}

void AnimatedButtonBase::setSpotlightFadeDuration(int milliseconds) {
    PipelineEffectUtils::setSpotlightFadeDuration(d->m_pipeline.get(), milliseconds);
}

SurfacePipeline* AnimatedButtonBase::surfacePipeline() const {
    return d->m_pipeline.get();
}

void AnimatedButtonBase::playSheen() {
    PipelineEffectUtils::playSheen(d->m_pipeline.get());
}

void AnimatedButtonBase::stopSheen() {
    PipelineEffectUtils::stopSheen(d->m_pipeline.get());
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

void AnimatedButtonBase::setButtonRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides(
            [&renderer](StyleRulePatch& patch) {
                if (renderer) {
                    patch.setRenderer(
                        RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                } else {
                    patch.setRenderer(RendererSpec::defaultRenderer());
                }
            },
            false);
    }

    const auto previous = buttonRenderer();
    d->m_renderer = renderer;
    if (previous != buttonRenderer()) {
        updateGeometry();
        update();
    }
}

AnimatedButtonBase::RendererPtr AnimatedButtonBase::buttonRenderer() const {
    static const RendererPtr defaultRenderer = QSharedPointer<ButtonRenderer>::create();
    return d->m_renderer ? d->m_renderer : defaultRenderer;
}

void AnimatedButtonBase::resetButtonRenderer() {
    setButtonRenderer({});
}

QString AnimatedButtonBase::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void AnimatedButtonBase::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* AnimatedButtonBase::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void AnimatedButtonBase::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* AnimatedButtonBase::themeBinding() const {
    return d->m_themeBinding;
}

void AnimatedButtonBase::resetThemeOverrides() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void AnimatedButtonBase::clearBackgroundOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
    d->m_themeBinding->editExplicitOverrides(
        [slot](StyleRulePatch& patch) {
            patch.surface().background.at(slot) = StylePatchValue<SurfaceFill>::inherit();
        },
        true);
}

void AnimatedButtonBase::clearBorderOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
    d->m_themeBinding->editExplicitOverrides(
        [slot](StyleRulePatch& patch) {
            patch.surface().border.at(slot) = StylePatchValue<QColor>::inherit();
        },
        true);
}

void AnimatedButtonBase::clearContentOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
    d->m_themeBinding->editExplicitOverrides(
        [slot](StyleRulePatch& patch) {
            patch.surface().content.at(slot) = StylePatchValue<QColor>::inherit();
        },
        true);
}

void AnimatedButtonBase::clearCornerRadiusOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.surface().cornerRadius = StylePatchValue<int>::inherit(); },
        true);
}

void AnimatedButtonBase::clearBorderWidthOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.surface().borderWidth = StylePatchValue<qreal>::inherit(); },
        true);
}

void AnimatedButtonBase::clearAnimationDurationOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.surface().animationDuration = StylePatchValue<int>::inherit(); },
        true);
}

void AnimatedButtonBase::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.renderer() = PatchValue<RendererSpec>::inherit(); },
        true);
}

void AnimatedButtonBase::initThemeBinding() {
    if (d->m_themeBinding)
        return;
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("button"), themeVariant()), d.get());
}

bool AnimatedButtonBase::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

void AnimatedButtonBase::recordExplicitCornerRadius(int radius) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const int clamped = qMax(0, radius);
    d->m_themeBinding->editExplicitOverrides(
        [clamped](StyleRulePatch& patch) { patch.surface().cornerRadius = clamped; }, false);
}

void AnimatedButtonBase::recordExplicitBorderWidth(qreal width) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const qreal clamped = qMax(qreal(0), width);
    d->m_themeBinding->editExplicitOverrides(
        [clamped](StyleRulePatch& patch) { patch.surface().borderWidth = clamped; }, false);
}

void AnimatedButtonBase::recordExplicitBorderColor(ButtonState state, const QColor& color) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
    d->m_themeBinding->editExplicitOverrides(
        [slot, color](StyleRulePatch& patch) { patch.surface().border.at(slot) = color; }, false);
}

void AnimatedButtonBase::recordExplicitContentColor(ButtonState state, const QColor& color) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const StateSlot slot = ButtonStateMapUtils::toStateSlot(state);
    d->m_themeBinding->editExplicitOverrides(
        [slot, color](StyleRulePatch& patch) { patch.surface().content.at(slot) = color; }, false);
}

QString AnimatedButtonBase::themeVariant() const {
    return {};
}

void AnimatedButtonBase::captureButtonThemeDefaults(ResolvedStyle&) const {
}

void AnimatedButtonBase::applyButtonThemeSurface(const ResolvedStyle&, const StyleDiff&, bool&, bool&) {
}

QSize AnimatedButtonBase::sizeHint() const {
    if (d->m_themeBinding)
        d->m_themeBinding->ensureCurrent(true);
    ensurePolished();
    const auto renderer = buttonRenderer();
    ButtonLayoutOption option;
    initLayoutOption(option);
    return ButtonStylePainter::sizeHint(*this, option, *renderer);
}

QSize AnimatedButtonBase::minimumSizeHint() const {
    return sizeHint();
}

void AnimatedButtonBase::paintEvent(QPaintEvent*) {
    // Keep this renderer alive for the entire frame even if a callback replaces it.
    const auto renderer = buttonRenderer();
    preparePaint();
    ButtonPaintOption option;
    initLayoutOption(option);
    // Match sizeHint() by resolving insets before adding transient colors, rotation and interaction state.
    option.contentInsets = ButtonStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const ButtonPaintResources resources{*this, *d->m_pipeline, d->m_backgroundFillTransition};
    ButtonStylePainter::draw(painter, option, *renderer, resources);
}

IconTextOptions::Placement AnimatedButtonBase::contentPlacement(IconPlacement placement) {
    switch (placement) {
        case AfterText:
            return IconTextOptions::Placement::AfterText;
        case AboveText:
            return IconTextOptions::Placement::AboveText;
        case BelowText:
            return IconTextOptions::Placement::BelowText;
        case BeforeText:
            break;
    }
    return IconTextOptions::Placement::BeforeText;
}

void AnimatedButtonBase::preparePaint() {
}

void AnimatedButtonBase::initLayoutOption(ButtonLayoutOption& option) const {
    option.content.icon = icon();
    option.content.iconSize = iconSize();
    option.content.font = font();
    option.content.direction = layoutDirection();
}

void AnimatedButtonBase::initPaintOption(ButtonPaintOption& option) const {
    option.rect = rect();
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.state = buttonState();
    option.content.color = animatedContentColor();
    option.content.iconHint = iconHint();
    option.content.enabled = isEnabled();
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
