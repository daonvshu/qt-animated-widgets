#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPointer>
#include <QScopeGuard>
#include <QTimer>
#include <QtMath>

#include <memory>

namespace animatedwidgets {
namespace {

class InputStateMapUtils final {
public:
    static InputState toLegacyInputState(StateSet states) {
        if (states.contains(StyleState::Disabled))
            return InputState::Disabled;
        if (states.contains(StyleState::Error))
            return InputState::Error;
        if (states.contains(StyleState::Focus))
            return InputState::Focus;
        if (states.contains(StyleState::Hover))
            return InputState::Hover;
        return InputState::Normal;
    }

    static WidgetThemeSpec buildSingleLineSpec(const QStringList& typeChain) {
        WidgetThemeSpec spec;
        spec.typeChain = typeChain.isEmpty()
            ? QStringList{QStringLiteral("LineEdit"), QStringLiteral("Input")}
            : typeChain;
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        spec.semanticBindings = StyleResolverV2::standardInputBindings(spec.typeChain.first());
        spec.derivableProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor()
        };
        spec.autoDerivation = AutoDerivationConfig::forInput();
        return spec;
    }
};

struct LineEditDefaults {
    SurfaceFill normalBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill focusBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill errorBackground = SurfaceFill::solid(QColor(QStringLiteral("#fff8f8")));
    SurfaceFill disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f3f5f7")));
    QColor normalBorder = QColor(QStringLiteral("#c8cdd5"));
    QColor hoverBorder = QColor(QStringLiteral("#8da3c0"));
    QColor focusBorder = QColor(QStringLiteral("#3478f6"));
    QColor errorBorder = QColor(QStringLiteral("#e5484d"));
    QColor disabledBorder = QColor(QStringLiteral("#d5dae0"));
    QColor normalText = QColor(QStringLiteral("#20242a"));
    QColor disabledText = QColor(QStringLiteral("#9298a2"));
    qreal borderWidth = 1.0;
    int cornerRadius = 6;
    int contentPadding = 10;
    int animationDuration = 300;
    QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;
};

} // namespace

