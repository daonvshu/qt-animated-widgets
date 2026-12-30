#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/internal/buttonstylepainter.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/resolvedstylev2.h"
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

    static StateSet toStateSet(ButtonState state) {
        switch (state) {
            case ButtonState::Hover:
                return StateSet(StyleState::Hover);
            case ButtonState::Pressed:
                return StateSet(StyleState::Pressed);
            case ButtonState::Checked:
                return StateSet(StyleState::Checked);
            case ButtonState::Disabled:
                return StateSet(StyleState::Disabled);
            case ButtonState::Normal:
                break;
        }
        return {};
    }

    static WidgetThemeSpec buildWidgetSpec(const QString& variant, int darkerStep) {
        WidgetThemeSpec spec;
        if (variant == QLatin1String("filled")) {
            spec.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("FilledButton"));
        } else if (variant == QLatin1String("filled-icon")) {
            spec.typeChain = QStringList{QStringLiteral("FilledIconButton"), QStringLiteral("FilledButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("FilledIconButton"));
        } else if (variant == QLatin1String("outline")) {
            spec.typeChain = QStringList{QStringLiteral("OutlineButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("OutlineButton"));
        } else if (variant == QLatin1String("outline-icon")) {
            spec.typeChain = QStringList{QStringLiteral("OutlineIconButton"), QStringLiteral("OutlineButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("OutlineIconButton"));
        } else if (variant == QLatin1String("bordered")) {
            spec.typeChain = QStringList{QStringLiteral("BorderedButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("BorderedButton"));
        } else if (variant == QLatin1String("bordered-icon")) {
            spec.typeChain = QStringList{QStringLiteral("BorderedIconButton"), QStringLiteral("BorderedButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("BorderedIconButton"));
        } else if (variant == QLatin1String("hover")) {
            spec.typeChain = QStringList{QStringLiteral("HoverButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("HoverButton"));
        } else if (variant == QLatin1String("hover-icon")) {
            spec.typeChain = QStringList{QStringLiteral("HoverIconButton"), QStringLiteral("HoverButton"), QStringLiteral("Button")};
            spec.semanticBindings = StyleResolverV2::standardButtonBindings(QStringLiteral("HoverIconButton"));
        } else {
            spec.typeChain = QStringList{QStringLiteral("Button")};
        }
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
            | StyleState::Focus | StyleState::Disabled;
        spec.autoDerivation = AutoDerivationConfig::forButton(darkerStep);
        return spec;
    }

    static constexpr std::array<ButtonState, 5> kAllButtonStates = {
        ButtonState::Normal,
        ButtonState::Hover,
        ButtonState::Pressed,
        ButtonState::Checked,
        ButtonState::Disabled,
    };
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
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));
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
        if (m_effects)
            m_effects->refreshGlassBackdrop();
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(m_backgroundFills[stateIndex(ButtonState::Normal)]));
        for (const ButtonState state : {ButtonState::Hover, ButtonState::Pressed, ButtonState::Checked, ButtonState::Disabled}) {
            const SurfaceFill& fill = m_backgroundFills[stateIndex(state)];
            if (!fill.isEmpty()) {
                defaults.style.setStateProperty(ButtonStateMapUtils::toStateSet(state),
                                                StylePropertyNames::backgroundColor(),
                                                QVariant::fromValue(fill));
            }
        }
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_animationDuration);
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        m_owner->captureButtonThemeDefaults(defaults.style);
        return defaults;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override {
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (options.forceFullSync || options.forceRendererRebind || diff.rendererChanged) {
            const RendererRef ref = target.renderer.value_or(RendererRef::none());
            if (ref.isNone()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (ref.isRuntimeHandle()) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == ref.runtimeIdentity()) {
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
                const RendererPtr created = ctx->rendererRegistry().createButtonRenderer(ref, &ok, errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        const bool shouldSyncEffects =
            options.forceFullSync || options.forceEffectsRebind
            || diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), target.resolvedEffects, effectRegistry(),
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

            if (options.forceFullSync || diff.categories.testFlag(StyleChangeCategory::Animation)) {
                const int clamped = qMax(0, target.animationDuration(m_animationDuration));
                if (m_animationDuration != clamped) {
                    m_animationDuration = clamped;
                    for (auto* transition : {&m_backgroundTransition, &m_borderTransition, &m_contentTransition})
                        transition->setDuration(m_animationDuration);
                    m_backgroundFillTransition.setDuration(m_animationDuration);
                    stateRefreshNeeded = true;
                }
            }

            if (options.forceFullSync || diff.categories.testFlag(StyleChangeCategory::Fill)) {
                for (const ButtonState state : ButtonStateMapUtils::kAllButtonStates) {
                    const int idx = stateIndex(state);
                    const SurfaceFill nextFill = target.backgroundFill(ButtonStateMapUtils::toStateSet(state));
                    if (!ResolvedSurface::fillsEqual(m_backgroundFills[idx], nextFill)) {
                        m_backgroundFills[idx] = nextFill;
                        stateRefreshNeeded = true;
                        visualChanged = true;
                    }
                }
            }

            const bool prevColorDiff = diff.categories.testFlag(StyleChangeCategory::Color);
            m_owner->applyButtonThemeSurface(target, diff, geometryChanged, visualChanged);
            if (options.forceFullSync || prevColorDiff)
                stateRefreshNeeded = true;

            if (options.forceFullSync || diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), target.glass, options.forceFullSync))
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
            m_owner->refreshButtonState(options.immediate || !m_owner->isVisible() || m_animationDuration == 0);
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
    std::unique_ptr<SurfaceEffects> m_effects;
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
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::animationDuration(), clamped);
            },
            false);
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
    const int clamped = qMax(0, step);
    if (d->m_darkerStep == clamped)
        return;

    d->m_darkerStep = clamped;
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (d->m_themeBinding)
        d->m_themeBinding->setAutoDerivation(AutoDerivationConfig::forButton(d->m_darkerStep));
    if (!selfGuard)
        return;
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
        const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
        d->m_themeBinding->editExplicitOverrides(
            [stateSet, &fill](WidgetStyleData& overrides) {
                if (stateSet.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(stateSet, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            },
            false);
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
            [](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
                for (const ButtonState state : {ButtonState::Hover, ButtonState::Pressed, ButtonState::Checked, ButtonState::Disabled}) {
                    overrides.setStateProperty(ButtonStateMapUtils::toStateSet(state),
                                               StylePropertyNames::backgroundColor(),
                                               QVariant::fromValue(SurfaceFill::none()));
                }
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

SurfaceEffects* AnimatedButtonBase::effects() const {
    return d->m_effects.get();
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
            [&renderer](WidgetStyleData& overrides) {
                if (renderer)
                    overrides.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                else
                    overrides.setRenderer(RendererRef::none());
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
        const bool hadOverrides = !d->m_themeBinding->explicitOverrides().isEmpty()
            || !d->m_themeBinding->explicitGlassOverrides().isEmpty();
        if (hadOverrides) {
            d->m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->markLocalDirty();
            d->m_themeBinding->syncNow(true);
        }
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle()))
        d->m_pipeline->clearThemeManagedEffects();
}

void AnimatedButtonBase::clearBackgroundOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
    d->m_themeBinding->editExplicitOverrides(
        [stateSet](WidgetStyleData& overrides) {
            if (stateSet.isEmpty())
                overrides.clearProperty(StylePropertyNames::backgroundColor());
            else
                overrides.clearStateProperty(stateSet, StylePropertyNames::backgroundColor());
        },
        true);
}

void AnimatedButtonBase::clearBorderOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
    d->m_themeBinding->editExplicitOverrides(
        [stateSet](WidgetStyleData& overrides) {
            if (stateSet.isEmpty())
                overrides.clearProperty(StylePropertyNames::borderColor());
            else
                overrides.clearStateProperty(stateSet, StylePropertyNames::borderColor());
        },
        true);
}

void AnimatedButtonBase::clearContentOverride(ButtonState state) {
    if (!d->m_themeBinding)
        return;
    const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
    d->m_themeBinding->editExplicitOverrides(
        [stateSet](WidgetStyleData& overrides) {
            if (stateSet.isEmpty())
                overrides.clearProperty(StylePropertyNames::textColor());
            else
                overrides.clearStateProperty(stateSet, StylePropertyNames::textColor());
        },
        true);
}

void AnimatedButtonBase::clearCornerRadiusOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); },
        true);
}

void AnimatedButtonBase::clearBorderWidthOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::borderWidth()); },
        true);
}

