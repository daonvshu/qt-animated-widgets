#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/internal/buttonstylepainter.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineeffectutils.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/glasspatch.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>
#include <QtMath>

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

class ButtonGlassOverrideUtils final {
public:
    static qreal clampBlurRadius(double value) {
        return qIsFinite(value)
            ? qBound(GlassConstraints::minBlurRadius, qreal(value), GlassConstraints::maxBlurRadius)
            : GlassStyle{}.blurRadius;
    }

    static qreal clampDownsampleRatio(double value) {
        return qIsFinite(value)
            ? qBound(GlassConstraints::minDownsampleRatio, qreal(value), GlassConstraints::maxDownsampleRatio)
            : GlassStyle{}.downsampleRatio;
    }

    static qreal clampSaturation(double value) {
        return qIsFinite(value)
            ? qBound(GlassConstraints::minSaturation, qreal(value), GlassConstraints::maxSaturation)
            : GlassStyle{}.saturation;
    }

    static qreal clampBrightness(double value) {
        return qIsFinite(value)
            ? qBound(GlassConstraints::minBrightness, qreal(value), GlassConstraints::maxBrightness)
            : GlassStyle{}.brightness;
    }

    static qreal clampHueDegrees(double value) {
        return qIsFinite(value)
            ? qBound(GlassConstraints::minHueDegrees, qreal(value), GlassConstraints::maxHueDegrees)
            : GlassStyle{}.hueDegrees;
    }

    static ResolvedGlass sanitizedResolved(const GlassStyle& style) {
        ResolvedGlass resolved = PipelineEffectSync::glassToResolved(style);
        resolved.blurRadius = clampBlurRadius(resolved.blurRadius);
        resolved.downsampleRatio = clampDownsampleRatio(resolved.downsampleRatio);
        resolved.saturation = clampSaturation(resolved.saturation);
        resolved.brightness = clampBrightness(resolved.brightness);
        resolved.hueDegrees = clampHueDegrees(resolved.hueDegrees);
        return resolved;
    }
};

class ButtonSheenTriggerUtils final {
public:
    static QString toString(SheenEffect::Trigger trigger) {
        switch (trigger) {
            case SheenEffect::Trigger::Manual:
                return QStringLiteral("Manual");
            case SheenEffect::Trigger::Loop:
                return QStringLiteral("Loop");
            case SheenEffect::Trigger::OnHover:
                break;
        }
        return QStringLiteral("OnHover");
    }

    static SheenEffect::Trigger fromVariant(const QVariant& value) {
        if (value.userType() == QMetaType::QString) {
            const QString key = value.toString();
            if (key == QLatin1String("Manual"))
                return SheenEffect::Trigger::Manual;
            if (key == QLatin1String("Loop"))
                return SheenEffect::Trigger::Loop;
            return SheenEffect::Trigger::OnHover;
        }
        const int code = value.toInt();
        if (code == int(SheenEffect::Trigger::Manual))
            return SheenEffect::Trigger::Manual;
        if (code == int(SheenEffect::Trigger::Loop))
            return SheenEffect::Trigger::Loop;
        return SheenEffect::Trigger::OnHover;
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

    const EffectRegistry& effectRegistry() const {
        ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
            ? m_themeBinding->context()
            : &ThemeContext::defaultContext();
        return ctx->effectRegistry();
    }

    quint64 pipelineTopologyVersion() const override {
        return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
    }

    bool hasActiveGlass() const override {
        return m_pipeline && m_pipeline->isGlassEnabled();
    }

    void refreshGlassBackdrop() override {
        m_owner->refreshGlassBackdrop();
    }

    GlassSurface* ensureGlassInitialized() {
        return PipelineEffectSync::ensureGlassInitialized(m_pipeline.get(), m_themeBinding);
    }

    void setEffectEnabledWithThemeSync(const QString& effectId, bool enabled) {
        if (enabled && m_pipeline->isThemeEffectSuppressed(effectId))
            return;

        if (enabled && !m_pipeline->effect(effectId)
            && m_themeBinding && !m_themeBinding->isApplying()
            && (m_themeBinding->hasAppliedStyle() || m_themeBinding->isDirty())) {
            const std::optional<bool> previousEnabled = m_effectSync.enabledOverride(effectId);
            m_effectSync.recordEnabledOverride(effectId, true);
            m_themeBinding->markEffectsDirty();
            const ThemeBinding::SyncOutcome outcome = m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed)
                return;
            if (outcome == ThemeBinding::SyncOutcome::Failed) {
                m_effectSync.restoreEnabledOverride(effectId, previousEnabled);
                return;
            }
            if (m_pipeline->effect(effectId) || m_themeBinding->hasAppliedStyle())
                return;
        }

        m_effectSync.setEnabledOverride(m_pipeline.get(), effectId, enabled, effectRegistry());
    }