struct LineEdit::Private : public IThemeStyleAdapter {
    explicit Private(LineEdit* owner)
        : m_owner(owner)
        , m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        opts.onGlassChanged = [owner] { owner->onThemeGlassChanged(); };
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
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.focusBackground));
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.errorBackground));
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.disabledBackground));

        defaults.style.setProperty(StylePropertyNames::borderColor(), m_defaults.normalBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(),
                                        m_defaults.hoverBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(),
                                        m_defaults.focusBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(),
                                        m_defaults.errorBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(),
                                        m_defaults.disabledBorder);

        defaults.style.setProperty(StylePropertyNames::textColor(), m_defaults.normalText);
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                        m_defaults.disabledText);

        defaults.style.setProperty(StylePropertyNames::borderWidth(), m_defaults.borderWidth);
        defaults.style.setProperty(StylePropertyNames::cornerRadius(), m_defaults.cornerRadius);
        defaults.style.setProperty(StylePropertyNames::contentPadding(), m_defaults.contentPadding);
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_defaults.animationDuration);
        defaults.style.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(m_defaults.easingCurve));

        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        m_owner->captureInputThemeDefaults(defaults.style);
        return defaults;
    }

    void applyTransitionsConfig(int duration, QEasingCurve::Type curve) {
        const int clampedDuration = qMax(0, duration);
        if (m_animationDuration != clampedDuration) {
            m_animationDuration = clampedDuration;
            m_borderTransition.setDuration(m_animationDuration);
            m_backgroundFill.setAnimationDuration(m_animationDuration);
        }
        if (m_easingCurve != curve) {
            m_easingCurve = curve;
            m_borderTransition.setEasingCurve(m_easingCurve);
            m_backgroundFill.setEasingCurve(m_easingCurve);
        }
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

        const qreal nextBorderWidth = qMax(qreal(0.0), style.borderWidth({}, m_defaults.borderWidth));
        if (!qFuzzyCompare(m_borderWidth + 1.0, nextBorderWidth + 1.0)) {
            m_borderWidth = nextBorderWidth;
            geometryChanged = true;
            visualChanged = true;
        }

        const int nextPadding = qMax(0, style.contentPadding(m_defaults.contentPadding));
        if (m_contentPadding != nextPadding) {
            m_contentPadding = nextPadding;
            geometryChanged = true;
            visualChanged = true;
        }
    }

    void recomputeLocalResolvedStyle(bool immediate = false) {
        if (!m_themeBinding)
            return;

        QPointer<LineEdit> ownerGuard(m_owner);
        const ResolvedStyleV2 previous = m_resolvedStyle;
        const bool hadPrevious = m_hasResolvedStyle;
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;

        bool geometryChanged = false;
        bool visualChanged = false;
        syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, visualChanged);

        StyleDiffV2 diff;
        if (hadPrevious) {
            diff = StyleDiffV2::compute(previous, m_resolvedStyle);
        } else {
            diff.categories = StyleChangeCategory::Fill | StyleChangeCategory::Color
                | StyleChangeCategory::Geometry | StyleChangeCategory::Animation | StyleChangeCategory::Extras;
        }

        m_owner->applyInputThemeStyle(m_resolvedStyle, diff, geometryChanged, visualChanged);
        if (!ownerGuard)
            return;

        const bool immediateRefresh = immediate || !m_owner->isVisible() || m_animationDuration == 0;
        if (geometryChanged) {
            m_owner->updateContentMargins();
            if (!ownerGuard)
                return;
            m_owner->updateGeometry();
        }
        if (visualChanged || geometryChanged)
            m_owner->update();
        m_owner->refreshInputState(immediateRefresh);
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override {
        const ThemeApplyContext applyCtx{target, diff, options, errorOut};
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (applyCtx.forceFullSync() || applyCtx.forceRendererRebind() || applyCtx.diff.rendererChanged) {
            const RendererRef ref = applyCtx.target.renderer.value_or(RendererRef::none());
            if (ref.isNone()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (ref.isRuntimeHandle()) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == ref.runtimeIdentity()) {
                    nextRenderer = m_explicitRenderer;
                    rendererUpdated = true;
                } else {
                    if (applyCtx.errorOut)
                        *applyCtx.errorOut = QStringLiteral("Runtime input renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<LineEdit> ownerGuard(m_owner);
                bool ok = false;
                const RendererPtr created = ctx->rendererRegistry().createInputRenderer(ref, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        const bool shouldSyncEffects =
            applyCtx.forceFullSync() || applyCtx.forceEffectsRebind()
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.resolvedEffects, effectRegistry(),
                                              &effectPlan, applyCtx.errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
        }

        QPointer<LineEdit> ownerGuard(m_owner);
        ThemeApplyChanges changes;

        {
            SurfacePipeline::BatchGuard batch(m_pipeline.get());

            if (shouldSyncEffects) {
                bool effectsChanged = false;
                const AdapterApplyResult effectResult = m_effectSync.commitSyncPlan(
                    m_pipeline.get(), effectPlan, effectRegistry(), &effectsChanged, applyCtx.errorOut);
                if (effectResult == AdapterApplyResult::PrecheckFailed
                    || effectResult == AdapterApplyResult::ApplyFailed
                    || effectResult == AdapterApplyResult::Destroyed) {
                    return effectResult;
                }
                if (effectsChanged)
                    changes.visualChanged = true;
            }

            m_resolvedStyle = target;
            m_hasResolvedStyle = true;
            syncScalarPropertiesFromStyle(target, changes.geometryChanged, changes.visualChanged);

            if (applyCtx.forceFullSync()
                || applyCtx.diff.statePlanChanged
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Fill)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Color)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)) {
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync())) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->inputRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->inputRenderer()) {
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        StyleDiffV2 effectiveDiff = diff;
        if (applyCtx.forceFullSync()) {
            effectiveDiff.categories |= StyleChangeCategory::Fill | StyleChangeCategory::Color
                | StyleChangeCategory::Geometry | StyleChangeCategory::Animation | StyleChangeCategory::Extras;
        }
        m_owner->applyInputThemeStyle(target, effectiveDiff, changes.geometryChanged, changes.visualChanged);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        const bool anyApplied = changes.anyApplied();
        const bool immediateRefresh = applyCtx.immediate() || !m_owner->isVisible() || m_animationDuration == 0;
        const bool refreshNeeded = changes.stateRefreshNeeded;
        const bool glassChanged = changes.glassChanged;
        if (changes.geometryChanged) {
            m_owner->updateContentMargins();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            m_owner->updateGeometry();
        }
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();
        if (refreshNeeded) {
            m_owner->refreshInputState(immediateRefresh);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (glassChanged) {
            m_owner->onThemeGlassChanged();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }

        return anyApplied ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    enum class PaletteSyncOrigin {
        External,
        Deferred
    };

    struct TextPaletteTargets {
        QColor activeText;
        QColor disabledText;
    };

    TextPaletteTargets resolveTextPaletteTargets(StateSet currentStates) const {
        const StateSet enabledStates = currentStates.without(StyleState::Disabled);
        const StateSet disabledStates = ResolvedStyleV2::normalizeStates(currentStates | StyleState::Disabled);

        TextPaletteTargets targets;
        targets.activeText = m_resolvedStyle.textColor(enabledStates);
        if (!targets.activeText.isValid())
            targets.activeText = m_defaults.normalText;
        targets.disabledText = m_resolvedStyle.textColor(disabledStates);
        if (!targets.disabledText.isValid())
            targets.disabledText = m_defaults.disabledText;
        return targets;
    }

    static bool paletteMatchesTargets(const QPalette& palette, const TextPaletteTargets& targets) {
        const QColor transparent(0, 0, 0, 0);
        return palette.color(QPalette::Active, QPalette::Base) == transparent
            && palette.color(QPalette::Inactive, QPalette::Base) == transparent
            && palette.color(QPalette::Disabled, QPalette::Base) == transparent
            && palette.color(QPalette::Active, QPalette::Text) == targets.activeText
            && palette.color(QPalette::Inactive, QPalette::Text) == targets.activeText
            && palette.color(QPalette::Disabled, QPalette::Text) == targets.disabledText;
    }

    void syncTextPalette(PaletteSyncOrigin origin) {
        if (m_updatingPalette) {
            m_paletteSyncPending = true;
            return;
        }

        if (origin == PaletteSyncOrigin::External)
            m_deferredPalettePasses = 0;
        else
            ++m_deferredPalettePasses;

        QPointer<LineEdit> ownerGuard(m_owner);
        m_updatingPalette = true;
        const auto resetFlag = qScopeGuard([this, ownerGuard] {
            if (ownerGuard) {
                m_updatingPalette = false;
                m_paletteSyncPending = false;
            }
        });

        // Coalesce reentrant text-color or state changes triggered synchronously during PaletteChange.
        constexpr int kMaxPalettePasses = 4;
        constexpr int kMaxDeferredPalettePasses = 2;
        for (int pass = 0; pass < kMaxPalettePasses; ++pass) {
            m_paletteSyncPending = false;

            const TextPaletteTargets targets = resolveTextPaletteTargets(m_owner->currentStyleStates());
            QPalette colors = m_owner->palette();
            if (paletteMatchesTargets(colors, targets)) {
                if (!m_paletteSyncPending) {
                    m_deferredPalettePasses = 0;
                    return;
                }
                continue;
            }

            const QColor transparent(0, 0, 0, 0);
            colors.setColor(QPalette::Active, QPalette::Base, transparent);
            colors.setColor(QPalette::Inactive, QPalette::Base, transparent);
            colors.setColor(QPalette::Disabled, QPalette::Base, transparent);
            colors.setColor(QPalette::Active, QPalette::Text, targets.activeText);
            colors.setColor(QPalette::Inactive, QPalette::Text, targets.activeText);
            colors.setColor(QPalette::Disabled, QPalette::Text, targets.disabledText);
            m_owner->setPalette(colors);
            if (!ownerGuard)
                return;
            if (!m_paletteSyncPending) {
                m_deferredPalettePasses = 0;
                return;
            }
        }

        // Bound consecutive deferred retries per external update so persistent oscillation settles idle.
        if (m_paletteSyncPending
            && !m_deferredPaletteSyncScheduled
            && m_deferredPalettePasses < kMaxDeferredPalettePasses
            && !paletteMatchesTargets(m_owner->palette(), resolveTextPaletteTargets(m_owner->currentStyleStates()))) {
            m_deferredPaletteSyncScheduled = true;
            QTimer::singleShot(0, m_owner, [this] {
                m_deferredPaletteSyncScheduled = false;
                syncTextPalette(PaletteSyncOrigin::Deferred);
            });
        }
    }

    LineEdit* m_owner = nullptr;
    LineEditDefaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;
    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    ThemeBinding* m_themeBinding = nullptr;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    qreal m_borderWidth = 1.0;
    qreal m_activeBorderWidth = 1.0;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    bool m_hasError = false;
    bool m_hovered = false;
    bool m_updatingPalette = false;
    bool m_paletteSyncPending = false;
    bool m_deferredPaletteSyncScheduled = false;
    int m_deferredPalettePasses = 0;
};

LineEdit::LineEdit(QWidget* parent)
    : LineEdit(InitMode::Standalone, parent)
{
}

LineEdit::LineEdit(InitMode initMode, QWidget* parent)
    : QLineEdit(parent)
    , d(new Private(this))
{
    setFrame(false);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::ClickFocus);
    setAttribute(Qt::WA_Hover, true);
    QSizePolicy policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    setSizePolicy(policy);
    LineEdit::updateContentMargins();
    InputContextMenu::install(this);
    connect(this, &QLineEdit::returnPressed, this, &QLineEdit::clearFocus, Qt::QueuedConnection);
    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(d->m_easingCurve);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    d->m_backgroundFill.setEasingCurve(d->m_easingCurve);

    if (initMode == InitMode::Standalone)
        initThemeBinding();
}

