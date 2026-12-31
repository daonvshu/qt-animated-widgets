#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/buttonstatestyle.h"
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

#include <memory>

namespace animatedwidgets {
namespace {

class ButtonStateMapUtils final {
public:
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

    static ButtonState toLegacyButtonState(StateSet states) {
        if (states.contains(StyleState::Disabled))
            return ButtonState::Disabled;
        if (states.contains(StyleState::Pressed))
            return ButtonState::Pressed;
        if (states.contains(StyleState::Checked))
            return ButtonState::Checked;
        if (states.contains(StyleState::Hover))
            return ButtonState::Hover;
        return ButtonState::Normal;
    }

    static QStringList buildDerivableProperties(bool animateContentColor) {
        QStringList props{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
        if (animateContentColor)
            props.append(StylePropertyNames::textColor());
        return props;
    }

    static WidgetThemeSpec buildWidgetSpec(const QString& variant, int darkerStep, bool animateContentColor) {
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
        spec.derivableProperties = buildDerivableProperties(animateContentColor);
        spec.autoDerivation = AutoDerivationConfig::forButton(darkerStep);
        return spec;
    }
};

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
                                   QVariant::fromValue(m_defaults.normalBackground));
        if (!m_defaults.hoverBackground.isEmpty()) {
            defaults.style.setStateProperty(StateSet(StyleState::Hover),
                                            StylePropertyNames::backgroundColor(),
                                            QVariant::fromValue(m_defaults.hoverBackground));
        }
        if (m_defaults.drawsBackground || !m_defaults.disabledBackground.isEmpty()) {
            defaults.style.setStateProperty(StateSet(StyleState::Disabled),
                                            StylePropertyNames::backgroundColor(),
                                            QVariant::fromValue(m_defaults.disabledBackground));
        }

        if (m_defaults.normalBorder.isValid())
            defaults.style.setProperty(StylePropertyNames::borderColor(), m_defaults.normalBorder);
        if (m_defaults.disabledBorder.isValid()) {
            defaults.style.setStateProperty(StateSet(StyleState::Disabled),
                                            StylePropertyNames::borderColor(),
                                            m_defaults.disabledBorder);
        }

        if (m_defaults.normalContent.isValid())
            defaults.style.setProperty(StylePropertyNames::textColor(), m_defaults.normalContent);
        if (m_defaults.disabledContent.isValid()) {
            defaults.style.setStateProperty(StateSet(StyleState::Disabled),
                                            StylePropertyNames::textColor(),
                                            m_defaults.disabledContent);
        }

