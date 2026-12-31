#include "animatedwidgets/inputs/internal/multilineinputappearance.h"

#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/scrollbars/overlayscrollbar.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPointer>
#include <QStyle>
#include <QTimer>
#include <QtMath>

#include <utility>

namespace animatedwidgets {
namespace {

class MultilineStateMapUtils final {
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

    static WidgetThemeSpec buildMultilineSpec(const QStringList& typeChain) {
        WidgetThemeSpec spec;
        spec.typeChain = typeChain;
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        const QString primaryType = typeChain.isEmpty() ? QStringLiteral("MultilineInput") : typeChain.first();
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
};

} // namespace

class MultilineInputAppearance::ViewportEventWatcher final : public QObject {
public:
    explicit ViewportEventWatcher(MultilineInputAppearance* owner)
        : m_appearance(owner)
    {
    }

    bool eventFilter(QObject* watched, QEvent* event) override {
        if (!m_appearance || !event)
            return false;

        if (watched == m_appearance->m_observedViewport.data()) {
            switch (event->type()) {
                case QEvent::PaletteChange:
                    if (!m_appearance->m_paletteSync.isUpdating())
                        m_appearance->updateTextPalette();
                    break;
                case QEvent::FocusIn:
                case QEvent::FocusOut:
                    m_appearance->refreshInputState();
                    break;
                default:
                    break;
            }
        }
        return false;
    }

private:
    MultilineInputAppearance* m_appearance = nullptr;
};

MultilineInputAppearance::MultilineInputAppearance(QAbstractScrollArea* owner,
                                                   QStringList typeChain,
                                                   std::function<bool()> isReadOnly,
                                                   std::function<void(const QMargins&)> applyMargin)
    : m_owner(owner)
    , m_typeChain(std::move(typeChain))
    , m_isReadOnly(std::move(isReadOnly))
    , m_applyMargin(std::move(applyMargin))
    , m_paletteSync(owner, InputPaletteSync::TargetMode::PrimaryAndSecondary,
                    [this]() -> QWidget* { return m_owner ? m_owner->viewport() : nullptr; })
    , m_backgroundFill(owner, [this] { updateVisuals(); })
    , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    , m_viewportWatcher(std::make_unique<ViewportEventWatcher>(this))
{
    SurfaceEffectsBridge::Options opts;
    opts.effectSync = &m_effectSync;
    opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
    opts.onGlassChanged = [this] { onThemeGlassChanged(); };
    SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));

    QObject::connect(m_pipeline.get(), &SurfacePipeline::updated, &m_connections, [this] {
        updateVisuals();
    });
}

MultilineInputAppearance::~MultilineInputAppearance() {
    if (m_observedViewport && m_viewportWatcher)
        m_observedViewport->removeEventFilter(m_viewportWatcher.get());
    delete m_themeBinding;
    m_themeBinding = nullptr;
}

void MultilineInputAppearance::initialize() {
    m_owner->setFrameShape(QFrame::NoFrame);
    m_owner->setAttribute(Qt::WA_Hover, true);
    QSizePolicy policy = m_owner->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    policy.setVerticalPolicy(QSizePolicy::Preferred);
    m_owner->setSizePolicy(policy);
    m_owner->setAutoFillBackground(false);
    attachViewport(m_owner->viewport());

    initializeScrollBars();
    updateContentMargins();
    ColorTransitionUtils::configure(m_borderTransition);
    m_borderTransition.setDuration(m_animationDuration);
    m_borderTransition.setEasingCurve(m_easingCurve);
    QObject::connect(&m_borderTransition, &ValueTransition::valueChanged, &m_connections, [this] {
        updateVisuals();
    });
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    m_backgroundFill.setEasingCurve(m_easingCurve);

    m_themeBinding = new ThemeBinding(m_owner, MultilineStateMapUtils::buildMultilineSpec(m_typeChain), this);
    SurfaceEffectsBridge::setThemeBinding(m_effects.get(), m_themeBinding);
    if (!m_hasResolvedStyle) {
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;
    }
    refreshInputState(true);
}

bool MultilineInputAppearance::ensureThemeCurrent(bool immediate) const {
    if (!m_themeBinding)
        return true;
    return m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
}

const EffectRegistry& MultilineInputAppearance::effectRegistry() const {
    ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
        ? m_themeBinding->context()
        : &ThemeContext::defaultContext();
    return ctx->effectRegistry();
}