LineEdit::~LineEdit() {
    if (d) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
}

void LineEdit::initThemeBinding() {
    if (d->m_themeBinding)
        return;

    d->m_themeBinding = new ThemeBinding(
        this, InputStateMapUtils::buildSingleLineSpec(themeTypeChain()), d.data());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);

    if (!d->m_hasResolvedStyle)
        d->recomputeLocalResolvedStyle(true);
}

bool LineEdit::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

ThemeBinding* LineEdit::mutableThemeBinding() const {
    return d->m_themeBinding;
}

void LineEdit::recomputeLocalResolvedStyle(bool immediate) {
    d->recomputeLocalResolvedStyle(immediate);
}

QStringList LineEdit::themeTypeChain() const {
    return {QStringLiteral("LineEdit"), QStringLiteral("Input")};
}

void LineEdit::captureInputThemeDefaults(WidgetStyleData&) const {
}

void LineEdit::applyInputThemeStyle(const ResolvedStyleV2&, const StyleDiffV2&, bool&, bool&) {
}

void LineEdit::setInputRenderer(const RendererPtr& renderer) {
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
    const auto previous = inputRenderer();
    d->m_renderer = renderer;
    if (previous != inputRenderer()) {
        QPointer<LineEdit> selfGuard(this);
        updateContentMargins();
        if (!selfGuard)
            return;
        updateGeometry();
        update();
    }
}

