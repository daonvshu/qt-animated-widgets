#include "animatedwidgets/inputs/internal/spinboxappearance.h"

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractSpinBox>
#include <QEvent>
#include <QFontMetrics>
#include <QLineEdit>
#include <QPainter>
#include <QtMath>

#include <utility>

namespace animatedwidgets {
namespace {

class SpinBoxStyleUtils final {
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

    static WidgetThemeSpec buildSpinBoxSpec(const QStringList& typeChain) {
        WidgetThemeSpec spec;
        spec.typeChain = typeChain;
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        const QString primaryType = typeChain.isEmpty() ? QStringLiteral("SpinBox") : typeChain.first();
        spec.semanticBindings = StyleResolverV2::standardInputBindings(primaryType);
        spec.derivableProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::textColor()
        };
        spec.stateProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::borderWidth(),
            StylePropertyNames::textColor()
        };
        spec.autoDerivation = AutoDerivationConfig::forInput();
        return spec;
    }

    // Builds the complete host-managed property set owned by SpinBox/DoubleSpinBox for step buttons.
    // Every parent-owned field (including explicit false and transparent fills) is written unconditionally
    // so step button appearance never depends on prior state or bleeds unrelated HoverIconButtonStyle rules.
    static WidgetStyleData buildStepButtonManagedProperties(const ResolvedStyleV2& target,
                                                            int duration,
                                                            QEasingCurve::Type curve,
                                                            const QColor& defaultColor,
                                                            const QColor& defaultDisabledColor,
                                                            const QColor& defaultHoverBackground) {
        WidgetStyleData managed;

        const bool iconHint = target.hasProperty(StylePropertyNames::iconHint())
            ? target.property(StylePropertyNames::iconHint()).toBool()
            : false;
        managed.setProperty(StylePropertyNames::iconHint(), iconHint);
        managed.setProperty(StylePropertyNames::cornerRadius(), 3);
        managed.setProperty(StylePropertyNames::animationDuration(), qMax(0, duration));
        managed.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));

        QColor normalColor = target.hasProperty(StylePropertyNames::stepButtonColor())
            ? target.property(StylePropertyNames::stepButtonColor()).value<QColor>()
            : defaultColor;
        if (!normalColor.isValid())
            normalColor = defaultColor;
        managed.setProperty(StylePropertyNames::textColor(), normalColor);

        auto writeOptionalTextState = [&](StateSet state, const QString& propName, const QColor& fallback) {
            if (target.hasProperty(propName)) {
                const QColor color = target.property(propName).value<QColor>();
                if (color.isValid())
                    managed.setStateProperty(state, StylePropertyNames::textColor(), color);
            } else if (fallback.isValid()) {
                managed.setStateProperty(state, StylePropertyNames::textColor(), fallback);
            }
        };
        writeOptionalTextState(StateSet(StyleState::Hover), StylePropertyNames::stepButtonHoverColor(), QColor());
        writeOptionalTextState(StateSet(StyleState::Pressed), StylePropertyNames::stepButtonPressedColor(), QColor());
        writeOptionalTextState(StateSet(StyleState::Disabled), StylePropertyNames::stepButtonDisabledColor(), defaultDisabledColor);

        // Normal background is always transparent so external HoverIconButtonStyle rules do not bleed in.
        managed.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));

        auto writeBackgroundState = [&](StateSet state, const QString& propName, const QColor& fallbackColor, bool writeNoneWhenAbsent) {
            if (target.hasProperty(propName)) {
                const QColor color = target.property(propName).value<QColor>();
                const SurfaceFill fill = (color.isValid() && color.alpha() > 0)
                    ? SurfaceFill::solid(color)
                    : SurfaceFill::none();
                managed.setStateProperty(state, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            } else if (fallbackColor.isValid() && fallbackColor.alpha() > 0) {
                managed.setStateProperty(state, StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(fallbackColor)));
            } else if (writeNoneWhenAbsent) {
                managed.setStateProperty(state, StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::none()));
            }
        };
        writeBackgroundState(StateSet(StyleState::Hover), StylePropertyNames::stepButtonHoverBackground(),
                             defaultHoverBackground, true);
        writeBackgroundState(StateSet(StyleState::Pressed), StylePropertyNames::stepButtonPressedBackground(),
                             QColor(), false);
        writeBackgroundState(StateSet(StyleState::Disabled), StylePropertyNames::stepButtonDisabledBackground(),
                             QColor(), true);

        return managed;
    }
};

// Restores step-button sync flags on scope exit only while the owning spinbox remains alive.
struct StepButtonsSyncGuard final {
    QPointer<QAbstractSpinBox> owner;
    bool* syncing = nullptr;
    bool* resyncPending = nullptr;

    StepButtonsSyncGuard(QAbstractSpinBox* target, bool& activeFlag, bool& pendingFlag)
        : owner(target)
        , syncing(&activeFlag)
        , resyncPending(&pendingFlag)
    {
        *syncing = true;
    }

    ~StepButtonsSyncGuard() {
        if (owner && syncing && resyncPending) {
            *syncing = false;
            *resyncPending = false;
        }
    }
};

} // namespace

class SpinBoxAppearance::EditorEventWatcher final : public QObject {
public:
    explicit EditorEventWatcher(SpinBoxAppearance* owner)
        : m_appearance(owner)
    {
    }

    bool eventFilter(QObject* watched, QEvent* event) override {
        if (!m_appearance || !event || watched != m_appearance->m_editor.data())
            return false;

        switch (event->type()) {
            case QEvent::FocusIn:
            case QEvent::FocusOut:
            case QEvent::ReadOnlyChange:
                m_appearance->refreshInputState();
                break;
            case QEvent::PaletteChange:
                if (!m_appearance->m_paletteSync.isUpdating())
                    m_appearance->updateEditorPalette();
                break;
            default:
                break;
        }
        return false;
    }

private:
    SpinBoxAppearance* m_appearance = nullptr;
};