quint64 MultilineInputAppearance::pipelineTopologyVersion() const {
    return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
}

bool MultilineInputAppearance::hasActiveGlass() const {
    return m_pipeline && m_pipeline->isGlassEnabled();
}

void MultilineInputAppearance::updateVisuals() {
    if (!m_owner)
        return;
    m_owner->update();
    if (QWidget* viewport = m_owner->viewport())
        viewport->update();
}

void MultilineInputAppearance::attachViewport(QWidget* viewport) {
    if (m_observedViewport.data() == viewport)
        return;
    if (m_observedViewport && m_viewportWatcher)
        m_observedViewport->removeEventFilter(m_viewportWatcher.get());
    m_observedViewport = viewport;
    if (m_observedViewport) {
        m_observedViewport->setAutoFillBackground(false);
        m_observedViewport->setAttribute(Qt::WA_OpaquePaintEvent, false);
        if (m_viewportWatcher)
            m_observedViewport->installEventFilter(m_viewportWatcher.get());
    }
}

void MultilineInputAppearance::handleViewportChanged(QWidget* viewport) {
    if (!m_owner)
        return;

    QWidget* activeViewport = viewport ? viewport : m_owner->viewport();
    attachViewport(activeViewport);
    if (!m_themeBinding)
        return;

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    updateContentMargins();
    if (!ownerGuard)
        return;
    refreshInputState(true);
    if (!ownerGuard)
        return;
    if (auto* overlay = OverlayScrollBar::find(*m_owner)) {
        overlay->updateGeometry();
        if (!ownerGuard)
            return;
    }
    updateVisuals();
}

void MultilineInputAppearance::onThemeGlassChanged() {
    updateVisuals();
}

ThemeWidgetDefaults MultilineInputAppearance::captureThemeDefaults() const {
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
    return defaults;
}

void MultilineInputAppearance::applyTransitionsConfig(int duration, QEasingCurve::Type curve) {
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

void MultilineInputAppearance::setContentPaddingChangedCallback(std::function<void(int)> callback) {
    m_onContentPaddingChanged = std::move(callback);
}

void MultilineInputAppearance::notifyContentPaddingChanged(const QPointer<QAbstractScrollArea>& ownerGuard,
                                                           quint64 paddingEpoch,
                                                           int padding) {
    if (!ownerGuard || !m_onContentPaddingChanged)
        return;
    if (m_contentPaddingEpoch != paddingEpoch || m_contentPadding != padding)
        return;
    const auto callback = m_onContentPaddingChanged;
    callback(padding);
}

void MultilineInputAppearance::syncScalarPropertiesFromStyle(const ResolvedStyleV2& style,
                                                             bool& geometryChanged,
                                                             bool& scrollBarLayoutChanged,
                                                             bool& visualChanged,
                                                             bool& paddingChanged) {
    const int nextDuration = qMax(0, style.animationDuration(m_defaults.animationDuration));
    const QEasingCurve::Type nextCurve = style.easingCurve(m_defaults.easingCurve);
    applyTransitionsConfig(nextDuration, nextCurve);

    const int nextRadius = qMax(0, style.cornerRadius(m_defaults.cornerRadius));
    if (m_cornerRadius != nextRadius) {
        m_cornerRadius = nextRadius;
        geometryChanged = true;
        scrollBarLayoutChanged = true;
        visualChanged = true;
    }

    const qreal nextBorderWidth = qMax(qreal(0.0), style.borderWidth({}, m_defaults.borderWidth));
    if (!qFuzzyCompare(m_borderWidth + 1.0, nextBorderWidth + 1.0)) {
        m_borderWidth = nextBorderWidth;
        geometryChanged = true;
        scrollBarLayoutChanged = true;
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

void MultilineInputAppearance::recomputeLocalResolvedStyle(bool immediate) {
    if (!m_themeBinding || !m_owner)
        return;

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
    m_hasResolvedStyle = true;

    bool geometryChanged = false;
    bool scrollBarLayoutChanged = false;
    bool visualChanged = false;
    bool paddingChanged = false;
    syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, scrollBarLayoutChanged, visualChanged, paddingChanged);
    const quint64 paddingEpoch = m_contentPaddingEpoch;
    const int notifiedPadding = m_contentPadding;

    const bool immediateRefresh = immediate || !m_owner->isVisible() || m_animationDuration == 0;
    if (geometryChanged) {
        updateContentMargins();
        if (!ownerGuard)
            return;
        if (scrollBarLayoutChanged) {
            updateScrollBarStyles();
            if (!ownerGuard)
                return;
        }
        m_owner->updateGeometry();
    }
    if (visualChanged || geometryChanged)
        updateVisuals();
    refreshInputState(immediateRefresh);
    if (paddingChanged)
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, notifiedPadding);
}

AdapterApplyResult MultilineInputAppearance::applyResolvedStyle(const ResolvedStyleV2& target,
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
                    *applyCtx.errorOut = QStringLiteral("Runtime multiline input renderer handle is no longer available");
                return AdapterApplyResult::PrecheckFailed;
            }
        } else {
            ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
            QPointer<QAbstractScrollArea> ownerGuard(m_owner);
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

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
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
            syncScalarPropertiesFromStyle(
                applyCtx.target, changes.geometryChanged, changes.scrollBarLayoutChanged,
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

    const bool anyApplied = changes.anyApplied();
    const bool immediateRefresh = applyCtx.immediate() || !m_owner->isVisible() || m_animationDuration == 0;
    const bool refreshNeeded = changes.stateRefreshNeeded;
    const bool glassChanged = changes.glassChanged;
    const bool scrollBarLayoutChanged = changes.scrollBarLayoutChanged;

    if (changes.geometryChanged) {
        updateContentMargins();
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
        if (scrollBarLayoutChanged) {
            updateScrollBarStyles();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        m_owner->updateGeometry();
    }
    if (changes.visualChanged || changes.geometryChanged)
        updateVisuals();
    if (refreshNeeded) {
        refreshInputState(immediateRefresh);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
    }
    if (glassChanged) {
        onThemeGlassChanged();
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
    }
    if (paddingChanged) {
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, notifiedPadding);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
    }

    return anyApplied ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
}

void MultilineInputAppearance::refreshScrollBarContextBindings() {
    if (!m_owner)
        return;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar)) {
            if (ThemeBinding* binding = ThemeBinding::find(scrollBar)) {
                binding->markLocalDirty();
                binding->refreshContextBinding();
                if (scrollBar->isVisible())
                    binding->syncNow(true);
            }
            if (!ownerGuard)
                return;
        }
    }
    syncHiddenScrollBarTheme(false);
}

