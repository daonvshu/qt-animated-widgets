#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/spotlightstyle.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>
#include <QPointer>
#include <QScopeGuard>
#include <QVBoxLayout>
#include <QVector>
#include <QtMath>

#include <array>
#include <functional>
#include <memory>
#include <utility>

namespace animatedwidgets {
namespace {

class CompositeInputStyleUtils final {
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

    static WidgetThemeSpec buildCompositeSpec(const QStringList& typeChain) {
        WidgetThemeSpec spec;
        spec.typeChain = typeChain.isEmpty()
            ? QStringList{QStringLiteral("CompositeInput")}
            : typeChain;
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        spec.semanticBindings = StyleResolverV2::standardInputBindings(spec.typeChain.first());
        spec.derivableProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::dividerColor()
        };
        spec.stateProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::borderWidth(),
            StylePropertyNames::dividerColor()
        };
        spec.autoDerivation = AutoDerivationConfig::forInput();
        return spec;
    }

    // Host-managed properties for the embedded editor: transparent fill across all resolved states
    // and suppression of duplicate frame-level effects without polluting user explicitOverrides().
    static WidgetStyleData buildManagedEditorProperties() {
        WidgetStyleData managed;
        managed.setProperty(StylePropertyNames::backgroundColor(),
                            QVariant::fromValue(SurfaceFill::none()));
        managed.disableEffect(GlassStyle::staticEffectId());
        managed.disableEffect(ShadowStyle::staticEffectId());
        managed.disableEffect(SheenStyle::staticEffectId());
        managed.disableEffect(SpotlightStyle::staticEffectId());
        return managed;
    }
};

struct CompositeInputDefaults {
    SurfaceFill normalBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill focusBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill errorBackground = SurfaceFill::solid(QColor(QStringLiteral("#fff8f8")));
    SurfaceFill disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f3f5f7")));
    QColor normalBorder = QColor(QStringLiteral("#c8cdd5"));
    QColor hoverBorder = QColor(QStringLiteral("#8da3c0"));
    QColor focusBorder = QColor(QStringLiteral("#3478f6"));
    QColor errorBorder = QColor(QStringLiteral("#e5484d"));
    QColor disabledBorder = QColor(QStringLiteral("#d5dae0"));
    qreal borderWidth = 1.0;
    int cornerRadius = 6;
    int animationDuration = 300;
    QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;
};

// Carries a cancellable slot-widget retirement decision through Qt's DeferredDelete loop-level queue
// so nested modal event loops cannot free an old slot widget before its own event handler returns.
class SlotWidgetRetirementRequest final : public QObject {
public:
    using Callback = std::function<void()>;

    SlotWidgetRetirementRequest(QObject* parent, Callback onDeferredDelete)
        : QObject(parent)
        , m_onDeferredDelete(std::move(onDeferredDelete))
    {
    }

    void cancel() {
        m_onDeferredDelete = {};
    }

protected:
    bool event(QEvent* event) override {
        if (event && event->type() == QEvent::DeferredDelete) {
            if (m_onDeferredDelete) {
                QPointer<SlotWidgetRetirementRequest> selfGuard(this);
                auto callback = std::move(m_onDeferredDelete);
                callback();
                if (!selfGuard)
                    return true;
            }
        }
        return QObject::event(event);
    }

private:
    Callback m_onDeferredDelete;
};

} // namespace

struct CompositeInputBase::Private : public IThemeStyleAdapter {
    struct SlotData {
        QWidget* host = nullptr;
        QBoxLayout* layout = nullptr;
        QWidget* divider = nullptr;
        QPointer<QWidget> widget;
        QWidget* trackedRawWidget = nullptr;
        QMetaObject::Connection destroyedConnection;
        quint64 generation = 0;
        int replaceDepth = 0;
    };

    struct PendingSlotRetirement {
        QPointer<QWidget> widget;
        QPointer<QWidget> expectedHost;
        QPointer<SlotWidgetRetirementRequest> request;
        quint64 token = 0;
    };