    ResolvedStyle captureThemeDefaults() const override {
        ResolvedStyle defaults;
        for (const StateSlot slot : kAllStateSlots) {
            const ButtonState state = ButtonStateMapUtils::toButtonState(slot);
            defaults.surface.background.at(slot) = m_backgroundFills[stateIndex(state)];
        }
        defaults.surface.animationDuration = m_animationDuration;
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        defaults.renderer = RendererSpec::defaultRenderer();
        m_owner->captureButtonThemeDefaults(defaults);
        return defaults;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool immediate, bool forceFullSync,
                                          bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
        // Prepare renderer and full effect sync plan before mutating any widget or pipeline state.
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

        const bool shouldSyncEffects =
            forceFullSync || forceEffectsRebind || diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), target.effects, effectRegistry(),
                                              &effectPlan, errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
        }

        QPointer<AnimatedButtonBase> ownerGuard(m_owner);
        bool geometryChanged = false;
        bool visualChanged = false;
        bool stateRefreshNeeded = false;

        {
            SurfacePipeline::BatchGuard batch(m_pipeline.get());

            // Commit effects first while inside BatchGuard: any runtime write failure rolls back before
            // touching surface, glass, or renderer fields.
            if (shouldSyncEffects) {
                bool effectsChanged = false;
                const AdapterApplyResult effectResult = m_effectSync.commitSyncPlan(
                    m_pipeline.get(), effectPlan, effectRegistry(), &effectsChanged, errorOut);
                if (effectResult == AdapterApplyResult::PrecheckFailed
                    || effectResult == AdapterApplyResult::ApplyFailed
                    || effectResult == AdapterApplyResult::Destroyed) {
                    return effectResult;
                }
                if (effectsChanged)
                    visualChanged = true;
            }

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

            if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), target.glass, forceFullSync))
                    visualChanged = true;
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->buttonRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->buttonRenderer()) {
                    geometryChanged = true;
                    visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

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
    PipelineEffectSync m_effectSync;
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const ResolvedGlass sanitized = ButtonGlassOverrideUtils::sanitizedResolved(style);
        d->m_themeBinding->editExplicitOverrides(
            [sanitized](StyleRulePatch& patch) { patch.glass() = GlassPatch::replace(sanitized); }, false);
    }
    if (!d->m_pipeline->hasGlass() && style == GlassStyle{})
        return;
    d->m_pipeline->glass(true)->setGlassStyle(style);
}

bool AnimatedButtonBase::isGlassEnabled() const {
    return d->m_pipeline->isGlassEnabled();
}

void AnimatedButtonBase::setGlassEnabled(bool enabled) {
    const bool needsInitialSync =
        enabled && !d->m_pipeline->hasGlass()
        && d->m_themeBinding && !d->m_themeBinding->isApplying()
        && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty());
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().enabled = enabled; },
            needsInitialSync);
        if (!selfGuard)
            return;
    }
    if (!enabled && !d->m_pipeline->hasGlass())
        return;
    if (needsInitialSync && d->m_pipeline->hasGlass() && d->m_pipeline->isGlassEnabled() == enabled)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEnabled(enabled);
}

double AnimatedButtonBase::glassBlurRadius() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->blurRadius() : GlassStyle{}.blurRadius;
}

void AnimatedButtonBase::setGlassBlurRadius(double radius) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = ButtonGlassOverrideUtils::clampBlurRadius(radius);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().blurRadius = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(radius + 1.0, GlassStyle{}.blurRadius + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setBlurRadius(radius);
}

double AnimatedButtonBase::glassDownsampleRatio() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->downsampleRatio() : GlassStyle{}.downsampleRatio;
}