LineEdit::RendererPtr LineEdit::inputRenderer() const {
    return d->m_renderer ? d->m_renderer : InputStylePainter::defaultRenderer();
}

void LineEdit::resetInputRenderer() {
    setInputRenderer({});
}

QString LineEdit::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void LineEdit::setStyleRole(const QString& role) {
    if (!d->m_themeBinding)
        return;
    QPointer<LineEdit> selfGuard(this);
    d->m_themeBinding->setRole(role);
    if (!selfGuard)
        return;
    if (!isVisible() && !d->m_themeBinding->isApplying())
        d->recomputeLocalResolvedStyle(true);
}

ThemeContext* LineEdit::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void LineEdit::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* LineEdit::themeBinding() const {
    return d->m_themeBinding;
}

const ResolvedStyleV2& LineEdit::resolvedStyle() const {
    return d->m_resolvedStyle;
}

StateSet LineEdit::currentStyleStates() const {
    StateSet states;
    if (!isEnabled())
        states |= StyleState::Disabled;
    if (d->m_hasError)
        states |= StyleState::Error;
    if (isReadOnly())
        states |= StyleState::ReadOnly;
    if (hasFocus())
        states |= StyleState::Focus;
    if (d->m_hovered)
        states |= StyleState::Hover;
    return ResolvedStyleV2::normalizeStates(states);
}

SurfaceFill LineEdit::resolvedBackgroundFill(StateSet states) const {
    return d->m_resolvedStyle.backgroundFill(states);
}

QColor LineEdit::resolvedBorderColor(StateSet states) const {
    return d->m_resolvedStyle.borderColor(states);
}