void MultilineInputAppearance::initializeScrollBars() {
    // QPlainTextEdit connects page actions directly to its original vertical scrollbar.
    if (!qobject_cast<QPlainTextEdit*>(m_owner))
        m_owner->setVerticalScrollBar(new ScrollBar(Qt::Vertical, m_owner));

    m_owner->setHorizontalScrollBar(new ScrollBar(Qt::Horizontal, m_owner));

    // Qt lays out the scrollbar containers outside the viewport margins.
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar)) {
            scrollBar->setManagedByMultilineInput();
            if (ThemeBinding* barBinding = ThemeBinding::find(scrollBar))
                barBinding->setAnchorWidget(m_owner);
            QObject::connect(scrollBar, &ScrollBar::scrollBarStyleChanged, &m_connections, [this] { updateScrollBarStyles(); });
        }

        auto* container = bar->parentWidget();
        if (container && container != m_owner && container != m_owner->viewport())
            makeScrollSurfaceTransparent(container);
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::updateScrollBarStyles() {
    if (!m_owner)
        return;
    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    bool extentChanged = false;
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (!bar)
            continue;
        const auto* scrollBar = qobject_cast<ScrollBar*>(bar);
        // The native vertical bar in QPlainTextEdit shares the theme of the custom horizontal bar.
        if (!scrollBar && bar->orientation() == Qt::Vertical)
            scrollBar = horizontal;

        const ScrollBarAppearance& style = scrollBar ? scrollBar->scrollBarStyle() : m_scrollBarStyle;
        const Qt::Orientation orientation = bar->orientation();
        const QSize oldSizeHint = bar->sizeHint();
        ScrollBar::applyStyleSheet(*bar, fitScrollBarStyle(style, orientation));
        const QSize newSizeHint = bar->sizeHint();
        extentChanged |= orientation == Qt::Vertical
            ? oldSizeHint.width() != newSizeHint.width()
            : oldSizeHint.height() != newSizeHint.height();
    }

    if (extentChanged)
        QCoreApplication::postEvent(m_owner, new QEvent(QEvent::LayoutRequest));
}