SpinBoxAppearance::SpinBoxAppearance(QAbstractSpinBox* owner,
                                     QStringList typeChain,
                                     Callbacks callbacks)
    : m_owner(owner)
    , m_typeChain(std::move(typeChain))
    , m_callbacks(std::move(callbacks))
    , m_paletteSync(owner, InputPaletteSync::TargetMode::PrimaryAndSecondary,
                    [this]() -> QWidget* { return currentEditor(); })
    , m_borderTransition(owner)
    , m_backgroundFill(owner)
    , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    , m_editorWatcher(std::make_unique<EditorEventWatcher>(this))
{
    SurfaceEffectsBridge::Options opts;
    opts.effectSync = &m_effectSync;
    opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
    opts.onGlassChanged = [owner] {
        if (owner)
            owner->update();
    };
    SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));

    QSizePolicy policy = owner->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    owner->setSizePolicy(policy);
    ColorTransitionUtils::configure(m_borderTransition);
    m_borderTransition.setDuration(m_animationDuration);
    m_borderTransition.setEasingCurve(m_easingCurve);
    QObject::connect(&m_borderTransition, &ValueTransition::valueChanged, &m_connections, [owner] {
        if (owner)
            owner->update();
    });
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    m_backgroundFill.setEasingCurve(m_easingCurve);
}

SpinBoxAppearance::~SpinBoxAppearance() {
    if (m_editorReturnConnection)
        QObject::disconnect(m_editorReturnConnection);
    if (m_editor && m_editorWatcher)
        m_editor->removeEventFilter(m_editorWatcher.get());
    delete m_themeBinding;
    m_themeBinding = nullptr;
}

QLineEdit* SpinBoxAppearance::currentEditor() const {
    if (m_callbacks.editorProvider)
        return m_callbacks.editorProvider();
    return m_editor.data();
}

void SpinBoxAppearance::syncActiveEditor(bool refreshAfterAttach) {
    QLineEdit* active = currentEditor();
    if (active == m_editor.data())
        return;

    if (m_editorReturnConnection) {
        QObject::disconnect(m_editorReturnConnection);
        m_editorReturnConnection = {};
    }
    if (m_editor && m_editorWatcher)
        m_editor->removeEventFilter(m_editorWatcher.get());

    m_editor = active;
    if (m_editor) {
        InputContextMenu::install(m_editor, m_owner);
        m_editor->setFrame(false);
        m_editor->setAutoFillBackground(false);
        if (m_editorWatcher)
            m_editor->installEventFilter(m_editorWatcher.get());
        m_editorReturnConnection = QObject::connect(
            m_editor, &QLineEdit::returnPressed, m_owner, &QWidget::clearFocus, Qt::QueuedConnection);
        updateEditorMargins();
    }

    if (refreshAfterAttach && m_owner && m_themeBinding)
        refreshInputState(true);
}

void SpinBoxAppearance::initialize(HoverIconButton* upButton, HoverIconButton* downButton) {
    m_upButton = upButton;
    m_downButton = downButton;

    syncActiveEditor(false);

    for (HoverIconButton* button : {m_upButton.data(), m_downButton.data()}) {
        if (!button)
            continue;
        if (ThemeBinding* binding = ThemeBinding::find(button))
            binding->setAnchorWidget(m_owner);
    }

    updateEditorMargins();
    m_themeBinding = new ThemeBinding(m_owner, SpinBoxStyleUtils::buildSpinBoxSpec(m_typeChain), this);
    SurfaceEffectsBridge::setThemeBinding(m_effects.get(), m_themeBinding);
    if (!m_hasResolvedStyle) {
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;
    }

    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    syncStepButtonsFromStyle(m_resolvedStyle);
    if (ownerGuard)
        refreshInputState(true);
}

bool SpinBoxAppearance::ensureThemeCurrent(bool immediate) const {
    if (!m_themeBinding)
        return true;
    return m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
}

const EffectRegistry& SpinBoxAppearance::effectRegistry() const {
    ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
        ? m_themeBinding->context()
        : &ThemeContext::defaultContext();
    return ctx->effectRegistry();
}

quint64 SpinBoxAppearance::pipelineTopologyVersion() const {
    return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
}

bool SpinBoxAppearance::hasActiveGlass() const {
    return m_pipeline && m_pipeline->isGlassEnabled();
}

ThemeWidgetDefaults SpinBoxAppearance::captureThemeDefaults() const {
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

    defaults.style.setProperty(StylePropertyNames::iconHint(), m_defaults.iconHint);
    defaults.style.setProperty(StylePropertyNames::stepButtonColor(), m_defaults.stepButtonColor);
    defaults.style.setProperty(StylePropertyNames::stepButtonDisabledColor(), m_defaults.stepButtonDisabledColor);
    defaults.style.setProperty(StylePropertyNames::stepButtonHoverBackground(), m_defaults.stepButtonHoverBackground);
    defaults.style.setProperty(StylePropertyNames::stepButtonDisabledBackground(),
                               m_defaults.stepButtonDisabledBackground);

    defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
    return defaults;
}