qreal LineEdit::resolvedBorderWidth(StateSet states) const {
    return qMax(qreal(0.0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
}

QColor LineEdit::resolvedTextColor(StateSet states) const {
    return d->m_resolvedStyle.textColor(states);
}

void LineEdit::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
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

void LineEdit::setBorderColor(StateSet states, const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [states, color](WidgetStyleData& overrides) {
                if (states.isEmpty()) {
                    if (color.isValid())
                        overrides.setProperty(StylePropertyNames::borderColor(), color);
                    else
                        overrides.clearProperty(StylePropertyNames::borderColor());
                } else {
                    if (color.isValid())
                        overrides.setStateProperty(states, StylePropertyNames::borderColor(), color);
                    else
                        overrides.clearStateProperty(states, StylePropertyNames::borderColor());
                }
            },
            false);
    }
    d->recomputeLocalResolvedStyle(!isVisible());
}

void LineEdit::setTextColor(StateSet states, const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [states, color](WidgetStyleData& overrides) {
                if (states.isEmpty()) {
                    if (color.isValid())
                        overrides.setProperty(StylePropertyNames::textColor(), color);
                    else
                        overrides.clearProperty(StylePropertyNames::textColor());
                } else {
                    if (color.isValid())
                        overrides.setStateProperty(states, StylePropertyNames::textColor(), color);
                    else
                        overrides.clearStateProperty(states, StylePropertyNames::textColor());
                }
            },
            false);
    }
    d->recomputeLocalResolvedStyle(!isVisible());
}

void LineEdit::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<LineEdit> selfGuard(this);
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
        } else if (hadRenderer) {
            d->m_renderer.reset();
            updateContentMargins();
            if (!selfGuard)
                return;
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

void LineEdit::clearBackgroundOverride(StateSet states) {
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

void LineEdit::clearBorderOverride(StateSet states) {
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

void LineEdit::clearTextOverride(StateSet states) {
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

void LineEdit::clearCornerRadiusOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); }, true);
    }
}

void LineEdit::clearBorderWidthOverride(StateSet states) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [states](WidgetStyleData& overrides) {
                if (states.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderWidth());
                else
                    overrides.clearStateProperty(states, StylePropertyNames::borderWidth());
            },
            true);
    }
}

void LineEdit::clearContentPaddingOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::contentPadding()); }, true);
    }
}

void LineEdit::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); }, true);
    }
}

void LineEdit::clearEasingCurveOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); }, true);
    }
}

void LineEdit::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true);
    }
}

SurfaceEffects* LineEdit::effects() const {
    return d->m_effects.get();
}

bool LineEdit::hasError() const {
    return d->m_hasError;
}

void LineEdit::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    QPointer<LineEdit> selfGuard(this);
    refreshInputState();
    if (selfGuard)
        emit hasErrorChanged(error);
}

QColor LineEdit::borderNormal() const {
    return d->m_resolvedStyle.borderColor();
}

void LineEdit::setBorderNormal(const QColor& color) {
    setBorderColor(StateSet(), color);
}

QColor LineEdit::borderHover() const {
    return d->m_resolvedStyle.borderColor(StateSet(StyleState::Hover));
}

void LineEdit::setBorderHover(const QColor& color) {
    setBorderColor(StateSet(StyleState::Hover), color);
}

QColor LineEdit::borderFocus() const {
    return d->m_resolvedStyle.borderColor(StateSet(StyleState::Focus));
}

void LineEdit::setBorderFocus(const QColor& color) {
    setBorderColor(StateSet(StyleState::Focus), color);
}

QColor LineEdit::borderError() const {
    return d->m_resolvedStyle.borderColor(StateSet(StyleState::Error));
}

void LineEdit::setBorderError(const QColor& color) {
    setBorderColor(StateSet(StyleState::Error), color);
}

QColor LineEdit::borderDisabled() const {
    return d->m_resolvedStyle.borderColor(StateSet(StyleState::Disabled));
}

void LineEdit::setBorderDisabled(const QColor& color) {
    setBorderColor(StateSet(StyleState::Disabled), color);
}

QString LineEdit::backgroundNormal() const {
    return d->m_resolvedStyle.backgroundFill().toCssString();
}

void LineEdit::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundNormal(fill);
}

void LineEdit::setBackgroundNormal(const QColor& color) {
    setBackgroundNormal(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundNormal(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(), fill);
}

QString LineEdit::backgroundHover() const {
    return d->m_resolvedStyle.backgroundFill(StateSet(StyleState::Hover)).toCssString();
}

void LineEdit::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundHover(fill);
}