    explicit Private(CompositeInputBase* owner)
        : m_owner(owner)
        , m_borderTransition(owner)
        , m_dividerTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        opts.onGlassChanged = [owner] {
            if (owner)
                owner->onGlassChanged();
        };
        SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));
    }

    ~Private() override {
        delete m_themeBinding;
        m_themeBinding = nullptr;
    }

    static constexpr size_t slotIndex(Slot slot) {
        return static_cast<size_t>(slot);
    }

    SlotData& slotData(Slot slot) {
        return m_slots[slotIndex(slot)];
    }

    const SlotData& slotData(Slot slot) const {
        return m_slots[slotIndex(slot)];
    }

    bool isWidgetInAnySlot(const QWidget* widget) const {
        if (!widget)
            return false;
        for (const auto& entry : m_slots) {
            if (entry.widget.data() == widget)
                return true;
        }
        return false;
    }

    void cancelAllSlotWidgetRetirements() {
        for (auto& entry : m_pendingSlotRetirements) {
            if (entry.request)
                entry.request->cancel();
        }
        m_pendingSlotRetirements.clear();
    }

    void cancelSlotWidgetRetirement(const QWidget* widget) {
        for (int i = m_pendingSlotRetirements.size() - 1; i >= 0; --i) {
            const auto& entry = m_pendingSlotRetirements.at(i);
            if (!entry.widget || !entry.request || entry.widget.data() == widget) {
                if (entry.request)
                    entry.request->cancel();
                m_pendingSlotRetirements.removeAt(i);
            }
        }
    }

    void scheduleSlotWidgetRetirement(QWidget* widget, QWidget* expectedHost) {
        if (!m_owner || !widget || !expectedHost)
            return;
        if (isWidgetInAnySlot(widget) || widget->parentWidget() != expectedHost)
            return;

        cancelSlotWidgetRetirement(widget);
        const quint64 token = ++m_nextRetirementToken;
        const QPointer<CompositeInputBase> ownerGuard(m_owner);
        const QPointer<QWidget> widgetGuard(widget);
        const QPointer<QWidget> hostGuard(expectedHost);
        auto* request = new SlotWidgetRetirementRequest(m_owner, [this, ownerGuard, widgetGuard, hostGuard, token] {
            if (!ownerGuard)
                return;
            retirePendingSlotWidget(widgetGuard, hostGuard, token);
        });
        m_pendingSlotRetirements.append(
            PendingSlotRetirement{widgetGuard, hostGuard, QPointer<SlotWidgetRetirementRequest>(request), token});
        request->deleteLater();
    }

    void retirePendingSlotWidget(const QPointer<QWidget>& widgetGuard,
                                 const QPointer<QWidget>& hostGuard,
                                 quint64 token) {
        bool found = false;
        for (int i = m_pendingSlotRetirements.size() - 1; i >= 0; --i) {
            const auto& entry = m_pendingSlotRetirements.at(i);
            if (entry.token == token) {
                found = true;
                m_pendingSlotRetirements.removeAt(i);
            } else if (!entry.widget || !entry.request) {
                if (entry.request)
                    entry.request->cancel();
                m_pendingSlotRetirements.removeAt(i);
            }
        }
        if (!found || !widgetGuard || !hostGuard)
            return;
        if (isWidgetInAnySlot(widgetGuard.data()) || widgetGuard->parentWidget() != hostGuard.data())
            return;

        delete widgetGuard.data();
    }

    bool isDividerEnabledForSlot(Slot slot, bool leftToRight) const {
        const auto& data = slotData(slot);
        if (!data.widget || data.widget->isHidden())
            return false;
        switch (slot) {
            case Slot::Leading:
                return leftToRight ? m_drawInputLeftBorder : m_drawInputRightBorder;
            case Slot::Trailing:
                return leftToRight ? m_drawInputRightBorder : m_drawInputLeftBorder;
            case Slot::Top:
                return m_drawInputTopBorder;
            case Slot::Bottom:
                return m_drawInputBottomBorder;
        }
        return false;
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

    void syncAuxiliaryState() override {
        if (!m_owner || !m_editorHooks.paddingSync)
            return;
        const auto paddingSync = m_editorHooks.paddingSync;
        paddingSync();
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

        defaults.style.setProperty(StylePropertyNames::borderWidth(), m_defaults.borderWidth);
        defaults.style.setProperty(StylePropertyNames::cornerRadius(), m_defaults.cornerRadius);
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_defaults.animationDuration);
        defaults.style.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(m_defaults.easingCurve));

        if (m_owner)
            m_owner->captureCompositeThemeDefaults(defaults.style);

        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        return defaults;
    }

    void applyTransitionsConfig(int duration, QEasingCurve::Type curve) {
        const int clamped = qMax(0, duration);
        if (m_animationDuration != clamped) {
            m_animationDuration = clamped;
            m_borderTransition.setDuration(m_animationDuration);
            m_dividerTransition.setDuration(m_animationDuration);
            m_backgroundFill.setAnimationDuration(m_animationDuration);
        }
        if (m_easingCurve != curve) {
            m_easingCurve = curve;
            m_borderTransition.setEasingCurve(m_easingCurve);
            m_dividerTransition.setEasingCurve(m_easingCurve);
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
    }

    bool ensureThemeCurrent(bool immediate = true) const {
        if (!m_themeBinding)
            return true;
        return m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
    }

    void recomputeLocalResolvedStyle(bool immediate = false) {
        if (!m_themeBinding || !m_owner)
            return;

        QPointer<CompositeInputBase> ownerGuard(m_owner);
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;

        bool geometryChanged = false;
        bool visualChanged = false;
        syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, visualChanged);
        const StyleDiffV2 emptyDiff;
        m_owner->applyCompositeThemeStyle(m_resolvedStyle, emptyDiff, geometryChanged, visualChanged);
        if (!ownerGuard)
            return;

        const bool immediateRefresh = immediate || !m_owner->isVisible() || m_animationDuration == 0;
        if (geometryChanged) {
            m_owner->updateFrameMargins();
            if (!ownerGuard)
                return;
            m_owner->updateDividers();
            if (!ownerGuard)
                return;
        }
        if (visualChanged || geometryChanged)
            m_owner->update();
        m_owner->refreshState(immediateRefresh);
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target,
                                          const StyleDiffV2& diff,
                                          const StyleApplyOptions& options,
                                          QString* errorOut) override {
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
                        *applyCtx.errorOut = QStringLiteral("Runtime composite input renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<CompositeInputBase> ownerGuard(m_owner);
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

        QPointer<CompositeInputBase> ownerGuard(m_owner);
        ThemeApplyChanges changes;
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
                syncScalarPropertiesFromStyle(applyCtx.target, changes.geometryChanged, changes.visualChanged);
            }

            m_owner->applyCompositeThemeStyle(applyCtx.target, applyCtx.diff,
                                              changes.geometryChanged, changes.visualChanged);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;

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

        const bool anyApplied = changes.anyApplied();
        const bool immediateRefresh = applyCtx.immediate() || !m_owner->isVisible() || m_animationDuration == 0;
        const bool refreshNeeded = changes.stateRefreshNeeded;
        const bool glassChanged = changes.glassChanged;

        if (changes.geometryChanged) {
            m_owner->updateFrameMargins();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            m_owner->updateDividers();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();
        if (refreshNeeded) {
            m_owner->refreshState(immediateRefresh);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (m_editorHooks.paddingSync) {
            const auto paddingSync = m_editorHooks.paddingSync;
            paddingSync();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (glassChanged) {
            m_owner->onGlassChanged();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            m_owner->update();
        }

        return anyApplied ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    CompositeInputBase* m_owner = nullptr;
    QVBoxLayout* m_layout = nullptr;
    QHBoxLayout* m_middleLayout = nullptr;
    QWidget* m_middleHost = nullptr;
    QWidget* m_editorHost = nullptr;
    QPointer<QWidget> m_editorWidget;
    QMetaObject::Connection m_editorDestroyedConnection;
    ManagedEditorHooks m_editorHooks;
    std::array<SlotData, 4> m_slots;
    QVector<PendingSlotRetirement> m_pendingSlotRetirements;
    quint64 m_nextRetirementToken = 0;

    CompositeInputDefaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;

    ValueTransition m_borderTransition;
    ValueTransition m_dividerTransition;
    bool m_hasExplicitDividerColor = false;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    ThemeBinding* m_themeBinding = nullptr;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;

    qreal m_borderWidth = 1.0;
    qreal m_activeBorderWidth = 1.0;
    int m_horizontalFrameInset = 0;
    int m_cornerRadius = 6;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    bool m_borderVisible = true;
    bool m_drawInputLeftBorder = false;
    bool m_drawInputRightBorder = false;
    bool m_drawInputTopBorder = false;
    bool m_drawInputBottomBorder = false;
    bool m_hasError = false;
    quint64 m_errorEpoch = 0;
    quint64 m_contextChangeSerial = 0;
    quint64 m_refreshSerial = 0;
    bool m_hovered = false;
};

CompositeInputBase::CompositeInputBase(QWidget* parent)
    : CompositeInputBase(InitMode::Standalone, parent)
{
}

CompositeInputBase::CompositeInputBase(InitMode initMode, QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    setAttribute(Qt::WA_Hover, true);
    d->m_layout = new QVBoxLayout(this);
    d->m_layout->setSpacing(0);

    const auto makeHost = [this] {
        auto* host = new QWidget(this);
        auto* layout = new QHBoxLayout(host);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        return host;
    };

    const auto makeDivider = [this] {
        auto* divider = new QWidget(this);
        divider->setAttribute(Qt::WA_TransparentForMouseEvents);
        divider->hide();
        return divider;
    };

    const auto initSlot = [&](Slot slot, bool compactHorizontal) -> Private::SlotData& {
        auto& data = d->slotData(slot);
        data.host = makeHost();
        data.layout = static_cast<QBoxLayout*>(data.host->layout());
        if (compactHorizontal)
            data.host->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        data.host->hide();
        data.divider = makeDivider();
        return data;
    };

    auto& topSlot = initSlot(Slot::Top, false);
    d->m_layout->addWidget(topSlot.host);
    d->m_layout->addWidget(topSlot.divider);

    d->m_middleHost = new QWidget(this);
    d->m_middleLayout = new QHBoxLayout(d->m_middleHost);
    d->m_middleLayout->setContentsMargins(0, 0, 0, 0);
    d->m_middleLayout->setSpacing(0);

    auto& leadingSlot = initSlot(Slot::Leading, true);
    d->m_editorHost = makeHost();
    d->m_editorHost->installEventFilter(this);
    auto& trailingSlot = initSlot(Slot::Trailing, true);

    d->m_middleLayout->addWidget(leadingSlot.host);
    d->m_middleLayout->addWidget(leadingSlot.divider);
    d->m_middleLayout->addWidget(d->m_editorHost);
    d->m_middleLayout->addWidget(trailingSlot.divider);
    d->m_middleLayout->addWidget(trailingSlot.host);
    d->m_layout->addWidget(d->m_middleHost, 1);

    auto& bottomSlot = initSlot(Slot::Bottom, false);
    d->m_layout->addWidget(bottomSlot.divider);
    d->m_layout->addWidget(bottomSlot.host);

    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(d->m_easingCurve);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] {
        update();
        emit currentBorderColorChanged(currentBorderColor());
    });

    ColorTransitionUtils::configure(d->m_dividerTransition);
    d->m_dividerTransition.setDuration(d->m_animationDuration);
    d->m_dividerTransition.setEasingCurve(d->m_easingCurve);
    connect(&d->m_dividerTransition, &ValueTransition::valueChanged, this, [this] { update(); });

    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    d->m_backgroundFill.setEasingCurve(d->m_easingCurve);

    connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* current) {
        if ((old && isAncestorOf(old)) || (current && isAncestorOf(current)))
            refreshState();
    });

    updateFrameMargins();
    updateDividers();

    if (initMode == InitMode::Standalone)
        initializeThemeBinding(QStringList{QStringLiteral("CompositeInput")});
}