void MultilineInputAppearance::syncHiddenScrollBarTheme(bool repolish) {
    if (!m_owner || qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    if (!horizontal)
        return;

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    QPointer<ScrollBar> barGuard(horizontal);
    ThemeBinding::ensureCurrent(horizontal, m_owner, true);
    if (!ownerGuard || !barGuard)
        return;

    if (repolish && !horizontal->isVisible() && horizontal->testAttribute(Qt::WA_WState_Polished)) {
        if (auto* widgetStyle = horizontal->style()) {
            widgetStyle->unpolish(horizontal);
            widgetStyle->polish(horizontal);
        }
    } else {
        horizontal->ensurePolished();
    }

    if (ownerGuard)
        updateScrollBarStyles();
}

void MultilineInputAppearance::scheduleHiddenScrollBarThemeSync() {
    if (!m_owner || m_hiddenScrollBarSyncPending || qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    m_hiddenScrollBarSyncPending = true;
    QTimer::singleShot(0, &m_connections, [this] {
        m_hiddenScrollBarSyncPending = false;
        syncHiddenScrollBarTheme(true);
    });
}

ScrollBarAppearance MultilineInputAppearance::fitScrollBarStyle(const ScrollBarAppearance& style, Qt::Orientation orientation) const {
    const QSize size = m_owner->size();
    if (size.isEmpty())
        return style;

    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int availableBorder = qMax(0, (qMin(size.width(), size.height()) - thickness) / 2);
    const int borderInt = qCeil(m_borderWidth);
    const int border = m_borderVisible ? qMin(availableBorder, borderInt) : 0;
    const int minimumSideInset = qMin(availableBorder, border + (m_cornerRadius > 0 ? 1 : 0));

    ScrollBarAppearance effectiveStyle = style;
    effectiveStyle.extent = qMax(extent, thickness + 2 * minimumSideInset);
    effectiveStyle.handleThickness = thickness;
    const int sideInset = (effectiveStyle.extent - thickness) / 2;

    const qreal innerRadiusX = qMax<qreal>(0, qMin<qreal>(m_cornerRadius, (size.width() - border) / 2.0) - border / 2.0);
    const qreal innerRadiusY = qMax<qreal>(0, qMin<qreal>(m_cornerRadius, (size.height() - border) / 2.0) - border / 2.0);
    const qreal innerRadius = qMin(innerRadiusX, innerRadiusY);
    const int minimumLength = qMax(1, style.minimumHandleLength);
    const int handleRadius = qBound(0, style.cornerRadius, qMin(thickness, minimumLength) / 2);

    // Shrink the corner ellipse to find the safe region for the center of the thumb's rounded end.
    constexpr int cornerClearance = 2;
    const qreal thumbRadius = qMin<qreal>(handleRadius, innerRadius);
    const qreal scale = innerRadius > 0 ? (innerRadius - thumbRadius) / innerRadius : 0;
    const qreal sideRadius = orientation == Qt::Vertical ? innerRadiusX : innerRadiusY;
    const qreal endRadius = orientation == Qt::Vertical ? innerRadiusY : innerRadiusX;
    const qreal sideDistance = qMax<qreal>(0, border + sideRadius - sideInset - thumbRadius);
    const qreal safeSideRadius = sideRadius * scale;
    const qreal fraction = safeSideRadius > 0 ? qMin<qreal>(1, sideDistance / safeSideRadius) : 1;
    const qreal safeEnd = border + endRadius - thumbRadius - endRadius * scale * qSqrt(1 - fraction * fraction);

    const int safeEndInset = qCeil(safeEnd);
    effectiveStyle.endInset = qMax(style.endInset, safeEndInset);
    if (m_cornerRadius > 0 && safeEndInset > style.endInset)
        effectiveStyle.endInset += cornerClearance;

    return effectiveStyle;
}

void MultilineInputAppearance::makeScrollSurfaceTransparent(QWidget* widget) {
    widget->setProperty("awScrollBarSurface", true);
    widget->setStyleSheet(QStringLiteral(R"(
QWidget[awScrollBarSurface="true"] {
    background: transparent;
    border: none;
}
)"));
    widget->setAutoFillBackground(false);
    widget->setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void MultilineInputAppearance::setInputRenderer(const RendererPtr& renderer) {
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
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (previous != inputRenderer()) {
        updateContentMargins();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        updateVisuals();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

MultilineInputAppearance::RendererPtr MultilineInputAppearance::inputRenderer() const {
    return m_renderer ? m_renderer : InputStylePainter::defaultRenderer();
}

void MultilineInputAppearance::resetInputRenderer() {
    setInputRenderer({});
}

QString MultilineInputAppearance::styleRole() const {
    return m_themeBinding ? m_themeBinding->role() : QString();
}

void MultilineInputAppearance::setStyleRole(const QString& role) {
    if (m_themeBinding)
        m_themeBinding->setRole(role);
}

ThemeContext* MultilineInputAppearance::themeContext() const {
    return m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
}

void MultilineInputAppearance::setThemeContext(ThemeContext* context) {
    if (!m_owner)
        return;

    const bool hadTargetContext = (context != nullptr);
    const QPointer<ThemeManager> targetManager(context ? &context->themeManager() : nullptr);
    const quint64 serial = ++m_contextChangeSerial;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);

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

    const QPointer<ScrollBar> verticalBar(qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()));
    const QPointer<ScrollBar> horizontalBar(qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar()));
    for (const QPointer<ScrollBar>& bar : {verticalBar, horizontalBar}) {
        if (!resolveValidTarget(activeTarget))
            return;
        if (bar)
            bar->setThemeContext(activeTarget);
    }

    if (!resolveValidTarget(activeTarget))
        return;
    if (auto* overlay = OverlayScrollBar::find(*m_owner)) {
        overlay->setThemeContext(activeTarget);
        if (!resolveValidTarget(activeTarget))
            return;
    }
    syncHiddenScrollBarTheme(false);
}

const ThemeBinding* MultilineInputAppearance::themeBinding() const {
    return m_themeBinding;
}

const ResolvedStyleV2& MultilineInputAppearance::resolvedStyle() const {
    return m_resolvedStyle;
}

StateSet MultilineInputAppearance::currentStyleStates() const {
    StateSet states;
    if (m_owner && !m_owner->isEnabled())
        states |= StyleState::Disabled;
    if (m_isReadOnly && m_isReadOnly())
        states |= StyleState::ReadOnly;
    if (m_hasError)
        states |= StyleState::Error;
    const bool hasFocus = m_owner
        && (m_owner->hasFocus() || (m_owner->viewport() && m_owner->viewport()->hasFocus()));
    if (hasFocus)
        states |= StyleState::Focus;
    if (m_hovered)
        states |= StyleState::Hover;
    return ResolvedStyleV2::normalizeStates(states);
}

SurfaceFill MultilineInputAppearance::resolvedBackgroundFill(StateSet states) const {
    return m_resolvedStyle.backgroundFill(states);
}

QColor MultilineInputAppearance::resolvedBorderColor(StateSet states) const {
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

qreal MultilineInputAppearance::resolvedBorderWidth(StateSet states) const {
    return qMax(qreal(0.0), m_resolvedStyle.borderWidth(states, m_defaults.borderWidth));
}

QColor MultilineInputAppearance::resolvedTextColor(StateSet states) const {
    const QColor color = m_resolvedStyle.textColor(states);
    if (color.isValid())
        return color;
    return states.contains(StyleState::Disabled) ? m_defaults.disabledText : m_defaults.normalText;
}

void MultilineInputAppearance::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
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

void MultilineInputAppearance::setBorderColor(StateSet states, const QColor& color) {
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

void MultilineInputAppearance::setTextColor(StateSet states, const QColor& color) {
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

void MultilineInputAppearance::resetThemeOverrides() {
    const bool hadRenderer = !m_explicitRenderer.isNull();
    m_explicitRenderer.reset();
    const bool hadEffectOverrides = m_effectSync.resetAllOverrides(m_pipeline.get());
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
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
            updateContentMargins();
            if (!ownerGuard)
                return;
            m_owner->updateGeometry();
            updateVisuals();
            recomputeLocalResolvedStyle(true);
        }
        if (!ownerGuard)
            return;
    }
    if (hadEffectOverrides && (!m_themeBinding || !m_themeBinding->hasAppliedStyle()))
        m_pipeline->clearThemeManagedEffects();
}

void MultilineInputAppearance::clearBackgroundOverride(StateSet states) {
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

void MultilineInputAppearance::clearBorderOverride(StateSet states) {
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

void MultilineInputAppearance::clearTextOverride(StateSet states) {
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

void MultilineInputAppearance::clearCornerRadiusOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); }, true);
    }
}

void MultilineInputAppearance::clearBorderWidthOverride(StateSet states) {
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

void MultilineInputAppearance::clearContentPaddingOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::contentPadding()); }, true);
    }
}