        defaults.style.setProperty(StylePropertyNames::cornerRadius(), m_defaults.cornerRadius);
        defaults.style.setProperty(StylePropertyNames::borderWidth(), m_defaults.borderWidth);
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_defaults.animationDuration);
        defaults.style.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(m_defaults.easingCurve));
        defaults.style.setProperty(StylePropertyNames::iconHint(), m_defaults.iconHint);
        if (m_defaults.supportsIconSpacing)
            defaults.style.setProperty(StylePropertyNames::iconSpacing(), m_defaults.iconSpacing);

        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        m_owner->captureButtonThemeDefaults(defaults.style);
        return defaults;
    }

    void applyTransitionsConfig(int duration, QEasingCurve::Type curve) {
        const int clampedDuration = qMax(0, duration);
        if (m_animationDuration != clampedDuration) {
            m_animationDuration = clampedDuration;
            for (auto* transition : {&m_backgroundTransition, &m_borderTransition, &m_contentTransition})
                transition->setDuration(m_animationDuration);
            m_backgroundFillTransition.setDuration(m_animationDuration);
        }
        if (m_easingCurve != curve) {
            m_easingCurve = curve;
            for (auto* transition : {&m_backgroundTransition, &m_borderTransition, &m_contentTransition})
                transition->setEasingCurve(m_easingCurve);
            m_backgroundFillTransition.setEasingCurve(m_easingCurve);
        }
    }

    static bool isVisibleColor(const QColor& color) {
        return color.isValid() && color.alpha() > 0;
    }

    bool hasBaseBorder(const ResolvedStyleV2& style) const {
        return m_defaults.drawsBorder || isVisibleColor(style.borderColor());
    }

    void syncScalarPropertiesFromStyle(const ResolvedStyleV2& style, bool& geometryChanged, bool& visualChanged) {
        const int nextDuration = qMax(0, style.animationDuration(m_defaults.animationDuration));
        const QEasingCurve::Type nextCurve = style.easingCurve(m_defaults.easingCurve);
        applyTransitionsConfig(nextDuration, nextCurve);

        const int nextRadius = qMax(0, style.cornerRadius(m_defaults.cornerRadius));
        if (m_cornerRadius != nextRadius) {
            m_cornerRadius = nextRadius;
            geometryChanged = true;
            visualChanged = true;
        }

        const bool baseBorderVisible = hasBaseBorder(style);
        const qreal nextBorderWidth = qMax(qreal(0), style.borderWidth({}, m_defaults.borderWidth));
        if (!qFuzzyCompare(m_borderWidth + 1.0, nextBorderWidth + 1.0)) {
            m_borderWidth = nextBorderWidth;
            if (baseBorderVisible)
                geometryChanged = true;
            visualChanged = true;
        }

        if (m_defaults.supportsIconSpacing) {
            const int nextSpacing = qMax(0, style.iconSpacing(m_defaults.iconSpacing));
            if (m_iconSpacing != nextSpacing) {
                m_iconSpacing = nextSpacing;
                geometryChanged = true;
                visualChanged = true;
            }
        }

        const bool nextIconHint = style.iconHint(m_defaults.iconHint);
        if (m_iconHint != nextIconHint) {
            m_iconHint = nextIconHint;
            visualChanged = true;
        }
    }

    void recomputeLocalResolvedStyle(bool immediate = false) {
        if (!m_themeBinding)
            return;

        const bool prevHasBaseBorder = m_hasResolvedStyle ? hasBaseBorder(m_resolvedStyle) : m_defaults.drawsBorder;
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;
        const bool nextHasBaseBorder = hasBaseBorder(m_resolvedStyle);

        bool geometryChanged = prevHasBaseBorder != nextHasBaseBorder;
        bool visualChanged = geometryChanged;
        syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, visualChanged);
        if (geometryChanged)
            m_owner->updateGeometry();
        if (visualChanged || geometryChanged)
            m_owner->update();
        // Keep refreshButtonState() last because updateAnimationTargets() may synchronously destroy m_owner.
        m_owner->refreshButtonState(immediate);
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

            const bool prevHasBaseBorder = m_hasResolvedStyle ? hasBaseBorder(m_resolvedStyle) : m_defaults.drawsBorder;
            m_resolvedStyle = target;
            m_hasResolvedStyle = true;
            const bool nextHasBaseBorder = hasBaseBorder(target);
            if (prevHasBaseBorder != nextHasBaseBorder)
                geometryChanged = true;

            syncScalarPropertiesFromStyle(target, geometryChanged, visualChanged);

            if (options.forceFullSync
                || diff.statePlanChanged
                || diff.categories.testFlag(StyleChangeCategory::Fill)
                || diff.categories.testFlag(StyleChangeCategory::Color)
                || diff.categories.testFlag(StyleChangeCategory::Geometry)
                || diff.categories.testFlag(StyleChangeCategory::Animation)) {
                stateRefreshNeeded = true;
                visualChanged = true;
            }

            m_owner->applyButtonThemeSurface(target, diff, geometryChanged, visualChanged);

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

        const bool anyChanged = geometryChanged || visualChanged || stateRefreshNeeded;
        const bool immediateRefresh = options.immediate || !m_owner->isVisible() || m_animationDuration == 0;
        if (geometryChanged)
            m_owner->updateGeometry();
        if (visualChanged || geometryChanged)
            m_owner->update();
        if (stateRefreshNeeded) {
            m_owner->refreshButtonState(immediateRefresh);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }

        return anyChanged ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    AnimatedButtonBase* m_owner = nullptr;
    ButtonDefaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;
    ValueTransition m_backgroundTransition;
    ValueTransition m_borderTransition;
    ValueTransition m_contentTransition;
    SurfaceFillTransition m_backgroundFillTransition;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    int m_cornerRadius = 6;
    qreal m_borderWidth = 1.0;
    qreal m_activeBorderWidth = 1.0;
    int m_iconSpacing = 6;
    bool m_iconHint = false;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    int m_darkerStep = 15;
    bool m_animateContentColor = false;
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
        transition->setEasingCurve(d->m_easingCurve);
        connect(transition, &ValueTransition::valueChanged, this, [this] { update(); });
    }
    d->m_backgroundFillTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFillTransition.setEasingCurve(d->m_easingCurve);
    connect(&d->m_backgroundFillTransition, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(this, &QAbstractButton::pressed, this, [this] { refreshButtonState(); });
    connect(this, &QAbstractButton::released, this, [this] { refreshButtonState(); });
    connect(this, &QPushButton::toggled, this, [this] { refreshButtonState(); });
}