CompositeInputBase::~CompositeInputBase() {
    disconnect(qApp, nullptr, this, nullptr);
    d->cancelAllSlotWidgetRetirements();
    if (d->m_editorDestroyedConnection)
        QObject::disconnect(d->m_editorDestroyedConnection);
    for (auto& slot : d->m_slots) {
        if (slot.destroyedConnection)
            QObject::disconnect(slot.destroyedConnection);
        if (slot.widget)
            slot.widget->removeEventFilter(this);
    }
    if (d->m_editorWidget)
        d->m_editorWidget->removeEventFilter(this);
    if (d->m_editorHost)
        d->m_editorHost->removeEventFilter(this);
}

void CompositeInputBase::initializeThemeBinding(const QStringList& typeChain) {
    if (d->m_themeBinding)
        return;

    WidgetThemeSpec spec = CompositeInputStyleUtils::buildCompositeSpec(typeChain);
    const QString primaryType = typeChain.isEmpty() ? QStringLiteral("CompositeInput") : typeChain.first();
    spec.semanticBindings = compositeSemanticBindings(primaryType);
    d->m_themeBinding = new ThemeBinding(this, std::move(spec), d.data());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
    if (!d->m_hasResolvedStyle) {
        d->m_resolvedStyle = d->m_themeBinding->resolveStyleForCurrentOverrides();
        d->m_hasResolvedStyle = true;
    }
    refreshState(true);
}

ThemeBinding* CompositeInputBase::mutableThemeBinding() const {
    return d->m_themeBinding;
}

bool CompositeInputBase::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

void CompositeInputBase::recomputeCompositeResolvedStyle(bool immediate) {
    d->recomputeLocalResolvedStyle(immediate);
}

QVector<SemanticPropertyBinding> CompositeInputBase::compositeSemanticBindings(const QString& widgetType) const {
    QVector<SemanticPropertyBinding> bindings = StyleResolverV2::standardInputBindings(widgetType);
    bindings.append({StylePropertyNames::dividerColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}});
    return bindings;
}

void CompositeInputBase::captureCompositeThemeDefaults(WidgetStyleData&) const {
}

void CompositeInputBase::applyCompositeThemeStyle(const ResolvedStyleV2&, const StyleDiffV2&, bool&, bool&) {
}

void CompositeInputBase::configureManagedEditor(QWidget* editor, ManagedEditorHooks hooks) {
    if (!editor)
        return;

    d->m_editorHooks = std::move(hooks);
    if (ThemeBinding* editorBinding = ThemeBinding::find(editor)) {
        editorBinding->setAnchorWidget(this);
        editorBinding->setHostManagedProperties(CompositeInputStyleUtils::buildManagedEditorProperties(), true);
    }
    setEditorWidget(editor);
}

void CompositeInputBase::setInputRenderer(const RendererPtr& renderer) {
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
    QPointer<CompositeInputBase> selfGuard(this);
    if (previous != inputRenderer()) {
        updateFrameMargins();
        if (!selfGuard)
            return;
        updateDividers();
        if (!selfGuard)
            return;
        update();
    }
    if (selfGuard)
        d->recomputeLocalResolvedStyle(false);
}

CompositeInputBase::RendererPtr CompositeInputBase::inputRenderer() const {
    return d->m_renderer ? d->m_renderer : InputStylePainter::defaultRenderer();
}