void AnimatedButtonBase::setGlassDownsampleRatio(double ratio) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = ButtonGlassOverrideUtils::clampDownsampleRatio(ratio);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().downsampleRatio = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(ratio + 1.0, GlassStyle{}.downsampleRatio + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setDownsampleRatio(ratio);
}

QColor AnimatedButtonBase::glassTint() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->tint() : GlassStyle{}.tint;
}

void AnimatedButtonBase::setGlassTint(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().tint = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.tint)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setTint(color);
}

double AnimatedButtonBase::glassSaturation() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->saturation() : GlassStyle{}.saturation;
}

void AnimatedButtonBase::setGlassSaturation(double saturation) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = ButtonGlassOverrideUtils::clampSaturation(saturation);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().saturation = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(saturation + 1.0, GlassStyle{}.saturation + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setSaturation(saturation);
}

double AnimatedButtonBase::glassBrightness() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->brightness() : GlassStyle{}.brightness;
}

void AnimatedButtonBase::setGlassBrightness(double brightness) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = ButtonGlassOverrideUtils::clampBrightness(brightness);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().brightness = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(brightness + 1.0, GlassStyle{}.brightness + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setBrightness(brightness);
}

double AnimatedButtonBase::glassHue() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->hueDegrees() : GlassStyle{}.hueDegrees;
}

void AnimatedButtonBase::setGlassHue(double degrees) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = ButtonGlassOverrideUtils::clampHueDegrees(degrees);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().hueDegrees = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(degrees + 1.0, GlassStyle{}.hueDegrees + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setHueDegrees(degrees);
}

bool AnimatedButtonBase::glassEdgeHighlight() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlight() : GlassStyle{}.edgeHighlight;
}

void AnimatedButtonBase::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().edgeHighlight = enabled; }, false);
    }
    if (!d->m_pipeline->hasGlass() && enabled == GlassStyle{}.edgeHighlight)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEdgeHighlight(enabled);
}

QColor AnimatedButtonBase::glassEdgeHighlightColor() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlightColor() : GlassStyle{}.edgeHighlightColor;
}

void AnimatedButtonBase::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().edgeHighlightColor = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.edgeHighlightColor)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEdgeHighlightColor(color);
}

bool AnimatedButtonBase::isGlassRealtime() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->isRealtime() : GlassStyle{}.realtime;
}

void AnimatedButtonBase::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [realtime](StyleRulePatch& patch) { patch.glass().realtime = realtime; }, false);
    }
    if (!d->m_pipeline->hasGlass() && realtime == GlassStyle{}.realtime)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setRealtime(realtime);
}

GlassSurface* AnimatedButtonBase::glassSurface() const {
    return d->ensureGlassInitialized();
}

void AnimatedButtonBase::refreshGlassBackdrop() {
    if (GlassSurface* glass = d->m_pipeline->glass(false))
        glass->refreshBackdrop();
}

bool AnimatedButtonBase::isSheenEnabled() const {
    return d->m_effectSync.isEffectEnabled(d->m_pipeline.get(), SheenEffect::staticEffectId());
}

void AnimatedButtonBase::setSheenEnabled(bool enabled) {
    d->setEffectEnabledWithThemeSync(SheenEffect::staticEffectId(), enabled);
}

SheenEffect::Trigger AnimatedButtonBase::sheenTrigger() const {
    const QVariant value = d->m_effectSync.propertyValue(
        d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("trigger"),
        ButtonSheenTriggerUtils::toString(SheenEffect::defaultTrigger()));
    return ButtonSheenTriggerUtils::fromVariant(value);
}

void AnimatedButtonBase::setSheenTrigger(SheenEffect::Trigger trigger) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("trigger"),
                                        ButtonSheenTriggerUtils::toString(trigger),
                                        d->effectRegistry());
}

QColor AnimatedButtonBase::sheenColor() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("color"),
                       SheenEffect::defaultColor())
        .value<QColor>();
}

void AnimatedButtonBase::setSheenColor(const QColor& color) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("color"), color, d->effectRegistry());
}

double AnimatedButtonBase::sheenAngle() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("angle"),
                       SheenEffect::defaultAngle())
        .toDouble();
}

void AnimatedButtonBase::setSheenAngle(double degrees) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("angle"), degrees, d->effectRegistry());
}

double AnimatedButtonBase::sheenWidth() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("width"),
                       SheenEffect::defaultWidth())
        .toDouble();
}