void LineEdit::setBackgroundHover(const QColor& color) {
    setBackgroundHover(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundHover(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Hover), fill);
}

QString LineEdit::backgroundFocus() const {
    return d->m_resolvedStyle.backgroundFill(StateSet(StyleState::Focus)).toCssString();
}

void LineEdit::setBackgroundFocus(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFocus(fill);
}

void LineEdit::setBackgroundFocus(const QColor& color) {
    setBackgroundFocus(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundFocus(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Focus), fill);
}

QString LineEdit::backgroundError() const {
    return d->m_resolvedStyle.backgroundFill(StateSet(StyleState::Error)).toCssString();
}

void LineEdit::setBackgroundError(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundError(fill);
}

void LineEdit::setBackgroundError(const QColor& color) {
    setBackgroundError(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundError(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Error), fill);
}

QString LineEdit::backgroundDisabled() const {
    return d->m_resolvedStyle.backgroundFill(StateSet(StyleState::Disabled)).toCssString();
}

void LineEdit::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundDisabled(fill);
}

void LineEdit::setBackgroundDisabled(const QColor& color) {
    setBackgroundDisabled(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundDisabled(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Disabled), fill);
}

QColor LineEdit::textColor() const {
    return d->m_resolvedStyle.textColor();
}

void LineEdit::setTextColor(const QColor& color) {
    setTextColor(StateSet(), color);
}

QColor LineEdit::disabledTextColor() const {
    return d->m_resolvedStyle.textColor(StateSet(StyleState::Disabled));
}

void LineEdit::setDisabledTextColor(const QColor& color) {
    setTextColor(StateSet(StyleState::Disabled), color);
}

qreal LineEdit::borderWidth() const {
    return d->m_borderWidth;
}

void LineEdit::setBorderWidth(qreal width) {
    const qreal clamped = qIsFinite(width) ? qMax(qreal(0.0), width) : qreal(0.0);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderWidth(), clamped);
            },
            false);
    }
    d->m_borderWidth = clamped;
    d->m_activeBorderWidth = clamped;
    QPointer<LineEdit> selfGuard(this);
    updateContentMargins();
    if (!selfGuard)
        return;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

bool LineEdit::isBorderVisible() const {
    return d->m_borderVisible;
}

void LineEdit::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    QPointer<LineEdit> selfGuard(this);
    updateContentMargins();
    if (!selfGuard)
        return;
    updateGeometry();
    update();
}

int LineEdit::cornerRadius() const {
    return d->m_cornerRadius;
}

void LineEdit::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::cornerRadius(), clamped); },
            false);
    }
    d->m_cornerRadius = clamped;
    QPointer<LineEdit> selfGuard(this);
    updateContentMargins();
    if (!selfGuard)
        return;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

int LineEdit::contentPadding() const {
    return d->m_contentPadding;
}

void LineEdit::setContentPadding(int padding) {
    const int clamped = qMax(0, padding);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::contentPadding(), clamped);
            },
            false);
    }
    d->m_contentPadding = clamped;
    QPointer<LineEdit> selfGuard(this);
    updateContentMargins();
    if (!selfGuard)
        return;
    updateGeometry();
    update();
    d->recomputeLocalResolvedStyle(false);
}

QMargins LineEdit::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

void LineEdit::updateContentMargins() {
    const QMargins extra = rendererInsets();
    setTextMargins(d->m_contentPadding + extra.left(), extra.top(),
                   d->m_contentPadding + extra.right(), extra.bottom());
}

void LineEdit::onThemeGlassChanged() {
}

int LineEdit::animationDuration() const {
    return d->m_animationDuration;
}

void LineEdit::setAnimationDuration(int duration) {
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

QEasingCurve::Type LineEdit::easingCurve() const {
    return d->m_easingCurve;
}

void LineEdit::setEasingCurve(QEasingCurve::Type curve) {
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

QSize LineEdit::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QString content = !text().isEmpty() ? displayText() : placeholderText();
    const int textWidth = content.isEmpty() ? 0 : QFontMetrics(font()).horizontalAdvance(content);
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? qCeil(2.0 * d->m_borderWidth) : 0;
    const int width = textWidth + textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    const int height = QLineEdit::sizeHint().height() + textInset.top() + textInset.bottom();
    return QSize(qMax(1, width), height);
}

QSize LineEdit::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? qCeil(2.0 * d->m_borderWidth) : 0;
    const int width = textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    const int height = QLineEdit::minimumSizeHint().height() + textInset.top() + textInset.bottom();
    return QSize(qMax(1, width), height);
}