void CompositeInputBase::resetInputRenderer() {
    setInputRenderer({});
}

QString CompositeInputBase::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void CompositeInputBase::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* CompositeInputBase::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void CompositeInputBase::setThemeContext(ThemeContext* context) {
    const bool hadTargetContext = (context != nullptr);
    const QPointer<ThemeManager> targetManager(context ? &context->themeManager() : nullptr);
    const quint64 serial = ++d->m_contextChangeSerial;
    QPointer<CompositeInputBase> selfGuard(this);

    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);

    auto resolveValidTarget = [&](ThemeContext*& outContext) -> bool {
        if (!selfGuard || d->m_contextChangeSerial != serial)
            return false;
        if (!hadTargetContext) {
            if (d->m_themeBinding && d->m_themeBinding->explicitContext() != nullptr)
                return false;
            outContext = nullptr;
            return true;
        }
        if (!targetManager)
            return false;
        ThemeContext* liveTarget = &targetManager->context();
        if (d->m_themeBinding && d->m_themeBinding->explicitContext() != liveTarget)
            return false;
        outContext = liveTarget;
        return true;
    };

    ThemeContext* activeTarget = nullptr;
    if (!resolveValidTarget(activeTarget))
        return;

    const QPointer<QWidget> editorGuard = d->m_editorWidget;
    if (!editorGuard)
        return;

    if (d->m_editorHooks.contextSync) {
        const auto contextSync = d->m_editorHooks.contextSync;
        contextSync(activeTarget);
        return;
    }

    if (ThemeBinding* editorBinding = ThemeBinding::find(editorGuard.data()))
        editorBinding->setExplicitContext(activeTarget);
}

const ThemeBinding* CompositeInputBase::themeBinding() const {
    return d->m_themeBinding;
}

const ResolvedStyleV2& CompositeInputBase::resolvedStyle() const {
    return d->m_resolvedStyle;
}

StateSet CompositeInputBase::currentStyleStates() const {
    StateSet states;
    if (!isEnabled())
        states |= StyleState::Disabled;

    bool readOnly = false;
    if (d->m_editorHooks.readOnlyProvider)
        readOnly = d->m_editorHooks.readOnlyProvider();
    else if (d->m_editorWidget)
        readOnly = d->m_editorWidget->property("readOnly").toBool();
    if (readOnly)
        states |= StyleState::ReadOnly;

    if (d->m_hasError)
        states |= StyleState::Error;

    QWidget* focused = QApplication::focusWidget();
    if (hasFocus() || (focused && isAncestorOf(focused)))
        states |= StyleState::Focus;
    if (d->m_hovered)
        states |= StyleState::Hover;
    return ResolvedStyleV2::normalizeStates(states);
}

SurfaceFill CompositeInputBase::resolvedBackgroundFill(StateSet states) const {
    return d->m_resolvedStyle.backgroundFill(states);
}

QColor CompositeInputBase::resolvedBorderColor(StateSet states) const {
    const QColor color = d->m_resolvedStyle.borderColor(states);
    if (color.isValid())
        return color;
    if (states.contains(StyleState::Disabled))
        return d->m_defaults.disabledBorder;
    if (states.contains(StyleState::Error))
        return d->m_defaults.errorBorder;
    if (states.contains(StyleState::Focus))
        return d->m_defaults.focusBorder;
    if (states.contains(StyleState::Hover))
        return d->m_defaults.hoverBorder;
    return d->m_defaults.normalBorder;
}

qreal CompositeInputBase::resolvedBorderWidth(StateSet states) const {
    return qMax(qreal(0.0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
}

QColor CompositeInputBase::resolvedDividerColor(StateSet states) const {
    return d->m_resolvedStyle.dividerColor(states);
}

void CompositeInputBase::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [states, fill](WidgetStyleData& overrides) {
                if (states.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(states, StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
            },
            false);
    }
    d->recomputeLocalResolvedStyle(false);
}

void CompositeInputBase::setBorderColor(StateSet states, const QColor& color) {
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
    d->recomputeLocalResolvedStyle(false);
}

void CompositeInputBase::setDividerColor(StateSet states, const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [states, color](WidgetStyleData& overrides) {
                if (states.isEmpty()) {
                    if (color.isValid())
                        overrides.setProperty(StylePropertyNames::dividerColor(), color);
                    else
                        overrides.clearProperty(StylePropertyNames::dividerColor());
                } else {
                    if (color.isValid())
                        overrides.setStateProperty(states, StylePropertyNames::dividerColor(), color);
                    else
                        overrides.clearStateProperty(states, StylePropertyNames::dividerColor());
                }
            },
            false);
    }
    d->recomputeLocalResolvedStyle(false);
}

void CompositeInputBase::resetThemeOverrides() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void CompositeInputBase::clearBackgroundOverride(StateSet states) {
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

void CompositeInputBase::clearBorderOverride(StateSet states) {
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

void CompositeInputBase::clearDividerColorOverride(StateSet states) {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(StylePropertyNames::dividerColor());
            else
                overrides.clearStateProperty(states, StylePropertyNames::dividerColor());
        },
        true);
}

void CompositeInputBase::clearCornerRadiusOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); },
        true);
}

void CompositeInputBase::clearBorderWidthOverride(StateSet states) {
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

void CompositeInputBase::clearAnimationDurationOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); },
        true);
}

void CompositeInputBase::clearEasingCurveOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); },
        true);
}

void CompositeInputBase::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearRenderer(); },
        true);
}

QWidget* CompositeInputBase::topWidget() const {
    return slotWidget(Slot::Top);
}

QWidget* CompositeInputBase::bottomWidget() const {
    return slotWidget(Slot::Bottom);
}

QWidget* CompositeInputBase::leadingWidget() const {
    return slotWidget(Slot::Leading);
}

QWidget* CompositeInputBase::trailingWidget() const {
    return slotWidget(Slot::Trailing);
}

void CompositeInputBase::setTopWidget(QWidget* widget) {
    setSlotWidget(Slot::Top, widget);
}

void CompositeInputBase::setBottomWidget(QWidget* widget) {
    setSlotWidget(Slot::Bottom, widget);
}

void CompositeInputBase::setLeadingWidget(QWidget* widget) {
    setSlotWidget(Slot::Leading, widget);
}

void CompositeInputBase::setTrailingWidget(QWidget* widget) {
    setSlotWidget(Slot::Trailing, widget);
}

QWidget* CompositeInputBase::slotWidget(Slot slot) const {
    return d->slotData(slot).widget;
}