void SpinBoxAppearance::applyTransitionsConfig(int duration, QEasingCurve::Type curve) {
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

void SpinBoxAppearance::notifyContentPaddingChanged(const QPointer<QAbstractSpinBox>& ownerGuard,
                                                    quint64 paddingEpoch,
                                                    int padding) {
    if (!ownerGuard || !m_callbacks.onContentPaddingChanged)
        return;
    if (m_contentPaddingEpoch != paddingEpoch || m_contentPadding != padding)
        return;
    const auto callback = m_callbacks.onContentPaddingChanged;
    callback(padding);
}

void SpinBoxAppearance::syncScalarPropertiesFromStyle(const ResolvedStyleV2& style,
                                                      bool& geometryChanged,
                                                      bool& visualChanged,
                                                      bool& paddingChanged) {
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
        ++m_contentPaddingEpoch;
        paddingChanged = true;
        geometryChanged = true;
        visualChanged = true;
    }
}

bool SpinBoxAppearance::syncStepButtonsFromStyle(const ResolvedStyleV2& target) {
    const WidgetStyleData managed = SpinBoxStyleUtils::buildStepButtonManagedProperties(
        target,
        m_animationDuration,
        m_easingCurve,
        m_defaults.stepButtonColor,
        m_defaults.stepButtonDisabledColor,
        m_defaults.stepButtonHoverBackground);

    bool changed = false;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    const QPointer<HoverIconButton> upButton = m_upButton;
    const QPointer<HoverIconButton> downButton = m_downButton;
    for (const QPointer<HoverIconButton>& button : {upButton, downButton}) {
        if (!button)
            continue;
        ThemeBinding* binding = ThemeBinding::find(button.data());
        if (!binding)
            continue;
        if (binding->setHostManagedProperties(managed, true) == ThemeBinding::SyncOutcome::Applied)
            changed = true;
        if (!ownerGuard)
            return changed;
    }
    return changed;
}

void SpinBoxAppearance::recomputeLocalResolvedStyle(bool immediate) {
    if (!m_themeBinding || !m_owner)
        return;

    syncActiveEditor(false);
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
    m_hasResolvedStyle = true;

    bool geometryChanged = false;
    bool visualChanged = false;
    bool paddingChanged = false;
    syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, visualChanged, paddingChanged);
    const quint64 paddingEpoch = m_contentPaddingEpoch;
    const int notifiedPadding = m_contentPadding;

    if (syncStepButtonsFromStyle(m_resolvedStyle))
        visualChanged = true;
    if (!ownerGuard)
        return;
    syncStepButtonStates();
    if (!ownerGuard)
        return;

    const bool immediateRefresh = immediate || !m_owner->isVisible() || m_animationDuration == 0;
    if (geometryChanged) {
        updateEditorMargins();
        if (!ownerGuard)
            return;
        notifyLayoutChanged();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
    }
    if (visualChanged || geometryChanged)
        m_owner->update();
    refreshInputState(immediateRefresh);
    if (paddingChanged)
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, notifiedPadding);
}

AdapterApplyResult SpinBoxAppearance::applyResolvedStyle(const ResolvedStyleV2& target,
                                                         const StyleDiffV2& diff,
                                                         const StyleApplyOptions& options,
                                                         QString* errorOut) {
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
                    *applyCtx.errorOut = QStringLiteral("Runtime spinbox renderer handle is no longer available");
                return AdapterApplyResult::PrecheckFailed;
            }
        } else {
            ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
            QPointer<QAbstractSpinBox> ownerGuard(m_owner);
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

    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    ThemeApplyChanges changes;
    bool paddingChanged = false;
    quint64 paddingEpoch = m_contentPaddingEpoch;
    int notifiedPadding = m_contentPadding;
    const bool firstApply = !m_hasResolvedStyle;
    const ResolvedStyleV2 previousStyle = m_resolvedStyle;
    m_resolvedStyle = applyCtx.target;
    m_hasResolvedStyle = true;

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

        if (applyCtx.forceFullSync() || firstApply
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)) {
            syncScalarPropertiesFromStyle(applyCtx.target, changes.geometryChanged,
                                          changes.visualChanged, paddingChanged);
            paddingEpoch = m_contentPaddingEpoch;
            notifiedPadding = m_contentPadding;
        }

        if (applyCtx.forceFullSync() || firstApply
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Fill)
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Color)
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)
            || applyCtx.diff.statePlanChanged
            || previousStyle != applyCtx.target) {
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;
        }

        if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
            if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync())) {
                changes.glassChanged = true;
                changes.visualChanged = true;
            }
        }

        if (rendererUpdated) {
            const RendererPtr previousRenderer = inputRenderer();
            m_renderer = nextRenderer;
            if (previousRenderer != inputRenderer()) {
                changes.geometryChanged = true;
                changes.visualChanged = true;
            }
        }
    }

    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    if (syncStepButtonsFromStyle(m_resolvedStyle))
        changes.visualChanged = true;
    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    syncStepButtonStates();
    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    syncActiveEditor(false);
    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    const bool anyApplied = changes.anyApplied();
    const bool immediateRefresh = applyCtx.immediate() || !m_owner->isVisible() || m_animationDuration == 0;
    const bool refreshNeeded = changes.stateRefreshNeeded;
    const bool glassChanged = changes.glassChanged;

    if (changes.geometryChanged) {
        updateEditorMargins();
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
        notifyLayoutChanged();
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
        m_owner->updateGeometry();
    }
    if (changes.visualChanged || changes.geometryChanged)
        m_owner->update();
    if (refreshNeeded) {
        refreshInputState(immediateRefresh);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
    }
    if (glassChanged)
        m_owner->update();
    if (paddingChanged) {
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, notifiedPadding);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
    }

    return anyApplied ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
}

void SpinBoxAppearance::notifyLayoutChanged() {
    if (m_callbacks.onLayoutChanged)
        m_callbacks.onLayoutChanged();
}