AnimatedButtonBase::~AnimatedButtonBase() {
    if (d && d->m_themeBinding) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
}

const ResolvedStyleV2& AnimatedButtonBase::resolvedStyle() const {
    return d->m_resolvedStyle;
}

StateSet AnimatedButtonBase::currentStyleStates() const {
    QStyleOptionButton option;
    initStyleOption(&option);

    StateSet states;
    if (!(option.state & QStyle::State_Enabled))
        states |= StyleState::Disabled;
    if (option.state & QStyle::State_Sunken)
        states |= StyleState::Pressed;
    if (option.state & QStyle::State_On)
        states |= StyleState::Checked;
    if (option.state & QStyle::State_MouseOver)
        states |= StyleState::Hover;
    if (option.state & QStyle::State_HasFocus)
        states |= StyleState::Focus;
    return ResolvedStyleV2::normalizeStates(states);
}

SurfaceFill AnimatedButtonBase::resolvedBackgroundFill(StateSet states) const {
    return d->m_resolvedStyle.backgroundFill(states);
}

QColor AnimatedButtonBase::resolvedBorderColor(StateSet states) const {
    return d->m_resolvedStyle.borderColor(states);
}

qreal AnimatedButtonBase::resolvedBorderWidth(StateSet states) const {
    return qMax(qreal(0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
}

QColor AnimatedButtonBase::resolvedContentColor(StateSet states) const {
    return d->m_resolvedStyle.textColor(states);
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
    d->applyTransitionsConfig(clamped, d->m_easingCurve);
    d->recomputeLocalResolvedStyle(d->m_animationDuration == 0);
}

QEasingCurve::Type AnimatedButtonBase::easingCurve() const {
    return d->m_easingCurve;
}

void AnimatedButtonBase::setEasingCurve(QEasingCurve::Type curve) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [curve](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));
            },
            false);
    }
    d->applyTransitionsConfig(d->m_animationDuration, curve);
    d->recomputeLocalResolvedStyle(false);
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
    if (!d->m_themeBinding || d->m_themeBinding->isDirty())
        d->recomputeLocalResolvedStyle(false);
}

bool AnimatedButtonBase::animateContentColor() const {
    return d->m_animateContentColor;
}

void AnimatedButtonBase::setAnimateContentColor(bool enabled) {
    if (d->m_animateContentColor == enabled)
        return;

    d->m_animateContentColor = enabled;
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (d->m_themeBinding) {
        d->m_themeBinding->setDerivableProperties(
            ButtonStateMapUtils::buildDerivableProperties(d->m_animateContentColor));
    }
    if (!selfGuard)
        return;
    if (!d->m_themeBinding || d->m_themeBinding->isDirty())
        d->recomputeLocalResolvedStyle(false);
}

bool AnimatedButtonBase::iconHint() const {
    return d->m_iconHint;
}

void AnimatedButtonBase::setIconHint(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::iconHint(), enabled);
            },
            false);
    }
    d->m_iconHint = enabled;
    update();
    d->recomputeLocalResolvedStyle(false);
}