QWidget* CompositeInputBase::slotHost(Slot slot) const {
    return d->slotData(slot).host;
}

QBoxLayout* CompositeInputBase::slotLayout(Slot slot) const {
    return d->slotData(slot).layout;
}

void CompositeInputBase::setSlotWidget(Slot slot, QWidget* widget) {
    auto& target = d->slotData(slot);
    QPointer<QWidget> previousGuard(target.widget);
    if (widget == previousGuard.data()) {
        if (!widget && target.replaceDepth > 0) {
            const quint64 clearGeneration = ++target.generation;
            QPointer<CompositeInputBase> selfGuard(this);
            target.host->setVisible(false);
            if (!selfGuard || target.generation != clearGeneration)
                return;
            updateDividers();
            if (!selfGuard || target.generation != clearGeneration)
                return;
            updateGeometry();
            if (!selfGuard || target.generation != clearGeneration)
                return;
            refreshState();
        }
        return;
    }

    auto isAllowedSlotWidget = [this, slot](const QWidget* candidate) -> bool {
        if (!candidate)
            return true;
        if (candidate == this || candidate == d->m_editorWidget.data() || candidate == d->m_editorHost
            || candidate == d->m_middleHost || candidate->isAncestorOf(this)) {
            return false;
        }
        for (size_t i = 0; i < d->m_slots.size(); ++i) {
            const auto& entry = d->m_slots[i];
            if (candidate == entry.host || candidate == entry.divider)
                return false;
            if (i != Private::slotIndex(slot) && candidate == entry.widget.data())
                return false;
        }
        return true;
    };

    if (!isAllowedSlotWidget(widget))
        return;

    QPointer<CompositeInputBase> selfGuard(this);
    QPointer<QWidget> widgetGuard(widget);
    const quint64 generation = ++target.generation;
    ++target.replaceDepth;
    const auto restoreReplaceDepth = qScopeGuard([&target, selfGuard] {
        if (selfGuard && target.replaceDepth > 0)
            --target.replaceDepth;
    });

    if (target.destroyedConnection) {
        QObject::disconnect(target.destroyedConnection);
        target.destroyedConnection = {};
    }

    if (previousGuard) {
        previousGuard->removeEventFilter(this);
        target.layout->removeWidget(previousGuard.data());
        target.widget.clear();
        target.trackedRawWidget = nullptr;
        previousGuard->hide();
        if (!selfGuard)
            return;
        if (previousGuard)
            d->scheduleSlotWidgetRetirement(previousGuard.data(), target.host);
        if (target.generation != generation)
            return;
    }

    // Re-validate widgetGuard in case previousGuard->hide() reentrantly moved or reparented it.
    if (widgetGuard && (!isAllowedSlotWidget(widgetGuard.data()) || d->isWidgetInAnySlot(widgetGuard.data())))
        widgetGuard.clear();

    if (widgetGuard) {
        d->cancelSlotWidgetRetirement(widgetGuard.data());
        if (QWidget* currentParent = widgetGuard->parentWidget()) {
            if (QLayout* parentLayout = currentParent->layout())
                parentLayout->removeWidget(widgetGuard.data());
        }
        if (widgetGuard->parentWidget() != target.host) {
            widgetGuard->setParent(target.host);
            if (!selfGuard)
                return;
            if (target.generation != generation) {
                if (widgetGuard && widgetGuard->parentWidget() == target.host
                    && !d->isWidgetInAnySlot(widgetGuard.data())) {
                    widgetGuard->hide();
                    if (!selfGuard)
                        return;
                    if (widgetGuard)
                        d->scheduleSlotWidgetRetirement(widgetGuard.data(), target.host);
                }
                return;
            }
            if (widgetGuard && (widgetGuard->parentWidget() != target.host
                                || !isAllowedSlotWidget(widgetGuard.data())
                                || d->isWidgetInAnySlot(widgetGuard.data()))) {
                widgetGuard.clear();
            }
        }
    }

    if (widgetGuard) {
        target.widget = widgetGuard;
        target.trackedRawWidget = widgetGuard.data();
        widgetGuard->installEventFilter(this);
        QWidget* rawPtr = widgetGuard.data();
        target.destroyedConnection = connect(widgetGuard.data(), &QObject::destroyed, this, [this, slot, rawPtr] {
            auto& slotRef = d->slotData(slot);
            if (slotRef.trackedRawWidget != rawPtr)
                return;
            const quint64 destroyGeneration = ++slotRef.generation;
            slotRef.trackedRawWidget = nullptr;
            slotRef.widget.clear();
            slotRef.destroyedConnection = {};
            QPointer<CompositeInputBase> guard(this);
            slotRef.host->hide();
            if (!guard || slotRef.generation != destroyGeneration)
                return;
            updateDividers();
            if (!guard || slotRef.generation != destroyGeneration)
                return;
            updateGeometry();
            if (!guard || slotRef.generation != destroyGeneration)
                return;
            refreshState();
        });
        target.layout->addWidget(widgetGuard.data());
        if (!selfGuard || target.generation != generation)
            return;
        if (widgetGuard) {
            widgetGuard->show();
            if (!selfGuard || target.generation != generation)
                return;
        }
    }

    target.host->setVisible(target.widget && !target.widget->isHidden());
    if (!selfGuard || target.generation != generation)
        return;
    updateDividers();
    if (!selfGuard || target.generation != generation)
        return;
    updateGeometry();
    if (!selfGuard || target.generation != generation)
        return;
    refreshState();
}

void CompositeInputBase::setEditorWidget(QWidget* editor) {
    if (!editor || d->m_editorWidget)
        return;
    d->m_editorWidget = editor;
    editor->setParent(d->m_editorHost);
    d->m_editorHost->layout()->addWidget(editor);
    editor->installEventFilter(this);
    if (d->m_editorDestroyedConnection)
        QObject::disconnect(d->m_editorDestroyedConnection);
    QWidget* rawEditor = editor;
    d->m_editorDestroyedConnection = connect(editor, &QObject::destroyed, this, [this, rawEditor] {
        if (d->m_editorWidget && d->m_editorWidget.data() != rawEditor)
            return;
        d->m_editorDestroyedConnection = {};
        d->m_editorWidget.clear();
        QPointer<CompositeInputBase> selfGuard(this);
        updateGeometry();
        if (!selfGuard)
            return;
        refreshState();
    });
    if (ThemeBinding* editorBinding = ThemeBinding::find(editor))
        editorBinding->setAnchorWidget(this);
    updateGeometry();
}