bool SpinBoxAppearance::queryStepButtonStates(const QPointer<QAbstractSpinBox>& ownerGuard,
                                              bool& upEnabledOut,
                                              bool& downEnabledOut) const {
    if (!ownerGuard)
        return false;
    if (!m_owner->isEnabled() || m_owner->isReadOnly()) {
        upEnabledOut = false;
        downEnabledOut = false;
        return true;
    }

    // Copy the callback locally before invoking virtual QAbstractSpinBox::stepEnabled(),
    // which may synchronously destroy the host or re-enter via step button getters (D-073).
    const auto provider = m_callbacks.stepEnabledProvider;
    const QAbstractSpinBox::StepEnabled steps = provider();
    if (!ownerGuard)
        return false;

    const bool interactive = m_owner->isEnabled() && !m_owner->isReadOnly();
    upEnabledOut = interactive && steps.testFlag(QAbstractSpinBox::StepUpEnabled);
    downEnabledOut = interactive && steps.testFlag(QAbstractSpinBox::StepDownEnabled);
    return true;
}

void SpinBoxAppearance::syncStepButtonStates() {
    if (!m_owner || !m_callbacks.stepEnabledProvider)
        return;

    if (m_syncingStepButtons) {
        m_stepButtonsResyncPending = true;
        return;
    }

    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (!m_upButton && !m_downButton)
        return;

    StepButtonsSyncGuard syncGuard(m_owner, m_syncingStepButtons, m_stepButtonsResyncPending);
    constexpr int kMaxPasses = 4;

    for (int pass = 0; pass < kMaxPasses; ++pass) {
        m_stepButtonsResyncPending = false;

        bool desiredUp = false;
        bool desiredDown = false;
        if (!queryStepButtonStates(ownerGuard, desiredUp, desiredDown))
            return;

        bool upWrote = false;
        if (const QPointer<HoverIconButton> upButton = m_upButton) {
            if (upButton->isEnabled() != desiredUp) {
                upButton->setEnabled(desiredUp);
                upWrote = true;
                if (!ownerGuard)
                    return;
            }
        }

        if (upWrote) {
            m_stepButtonsResyncPending = false;
            if (!queryStepButtonStates(ownerGuard, desiredUp, desiredDown))
                return;
        }

        bool downWrote = false;
        if (const QPointer<HoverIconButton> downButton = m_downButton) {
            if (downButton->isEnabled() != desiredDown) {
                downButton->setEnabled(desiredDown);
                downWrote = true;
                if (!ownerGuard)
                    return;
            }
        }

        if (!upWrote && !downWrote && !m_stepButtonsResyncPending)
            return;

        if (downWrote || m_stepButtonsResyncPending) {
            m_stepButtonsResyncPending = false;
            if (!queryStepButtonStates(ownerGuard, desiredUp, desiredDown))
                return;
        }

        const QPointer<HoverIconButton> liveUp = m_upButton;
        const QPointer<HoverIconButton> liveDown = m_downButton;
        const bool upMatches = !liveUp || (liveUp->isEnabled() == desiredUp);
        const bool downMatches = !liveDown || (liveDown->isEnabled() == desiredDown);
        if (upMatches && downMatches)
            return;
    }
}

void SpinBoxAppearance::syncAuxiliaryState() {
    if (!m_owner)
        return;

    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    syncActiveEditor(false);
    if (!ownerGuard)
        return;
    syncStepButtonStates();
}

void SpinBoxAppearance::handleEvent(QEvent* event) {
    if (!m_owner || !event)
        return;

    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (event->type() == QEvent::Enter)
        m_hovered = true;
    if (event->type() == QEvent::Leave)
        m_hovered = false;

    switch (event->type()) {
        case QEvent::ChildAdded:
        case QEvent::ChildRemoved:
        case QEvent::ChildPolished:
            syncActiveEditor(true);
            break;
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
        case QEvent::ReadOnlyChange:
            syncActiveEditor(false);
            if (ownerGuard)
                refreshInputState();
            break;
        case QEvent::Show:
            syncActiveEditor(true);
            if (!ownerGuard)
                break;
            if (!m_hasAppliedVisualStates || m_appliedVisualStates != currentStyleStates())
                refreshInputState();
            break;
        case QEvent::ParentChange: {
            const QPointer<HoverIconButton> upButton = m_upButton;
            const QPointer<HoverIconButton> downButton = m_downButton;
            for (const QPointer<HoverIconButton>& button : {upButton, downButton}) {
                if (button) {
                    if (ThemeBinding* binding = ThemeBinding::find(button.data())) {
                        binding->markLocalDirty();
                        binding->refreshContextBinding();
                        if (button->isVisible())
                            binding->syncNow(true);
                    }
                }
                if (!ownerGuard)
                    return;
            }
            break;
        }
        case QEvent::LayoutDirectionChange:
            updateEditorMargins();
            if (ownerGuard)
                m_owner->updateGeometry();
            break;
        case QEvent::PaletteChange:
            if (!m_paletteSync.isUpdating())
                updateEditorPalette();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            syncActiveEditor(false);
            if (!ownerGuard)
                break;
            updateEditorPalette();
            if (!ownerGuard)
                break;
            updateEditorMargins();
            if (!ownerGuard)
                break;
            refreshInputState();
            break;
        default:
            break;
    }
}