SurfaceFill AnimatedButtonBase::backgroundFill(ButtonState state) const {
    return d->m_resolvedStyle.backgroundFill(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::setBackgroundFill(ButtonState state, const SurfaceFill& fill) {
    setBackgroundFill(ButtonStateMapUtils::toStateSet(state), fill);
}

void AnimatedButtonBase::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [states, &fill](WidgetStyleData& overrides) {
                if (states.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(states, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            },
            false);
    }
    d->recomputeLocalResolvedStyle(!isVisible());
}

void AnimatedButtonBase::setBackgroundFill(const SurfaceFill& fill) {
    setBackgroundFill(ButtonState::Normal, fill);
}

void AnimatedButtonBase::clearBackgroundFill(ButtonState state) {
    setBackgroundFill(state, SurfaceFill::none());
}

void AnimatedButtonBase::clearBackgroundFills() {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const QVector<StateSet> declaredStates =
            d->m_resolvedStyle.declaredStatesForProperty(StylePropertyNames::backgroundColor());
        d->m_themeBinding->editExplicitOverrides(
            [&declaredStates](WidgetStyleData& overrides) {
                const QVariant noneFill = QVariant::fromValue(SurfaceFill::none());
                overrides.setProperty(StylePropertyNames::backgroundColor(), noneFill);

                QVector<StateSet> statesToClear;
                auto appendUnique = [&statesToClear](StateSet state) {
                    if (!state.isEmpty() && !statesToClear.contains(state))
                        statesToClear.append(state);
                };

                for (const StyleState st : {StyleState::Hover, StyleState::Pressed, StyleState::Checked,
                                            StyleState::Focus, StyleState::Disabled}) {
                    appendUnique(StateSet(st));
                }
                for (const StateSet& state : declaredStates)
                    appendUnique(state);
                for (auto it = overrides.stateProperties().cbegin(); it != overrides.stateProperties().cend(); ++it) {
                    if (it.value().hasProperty(StylePropertyNames::backgroundColor()))
                        appendUnique(it.key());
                }

                for (const StateSet& state : statesToClear)
                    overrides.setStateProperty(state, StylePropertyNames::backgroundColor(), noneFill);
            },
            false);
    }
    d->m_backgroundFillTransition.setTarget(SurfaceFill::none(), true);
    d->recomputeLocalResolvedStyle(true);
}

bool AnimatedButtonBase::hasBackgroundFill() const {
    if (!d->m_resolvedStyle.backgroundFill().isEmpty())
        return true;
    if (!d->m_resolvedStyle.backgroundFill(currentStyleStates()).isEmpty())
        return true;
    for (const StyleState st : {StyleState::Hover, StyleState::Pressed, StyleState::Checked}) {
        if (!d->m_resolvedStyle.backgroundFill(StateSet(st)).isEmpty())
            return true;
    }
    const QVector<StateSet> declaredStates =
        d->m_resolvedStyle.declaredStatesForProperty(StylePropertyNames::backgroundColor());
    for (const StateSet& state : declaredStates) {
        if (!d->m_resolvedStyle.backgroundFill(state).isEmpty())
            return true;
    }
    return false;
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
    return ButtonStateMapUtils::toLegacyButtonState(currentStyleStates());
}