void AnimatedButtonBase::clearAnimationDurationOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); },
        true);
}

void AnimatedButtonBase::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearRenderer(); },
        true);
}

void AnimatedButtonBase::initThemeBinding() {
    if (d->m_themeBinding)
        return;
    d->m_themeBinding = new ThemeBinding(
        this, ButtonStateMapUtils::buildWidgetSpec(themeVariant(), d->m_darkerStep), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
}

bool AnimatedButtonBase::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

void AnimatedButtonBase::recordExplicitCornerRadius(int radius) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const int clamped = qMax(0, radius);
    d->m_themeBinding->editExplicitOverrides(
        [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::cornerRadius(), clamped); },
        false);
}

void AnimatedButtonBase::recordExplicitBorderWidth(qreal width) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const qreal clamped = qMax(qreal(0), width);
    d->m_themeBinding->editExplicitOverrides(
        [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::borderWidth(), clamped); },
        false);
}

void AnimatedButtonBase::recordExplicitBorderColor(ButtonState state, const QColor& color) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
    d->m_themeBinding->editExplicitOverrides(
        [stateSet, color](WidgetStyleData& overrides) {
            if (stateSet.isEmpty()) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::borderColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::borderColor());
            } else {
                if (color.isValid())
                    overrides.setStateProperty(stateSet, StylePropertyNames::borderColor(), color);
                else
                    overrides.clearStateProperty(stateSet, StylePropertyNames::borderColor());
            }
        },
        false);
}

void AnimatedButtonBase::recordExplicitContentColor(ButtonState state, const QColor& color) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
    d->m_themeBinding->editExplicitOverrides(
        [stateSet, color](WidgetStyleData& overrides) {
            if (stateSet.isEmpty()) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::textColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::textColor());
            } else {
                if (color.isValid())
                    overrides.setStateProperty(stateSet, StylePropertyNames::textColor(), color);
                else
                    overrides.clearStateProperty(stateSet, StylePropertyNames::textColor());
            }
        },
        false);
}

QString AnimatedButtonBase::themeVariant() const {
    return {};
}

void AnimatedButtonBase::captureButtonThemeDefaults(WidgetStyleData&) const {
}

void AnimatedButtonBase::applyButtonThemeSurface(const ResolvedStyleV2&, const StyleDiffV2&, bool&, bool&) {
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