void MultilineInputAppearance::clearAnimationDurationOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); }, true);
    }
}

void MultilineInputAppearance::clearEasingCurveOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); }, true);
    }
}

void MultilineInputAppearance::clearRendererOverride() {
    m_explicitRenderer.reset();
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true);
    }
}

SurfaceEffects* MultilineInputAppearance::effects() const {
    return m_effects.get();
}

void MultilineInputAppearance::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::Multiline;
    option.borderWidth = m_borderWidth;
    option.borderVisible = m_borderVisible;
    option.cornerRadius = m_cornerRadius;
    option.contentPadding = m_contentPadding;
    option.direction = m_owner ? m_owner->layoutDirection() : Qt::LeftToRight;
}

void MultilineInputAppearance::initPaintOption(InputPaintOption& option) const {
    option.rect = m_owner ? QRectF(m_owner->rect()) : QRectF();
    option.contentRect = m_owner ? WidgetMarginUtils::contentRectF(*m_owner) : QRectF();
    option.states = currentStyleStates();
    option.state = MultilineStateMapUtils::toLegacyInputState(option.states);
    option.borderWidth = m_activeBorderWidth;
    option.surface.border = currentBorderColor();
    option.surface.drawBorder = m_borderVisible && m_activeBorderWidth > 0.0;
}