void AnimatedButtonBase::refreshButtonState(bool immediate) {
    const StateSet states = currentStyleStates();
    d->m_appliedVisualStates = states;
    d->m_hasAppliedVisualStates = true;
    const bool instant = immediate || !isVisible() || d->m_animationDuration == 0;

    // Resolve all visual state targets directly from ResolvedStyleV2 (single source of truth; no second-pass derivation).
    const SurfaceFill targetFill = d->m_resolvedStyle.backgroundFill(states);
    const QColor targetBgColor = (targetFill.type() == SurfaceFill::Type::Solid)
        ? targetFill.solidColor()
        : QColor(Qt::transparent);
    ColorTransitionUtils::setTarget(d->m_backgroundTransition, targetBgColor, instant);
    d->m_backgroundFillTransition.setTarget(
        targetFill,
        instant || (!d->m_backgroundFillTransition.isActive() && targetFill.isEmpty()),
        QSizeF(size()),
        devicePixelRatioF());

    const QColor targetBorder = d->m_resolvedStyle.borderColor(states);
    ColorTransitionUtils::setTarget(
        d->m_borderTransition,
        targetBorder.isValid() ? targetBorder : QColor(Qt::transparent),
        instant);

    const qreal nextActiveBorderWidth = qMax(qreal(0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
    if (!qFuzzyCompare(d->m_activeBorderWidth + 1.0, nextActiveBorderWidth + 1.0)) {
        d->m_activeBorderWidth = nextActiveBorderWidth;
        update();
    }

    const QColor targetContent = d->m_resolvedStyle.textColor(states);
    ColorTransitionUtils::setTarget(d->m_contentTransition, targetContent, instant);

    updateAnimationTargets(immediate);
}

void AnimatedButtonBase::animateBackgroundColor(const QColor& target, bool immediate) {
    const bool instant = immediate || !isVisible() || d->m_animationDuration == 0;
    ColorTransitionUtils::setTarget(d->m_backgroundTransition, target, instant);
    const SurfaceFill fill = (target.isValid() && target.alpha() > 0) ? SurfaceFill::solid(target) : SurfaceFill::none();
    d->m_backgroundFillTransition.setTarget(
        fill, instant || (!d->m_backgroundFillTransition.isActive() && fill.isEmpty()),
        QSizeF(size()), devicePixelRatioF());
}

void AnimatedButtonBase::animateBorderColor(const QColor& target, bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, target, immediate || !isVisible() || d->m_animationDuration == 0);
}

void AnimatedButtonBase::animateContentColor(const QColor& target, bool immediate) {
    ColorTransitionUtils::setTarget(d->m_contentTransition, target, immediate || !isVisible() || d->m_animationDuration == 0);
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
    const SurfaceFill fill = backgroundFill(state);
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void AnimatedButtonBase::setSolidBackgroundColor(ButtonState state, const QColor& color) {
    if (!color.isValid() && state != ButtonState::Normal) {
        const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
        if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
            d->m_themeBinding->editExplicitOverrides(
                [stateSet](WidgetStyleData& overrides) {
                    overrides.clearStateProperty(stateSet, StylePropertyNames::backgroundColor());
                },
                false);
        }
        d->recomputeLocalResolvedStyle(!isVisible());
        return;
    }
    setBackgroundFill(state, color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void AnimatedButtonBase::applyButtonStateStyle(ButtonState state, const ButtonStateStyle& style,
                                               ButtonStateStyleMask mask) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const StateSet stateSet = ButtonStateMapUtils::toStateSet(state);
        d->m_themeBinding->editExplicitOverrides(
            [state, stateSet, &style, mask](WidgetStyleData& overrides) {
                auto writeColor = [stateSet, &overrides](const QString& propName, const QColor& color) {
                    if (stateSet.isEmpty()) {
                        if (color.isValid())
                            overrides.setProperty(propName, color);
                        else
                            overrides.clearProperty(propName);
                    } else {
                        if (color.isValid())
                            overrides.setStateProperty(stateSet, propName, color);
                        else
                            overrides.clearStateProperty(stateSet, propName);
                    }
                };

                if (mask.applyBackground) {
                    const QColor bg = style.background();
                    if (mask.clearTransparentBackground && (!bg.isValid() || bg.alpha() == 0)) {
                        if (stateSet.isEmpty())
                            overrides.setProperty(StylePropertyNames::backgroundColor(),
                                                  QVariant::fromValue(SurfaceFill::none()));
                        else
                            overrides.setStateProperty(stateSet, StylePropertyNames::backgroundColor(),
                                                       QVariant::fromValue(SurfaceFill::none()));
                    } else if (!bg.isValid() && state != ButtonState::Normal) {
                        overrides.clearStateProperty(stateSet, StylePropertyNames::backgroundColor());
                    } else {
                        const SurfaceFill fill = bg.isValid() ? SurfaceFill::solid(bg) : SurfaceFill::none();
                        if (stateSet.isEmpty())
                            overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                        else
                            overrides.setStateProperty(stateSet, StylePropertyNames::backgroundColor(),
                                                       QVariant::fromValue(fill));
                    }
                }

                if (mask.applyBorder)
                    writeColor(StylePropertyNames::borderColor(), style.border());

                if (mask.applyContent)
                    writeColor(StylePropertyNames::textColor(), style.content());
            },
            false);
    }
    d->recomputeLocalResolvedStyle(!isVisible());
}

int AnimatedButtonBase::buttonCornerRadius() const {
    return d->m_cornerRadius;
}

void AnimatedButtonBase::setButtonCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

qreal AnimatedButtonBase::buttonBorderWidth() const {
    return d->m_borderWidth;
}

void AnimatedButtonBase::setButtonBorderWidth(qreal width) {
    const qreal clamped = qMax(qreal(0), width);
    recordExplicitBorderWidth(clamped);
    d->m_borderWidth = clamped;
    d->m_activeBorderWidth = clamped;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

int AnimatedButtonBase::buttonIconSpacing() const {
    return d->m_iconSpacing;
}

void AnimatedButtonBase::setButtonIconSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    recordExplicitIconSpacing(clamped);
    d->m_iconSpacing = clamped;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

QColor AnimatedButtonBase::buttonBorderColor(ButtonState state) const {
    return d->m_resolvedStyle.borderColor(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::setButtonBorderColor(ButtonState state, const QColor& color) {
    recordExplicitBorderColor(state, color);
    d->recomputeLocalResolvedStyle(!isVisible());
}

QColor AnimatedButtonBase::buttonContentColor(ButtonState state) const {
    return d->m_resolvedStyle.textColor(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::setButtonContentColor(ButtonState state, const QColor& color) {
    recordExplicitContentColor(state, color);
    d->recomputeLocalResolvedStyle(!isVisible());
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
    if (!d->m_themeBinding)
        return;
    QPointer<AnimatedButtonBase> selfGuard(this);
    d->m_themeBinding->setRole(role);
    if (!selfGuard)
        return;
    if (!isVisible() && !d->m_themeBinding->isApplying())
        d->recomputeLocalResolvedStyle(true);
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
        const bool hadOverrides = d->m_themeBinding->hasManagedProperties()
            || !d->m_themeBinding->explicitOverrides().isEmpty()
            || !d->m_themeBinding->explicitGlassOverrides().isEmpty();
        if (hadOverrides) {
            d->m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->markLocalDirty();
            d->m_themeBinding->syncNow(true);
        } else if (hadRenderer) {
            d->m_renderer.reset();
            updateGeometry();
            update();
            d->recomputeLocalResolvedStyle(true);
        }
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle()))
        d->m_pipeline->clearThemeManagedEffects();
}

void AnimatedButtonBase::clearBackgroundOverride(ButtonState state) {
    clearBackgroundOverride(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::clearBackgroundOverride(StateSet states) {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::backgroundColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::backgroundColor());
        },
        true);
}

void AnimatedButtonBase::clearBorderOverride(ButtonState state) {
    clearBorderOverride(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::clearBorderOverride(StateSet states) {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::borderColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::borderColor());
        },
        true);
}

void AnimatedButtonBase::clearContentOverride(ButtonState state) {
    clearContentOverride(ButtonStateMapUtils::toStateSet(state));
}

void AnimatedButtonBase::clearContentOverride(StateSet states) {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::textColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::textColor());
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
    clearBorderWidthOverride(StateSet{});
}

void AnimatedButtonBase::clearBorderWidthOverride(StateSet states) {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::borderWidth());
            else
                overrides.clearStateProperty(states, StylePropertyNames::borderWidth());
        },
        true);
}