void SpinBoxAppearance::setInputRenderer(const RendererPtr& renderer) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_explicitRenderer = renderer;
        m_themeBinding->editExplicitOverrides(
            [&renderer](WidgetStyleData& overrides) {
                if (renderer)
                    overrides.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                else
                    overrides.setRenderer(RendererRef::none());
            },
            false);
    }
    const auto previous = inputRenderer();
    m_renderer = renderer;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (previous != inputRenderer()) {
        updateEditorMargins();
        if (!ownerGuard)
            return;
        notifyLayoutChanged();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        m_owner->update();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

SpinBoxAppearance::RendererPtr SpinBoxAppearance::inputRenderer() const {
    return m_renderer ? m_renderer : InputStylePainter::defaultRenderer();
}

void SpinBoxAppearance::resetInputRenderer() {
    setInputRenderer({});
}

QString SpinBoxAppearance::styleRole() const {
    return m_themeBinding ? m_themeBinding->role() : QString();
}

void SpinBoxAppearance::setStyleRole(const QString& role) {
    if (m_themeBinding)
        m_themeBinding->setRole(role);
}

ThemeContext* SpinBoxAppearance::themeContext() const {
    return m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
}

void SpinBoxAppearance::setThemeContext(ThemeContext* context) {
    if (!m_owner)
        return;

    const bool hadTargetContext = (context != nullptr);
    const QPointer<ThemeManager> targetManager(context ? &context->themeManager() : nullptr);
    const quint64 serial = ++m_contextChangeSerial;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);

    if (m_themeBinding)
        m_themeBinding->setExplicitContext(context);

    auto resolveValidTarget = [&](ThemeContext*& outContext) -> bool {
        if (!ownerGuard || m_contextChangeSerial != serial)
            return false;
        if (!hadTargetContext) {
            if (m_themeBinding && m_themeBinding->explicitContext() != nullptr)
                return false;
            outContext = nullptr;
            return true;
        }
        if (!targetManager)
            return false;
        ThemeContext* liveTarget = &targetManager->context();
        if (m_themeBinding && m_themeBinding->explicitContext() != liveTarget)
            return false;
        outContext = liveTarget;
        return true;
    };

    ThemeContext* activeTarget = nullptr;
    if (!resolveValidTarget(activeTarget))
        return;

    const QPointer<HoverIconButton> upButton = m_upButton;
    const QPointer<HoverIconButton> downButton = m_downButton;
    for (const QPointer<HoverIconButton>& button : {upButton, downButton}) {
        if (!resolveValidTarget(activeTarget))
            return;
        if (button)
            button->setThemeContext(activeTarget);
    }
}

const ThemeBinding* SpinBoxAppearance::themeBinding() const {
    return m_themeBinding;
}

const ResolvedStyleV2& SpinBoxAppearance::resolvedStyle() const {
    return m_resolvedStyle;
}

StateSet SpinBoxAppearance::currentStyleStates() const {
    StateSet states;
    if (m_owner && !m_owner->isEnabled())
        states |= StyleState::Disabled;
    if (m_owner && m_owner->isReadOnly())
        states |= StyleState::ReadOnly;
    if (m_hasError)
        states |= StyleState::Error;
    QLineEdit* activeEditor = currentEditor();
    const bool hasFocus = m_owner && (m_owner->hasFocus() || (activeEditor && activeEditor->hasFocus()));
    if (hasFocus)
        states |= StyleState::Focus;
    if (m_hovered)
        states |= StyleState::Hover;
    return ResolvedStyleV2::normalizeStates(states);
}

SurfaceFill SpinBoxAppearance::resolvedBackgroundFill(StateSet states) const {
    return m_resolvedStyle.backgroundFill(states);
}

QColor SpinBoxAppearance::resolvedBorderColor(StateSet states) const {
    const QColor color = m_resolvedStyle.borderColor(states);
    if (color.isValid())
        return color;
    if (states.contains(StyleState::Disabled))
        return m_defaults.disabledBorder;
    if (states.contains(StyleState::Error))
        return m_defaults.errorBorder;
    if (states.contains(StyleState::Focus))
        return m_defaults.focusBorder;
    if (states.contains(StyleState::Hover))
        return m_defaults.hoverBorder;
    return m_defaults.normalBorder;
}

qreal SpinBoxAppearance::resolvedBorderWidth(StateSet states) const {
    return qMax(qreal(0.0), m_resolvedStyle.borderWidth(states, m_defaults.borderWidth));
}

QColor SpinBoxAppearance::resolvedTextColor(StateSet states) const {
    const QColor color = m_resolvedStyle.textColor(states);
    if (color.isValid())
        return color;
    return states.contains(StyleState::Disabled) ? m_defaults.disabledText : m_defaults.normalText;
}

void SpinBoxAppearance::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [states, fill](WidgetStyleData& overrides) {
                if (states.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(states, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

void SpinBoxAppearance::setBorderColor(StateSet states, const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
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
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

void SpinBoxAppearance::setTextColor(StateSet states, const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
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
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

void SpinBoxAppearance::resetThemeOverrides() {
    const bool hadRenderer = !m_explicitRenderer.isNull();
    m_explicitRenderer.reset();
    const bool hadEffectOverrides = m_effectSync.resetAllOverrides(m_pipeline.get());
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (m_themeBinding) {
        if (hadEffectOverrides)
            m_themeBinding->markEffectsDirty();
        const bool hadOverrides = m_themeBinding->hasManagedProperties()
            || !m_themeBinding->explicitOverrides().isEmpty()
            || !m_themeBinding->explicitGlassOverrides().isEmpty();
        if (hadOverrides) {
            m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && m_themeBinding->hasAppliedStyle()) {
            m_themeBinding->markLocalDirty();
            m_themeBinding->syncNow(true);
        } else if (hadRenderer) {
            m_renderer.reset();
            updateEditorMargins();
            if (!ownerGuard)
                return;
            notifyLayoutChanged();
            if (!ownerGuard)
                return;
            m_owner->updateGeometry();
            m_owner->update();
            recomputeLocalResolvedStyle(true);
        }
        if (!ownerGuard)
            return;
    }
    if (hadEffectOverrides && (!m_themeBinding || !m_themeBinding->hasAppliedStyle()))
        m_pipeline->clearThemeManagedEffects();
}

void SpinBoxAppearance::clearBackgroundOverride(StateSet states) {
    if (!m_themeBinding)
        return;
    m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::backgroundColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::backgroundColor());
        },
        true);
}

void SpinBoxAppearance::clearBorderOverride(StateSet states) {
    if (!m_themeBinding)
        return;
    m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::borderColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::borderColor());
        },
        true);
}