QMargins MultilineInputAppearance::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

bool MultilineInputAppearance::hasError() const {
    return m_hasError;
}

bool MultilineInputAppearance::setHasError(bool error) {
    if (m_hasError == error)
        return false;

    m_hasError = error;
    const quint64 epoch = ++m_errorEpoch;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    refreshInputState();
    return ownerGuard && m_errorEpoch == epoch && m_hasError == error;
}

QColor MultilineInputAppearance::borderNormal() const {
    return resolvedBorderColor({});
}

void MultilineInputAppearance::setBorderNormal(const QColor& color) {
    setBorderColor({}, color);
}

QColor MultilineInputAppearance::borderHover() const {
    return resolvedBorderColor(StateSet(StyleState::Hover));
}

void MultilineInputAppearance::setBorderHover(const QColor& color) {
    setBorderColor(StateSet(StyleState::Hover), color);
}

QColor MultilineInputAppearance::borderFocus() const {
    return resolvedBorderColor(StateSet(StyleState::Focus));
}

void MultilineInputAppearance::setBorderFocus(const QColor& color) {
    setBorderColor(StateSet(StyleState::Focus), color);
}

QColor MultilineInputAppearance::borderError() const {
    return resolvedBorderColor(StateSet(StyleState::Error));
}

void MultilineInputAppearance::setBorderError(const QColor& color) {
    setBorderColor(StateSet(StyleState::Error), color);
}

QColor MultilineInputAppearance::borderDisabled() const {
    return resolvedBorderColor(StateSet(StyleState::Disabled));
}

void MultilineInputAppearance::setBorderDisabled(const QColor& color) {
    setBorderColor(StateSet(StyleState::Disabled), color);
}

QString MultilineInputAppearance::backgroundNormal() const {
    return resolvedBackgroundFill({}).toCssString();
}

void MultilineInputAppearance::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundNormal(fill);
}

void MultilineInputAppearance::setBackgroundNormal(const QColor& color) {
    setBackgroundNormal(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultilineInputAppearance::setBackgroundNormal(const SurfaceFill& fill) {
    setBackgroundFill({}, fill);
}

QString MultilineInputAppearance::backgroundHover() const {
    return resolvedBackgroundFill(StateSet(StyleState::Hover)).toCssString();
}

void MultilineInputAppearance::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundHover(fill);
}

void MultilineInputAppearance::setBackgroundHover(const QColor& color) {
    setBackgroundHover(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultilineInputAppearance::setBackgroundHover(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Hover), fill);
}

QString MultilineInputAppearance::backgroundFocus() const {
    return resolvedBackgroundFill(StateSet(StyleState::Focus)).toCssString();
}

void MultilineInputAppearance::setBackgroundFocus(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFocus(fill);
}

void MultilineInputAppearance::setBackgroundFocus(const QColor& color) {
    setBackgroundFocus(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultilineInputAppearance::setBackgroundFocus(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Focus), fill);
}

QString MultilineInputAppearance::backgroundError() const {
    return resolvedBackgroundFill(StateSet(StyleState::Error)).toCssString();
}

void MultilineInputAppearance::setBackgroundError(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundError(fill);
}

void MultilineInputAppearance::setBackgroundError(const QColor& color) {
    setBackgroundError(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultilineInputAppearance::setBackgroundError(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Error), fill);
}

QString MultilineInputAppearance::backgroundDisabled() const {
    return resolvedBackgroundFill(StateSet(StyleState::Disabled)).toCssString();
}

void MultilineInputAppearance::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundDisabled(fill);
}