void CompositeInputBase::setSlotMargins(const QMargins& top, const QMargins& bottom) {
    auto* topLayout = d->slotData(Slot::Top).layout;
    auto* bottomLayout = d->slotData(Slot::Bottom).layout;
    if (topLayout->contentsMargins() == top && bottomLayout->contentsMargins() == bottom)
        return;
    topLayout->setContentsMargins(top);
    bottomLayout->setContentsMargins(bottom);
    updateGeometry();
}

void CompositeInputBase::setHorizontalFrameInset(int extra) {
    d->m_horizontalFrameInset = qMax(0, extra);
    updateFrameMargins();
}

bool CompositeInputBase::hasError() const {
    return d->m_hasError;
}

void CompositeInputBase::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    const quint64 epoch = ++d->m_errorEpoch;
    QPointer<CompositeInputBase> selfGuard(this);
    refreshState();
    if (!selfGuard || d->m_errorEpoch != epoch || d->m_hasError != error)
        return;
    emit hasErrorChanged(error);
}

QColor CompositeInputBase::borderNormal() const {
    return resolvedBorderColor({});
}

void CompositeInputBase::setBorderNormal(const QColor& color) {
    setBorderColor({}, color);
}

QColor CompositeInputBase::borderHover() const {
    return resolvedBorderColor(StateSet(StyleState::Hover));
}

void CompositeInputBase::setBorderHover(const QColor& color) {
    setBorderColor(StateSet(StyleState::Hover), color);
}

QColor CompositeInputBase::borderFocus() const {
    return resolvedBorderColor(StateSet(StyleState::Focus));
}

void CompositeInputBase::setBorderFocus(const QColor& color) {
    setBorderColor(StateSet(StyleState::Focus), color);
}

QColor CompositeInputBase::borderError() const {
    return resolvedBorderColor(StateSet(StyleState::Error));
}

void CompositeInputBase::setBorderError(const QColor& color) {
    setBorderColor(StateSet(StyleState::Error), color);
}

QColor CompositeInputBase::borderDisabled() const {
    return resolvedBorderColor(StateSet(StyleState::Disabled));
}

void CompositeInputBase::setBorderDisabled(const QColor& color) {
    setBorderColor(StateSet(StyleState::Disabled), color);
}

QColor CompositeInputBase::currentBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor CompositeInputBase::dividerColor() const {
    return resolvedDividerColor({});
}

void CompositeInputBase::setDividerColor(const QColor& color) {
    setDividerColor(StateSet{}, color);
}

QString CompositeInputBase::backgroundNormal() const {
    return resolvedBackgroundFill({}).toCssString();
}

void CompositeInputBase::setBackgroundNormal(const QString& css) {
    setBackgroundFill({}, SurfaceFill::fromCssString(css));
}

void CompositeInputBase::setBackgroundNormal(const QColor& color) {
    setBackgroundFill({}, WidgetStyleData::encodeFillColor(color).value<SurfaceFill>());
}

void CompositeInputBase::setBackgroundNormal(const SurfaceFill& fill) {
    setBackgroundFill({}, fill);
}

QString CompositeInputBase::backgroundHover() const {
    return resolvedBackgroundFill(StateSet(StyleState::Hover)).toCssString();
}

void CompositeInputBase::setBackgroundHover(const QString& css) {
    setBackgroundFill(StateSet(StyleState::Hover), SurfaceFill::fromCssString(css));
}

void CompositeInputBase::setBackgroundHover(const QColor& color) {
    setBackgroundFill(StateSet(StyleState::Hover), WidgetStyleData::encodeFillColor(color).value<SurfaceFill>());
}

void CompositeInputBase::setBackgroundHover(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Hover), fill);
}

QString CompositeInputBase::backgroundFocus() const {
    return resolvedBackgroundFill(StateSet(StyleState::Focus)).toCssString();
}

void CompositeInputBase::setBackgroundFocus(const QString& css) {
    setBackgroundFill(StateSet(StyleState::Focus), SurfaceFill::fromCssString(css));
}

void CompositeInputBase::setBackgroundFocus(const QColor& color) {
    setBackgroundFill(StateSet(StyleState::Focus), WidgetStyleData::encodeFillColor(color).value<SurfaceFill>());
}

void CompositeInputBase::setBackgroundFocus(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Focus), fill);
}

QString CompositeInputBase::backgroundError() const {
    return resolvedBackgroundFill(StateSet(StyleState::Error)).toCssString();
}

void CompositeInputBase::setBackgroundError(const QString& css) {
    setBackgroundFill(StateSet(StyleState::Error), SurfaceFill::fromCssString(css));
}

void CompositeInputBase::setBackgroundError(const QColor& color) {
    setBackgroundFill(StateSet(StyleState::Error), WidgetStyleData::encodeFillColor(color).value<SurfaceFill>());
}

void CompositeInputBase::setBackgroundError(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Error), fill);
}

QString CompositeInputBase::backgroundDisabled() const {
    return resolvedBackgroundFill(StateSet(StyleState::Disabled)).toCssString();
}

void CompositeInputBase::setBackgroundDisabled(const QString& css) {
    setBackgroundFill(StateSet(StyleState::Disabled), SurfaceFill::fromCssString(css));
}

void CompositeInputBase::setBackgroundDisabled(const QColor& color) {
    setBackgroundFill(StateSet(StyleState::Disabled), WidgetStyleData::encodeFillColor(color).value<SurfaceFill>());
}

void CompositeInputBase::setBackgroundDisabled(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Disabled), fill);
}

qreal CompositeInputBase::borderWidth() const {
    return d->m_borderWidth;
}

void CompositeInputBase::setBorderWidth(qreal width) {
    const qreal clamped = qMax(qreal(0.0), width);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderWidth(), clamped);
            },
            false);
    }
    d->m_borderWidth = clamped;
    d->m_activeBorderWidth = clamped;
    QPointer<CompositeInputBase> selfGuard(this);
    updateFrameMargins();
    if (!selfGuard)
        return;
    updateDividers();
    if (!selfGuard)
        return;
    update();
    d->recomputeLocalResolvedStyle(false);
}

bool CompositeInputBase::isBorderVisible() const {
    return d->m_borderVisible;
}

void CompositeInputBase::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    QPointer<CompositeInputBase> selfGuard(this);
    updateFrameMargins();
    if (!selfGuard)
        return;
    updateDividers();
    if (!selfGuard)
        return;
    update();
}