void SpinBoxAppearance::clearTextOverride(StateSet states) {
    if (!m_themeBinding)
        return;
    m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::textColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::textColor());
        },
        true);
}

void SpinBoxAppearance::clearCornerRadiusOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); }, true);
    }
}

void SpinBoxAppearance::clearBorderWidthOverride(StateSet states) {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [states](WidgetStyleData& overrides) {
                if (states.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderWidth());
                else
                    overrides.clearStateProperty(states, StylePropertyNames::borderWidth());
            },
            true);
    }
}

void SpinBoxAppearance::clearContentPaddingOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::contentPadding()); }, true);
    }
}

void SpinBoxAppearance::clearAnimationDurationOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); }, true);
    }
}

void SpinBoxAppearance::clearEasingCurveOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); }, true);
    }
}

void SpinBoxAppearance::clearRendererOverride() {
    m_explicitRenderer.reset();
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true);
    }
}

void SpinBoxAppearance::clearIconHintOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::iconHint()); }, true);
    }
}

void SpinBoxAppearance::clearStepButtonColorsOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) {
                overrides.clearProperty(StylePropertyNames::stepButtonColor());
                overrides.clearProperty(StylePropertyNames::stepButtonHoverColor());
                overrides.clearProperty(StylePropertyNames::stepButtonPressedColor());
                overrides.clearProperty(StylePropertyNames::stepButtonDisabledColor());
                overrides.clearProperty(StylePropertyNames::stepButtonHoverBackground());
                overrides.clearProperty(StylePropertyNames::stepButtonPressedBackground());
                overrides.clearProperty(StylePropertyNames::stepButtonDisabledBackground());
            },
            true);
    }
}

void SpinBoxAppearance::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::SpinBox;
    option.borderWidth = m_borderWidth;
    option.borderVisible = m_borderVisible;
    option.cornerRadius = m_cornerRadius;
    option.contentPadding = m_contentPadding;
    option.direction = m_owner ? m_owner->layoutDirection() : Qt::LeftToRight;
}

void SpinBoxAppearance::initPaintOption(InputPaintOption& option) const {
    option.rect = m_owner ? QRectF(m_owner->rect()) : QRectF();
    option.contentRect = m_owner ? WidgetMarginUtils::contentRectF(*m_owner) : QRectF();
    option.states = currentStyleStates();
    option.state = SpinBoxStyleUtils::toLegacyInputState(option.states);
    option.borderWidth = m_activeBorderWidth;
    option.surface.border = currentBorderColor();
    option.surface.drawBorder = m_borderVisible && m_activeBorderWidth > 0.0;
}

QMargins SpinBoxAppearance::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

void SpinBoxAppearance::paint(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const {
    if (!m_owner || option.rect.isEmpty())
        return;

    const InputPaintResources resources{*m_owner, *m_pipeline, m_backgroundFill};
    InputStylePainter::draw(painter, option, renderer, resources);
}

QColor SpinBoxAppearance::currentBorderColor() const {
    return m_borderTransition.current().value<QColor>();
}

QColor SpinBoxAppearance::currentBackgroundColor() const {
    return m_backgroundFill.currentSolidColor();
}

bool SpinBoxAppearance::hasError() const {
    return m_hasError;
}

bool SpinBoxAppearance::setHasError(bool error) {
    if (m_hasError == error)
        return false;
    m_hasError = error;
    const quint64 epoch = ++m_errorEpoch;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    refreshInputState();
    return ownerGuard && m_errorEpoch == epoch && m_hasError == error;
}

QColor SpinBoxAppearance::borderNormal() const {
    return resolvedBorderColor({});
}

void SpinBoxAppearance::setBorderNormal(const QColor& color) {
    setBorderColor({}, color);
}

QColor SpinBoxAppearance::borderHover() const {
    return resolvedBorderColor(StateSet(StyleState::Hover));
}

void SpinBoxAppearance::setBorderHover(const QColor& color) {
    setBorderColor(StateSet(StyleState::Hover), color);
}

QColor SpinBoxAppearance::borderFocus() const {
    return resolvedBorderColor(StateSet(StyleState::Focus));
}

void SpinBoxAppearance::setBorderFocus(const QColor& color) {
    setBorderColor(StateSet(StyleState::Focus), color);
}

QColor SpinBoxAppearance::borderError() const {
    return resolvedBorderColor(StateSet(StyleState::Error));
}

void SpinBoxAppearance::setBorderError(const QColor& color) {
    setBorderColor(StateSet(StyleState::Error), color);
}

QColor SpinBoxAppearance::borderDisabled() const {
    return resolvedBorderColor(StateSet(StyleState::Disabled));
}

void SpinBoxAppearance::setBorderDisabled(const QColor& color) {
    setBorderColor(StateSet(StyleState::Disabled), color);
}

QString SpinBoxAppearance::backgroundNormal() const {
    return resolvedBackgroundFill({}).toCssString();
}

void SpinBoxAppearance::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundNormal(fill);
}