void MultilineInputAppearance::setBackgroundDisabled(const QColor& color) {
    setBackgroundDisabled(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void MultilineInputAppearance::setBackgroundDisabled(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Disabled), fill);
}

QColor MultilineInputAppearance::textColor() const {
    return resolvedTextColor({});
}

void MultilineInputAppearance::setTextColor(const QColor& color) {
    setTextColor({}, color);
}

QColor MultilineInputAppearance::disabledTextColor() const {
    return resolvedTextColor(StateSet(StyleState::Disabled));
}

void MultilineInputAppearance::setDisabledTextColor(const QColor& color) {
    setTextColor(StateSet(StyleState::Disabled), color);
}

qreal MultilineInputAppearance::borderWidth() const {
    return m_borderWidth;
}

void MultilineInputAppearance::setBorderWidth(qreal width) {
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
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (changed) {
        updateContentMargins();
        if (!ownerGuard)
            return;
        updateScrollBarStyles();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        updateVisuals();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

bool MultilineInputAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void MultilineInputAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    updateContentMargins();
    if (!ownerGuard)
        return;
    updateScrollBarStyles();
    if (!ownerGuard)
        return;
    m_owner->updateGeometry();
    updateVisuals();
}

int MultilineInputAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void MultilineInputAppearance::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::cornerRadius(), clamped); },
            false);
    }
    const bool changed = m_cornerRadius != clamped;
    m_cornerRadius = clamped;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (changed) {
        updateContentMargins();
        if (!ownerGuard)
            return;
        updateScrollBarStyles();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
        updateVisuals();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
}

int MultilineInputAppearance::contentPadding() const {
    return m_contentPadding;
}

void MultilineInputAppearance::setContentPadding(int padding) {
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
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (changed) {
        updateContentMargins();
        if (!ownerGuard)
            return;
        m_owner->updateGeometry();
    }
    if (ownerGuard)
        recomputeLocalResolvedStyle(false);
    if (changed)
        notifyContentPaddingChanged(ownerGuard, paddingEpoch, clamped);
}

int MultilineInputAppearance::animationDuration() const {
    return m_animationDuration;
}

void MultilineInputAppearance::setAnimationDuration(int duration) {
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

QEasingCurve::Type MultilineInputAppearance::easingCurve() const {
    return m_easingCurve;
}

void MultilineInputAppearance::setEasingCurve(QEasingCurve::Type curve) {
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

const ScrollBarAppearance& MultilineInputAppearance::scrollBarStyle() const {
    return m_scrollBarStyle;
}

void MultilineInputAppearance::setScrollBarStyle(const ScrollBarAppearance& style) {
    m_scrollBarStyle = style;
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar)) {
            scrollBar->setScrollBarStyle(style);
            if (!ownerGuard)
                return;
        }
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::refreshGlassBackdrop() {
    if (m_effects)
        m_effects->refreshGlassBackdrop();
}

void MultilineInputAppearance::refreshInputState(bool immediate) {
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
        updateVisuals();
    }

    updateTextPalette();
}

void MultilineInputAppearance::updateTextPalette() {
    m_paletteSync.sync([this] {
        return InputPaletteSync::resolveFromStyle(
            m_resolvedStyle, currentStyleStates(), m_defaults.normalText, m_defaults.disabledText);
    });
}

void MultilineInputAppearance::updateContentMargins() {
    if (!m_owner)
        return;
    const int base = m_contentPadding + (m_borderVisible ? qCeil(m_borderWidth) : 0);
    const QMargins extra = rendererInsets();
    m_applyMargin(QMargins(base + extra.left(), base + extra.top(), base + extra.right(), base + extra.bottom()));
}