void AnimatedButtonBase::clearAnimationDurationOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); },
        true);
}

void AnimatedButtonBase::clearEasingCurveOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); },
        true);
}

void AnimatedButtonBase::clearIconHintOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::iconHint()); },
        true);
}

void AnimatedButtonBase::clearIconSpacingOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::iconSpacing()); },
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

    d->m_defaults = buttonDefaults();
    if (d->m_defaults.variant.isEmpty())
        d->m_defaults.variant = themeVariant();

    d->m_cornerRadius = qMax(0, d->m_defaults.cornerRadius);
    d->m_borderWidth = qMax(qreal(0), d->m_defaults.borderWidth);
    d->m_activeBorderWidth = d->m_borderWidth;
    d->m_iconSpacing = qMax(0, d->m_defaults.iconSpacing);
    d->m_iconHint = d->m_defaults.iconHint;
    d->applyTransitionsConfig(d->m_defaults.animationDuration, d->m_defaults.easingCurve);

    d->m_themeBinding = new ThemeBinding(
        this,
        ButtonStateMapUtils::buildWidgetSpec(d->m_defaults.variant, d->m_darkerStep, d->m_animateContentColor),
        d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);

    if (!d->m_hasResolvedStyle)
        d->recomputeLocalResolvedStyle(true);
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