void AnimatedButtonBase::setSheenWidth(double normalizedWidth) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("width"), normalizedWidth, d->effectRegistry());
}

int AnimatedButtonBase::sheenDuration() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("duration"),
                       SheenEffect::defaultDuration())
        .toInt();
}

void AnimatedButtonBase::setSheenDuration(int milliseconds) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("duration"), milliseconds, d->effectRegistry());
}

int AnimatedButtonBase::sheenInterval() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SheenEffect::staticEffectId(), QStringLiteral("interval"),
                       SheenEffect::defaultInterval())
        .toInt();
}

void AnimatedButtonBase::setSheenInterval(int milliseconds) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SheenEffect::staticEffectId(),
                                        QStringLiteral("interval"), milliseconds, d->effectRegistry());
}

bool AnimatedButtonBase::isSpotlightEnabled() const {
    return d->m_effectSync.isEffectEnabled(d->m_pipeline.get(), SpotlightEffect::staticEffectId());
}

void AnimatedButtonBase::setSpotlightEnabled(bool enabled) {
    d->setEffectEnabledWithThemeSync(SpotlightEffect::staticEffectId(), enabled);
}

QColor AnimatedButtonBase::spotlightColor() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SpotlightEffect::staticEffectId(), QStringLiteral("color"),
                       SpotlightEffect::defaultColor())
        .value<QColor>();
}

void AnimatedButtonBase::setSpotlightColor(const QColor& color) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                                        QStringLiteral("color"), color, d->effectRegistry());
}

double AnimatedButtonBase::spotlightRadius() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SpotlightEffect::staticEffectId(), QStringLiteral("radius"),
                       SpotlightEffect::defaultRadius())
        .toDouble();
}

void AnimatedButtonBase::setSpotlightRadius(double radius) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                                        QStringLiteral("radius"), radius, d->effectRegistry());
}

bool AnimatedButtonBase::spotlightBorderHighlight() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                       QStringLiteral("borderHighlight"), SpotlightEffect::defaultBorderHighlight())
        .toBool();
}

void AnimatedButtonBase::setSpotlightBorderHighlight(bool enabled) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                                        QStringLiteral("borderHighlight"), enabled, d->effectRegistry());
}

QColor AnimatedButtonBase::spotlightBorderColor() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SpotlightEffect::staticEffectId(), QStringLiteral("borderColor"),
                       SpotlightEffect::defaultBorderColor())
        .value<QColor>();
}

void AnimatedButtonBase::setSpotlightBorderColor(const QColor& color) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                                        QStringLiteral("borderColor"), color, d->effectRegistry());
}

int AnimatedButtonBase::spotlightFadeDuration() const {
    return d->m_effectSync
        .propertyValue(d->m_pipeline.get(), SpotlightEffect::staticEffectId(), QStringLiteral("fadeDuration"),
                       SpotlightEffect::defaultFadeDuration())
        .toInt();
}

void AnimatedButtonBase::setSpotlightFadeDuration(int milliseconds) {
    d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), SpotlightEffect::staticEffectId(),
                                        QStringLiteral("fadeDuration"), milliseconds, d->effectRegistry());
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
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (d->m_themeBinding) {
        if (hadEffectOverrides)
            d->m_themeBinding->markEffectsDirty();
        const bool hadPatchOverrides = !d->m_themeBinding->explicitOverrides().isEmpty();
        if (hadPatchOverrides) {
            d->m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->markLocalDirty();
            d->m_themeBinding->syncNow(true);
        }
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle())) {
        const QVector<VisualEffect*> current = d->m_pipeline->effects();
        for (VisualEffect* effect : current) {
            if (effect && d->m_pipeline->isThemeManagedEffect(effect->effectId()))
                d->m_pipeline->removeThemeManagedEffect(effect->effectId());
        }
    }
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

void AnimatedButtonBase::clearGlassOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; },
        true);
}

void AnimatedButtonBase::resetEffectOverrides(const QString& effectId) {
    const bool cleared = d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId);
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (d->m_themeBinding && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            d->m_themeBinding->markEffectsDirty();
        if (d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->syncNow(true);
            return;
        }
        if (d->m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard)
                return;
            if (d->m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && d->m_pipeline && d->m_pipeline->isThemeManagedEffect(effectId))
        d->m_pipeline->removeThemeManagedEffect(effectId);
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
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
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