void MultilineInputAppearance::handleEvent(QEvent* event) {
    if (!m_owner || !event)
        return;

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
            m_hovered = event->type() == QEvent::Enter;
            refreshInputState();
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
        case QEvent::ReadOnlyChange:
            refreshInputState();
            break;
        case QEvent::Show:
            if (!m_hasAppliedVisualStates || m_appliedVisualStates != currentStyleStates())
                refreshInputState();
            break;
        case QEvent::ChildAdded:
            if (m_owner->viewport() != m_observedViewport.data())
                handleViewportChanged(m_owner->viewport());
            break;
        case QEvent::ParentChange:
            refreshScrollBarContextBindings();
            break;
        case QEvent::LayoutDirectionChange:
            updateContentMargins();
            if (ownerGuard)
                m_owner->updateGeometry();
            break;
        case QEvent::Resize:
            updateScrollBarStyles();
            break;
        case QEvent::PaletteChange:
            if (!m_paletteSync.isUpdating())
                updateTextPalette();
            break;
        case QEvent::Polish:
            updateTextPalette();
            if (!ownerGuard)
                break;
            updateContentMargins();
            if (!ownerGuard)
                break;
            refreshInputState();
            if (!ownerGuard)
                break;
            syncHiddenScrollBarTheme(false);
            break;
        case QEvent::StyleChange:
            updateTextPalette();
            if (!ownerGuard)
                break;
            updateContentMargins();
            if (!ownerGuard)
                break;
            refreshInputState();
            if (!ownerGuard)
                break;
            scheduleHiddenScrollBarThemeSync();
            break;
        default:
            break;
    }
}

void MultilineInputAppearance::paintFrame(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const {
    if (!m_owner || option.rect.isEmpty())
        return;

    // Paint the scroll area's frame and corner as one surface without reserving a corner widget.
    const InputPaintResources resources{*m_owner, *m_pipeline, m_backgroundFill};
    InputStylePainter::draw(painter, option, renderer, resources);
}

void MultilineInputAppearance::paintViewportBackground(QPainter& painter, const QRect& rect) const {
    // Skip re-filling the viewport when non-solid, translucent, glass-backed, custom-rendered, or layered with active visual effects.
    if (!m_owner || m_renderer || m_pipeline->isGlassEnabled() || m_pipeline->hasActiveEffects() || !m_backgroundFill.isOpaqueSolid())
        return;

    QWidget* viewport = m_owner->viewport();
    if (!viewport)
        return;

    // Clip to the host's rounded surface mapped into viewport coordinates so large radii never bleed outside corners.
    const QRectF hostSurface = WidgetMarginUtils::contentRectF(*m_owner).translated(-viewport->pos());
    const qreal inset = m_borderVisible ? m_activeBorderWidth : 0.0;
    const QRectF innerRect = hostSurface.adjusted(inset, inset, -inset, -inset);
    if (innerRect.isEmpty())
        return;

    const qreal radius = qMax<qreal>(0.0, qMin<qreal>(m_cornerRadius, qMin(hostSurface.width(), hostSurface.height()) / 2.0) - inset);
    QPainterPath clipPath;
    clipPath.addRoundedRect(innerRect, radius, radius);
    painter.save();
    painter.setClipPath(clipPath, Qt::IntersectClip);
    painter.fillRect(rect, currentBackgroundColor());
    painter.restore();
}

QColor MultilineInputAppearance::currentBorderColor() const {
    return m_borderTransition.current().value<QColor>();
}

QColor MultilineInputAppearance::currentBackgroundColor() const {
    return m_backgroundFill.currentSolidColor();
}

QSize MultilineInputAppearance::sizeHint(const QSize& baseHint, const QString& text, const QString& placeholder) const {
    const QString& source = !text.isEmpty() ? text : placeholder;
    int textWidth = 0;
    if (!source.isEmpty()) {
        const QFontMetrics metrics(m_owner->font());
        const QStringList lines = source.split(QLatin1Char('\n'));
        for (const QString& line : lines)
            textWidth = qMax(textWidth, metrics.horizontalAdvance(line));
    }
    const QMargins extra = rendererInsets();
    const int frameInset = m_contentPadding + (m_borderVisible ? qCeil(m_borderWidth) : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = textWidth + 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

QSize MultilineInputAppearance::minimumSizeHint(const QSize& baseHint) const {
    const QMargins extra = rendererInsets();
    const int frameInset = m_contentPadding + (m_borderVisible ? qCeil(m_borderWidth) : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

} // namespace animatedwidgets