void AnimatedButtonBase::recordExplicitIconSpacing(int spacing) {
    if (!d->m_themeBinding || d->m_themeBinding->isApplying())
        return;
    const int clamped = qMax(0, spacing);
    d->m_themeBinding->editExplicitOverrides(
        [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::iconSpacing(), clamped); },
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

AnimatedButtonBase::ButtonDefaults AnimatedButtonBase::buttonDefaults() const {
    return {};
}

QString AnimatedButtonBase::themeVariant() const {
    return {};
}

void AnimatedButtonBase::captureButtonThemeDefaults(WidgetStyleData&) const {
}

void AnimatedButtonBase::applyButtonThemeSurface(const ResolvedStyleV2&, const StyleDiffV2&, bool&, bool&) {
}

void AnimatedButtonBase::updateAnimationTargets(bool) {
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
    QPointer<AnimatedButtonBase> selfGuard(this);
    if (!d->m_hasAppliedVisualStates || d->m_appliedVisualStates != currentStyleStates()) {
        refreshButtonState();
        if (!selfGuard)
            return;
    }

    // Keep this renderer alive for the entire frame even if a callback replaces it.
    const auto renderer = buttonRenderer();
    preparePaint();
    if (!selfGuard)
        return;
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
    option.cornerRadius = d->m_cornerRadius;
    option.borderWidth = d->hasBaseBorder(d->m_resolvedStyle) ? d->m_borderWidth : 0.0;
    option.content.icon = icon();
    option.content.iconSize = iconSize();
    option.content.font = font();
    option.content.direction = layoutDirection();
}

void AnimatedButtonBase::initPaintOption(ButtonPaintOption& option) const {
    option.rect = rect();
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.states = currentStyleStates();
    option.state = ButtonStateMapUtils::toLegacyButtonState(option.states);

    option.surface.background = animatedBackgroundColor();
    option.surface.border = animatedBorderColor();
    option.surface.drawBackground = d->m_defaults.drawsBackground
        || d->m_backgroundFillTransition.isActive()
        || Private::isVisibleColor(option.surface.background);

    const bool hasVisibleBorder = d->m_defaults.drawsBorder || Private::isVisibleColor(option.surface.border);
    option.borderWidth = hasVisibleBorder ? d->m_activeBorderWidth : 0.0;
    option.surface.drawBorder = hasVisibleBorder && option.borderWidth > 0.0;

    option.content.color = animatedContentColor();
    option.content.iconHint = d->m_iconHint;
    option.content.enabled = isEnabled();
}

bool AnimatedButtonBase::event(QEvent* event) {
    QPointer<AnimatedButtonBase> selfGuard(this);
    const QEvent::Type eventType = event->type();
    const bool handled = QPushButton::event(event);
    if (!selfGuard)
        return handled;

    switch (eventType) {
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
        case QEvent::MouseMove:
        case QEvent::Show:
            if (!d->m_hasAppliedVisualStates || d->m_appliedVisualStates != currentStyleStates())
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