void SpinBoxAppearance::setBackgroundNormal(const QColor& color) {
    setBackgroundNormal(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SpinBoxAppearance::setBackgroundNormal(const SurfaceFill& fill) {
    setBackgroundFill({}, fill);
}

QString SpinBoxAppearance::backgroundHover() const {
    return resolvedBackgroundFill(StateSet(StyleState::Hover)).toCssString();
}

void SpinBoxAppearance::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundHover(fill);
}

void SpinBoxAppearance::setBackgroundHover(const QColor& color) {
    setBackgroundHover(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SpinBoxAppearance::setBackgroundHover(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Hover), fill);
}

QString SpinBoxAppearance::backgroundFocus() const {
    return resolvedBackgroundFill(StateSet(StyleState::Focus)).toCssString();
}

void SpinBoxAppearance::setBackgroundFocus(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFocus(fill);
}

void SpinBoxAppearance::setBackgroundFocus(const QColor& color) {
    setBackgroundFocus(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SpinBoxAppearance::setBackgroundFocus(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Focus), fill);
}

QString SpinBoxAppearance::backgroundError() const {
    return resolvedBackgroundFill(StateSet(StyleState::Error)).toCssString();
}

void SpinBoxAppearance::setBackgroundError(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundError(fill);
}

void SpinBoxAppearance::setBackgroundError(const QColor& color) {
    setBackgroundError(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SpinBoxAppearance::setBackgroundError(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Error), fill);
}

QString SpinBoxAppearance::backgroundDisabled() const {
    return resolvedBackgroundFill(StateSet(StyleState::Disabled)).toCssString();
}

void SpinBoxAppearance::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundDisabled(fill);
}

void SpinBoxAppearance::setBackgroundDisabled(const QColor& color) {
    setBackgroundDisabled(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void SpinBoxAppearance::setBackgroundDisabled(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Disabled), fill);
}

QColor SpinBoxAppearance::textColor() const {
    return resolvedTextColor({});
}

void SpinBoxAppearance::setTextColor(const QColor& color) {
    setTextColor({}, color);
}

QColor SpinBoxAppearance::disabledTextColor() const {
    return resolvedTextColor(StateSet(StyleState::Disabled));
}

void SpinBoxAppearance::setDisabledTextColor(const QColor& color) {
    setTextColor(StateSet(StyleState::Disabled), color);
}

qreal SpinBoxAppearance::borderWidth() const {
    return m_borderWidth;
}

void SpinBoxAppearance::setBorderWidth(qreal width) {
    const qreal clamped = qMax(qreal(0.0), width);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderWidth(), clamped);
            },
            false);
    }
    const bool changed = !qFuzzyCompare(m_borderWidth + 1.0, clamped + 1.0);
    m_borderWidth = clamped;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (changed) {
        updateEditorMargins();
        if (!ownerGuard)
            return;
        notifyLayoutChanged();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        m_owner->update();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

bool SpinBoxAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void SpinBoxAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    updateEditorMargins();
    if (!ownerGuard)
        return;
    notifyLayoutChanged();
    if (!ownerGuard)
        return;
    m_owner->updateGeometry();
    m_owner->update();
}

int SpinBoxAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void SpinBoxAppearance::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::cornerRadius(), clamped);
            },
            false);
    }
    const bool changed = m_cornerRadius != clamped;
    m_cornerRadius = clamped;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (changed) {
        updateEditorMargins();
        if (!ownerGuard)
            return;
        notifyLayoutChanged();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        m_owner->update();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

int SpinBoxAppearance::contentPadding() const {
    return m_contentPadding;
}

void SpinBoxAppearance::setContentPadding(int padding) {
    const int clamped = qMax(0, padding);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::contentPadding(), clamped);
            },
            false);
    }
    const bool changed = m_contentPadding != clamped;
    m_contentPadding = clamped;
    const quint64 paddingEpoch = changed ? ++m_contentPaddingEpoch : m_contentPaddingEpoch;
    QPointer<QAbstractSpinBox> ownerGuard(m_owner);
    if (changed) {
        updateEditorMargins();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
    if (changed)
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, clamped);
}

void SpinBoxAppearance::setTrailingControlWidth(int width) {
    m_trailingControlWidth = qMax(0, width);
    updateEditorMargins();
    if (m_owner)
        m_owner->updateGeometry();
}

int SpinBoxAppearance::animationDuration() const {
    return m_animationDuration;
}

void SpinBoxAppearance::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::animationDuration(), clamped);
            },
            false);
    }
    applyTransitionsConfig(clamped, m_easingCurve);
    recomputeLocalResolvedStyle(m_animationDuration == 0);
}

QEasingCurve::Type SpinBoxAppearance::easingCurve() const {
    return m_easingCurve;
}

void SpinBoxAppearance::setEasingCurve(QEasingCurve::Type curve) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [curve](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));
            },
            false);
    }
    applyTransitionsConfig(m_animationDuration, curve);
    recomputeLocalResolvedStyle(false);
}

HoverIconButton* SpinBoxAppearance::preferredStepButton() const {
    if (m_upButton)
        return m_upButton.data();
    return m_downButton.data();
}

bool SpinBoxAppearance::iconHint() const {
    if (m_upButton && m_downButton)
        return m_upButton->iconHint() && m_downButton->iconHint();
    if (const HoverIconButton* button = preferredStepButton())
        return button->iconHint();
    return m_resolvedStyle.hasProperty(StylePropertyNames::iconHint())
        ? m_resolvedStyle.property(StylePropertyNames::iconHint()).toBool()
        : m_defaults.iconHint;
}