void LineEdit::refreshInputState(bool immediate) {
    const StateSet states = currentStyleStates();
    d->m_appliedVisualStates = states;
    d->m_hasAppliedVisualStates = true;
    const bool instant = immediate || !isVisible() || d->m_animationDuration == 0;

    const QColor targetBorder = d->m_resolvedStyle.borderColor(states);
    ColorTransitionUtils::setTarget(
        d->m_borderTransition,
        targetBorder.isValid() ? targetBorder : QColor(Qt::transparent),
        instant);

    const SurfaceFill targetFill = d->m_resolvedStyle.backgroundFill(states);
    d->m_backgroundFill.setTargetFill(targetFill, instant);

    const qreal nextActiveBorderWidth = qMax(qreal(0.0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
    if (!qFuzzyCompare(d->m_activeBorderWidth + 1.0, nextActiveBorderWidth + 1.0)) {
        d->m_activeBorderWidth = nextActiveBorderWidth;
        update();
    }

    updateTextPalette();
}

void LineEdit::updateTextPalette() {
    d->syncTextPalette(Private::PaletteSyncOrigin::External);
}

bool LineEdit::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    if (eventType == QEvent::Enter)
        d->m_hovered = true;
    if (eventType == QEvent::Leave)
        d->m_hovered = false;

    QPointer<LineEdit> selfGuard(this);
    const bool handled = QLineEdit::event(event);
    if (!selfGuard)
        return handled;

    switch (eventType) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
        case QEvent::ReadOnlyChange:
            refreshInputState();
            break;
        case QEvent::Show:
            if (!d->m_hasAppliedVisualStates || d->m_appliedVisualStates != currentStyleStates())
                refreshInputState();
            break;
        case QEvent::LayoutDirectionChange:
            updateContentMargins();
            if (selfGuard)
                updateGeometry();
            break;
        case QEvent::PaletteChange:
            if (!d->m_updatingPalette)
                updateTextPalette();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            updateTextPalette();
            if (!selfGuard)
                break;
            updateContentMargins();
            if (!selfGuard)
                break;
            refreshInputState();
            break;
        default:
            break;
    }
    return handled;
}

void LineEdit::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::SingleLine;
    option.borderWidth = d->m_borderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_contentPadding;
    option.direction = layoutDirection();
}

void LineEdit::initPaintOption(InputPaintOption& option) const {
    option.rect = rect();
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.states = currentStyleStates();
    option.state = InputStateMapUtils::toLegacyInputState(option.states);
    option.borderWidth = d->m_activeBorderWidth;
    option.surface.border = animatedBorderColor();
    option.surface.drawBorder = d->m_borderVisible
        && option.borderWidth > 0.0
        && option.surface.border.isValid()
        && option.surface.border.alpha() > 0;
}

void LineEdit::paintEvent(QPaintEvent* event) {
    QPointer<LineEdit> selfGuard(this);
    if (!d->m_hasAppliedVisualStates || d->m_appliedVisualStates != currentStyleStates()) {
        refreshInputState();
        if (!selfGuard)
            return;
    }

    const auto renderer = inputRenderer();
    InputPaintOption option;
    initLayoutOption(option);
    option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    const InputPaintResources resources{*this, *d->m_pipeline, d->m_backgroundFill};
    InputGeometry geometry;
    {
        QPainter painter(this);
        geometry = InputStylePainter::drawBeforeContent(painter, option, *renderer, resources);
    }

    QLineEdit::paintEvent(event);
    if (!selfGuard)
        return;

    const bool hasForegroundEffects = d->m_pipeline && d->m_pipeline->hasEffectInPass(VisualEffect::RenderPass::Foreground);
    if (!geometry.surface.isEmpty() && (hasForegroundEffects || d->m_renderer)) {
        QPainter foregroundPainter(this);
        InputStylePainter::drawAfterContent(foregroundPainter, option, geometry, *renderer, resources);
    }
}

QColor LineEdit::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor LineEdit::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

} // namespace animatedwidgets