int CompositeInputBase::cornerRadius() const {
    return d->m_cornerRadius;
}

void CompositeInputBase::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::cornerRadius(), clamped);
            },
            false);
    }
    d->m_cornerRadius = clamped;
    QPointer<CompositeInputBase> selfGuard(this);
    updateFrameMargins();
    if (!selfGuard)
        return;
    update();
    d->recomputeLocalResolvedStyle(false);
}

bool CompositeInputBase::drawInputLeftBorder() const {
    return d->m_drawInputLeftBorder;
}

void CompositeInputBase::setDrawInputLeftBorder(bool draw) {
    if (d->m_drawInputLeftBorder == draw)
        return;
    d->m_drawInputLeftBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputRightBorder() const {
    return d->m_drawInputRightBorder;
}

void CompositeInputBase::setDrawInputRightBorder(bool draw) {
    if (d->m_drawInputRightBorder == draw)
        return;
    d->m_drawInputRightBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputTopBorder() const {
    return d->m_drawInputTopBorder;
}

void CompositeInputBase::setDrawInputTopBorder(bool draw) {
    if (d->m_drawInputTopBorder == draw)
        return;
    d->m_drawInputTopBorder = draw;
    updateDividers();
}

bool CompositeInputBase::drawInputBottomBorder() const {
    return d->m_drawInputBottomBorder;
}

void CompositeInputBase::setDrawInputBottomBorder(bool draw) {
    if (d->m_drawInputBottomBorder == draw)
        return;
    d->m_drawInputBottomBorder = draw;
    updateDividers();
}

int CompositeInputBase::spacing() const {
    return d->m_layout->spacing();
}

void CompositeInputBase::setSpacing(int spacing) {
    const int value = qMax(0, spacing);
    d->m_layout->setSpacing(value);
    d->m_middleLayout->setSpacing(value);
}

int CompositeInputBase::animationDuration() const {
    return d->m_animationDuration;
}

void CompositeInputBase::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::animationDuration(), clamped);
            },
            false);
    }
    d->applyTransitionsConfig(clamped, d->m_easingCurve);
    d->recomputeLocalResolvedStyle(clamped == 0);
}

QEasingCurve::Type CompositeInputBase::easingCurve() const {
    return d->m_easingCurve;
}

void CompositeInputBase::setEasingCurve(QEasingCurve::Type curve) {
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

SurfaceEffects* CompositeInputBase::effects() const {
    return d->m_effects.get();
}

QSize CompositeInputBase::sizeHint() const {
    if (!d->ensureThemeCurrent(true))
        return {};
    return QWidget::sizeHint();
}

QSize CompositeInputBase::minimumSizeHint() const {
    if (!d->ensureThemeCurrent(true))
        return {};
    return QWidget::minimumSizeHint();
}

void CompositeInputBase::onGlassChanged() {
}

void CompositeInputBase::refreshState(bool immediate) {
    const quint64 serial = ++d->m_refreshSerial;
    const StateSet states = currentStyleStates();
    d->m_appliedVisualStates = states;
    d->m_hasAppliedVisualStates = true;
    const bool instant = immediate || !isVisible() || d->m_animationDuration == 0;

    QPointer<CompositeInputBase> selfGuard(this);
    const QColor targetBorder = resolvedBorderColor(states);
    ColorTransitionUtils::setTarget(
        d->m_borderTransition,
        targetBorder.isValid() ? targetBorder : QColor(Qt::transparent),
        instant);
    if (!selfGuard || d->m_refreshSerial != serial)
        return;

    const QColor targetDivider = resolvedDividerColor(states);
    if (targetDivider.isValid()) {
        if (!d->m_hasExplicitDividerColor && !instant) {
            ColorTransitionUtils::setTarget(d->m_dividerTransition, currentBorderColor(), true);
            if (!selfGuard || d->m_refreshSerial != serial)
                return;
        }
        d->m_hasExplicitDividerColor = true;
        ColorTransitionUtils::setTarget(d->m_dividerTransition, targetDivider, instant);
        if (!selfGuard || d->m_refreshSerial != serial)
            return;
    } else if (d->m_hasExplicitDividerColor) {
        d->m_hasExplicitDividerColor = false;
        update();
    }

    const SurfaceFill targetFill = d->m_resolvedStyle.backgroundFill(states);
    d->m_backgroundFill.setTargetFill(targetFill, instant);
    if (!selfGuard || d->m_refreshSerial != serial)
        return;

    const qreal nextActiveBorderWidth = qMax(qreal(0.0), d->m_resolvedStyle.borderWidth(states, d->m_defaults.borderWidth));
    if (!qFuzzyCompare(d->m_activeBorderWidth + 1.0, nextActiveBorderWidth + 1.0)) {
        d->m_activeBorderWidth = nextActiveBorderWidth;
        update();
    }
}

void CompositeInputBase::updateFrameMargins() {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    const QMargins extra = InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));

    const int frame = d->m_borderVisible ? qCeil(d->m_borderWidth) : 0;
    const QMargins styled = WidgetMarginUtils::styleMargins(*this);
    d->m_layout->setContentsMargins(frame + d->m_horizontalFrameInset + styled.left() + extra.left(),
                                    frame + styled.top() + extra.top(),
                                    frame + d->m_horizontalFrameInset + styled.right() + extra.right(),
                                    frame + styled.bottom() + extra.bottom());
    updateGeometry();
}

void CompositeInputBase::updateDividers() {
    // Keep layout spacer allocation bound to the stable base borderWidth so state-only
    // borderWidth changes (e.g. Focus borderWidth > 0 when base borderWidth == 0) never cause layout jumps.
    const bool reserveLayoutSpace = d->m_borderVisible && d->m_borderWidth > 0.0;
    const int dividerExtent = reserveLayoutSpace ? qMax(1, qCeil(d->m_borderWidth)) : 0;
    const bool leftToRight = layoutDirection() == Qt::LeftToRight;
    auto& leading = d->slotData(Slot::Leading);
    auto& trailing = d->slotData(Slot::Trailing);
    auto& top = d->slotData(Slot::Top);
    auto& bottom = d->slotData(Slot::Bottom);

    leading.divider->setFixedWidth(dividerExtent);
    trailing.divider->setFixedWidth(dividerExtent);
    top.divider->setFixedHeight(dividerExtent);
    bottom.divider->setFixedHeight(dividerExtent);

    leading.divider->setVisible(reserveLayoutSpace && d->isDividerEnabledForSlot(Slot::Leading, leftToRight));
    trailing.divider->setVisible(reserveLayoutSpace && d->isDividerEnabledForSlot(Slot::Trailing, leftToRight));
    top.divider->setVisible(reserveLayoutSpace && d->isDividerEnabledForSlot(Slot::Top, leftToRight));
    bottom.divider->setVisible(reserveLayoutSpace && d->isDividerEnabledForSlot(Slot::Bottom, leftToRight));

    updateGeometry();
    update();
}