void SpinBoxAppearance::setIconHint(bool enabled) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::iconHint(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle(false);
}

QColor SpinBoxAppearance::stepButtonNormalColor() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->contentNormal();
    return m_defaults.stepButtonColor;
}

void SpinBoxAppearance::setStepButtonNormalColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::stepButtonColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::stepButtonColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonHoverColor() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->contentHover();
    return m_defaults.stepButtonColor;
}

void SpinBoxAppearance::setStepButtonHoverColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::stepButtonHoverColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::stepButtonHoverColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonPressedColor() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->contentPressed();
    return m_defaults.stepButtonColor;
}

void SpinBoxAppearance::setStepButtonPressedColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::stepButtonPressedColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::stepButtonPressedColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonDisabledColor() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->contentDisabled();
    return m_defaults.stepButtonDisabledColor;
}

void SpinBoxAppearance::setStepButtonDisabledColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::stepButtonDisabledColor(), color);
                else
                    overrides.clearProperty(StylePropertyNames::stepButtonDisabledColor());
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonBackgroundHover() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->backgroundColor(ButtonState::Hover);
    return m_defaults.stepButtonHoverBackground;
}

void SpinBoxAppearance::setStepButtonBackgroundHover(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::stepButtonHoverBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonBackgroundPressed() const {
    if (const HoverIconButton* button = preferredStepButton())
        return button->backgroundColor(ButtonState::Pressed);
    return {};
}

void SpinBoxAppearance::setStepButtonBackgroundPressed(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                if (color.isValid())
                    overrides.setProperty(StylePropertyNames::stepButtonPressedBackground(), color);
                else
                    overrides.clearProperty(StylePropertyNames::stepButtonPressedBackground());
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

QColor SpinBoxAppearance::stepButtonBackgroundDisabled() const {
    if (const HoverIconButton* button = preferredStepButton()) {
        const QColor color = button->backgroundColor(ButtonState::Disabled);
        return color.isValid() ? color : QColor(Qt::transparent);
    }
    return QColor(Qt::transparent);
}

void SpinBoxAppearance::setStepButtonBackgroundDisabled(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::stepButtonDisabledBackground(),
                                      color.isValid() ? color : QColor(Qt::transparent));
            },
            false);
    }
    recomputeLocalResolvedStyle(!m_owner || !m_owner->isVisible());
}

SurfaceEffects* SpinBoxAppearance::effects() const {
    return m_effects.get();
}

void SpinBoxAppearance::refreshGlassBackdrop() {
    if (m_effects)
        m_effects->refreshGlassBackdrop();
}

void SpinBoxAppearance::refreshInputState(bool immediate) {
    if (!m_owner)
        return;

    const StateSet states = currentStyleStates();
    m_appliedVisualStates = states;
    m_hasAppliedVisualStates = true;
    const bool instant = immediate || !m_owner->isVisible() || m_animationDuration == 0;

    const QColor targetBorder = resolvedBorderColor(states);
    ColorTransitionUtils::setTarget(
        m_borderTransition,
        targetBorder.isValid() ? targetBorder : QColor(Qt::transparent),
        instant);

    const SurfaceFill targetFill = m_resolvedStyle.backgroundFill(states);
    m_backgroundFill.setTargetFill(targetFill, instant);

    const qreal nextActiveBorderWidth = qMax(qreal(0.0), m_resolvedStyle.borderWidth(states, m_defaults.borderWidth));
    if (!qFuzzyCompare(m_activeBorderWidth + 1.0, nextActiveBorderWidth + 1.0)) {
        m_activeBorderWidth = nextActiveBorderWidth;
        m_owner->update();
    }

    updateEditorPalette();
}

void SpinBoxAppearance::updateEditorPalette() {
    syncActiveEditor(false);
    m_paletteSync.sync([this] {
        return InputPaletteSync::resolveFromStyle(
            m_resolvedStyle, currentStyleStates(), m_defaults.normalText, m_defaults.disabledText);
    });
}

void SpinBoxAppearance::updateEditorMargins() {
    syncActiveEditor(false);
    if (!m_editor || !m_owner)
        return;
    const QMargins extra = rendererInsets();
    const bool rtl = m_owner->layoutDirection() == Qt::RightToLeft;
    const int leftMargin = (rtl ? m_trailingControlWidth : 0) + m_contentPadding + extra.left();
    const int rightMargin = (rtl ? 0 : m_trailingControlWidth) + m_contentPadding + extra.right();
    m_editor->setTextMargins(leftMargin, extra.top(), rightMargin, extra.bottom());
}

QSize SpinBoxAppearance::sizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const {
    QLineEdit* activeEditor = currentEditor();
    const QString content = activeEditor ? activeEditor->text() : m_owner->text();
    const int textWidth = content.isEmpty() ? 0 : QFontMetrics(m_owner->font()).horizontalAdvance(content);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const QMargins extra = rendererInsets();
    const int border = m_borderVisible ? qCeil(2.0 * m_borderWidth) : 0;
    const int width = textWidth + 2 * m_contentPadding + m_trailingControlWidth + border
        + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = qMax(baseHint.height(), stepButtonsHeight + margins.top() + margins.bottom())
        + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

QSize SpinBoxAppearance::minimumSizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const {
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const QMargins extra = rendererInsets();
    const int border = m_borderVisible ? qCeil(2.0 * m_borderWidth) : 0;
    const int width = 2 * m_contentPadding + m_trailingControlWidth + border
        + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = qMax(baseHint.height(), stepButtonsHeight + margins.top() + margins.bottom())
        + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

} // namespace animatedwidgets