bool CompositeInputBase::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    if (eventType == QEvent::Enter)
        d->m_hovered = true;
    if (eventType == QEvent::Leave)
        d->m_hovered = false;

    QPointer<CompositeInputBase> selfGuard(this);
    const bool handled = QWidget::event(event);
    if (!selfGuard)
        return handled;

    switch (eventType) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshState();
            break;
        case QEvent::Show:
            if (!d->m_hasAppliedVisualStates || d->m_appliedVisualStates != currentStyleStates())
                refreshState();
            break;
        case QEvent::ParentChange:
            if (d->m_themeBinding)
                ThemeManager::notifySubtreeTopologyChanged(this);
            break;
        case QEvent::LayoutDirectionChange:
            updateFrameMargins();
            if (!selfGuard)
                return handled;
            updateDividers();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            updateFrameMargins();
            if (!selfGuard)
                return handled;
            updateDividers();
            if (!selfGuard)
                return handled;
            refreshState();
            break;
        default:
            break;
    }
    return handled;
}

bool CompositeInputBase::eventFilter(QObject* watched, QEvent* event) {
    if (!event)
        return QWidget::eventFilter(watched, event);

    if (watched == d->m_editorWidget.data()) {
        switch (event->type()) {
            case QEvent::ReadOnlyChange:
            case QEvent::FocusIn:
            case QEvent::FocusOut: {
                QPointer<CompositeInputBase> selfGuard(this);
                QPointer<QObject> watchedGuard(watched);
                refreshState();
                if (!watchedGuard)
                    return true;
                if (!selfGuard)
                    return false;
                break;
            }
            case QEvent::LayoutRequest:
            case QEvent::StyleChange:
                if (d->m_editorHooks.paddingSync) {
                    QPointer<CompositeInputBase> selfGuard(this);
                    QPointer<QObject> watchedGuard(watched);
                    const auto paddingSync = d->m_editorHooks.paddingSync;
                    paddingSync();
                    if (!watchedGuard)
                        return true;
                    if (!selfGuard)
                        return false;
                }
                break;
            default:
                break;
        }
        return QWidget::eventFilter(watched, event);
    }

    if (watched == d->m_editorHost && event->type() == QEvent::LayoutRequest) {
        if (d->m_editorHooks.paddingSync) {
            QPointer<CompositeInputBase> selfGuard(this);
            QPointer<QObject> watchedGuard(watched);
            const auto paddingSync = d->m_editorHooks.paddingSync;
            paddingSync();
            if (!watchedGuard)
                return true;
            if (!selfGuard)
                return false;
        }
        return QWidget::eventFilter(watched, event);
    }

    if (event->type() == QEvent::ShowToParent || event->type() == QEvent::HideToParent) {
        for (auto& slot : d->m_slots) {
            if (watched == slot.widget.data()) {
                QPointer<CompositeInputBase> selfGuard(this);
                QPointer<QObject> watchedGuard(watched);
                const bool shown = (event->type() == QEvent::ShowToParent);
                slot.host->setVisible(shown);
                if (!watchedGuard)
                    return true;
                if (!selfGuard)
                    return false;
                updateDividers();
                if (!watchedGuard)
                    return true;
                if (!selfGuard)
                    return false;
                updateGeometry();
                if (!watchedGuard)
                    return true;
                if (!selfGuard)
                    return false;
                break;
            }
        }
    }

    return QWidget::eventFilter(watched, event);
}

void CompositeInputBase::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::Composite;
    option.borderWidth = d->m_borderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_horizontalFrameInset;
    option.direction = layoutDirection();
}

void CompositeInputBase::initPaintOption(InputPaintOption& option) const {
    option.rect = rect();
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.states = currentStyleStates();
    option.state = CompositeInputStyleUtils::toLegacyInputState(option.states);
    option.borderWidth = d->m_activeBorderWidth;
    option.surface.border = currentBorderColor();
    option.surface.divider = d->m_hasExplicitDividerColor
        ? d->m_dividerTransition.current().value<QColor>()
        : QColor();
    option.surface.drawBorder = d->m_borderVisible && d->m_activeBorderWidth > 0.0;

    if (!option.surface.drawBorder)
        return;

    const auto widgetRect = [this](const QWidget* widget) -> QRectF {
        if (!widget)
            return {};
        return QRectF(widget->mapTo(this, QPoint(0, 0)), QSizeF(widget->size()));
    };

    const bool leftToRight = layoutDirection() == Qt::LeftToRight;
    const QRectF editorHostRect = widgetRect(d->m_editorHost);
    const QRectF middleHostRect = widgetRect(d->m_middleHost);

    const std::array<std::pair<Slot, CompositeDividerSlot>, 4> slotPairs = {{
        {Slot::Leading, CompositeDividerSlot::Leading},
        {Slot::Trailing, CompositeDividerSlot::Trailing},
        {Slot::Top, CompositeDividerSlot::Top},
        {Slot::Bottom, CompositeDividerSlot::Bottom}
    }};

    for (const auto& [slot, dividerSlot] : slotPairs) {
        if (!d->isDividerEnabledForSlot(slot, leftToRight))
            continue;
        const auto& data = d->slotData(slot);
        CompositeDividerRects rects;
        rects.spacerRect = widgetRect(data.divider);
        rects.spacerVisible = data.divider && !data.divider->isHidden();
        rects.slotHostRect = widgetRect(data.host);
        rects.editorHostRect = editorHostRect;
        rects.middleHostRect = middleHostRect;
        rects.leftToRight = leftToRight;
        if (const auto line = InputStylePainter::compositeDividerLine(dividerSlot, rects))
            option.dividers.append(*line);
    }
}

void CompositeInputBase::paintEvent(QPaintEvent*) {
    const auto renderer = inputRenderer();
    InputPaintOption option;
    initLayoutOption(option);
    option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const InputPaintResources resources{*this, *d->m_pipeline, d->m_backgroundFill};
    InputStylePainter::draw(painter, option, *renderer, resources);
}

QColor CompositeInputBase::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

} // namespace animatedwidgets
