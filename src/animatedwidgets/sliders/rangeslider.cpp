#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/sliders/internal/slidermath.h"
#include "animatedwidgets/sliders/internal/sliderpainter.h"
#include "animatedwidgets/sliders/internal/sliderstylepainter.h"
#include "animatedwidgets/sliders/internal/sliderthemesync.h"
#include "animatedwidgets/sliders/internal/slidertooltip.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QEvent>
#include <QFocusEvent>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>
#include <QShowEvent>

#include <cmath>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace animatedwidgets {

namespace {

struct HandleNode {
    explicit HandleNode(RangeSlider* owner)
        : position(owner)
        , fill(owner)
        , borderColor(owner)
        , iconColor(owner)
        , size(owner)
    {
        fill.setDuration(300);
        ColorTransitionUtils::configure(borderColor);
        ColorTransitionUtils::configure(iconColor);
        size.setEasingCurve(QEasingCurve::OutCubic);
    }

    ~HandleNode() {
        if (tooltip) {
            tooltip->hideTooltip();
            delete tooltip;
        }
    }

    int value = 0;
    int sliderPosition = 0;
    bool enabled = true;

    ValueTransition position;
    SurfaceFillTransition fill;
    ValueTransition borderColor;
    ValueTransition iconColor;
    ValueTransition size;
    QPointer<SliderTooltipPopup> tooltip;
};

SliderMath::CrossingPolicy toMathPolicy(RangeSlider::CrossingBehavior behavior) {
    return behavior == RangeSlider::CrossingBehavior::Swap
        ? SliderMath::CrossingPolicy::Swap
        : SliderMath::CrossingPolicy::Clamp;
}

} // namespace

struct RangeSlider::Private : public IThemeStyleAdapter {
    explicit Private(RangeSlider* owner)
        : m_owner(owner)
        , m_railFill(owner)
        , m_trackFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        m_railFill.setDuration(300);
        m_trackFill.setDuration(300);
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                if (owner->d->m_layout.railRect.isEmpty())
                    owner->updateLayoutCache();
                return owner->d->m_layout.railRect;
            });
        });
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));
    }

    ThemeContext& activeThemeContext() const {
        if (m_themeBinding) {
            if (ThemeContext* ctx = m_themeBinding->context())
                return *ctx;
        }
        return ThemeContext::defaultContext();
    }

    const EffectRegistry& effectRegistry() const {
        return activeThemeContext().effectRegistry();
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        return SliderThemeSync::captureDefaults(m_style, m_pipeline.get());
    }

    quint64 pipelineTopologyVersion() const override {
        return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
    }

    bool hasActiveGlass() const override {
        return m_pipeline && m_pipeline->isGlassEnabled();
    }

    void refreshGlassBackdrop() override {
        PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override {
        const ThemeApplyContext applyCtx{target, diff, options, errorOut};
        QPointer<RangeSlider> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.options.forceFullSync || applyCtx.options.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            const RendererRef ref = applyCtx.target.renderer.value_or(RendererRef::none());
            if (ref.isRuntimeHandle()) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createSliderRenderer(
                    ref, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
            }
            rendererUpdated = true;
        }

        PipelineEffectSync::EffectSyncPlan effectPlan;
        const bool shouldSyncEffects = applyCtx.options.forceFullSync || applyCtx.options.forceEffectsRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects)
            || m_effectSync.hasAnyOverrides();
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.resolvedEffects, effectRegistry(),
                                              &effectPlan, applyCtx.errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }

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

            m_liveStyle = applyCtx.target;
            SliderThemeSync::applyStyleFields(applyCtx, m_style, changes);
            if (applyCtx.diff.statePlanChanged || applyCtx.diff.replaceStates) {
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }

            if (applyCtx.options.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.options.forceFullSync)) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->sliderRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->sliderRenderer()) {
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (changes.geometryChanged) {
            m_owner->updateLayoutCache();
            if (m_pipeline->isGlassEnabled())
                PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
            m_owner->updateGeometry();
        }
        if (changes.stateRefreshNeeded)
            m_owner->refreshStateTargets(applyCtx.options.immediate || !m_owner->isVisible() || m_style.stateAnimationDuration == 0);
        if (changes.visualChanged || changes.geometryChanged) {
            m_owner->update();
            m_owner->updateTooltips();
        }

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    std::unique_ptr<HandleNode> createHandle(RangeSlider* owner, int initialValue, bool enabled) {
        auto node = std::make_unique<HandleNode>(owner);
        node->value = initialValue;
        node->sliderPosition = initialValue;
        node->enabled = enabled;
        node->position.setDuration(m_animationDuration);
        node->position.setEasingCurve(QEasingCurve(m_animationEasingCurve));
        node->position.setTarget(double(initialValue), true);

        const int stateDuration = m_animationEnabled ? qMax(0, m_style.stateAnimationDuration) : 0;
        node->fill.setDuration(stateDuration);
        node->borderColor.setDuration(stateDuration);
        node->iconColor.setDuration(stateDuration);
        node->size.setDuration(stateDuration);

        const SurfaceFill fillTarget = m_style.handle.resolveStateFill(enabled, false, false);
        const QColor border = m_style.handle.resolveBorderColor(enabled, false, false);
        const QColor iconCol = m_style.handle.resolveIconColor(enabled, false, false, border);
        node->fill.setTarget(fillTarget, true, QSizeF(m_style.handle.normalSize, m_style.handle.normalSize), owner ? owner->devicePixelRatioF() : 1.0);
        ColorTransitionUtils::setTarget(node->borderColor, border, true);
        ColorTransitionUtils::setTarget(node->iconColor, iconCol, true);
        node->size.setTarget(double(m_style.handle.normalSize), true);
        return node;
    }

    RangeSlider* m_owner = nullptr;
    SurfaceFillTransition m_railFill;
    SurfaceFillTransition m_trackFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;

    std::vector<std::unique_ptr<HandleNode>> m_handles;
    SliderAppearance m_style;
    ResolvedStyleV2 m_liveStyle;
    SliderStyleFieldTracker m_fieldTracker;
    QVector<SliderMark> m_rawMarks;
    QVector<SliderMark> m_sortedMarks;
    SliderTooltipFormatter m_tooltipFormatter;
    QPointer<QWidget> m_watchedWindow;
    SliderLayout m_layout;

    Qt::Orientation m_orientation = Qt::Horizontal;
    int m_minimum = 0;
    int m_maximum = 100;
    int m_singleStep = 1;
    int m_pageStep = 10;
    QSlider::TickPosition m_tickPosition = QSlider::NoTicks;
    int m_tickInterval = 0;
    bool m_reverse = false;
    bool m_included = true;
    bool m_showDots = false;
    bool m_snapToMarksOnly = false;
    bool m_tracking = true;
    bool m_draggableTrack = false;
    bool m_editable = false;
    int m_minimumHandleCount = 2;
    int m_maximumHandleCount = 10;
    int m_minimumDistance = 0;
    CrossingBehavior m_crossingBehavior = CrossingBehavior::Clamp;

    bool m_animationEnabled = true;
    int m_animationDuration = 300;
    QEasingCurve::Type m_animationEasingCurve = QEasingCurve::OutCubic;

    bool m_hovered = false;
    int m_activeHandle = 0;
    int m_hoveredHandle = -1;
    int m_pressedHandle = -1;
    int m_hoveredSegment = -1;
    int m_draggingSegment = -1;
    qreal m_dragStartCoord = 0.0;
    QVector<int> m_dragStartPositions;
    QVector<int> m_preRailJumpValues;
    bool m_railJumpedOnPress = false;

    bool isHandleDragging(int index) const {
        return m_pressedHandle == index || (m_draggingSegment >= 0 && (m_draggingSegment == index || m_draggingSegment + 1 == index));
    }

    qreal effectiveHitRadius() const {
        qreal visualHalf = qreal(m_style.handle.normalSize) / 2.0;
        if (m_style.handle.shape == SliderHandleShape::None && !m_style.handle.icon.isNull())
            visualHalf = qMax(qMax(1, m_style.handle.iconSize.width()), qMax(1, m_style.handle.iconSize.height())) / 2.0;
        return qMax(visualHalf + 3.0, qreal(m_style.handle.hitRadius));
    }

    SliderRange range() const {
        return {m_minimum, m_maximum, m_singleStep};
    }

    SliderAxis axis() const {
        return {m_orientation, m_reverse, m_layout.grooveStart, m_layout.grooveEnd};
    }

    SliderMath::Constraints constraints(bool snapToMarksOnly) const {
        SliderMath::Constraints result;
        result.range = range();
        result.sortedMarks = &m_sortedMarks;
        result.snapToMarksOnly = snapToMarksOnly;
        result.minimumDistance = m_minimumDistance;
        result.crossingPolicy = toMathPolicy(m_crossingBehavior);
        return result;
    }

    SliderMath::Constraints constraints() const {
        return constraints(m_snapToMarksOnly);
    }
};

RangeSlider::RangeSlider(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    initialize();
}

RangeSlider::RangeSlider(Qt::Orientation orientation, QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    d->m_orientation = orientation;
    initialize();
}

RangeSlider::~RangeSlider() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
    detachWindowFilter();
    d->m_handles.clear();
}

void RangeSlider::setSliderRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            if (renderer)
                patch.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererRef::none());
        });
    }

    const auto previous = sliderRenderer();
    d->m_renderer = renderer;
    if (previous != sliderRenderer()) {
        updateLayoutCache();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
        updateTooltips();
    }
}

RangeSlider::RendererPtr RangeSlider::sliderRenderer() const {
    return d->m_renderer ? d->m_renderer : SliderStylePainter::defaultRenderer();
}

void RangeSlider::resetSliderRenderer() {
    setSliderRenderer({});
}

QString RangeSlider::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void RangeSlider::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* RangeSlider::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void RangeSlider::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* RangeSlider::themeBinding() const {
    return d->m_themeBinding;
}

void RangeSlider::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<RangeSlider> selfGuard(this);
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
        }
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle()))
        d->m_pipeline->clearThemeManagedEffects();
}

void RangeSlider::clearStateAnimationDurationOverride() {
    d->m_fieldTracker.stateAnimationDuration.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](WidgetStyleData& patch) {
            patch.clearProperty(StylePropertyNames::animationDuration());
        }, true);
    }
}

void RangeSlider::clearRendererOverride() {
    const auto previous = sliderRenderer();
    d->m_explicitRenderer.clear();
    d->m_renderer.clear();
    QPointer<RangeSlider> selfGuard(this);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](WidgetStyleData& patch) {
            patch.clearRenderer();
        }, true);
        if (!selfGuard)
            return;
    }
    if (previous != sliderRenderer()) {
        updateLayoutCache();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
        updateTooltips();
    }
}

SurfaceEffects* RangeSlider::effects() const {
    return d->m_effects.get();
}

void RangeSlider::initialize() {
    setMouseTracking(true);
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(d->m_orientation == Qt::Horizontal ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                  d->m_orientation == Qt::Horizontal ? QSizePolicy::Fixed : QSizePolicy::Expanding);

    connect(&d->m_railFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });

    const auto addInitial = [this](int val) {
        auto node = d->createHandle(this, val, true);
        connect(&node->position, &ValueTransition::valueChanged, this, [this] {
            update();
            updateTooltips();
        });
        connect(&node->fill, &SurfaceFillTransition::updated, this, [this] { update(); });
        connect(&node->borderColor, &ValueTransition::valueChanged, this, [this] { update(); });
        connect(&node->iconColor, &ValueTransition::valueChanged, this, [this] { update(); });
        connect(&node->size, &ValueTransition::valueChanged, this, [this] {
            update();
            updateTooltips();
        });
        d->m_handles.push_back(std::move(node));
    };

    addInitial(20);
    addInitial(80);
    d->m_activeHandle = 0;

    updateLayoutCache();
    refreshStateTargets(true);
    d->m_themeBinding = new ThemeBinding(
        this, SliderThemeSync::buildWidgetSpec({QStringLiteral("RangeSlider"), QStringLiteral("Slider")}), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
}

Qt::Orientation RangeSlider::orientation() const {
    return d->m_orientation;
}

void RangeSlider::setOrientation(Qt::Orientation orientation) {
    if (d->m_orientation == orientation)
        return;
    d->m_orientation = orientation;
    setSizePolicy(orientation == Qt::Horizontal ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                  orientation == Qt::Horizontal ? QSizePolicy::Fixed : QSizePolicy::Expanding);
    updateLayoutCache();
    updateGeometry();
    update();
    updateTooltips();
}

int RangeSlider::minimum() const {
    return d->m_minimum;
}

void RangeSlider::setMinimum(int minimum) {
    setRange(minimum, qMax(minimum, d->m_maximum));
}

int RangeSlider::maximum() const {
    return d->m_maximum;
}

void RangeSlider::setMaximum(int maximum) {
    setRange(qMin(d->m_minimum, maximum), maximum);
}

void RangeSlider::setRange(int minimum, int maximum) {
    SliderMath::normalizeRange(minimum, maximum);
    if (d->m_minimum == minimum && d->m_maximum == maximum)
        return;
    d->m_minimum = minimum;
    d->m_maximum = maximum;
    rebuildMarks();
    normalizeAllHandles(true, true);
    updateLayoutCache();
    updateGeometry();
    update();
    updateTooltips();
    emit rangeChanged(d->m_minimum, d->m_maximum);
}

int RangeSlider::singleStep() const {
    return d->m_singleStep;
}

void RangeSlider::setSingleStep(int step) {
    const int safeStep = SliderMath::normalizeStep(step);
    if (d->m_singleStep == safeStep)
        return;
    d->m_singleStep = safeStep;
    normalizeAllHandles(true, true);
    update();
}

int RangeSlider::pageStep() const {
    return d->m_pageStep;
}

void RangeSlider::setPageStep(int step) {
    d->m_pageStep = SliderMath::normalizeStep(step);
}

QSlider::TickPosition RangeSlider::tickPosition() const {
    return d->m_tickPosition;
}

void RangeSlider::setTickPosition(QSlider::TickPosition position) {
    if (int(position) < int(QSlider::NoTicks) || int(position) > int(QSlider::TicksBothSides))
        return;
    if (d->m_tickPosition == position)
        return;
    d->m_tickPosition = position;
    updateLayoutCache();
    updateGeometry();
    update();
}

int RangeSlider::tickInterval() const {
    return d->m_tickInterval;
}

void RangeSlider::setTickInterval(int interval) {
    const int clamped = qMax(0, interval);
    if (d->m_tickInterval == clamped)
        return;
    d->m_tickInterval = clamped;
    update();
}

bool RangeSlider::isReverse() const {
    return d->m_reverse;
}

void RangeSlider::setReverse(bool reverse) {
    if (d->m_reverse == reverse)
        return;
    d->m_reverse = reverse;
    updateLayoutCache();
    update();
    updateTooltips();
}

bool RangeSlider::isIncluded() const {
    return d->m_included;
}

void RangeSlider::setIncluded(bool included) {
    if (d->m_included == included)
        return;
    d->m_included = included;
    update();
}

bool RangeSlider::showDots() const {
    return d->m_showDots;
}

void RangeSlider::setShowDots(bool show) {
    if (d->m_showDots == show)
        return;
    d->m_showDots = show;
    update();
}

bool RangeSlider::snapToMarksOnly() const {
    return d->m_snapToMarksOnly;
}

void RangeSlider::setSnapToMarksOnly(bool enabled) {
    if (d->m_snapToMarksOnly == enabled)
        return;
    d->m_snapToMarksOnly = enabled;
    if (enabled)
        normalizeAllHandles(true, true);
    update();
}

bool RangeSlider::hasTracking() const {
    return d->m_tracking;
}

void RangeSlider::setTracking(bool tracking) {
    d->m_tracking = tracking;
}

QVector<int> RangeSlider::values() const {
    QVector<int> result;
    result.reserve(static_cast<int>(d->m_handles.size()));
    for (const auto& node : d->m_handles)
        result.append(node->value);
    return result;
}

void RangeSlider::setValues(const QVector<int>& values) {
    if (values.isEmpty())
        return;

    QVector<int> clampedList = values;
    while (clampedList.size() < d->m_minimumHandleCount)
        clampedList.append(clampedList.isEmpty() ? d->m_minimum : clampedList.last());
    if (d->m_maximumHandleCount > 0 && clampedList.size() > d->m_maximumHandleCount)
        clampedList.resize(d->m_maximumHandleCount);

    const QVector<int> normalized = SliderMath::normalizeValues(clampedList, d->constraints());
    const QVector<int> oldValues = this->values();
    const bool countChanged = normalized.size() != static_cast<int>(d->m_handles.size());

    if (!countChanged) {
        applyNormalizedValues(normalized, !d->m_animationEnabled, true);
        return;
    }

    QVector<bool> oldEnabled = enabledFlags();
    d->m_handles.clear();
    d->m_hoveredHandle = -1;
    d->m_pressedHandle = -1;
    d->m_draggingSegment = -1;

    for (int i = 0; i < normalized.size(); ++i) {
        const bool handleEnabled = i < oldEnabled.size() ? oldEnabled.at(i) : true;
        auto node = d->createHandle(this, normalized.at(i), handleEnabled);
        connect(&node->position, &ValueTransition::valueChanged, this, [this] {
            update();
            updateTooltips();
        });
        connect(&node->fill, &SurfaceFillTransition::updated, this, [this] { update(); });
        connect(&node->borderColor, &ValueTransition::valueChanged, this, [this] { update(); });
        connect(&node->iconColor, &ValueTransition::valueChanged, this, [this] { update(); });
        connect(&node->size, &ValueTransition::valueChanged, this, [this] {
            update();
            updateTooltips();
        });
        d->m_handles.push_back(std::move(node));
    }

    const int newActive = qBound(0, d->m_activeHandle, static_cast<int>(d->m_handles.size()) - 1);
    if (d->m_activeHandle != newActive) {
        d->m_activeHandle = newActive;
        emit activeHandleChanged(d->m_activeHandle);
    }

    refreshStateTargets(true);
    update();
    updateTooltips();

    if (oldValues != normalized)
        emit valuesChanged(normalized);
}

int RangeSlider::handleCount() const {
    return static_cast<int>(d->m_handles.size());
}

int RangeSlider::handleValue(int index) const {
    if (index < 0 || index >= static_cast<int>(d->m_handles.size()))
        return d->m_minimum;
    return d->m_handles.at(static_cast<size_t>(index))->value;
}

void RangeSlider::setHandleValue(int index, int value) {
    if (index < 0 || index >= static_cast<int>(d->m_handles.size()))
        return;

    const QVector<int> current = values();
    const QVector<bool> flags = enabledFlags();
    // Programmatic setHandleValue still respects disabled barriers and ordering.
    const auto moved = SliderMath::moveHandle(current, flags, index, value, d->constraints());
    if (moved.values == current)
        return;

    applyNormalizedValues(moved.values, !d->m_animationEnabled, true);
    if (moved.activeIndex != d->m_activeHandle && d->m_activeHandle == index) {
        d->m_activeHandle = moved.activeIndex;
        emit activeHandleChanged(d->m_activeHandle);
    }
}

bool RangeSlider::isHandleEnabled(int index) const {
    if (index < 0 || index >= static_cast<int>(d->m_handles.size()))
        return false;
    return d->m_handles.at(static_cast<size_t>(index))->enabled;
}

void RangeSlider::setHandleEnabled(int index, bool enabled) {
    if (index < 0 || index >= static_cast<int>(d->m_handles.size()))
        return;
    auto& node = d->m_handles.at(static_cast<size_t>(index));
    if (node->enabled == enabled)
        return;
    node->enabled = enabled;
    if (!enabled) {
        if (d->m_pressedHandle == index)
            d->m_pressedHandle = -1;
        if (d->m_hoveredHandle == index)
            d->m_hoveredHandle = -1;
        if (d->m_draggingSegment >= 0 && (d->m_draggingSegment == index || d->m_draggingSegment + 1 == index))
            d->m_draggingSegment = -1;
    }
    refreshStateTargets();
    update();
    updateTooltips();
}

int RangeSlider::activeHandle() const {
    return d->m_activeHandle;
}

void RangeSlider::setActiveHandle(int index) {
    if (index < 0 || index >= static_cast<int>(d->m_handles.size()))
        return;
    if (d->m_activeHandle == index)
        return;
    d->m_activeHandle = index;
    update();
    updateTooltips();
    emit activeHandleChanged(d->m_activeHandle);
}

int RangeSlider::addHandle(int value) {
    const int count = handleCount();
    if (d->m_maximumHandleCount > 0 && count >= d->m_maximumHandleCount)
        return -1;

    const SliderMath::Constraints constraints = d->constraints();
    const int snapped = SliderMath::snapValue(value, constraints);

    int insertIndex = 0;
    while (insertIndex < count && d->m_handles.at(static_cast<size_t>(insertIndex))->value <= snapped)
        ++insertIndex;

    const qint64 leftReq64 = insertIndex > 0 ? qint64(d->m_handles.at(static_cast<size_t>(insertIndex - 1))->value) + d->m_minimumDistance : qint64(d->m_minimum);
    const qint64 rightReq64 = insertIndex < count ? qint64(d->m_handles.at(static_cast<size_t>(insertIndex))->value) - d->m_minimumDistance : qint64(d->m_maximum);
    if (leftReq64 > rightReq64)
        return -1;

    const int clampedVal = SliderMath::snapValueInBounds(snapped, static_cast<int>(leftReq64), static_cast<int>(rightReq64), constraints);

    auto node = d->createHandle(this, clampedVal, true);
    connect(&node->position, &ValueTransition::valueChanged, this, [this] {
        update();
        updateTooltips();
    });
    connect(&node->fill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&node->borderColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&node->iconColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&node->size, &ValueTransition::valueChanged, this, [this] {
        update();
        updateTooltips();
    });

    d->m_handles.insert(d->m_handles.begin() + insertIndex, std::move(node));
    d->m_hoveredHandle = -1;
    d->m_pressedHandle = -1;
    d->m_draggingSegment = -1;
    d->m_activeHandle = insertIndex;

    refreshStateTargets(true);
    update();
    updateTooltips();

    emit handleAdded(insertIndex, clampedVal);
    emit activeHandleChanged(d->m_activeHandle);
    emit valuesChanged(values());
    return insertIndex;
}

bool RangeSlider::removeHandle(int index) {
    const int count = handleCount();
    if (index < 0 || index >= count || count <= d->m_minimumHandleCount)
        return false;
    if (!d->m_handles.at(static_cast<size_t>(index))->enabled)
        return false;

    d->m_handles.erase(d->m_handles.begin() + index);
    d->m_hoveredHandle = -1;
    d->m_pressedHandle = -1;
    d->m_draggingSegment = -1;

    const int newCount = handleCount();
    const int nextActive = newCount > 0 ? qBound(0, index >= newCount ? newCount - 1 : index, newCount - 1) : -1;
    const bool activeChanged = d->m_activeHandle != nextActive;
    d->m_activeHandle = nextActive;

    refreshStateTargets(true);
    update();
    updateTooltips();

    emit handleRemoved(index);
    if (activeChanged)
        emit activeHandleChanged(d->m_activeHandle);
    emit valuesChanged(values());
    return true;
}

bool RangeSlider::isEditable() const {
    return d->m_editable;
}

void RangeSlider::setEditable(bool editable) {
    d->m_editable = editable;
}

int RangeSlider::minimumHandleCount() const {
    return d->m_minimumHandleCount;
}

void RangeSlider::setMinimumHandleCount(int count) {
    const int bounded = qMax(1, count);
    d->m_minimumHandleCount = bounded;
    if (d->m_maximumHandleCount > 0 && d->m_maximumHandleCount < bounded)
        d->m_maximumHandleCount = bounded;
    if (handleCount() < bounded) {
        QVector<int> padded = values();
        while (padded.size() < bounded)
            padded.append(d->m_maximum);
        setValues(padded);
    }
}

int RangeSlider::maximumHandleCount() const {
    return d->m_maximumHandleCount;
}

void RangeSlider::setMaximumHandleCount(int count) {
    if (count <= 0) {
        d->m_maximumHandleCount = 0;
        return;
    }
    const int bounded = qMax(d->m_minimumHandleCount, count);
    d->m_maximumHandleCount = bounded;
    if (handleCount() > bounded) {
        QVector<int> trimmed = values();
        trimmed.resize(bounded);
        setValues(trimmed);
    }
}

bool RangeSlider::isDraggableTrack() const {
    return d->m_draggableTrack;
}

void RangeSlider::setDraggableTrack(bool enabled) {
    d->m_draggableTrack = enabled;
}

int RangeSlider::minimumDistance() const {
    return d->m_minimumDistance;
}

void RangeSlider::setMinimumDistance(int distance) {
    const int safeDist = qMax(0, distance);
    if (d->m_minimumDistance == safeDist)
        return;
    d->m_minimumDistance = safeDist;
    normalizeAllHandles(true, true);
    update();
}

RangeSlider::CrossingBehavior RangeSlider::crossingBehavior() const {
    return d->m_crossingBehavior;
}

void RangeSlider::setCrossingBehavior(CrossingBehavior behavior) {
    d->m_crossingBehavior = behavior;
}

QVector<SliderMark> RangeSlider::marks() const {
    return d->m_sortedMarks;
}

void RangeSlider::setMarks(const QVector<SliderMark>& marks) {
    d->m_rawMarks = marks;
    rebuildMarks();
    if (d->m_snapToMarksOnly)
        normalizeAllHandles(true, true);
    updateLayoutCache();
    updateGeometry();
    update();
}

void RangeSlider::clearMarks() {
    if (d->m_rawMarks.isEmpty() && d->m_sortedMarks.isEmpty())
        return;
    d->m_rawMarks.clear();
    d->m_sortedMarks.clear();
    updateLayoutCache();
    updateGeometry();
    update();
}

const SliderAppearance& RangeSlider::sliderStyle() const {
    return d->m_style;
}

void RangeSlider::setSliderStyle(const SliderAppearance& style) {
    d->m_style = style;
    if (SliderThemeSync::syncStyleObjectOverrides(d->m_style, d->m_fieldTracker, d->m_themeBinding)
        == ThemeBinding::SyncOutcome::Destroyed) {
        return;
    }
    applyStyleUpdate(true);
}

int RangeSlider::stateAnimationDuration() const {
    return d->m_style.stateAnimationDuration;
}

void RangeSlider::setStateAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    d->m_fieldTracker.stateAnimationDuration.setDirect(clamped);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([clamped](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::animationDuration(), clamped);
        });
    }
    if (d->m_style.stateAnimationDuration == clamped)
        return;
    d->m_style.stateAnimationDuration = clamped;
    applyStyleUpdate(false);
}

QString RangeSlider::railNormal() const {
    return d->m_style.rail.normalCss();
}

void RangeSlider::setRailNormal(const QString& css) {
    setRailNormalFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setRailNormal(const QColor& color) {
    setRailNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::railNormalFill() const {
    return d->m_style.rail.resolvedNormalFill();
}

void RangeSlider::setRailNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railNormal.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.rail.resolvedNormalFill() == fill && d->m_style.rail.hasNormalFill)
        return;
    d->m_style.rail.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::railHover() const {
    return d->m_style.rail.hoverCss();
}

void RangeSlider::setRailHover(const QString& css) {
    setRailHoverFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setRailHover(const QColor& color) {
    setRailHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::railHoverFill() const {
    return d->m_style.rail.resolvedHoverFill();
}

void RangeSlider::setRailHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railHover.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Hover),
                                   StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.rail.resolvedHoverFill() == fill && d->m_style.rail.hasHoverFill)
        return;
    d->m_style.rail.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::railDisabled() const {
    return d->m_style.rail.disabledCss();
}

void RangeSlider::setRailDisabled(const QString& css) {
    setRailDisabledFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setRailDisabled(const QColor& color) {
    setRailDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::railDisabledFill() const {
    return d->m_style.rail.resolvedDisabledFill();
}

void RangeSlider::setRailDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railDisabled.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled),
                                   StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.rail.resolvedDisabledFill() == fill && d->m_style.rail.hasDisabledFill)
        return;
    d->m_style.rail.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

int RangeSlider::railThickness() const {
    return d->m_style.rail.thickness;
}

void RangeSlider::setRailThickness(int thickness) {
    if (d->m_style.rail.thickness == thickness)
        return;
    d->m_style.rail.thickness = thickness;
    applyStyleUpdate(true);
}

int RangeSlider::railCornerRadius() const {
    return d->m_style.rail.cornerRadius;
}

void RangeSlider::setRailCornerRadius(int radius) {
    if (d->m_style.rail.cornerRadius == radius)
        return;
    d->m_style.rail.cornerRadius = radius;
    applyStyleUpdate(false);
}

QString RangeSlider::trackNormal() const {
    return d->m_style.track.normalCss();
}

void RangeSlider::setTrackNormal(const QString& css) {
    setTrackNormalFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setTrackNormal(const QColor& color) {
    setTrackNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::trackNormalFill() const {
    return d->m_style.track.resolvedNormalFill();
}

void RangeSlider::setTrackNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackNormal.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::trackColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.track.resolvedNormalFill() == fill && d->m_style.track.hasNormalFill)
        return;
    d->m_style.track.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::trackHover() const {
    return d->m_style.track.hoverCss();
}

void RangeSlider::setTrackHover(const QString& css) {
    setTrackHoverFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setTrackHover(const QColor& color) {
    setTrackHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::trackHoverFill() const {
    return d->m_style.track.resolvedHoverFill();
}

void RangeSlider::setTrackHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackHover.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::trackColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.track.resolvedHoverFill() == fill && d->m_style.track.hasHoverFill)
        return;
    d->m_style.track.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::trackPressed() const {
    return d->m_style.track.pressedCss();
}

void RangeSlider::setTrackPressed(const QString& css) {
    setTrackPressedFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setTrackPressed(const QColor& color) {
    setTrackPressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::trackPressedFill() const {
    return d->m_style.track.resolvedPressedFill();
}

void RangeSlider::setTrackPressedFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackPressed.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::trackColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.track.resolvedPressedFill() == fill && d->m_style.track.hasPressedFill)
        return;
    d->m_style.track.setPressedFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::trackDisabled() const {
    return d->m_style.track.disabledCss();
}

void RangeSlider::setTrackDisabled(const QString& css) {
    setTrackDisabledFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setTrackDisabled(const QColor& color) {
    setTrackDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::trackDisabledFill() const {
    return d->m_style.track.resolvedDisabledFill();
}

void RangeSlider::setTrackDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackDisabled.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::trackColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.track.resolvedDisabledFill() == fill && d->m_style.track.hasDisabledFill)
        return;
    d->m_style.track.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

int RangeSlider::trackThickness() const {
    return d->m_style.track.thickness;
}

void RangeSlider::setTrackThickness(int thickness) {
    if (d->m_style.track.thickness == thickness)
        return;
    d->m_style.track.thickness = thickness;
    applyStyleUpdate(true);
}

int RangeSlider::trackCornerRadius() const {
    return d->m_style.track.cornerRadius;
}

void RangeSlider::setTrackCornerRadius(int radius) {
    if (d->m_style.track.cornerRadius == radius)
        return;
    d->m_style.track.cornerRadius = radius;
    applyStyleUpdate(false);
}

QString RangeSlider::handleNormal() const {
    return d->m_style.handle.normalCss();
}

void RangeSlider::setHandleNormal(const QString& css) {
    setHandleNormalFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setHandleNormal(const QColor& color) {
    setHandleNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::handleNormalFill() const {
    return d->m_style.handle.resolvedNormalFill();
}

void RangeSlider::setHandleNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleNormal.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::handleColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.handle.resolvedNormalFill() == fill && d->m_style.handle.hasNormalFill)
        return;
    d->m_style.handle.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::handleHover() const {
    return d->m_style.handle.hoverCss();
}

void RangeSlider::setHandleHover(const QString& css) {
    setHandleHoverFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setHandleHover(const QColor& color) {
    setHandleHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::handleHoverFill() const {
    return d->m_style.handle.resolvedHoverFill();
}

void RangeSlider::setHandleHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleHover.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::handleColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.handle.resolvedHoverFill() == fill && d->m_style.handle.hasHoverFill)
        return;
    d->m_style.handle.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::handlePressed() const {
    return d->m_style.handle.pressedCss();
}

void RangeSlider::setHandlePressed(const QString& css) {
    setHandlePressedFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setHandlePressed(const QColor& color) {
    setHandlePressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::handlePressedFill() const {
    return d->m_style.handle.resolvedPressedFill();
}

void RangeSlider::setHandlePressedFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handlePressed.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::handleColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.handle.resolvedPressedFill() == fill && d->m_style.handle.hasPressedFill)
        return;
    d->m_style.handle.setPressedFillValue(fill);
    applyStyleUpdate(false);
}

QString RangeSlider::handleDisabled() const {
    return d->m_style.handle.disabledCss();
}

void RangeSlider::setHandleDisabled(const QString& css) {
    setHandleDisabledFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setHandleDisabled(const QColor& color) {
    setHandleDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::handleDisabledFill() const {
    return d->m_style.handle.resolvedDisabledFill();
}

void RangeSlider::setHandleDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleDisabled.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::handleColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.handle.resolvedDisabledFill() == fill && d->m_style.handle.hasDisabledFill)
        return;
    d->m_style.handle.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QColor RangeSlider::handleBorderNormal() const {
    return d->m_style.handle.borderNormal;
}

void RangeSlider::setHandleBorderNormal(const QColor& color) {
    d->m_fieldTracker.handleBorderNormal.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::borderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.handle.borderNormal == color)
        return;
    d->m_style.handle.borderNormal = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleBorderHover() const {
    return d->m_style.handle.borderHover;
}

void RangeSlider::setHandleBorderHover(const QColor& color) {
    d->m_fieldTracker.handleBorderHover.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.handle.borderHover == color)
        return;
    d->m_style.handle.borderHover = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleBorderPressed() const {
    return d->m_style.handle.borderPressed;
}

void RangeSlider::setHandleBorderPressed(const QColor& color) {
    d->m_fieldTracker.handleBorderPressed.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::borderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.handle.borderPressed == color)
        return;
    d->m_style.handle.borderPressed = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleBorderDisabled() const {
    return d->m_style.handle.borderDisabled;
}

void RangeSlider::setHandleBorderDisabled(const QColor& color) {
    d->m_fieldTracker.handleBorderDisabled.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.handle.borderDisabled == color)
        return;
    d->m_style.handle.borderDisabled = color;
    applyStyleUpdate(false);
}

int RangeSlider::handleBorderWidth() const {
    return d->m_style.handle.borderWidth;
}

void RangeSlider::setHandleBorderWidth(int width) {
    if (d->m_style.handle.borderWidth == width)
        return;
    d->m_style.handle.borderWidth = width;
    applyStyleUpdate(true);
}

QColor RangeSlider::handleFocusRingColor() const {
    return d->m_style.handle.focusRingColor;
}

void RangeSlider::setHandleFocusRingColor(const QColor& color) {
    d->m_fieldTracker.handleFocusRing.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::focusRingColor(), color);
        }, true);
        return;
    }
    if (d->m_style.handle.focusRingColor == color)
        return;
    d->m_style.handle.focusRingColor = color;
    applyStyleUpdate(false);
}

int RangeSlider::handleFocusRingWidth() const {
    return d->m_style.handle.focusRingWidth;
}

void RangeSlider::setHandleFocusRingWidth(int width) {
    if (d->m_style.handle.focusRingWidth == width)
        return;
    d->m_style.handle.focusRingWidth = width;
    applyStyleUpdate(true);
}

int RangeSlider::handleNormalSize() const {
    return d->m_style.handle.normalSize;
}

void RangeSlider::setHandleNormalSize(int size) {
    if (d->m_style.handle.normalSize == size)
        return;
    d->m_style.handle.normalSize = size;
    applyStyleUpdate(true);
}

int RangeSlider::handleHoverSize() const {
    return d->m_style.handle.hoverSize;
}

void RangeSlider::setHandleHoverSize(int size) {
    if (d->m_style.handle.hoverSize == size)
        return;
    d->m_style.handle.hoverSize = size;
    applyStyleUpdate(true);
}

int RangeSlider::handlePressedSize() const {
    return d->m_style.handle.pressedSize;
}

void RangeSlider::setHandlePressedSize(int size) {
    if (d->m_style.handle.pressedSize == size)
        return;
    d->m_style.handle.pressedSize = size;
    applyStyleUpdate(true);
}

SliderHandleShape RangeSlider::handleShape() const {
    return d->m_style.handle.shape;
}

void RangeSlider::setHandleShape(SliderHandleShape shape) {
    if (int(shape) < int(SliderHandleShape::Circle) || int(shape) > int(SliderHandleShape::None))
        return;
    if (d->m_style.handle.shape == shape)
        return;
    d->m_style.handle.shape = shape;
    applyStyleUpdate(true);
}

int RangeSlider::handleCornerRadius() const {
    return d->m_style.handle.cornerRadius;
}

void RangeSlider::setHandleCornerRadius(int radius) {
    if (d->m_style.handle.cornerRadius == radius)
        return;
    d->m_style.handle.cornerRadius = radius;
    applyStyleUpdate(false);
}

QIcon RangeSlider::handleIcon() const {
    return d->m_style.handle.icon;
}

void RangeSlider::setHandleIcon(const QIcon& icon) {
    d->m_style.handle.icon = icon;
    applyStyleUpdate(true);
}

QSize RangeSlider::handleIconSize() const {
    return d->m_style.handle.iconSize;
}

void RangeSlider::setHandleIconSize(const QSize& size) {
    if (d->m_style.handle.iconSize == size)
        return;
    d->m_style.handle.iconSize = size;
    applyStyleUpdate(true);
}

bool RangeSlider::handleIconHint() const {
    return d->m_style.handle.iconHint;
}

void RangeSlider::setHandleIconHint(bool enabled) {
    if (d->m_style.handle.iconHint == enabled)
        return;
    d->m_style.handle.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleIconNormal() const {
    return d->m_style.handle.iconNormal;
}

void RangeSlider::setHandleIconNormal(const QColor& color) {
    if (d->m_style.handle.iconNormal == color)
        return;
    d->m_style.handle.iconNormal = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleIconHover() const {
    return d->m_style.handle.iconHover;
}

void RangeSlider::setHandleIconHover(const QColor& color) {
    if (d->m_style.handle.iconHover == color)
        return;
    d->m_style.handle.iconHover = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleIconPressed() const {
    return d->m_style.handle.iconPressed;
}

void RangeSlider::setHandleIconPressed(const QColor& color) {
    if (d->m_style.handle.iconPressed == color)
        return;
    d->m_style.handle.iconPressed = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::handleIconDisabled() const {
    return d->m_style.handle.iconDisabled;
}

void RangeSlider::setHandleIconDisabled(const QColor& color) {
    if (d->m_style.handle.iconDisabled == color)
        return;
    d->m_style.handle.iconDisabled = color;
    applyStyleUpdate(false);
}

int RangeSlider::handleHitRadius() const {
    return d->m_style.handle.hitRadius;
}

void RangeSlider::setHandleHitRadius(int radius) {
    if (d->m_style.handle.hitRadius == radius)
        return;
    d->m_style.handle.hitRadius = radius;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotNormal() const {
    return d->m_style.mark.dotNormal;
}

void RangeSlider::setMarkDotNormal(const QColor& color) {
    d->m_fieldTracker.markDotNormal.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::markDotColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotNormal == color)
        return;
    d->m_style.mark.dotNormal = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotActive() const {
    return d->m_style.mark.dotActive;
}

void RangeSlider::setMarkDotActive(const QColor& color) {
    d->m_fieldTracker.markDotActive.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotActive == color)
        return;
    d->m_style.mark.dotActive = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotDisabled() const {
    return d->m_style.mark.dotDisabled;
}

void RangeSlider::setMarkDotDisabled(const QColor& color) {
    d->m_fieldTracker.markDotDisabled.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::markDotColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotDisabled == color)
        return;
    d->m_style.mark.dotDisabled = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotBorderNormal() const {
    return d->m_style.mark.dotBorderNormal;
}

void RangeSlider::setMarkDotBorderNormal(const QColor& color) {
    d->m_fieldTracker.markDotBorderNormal.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::markDotBorderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotBorderNormal == color)
        return;
    d->m_style.mark.dotBorderNormal = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotBorderActive() const {
    return d->m_style.mark.dotBorderActive;
}

void RangeSlider::setMarkDotBorderActive(const QColor& color) {
    d->m_fieldTracker.markDotBorderActive.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotBorderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotBorderActive == color)
        return;
    d->m_style.mark.dotBorderActive = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDotBorderDisabled() const {
    return d->m_style.mark.dotBorderDisabled;
}

void RangeSlider::setMarkDotBorderDisabled(const QColor& color) {
    d->m_fieldTracker.markDotBorderDisabled.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::markDotBorderColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.dotBorderDisabled == color)
        return;
    d->m_style.mark.dotBorderDisabled = color;
    applyStyleUpdate(false);
}

int RangeSlider::markDotSize() const {
    return d->m_style.mark.dotSize;
}

void RangeSlider::setMarkDotSize(int size) {
    if (d->m_style.mark.dotSize == size)
        return;
    d->m_style.mark.dotSize = size;
    applyStyleUpdate(true);
}

int RangeSlider::markDotBorderWidth() const {
    return d->m_style.mark.dotBorderWidth;
}

void RangeSlider::setMarkDotBorderWidth(int width) {
    if (d->m_style.mark.dotBorderWidth == width)
        return;
    d->m_style.mark.dotBorderWidth = width;
    applyStyleUpdate(true);
}

QColor RangeSlider::markLabelColor() const {
    return d->m_style.mark.labelColor;
}

void RangeSlider::setMarkLabelColor(const QColor& color) {
    d->m_fieldTracker.markLabelColor.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::textColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.labelColor == color)
        return;
    d->m_style.mark.labelColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markActiveLabelColor() const {
    return d->m_style.mark.activeLabelColor;
}

void RangeSlider::setMarkActiveLabelColor(const QColor& color) {
    d->m_fieldTracker.markActiveLabelColor.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::textColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.activeLabelColor == color)
        return;
    d->m_style.mark.activeLabelColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::markDisabledLabelColor() const {
    return d->m_style.mark.disabledLabelColor;
}

void RangeSlider::setMarkDisabledLabelColor(const QColor& color) {
    d->m_fieldTracker.markDisabledLabelColor.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), color);
        }, true);
        return;
    }
    if (d->m_style.mark.disabledLabelColor == color)
        return;
    d->m_style.mark.disabledLabelColor = color;
    applyStyleUpdate(false);
}

int RangeSlider::markLabelSpacing() const {
    return d->m_style.mark.labelSpacing;
}

void RangeSlider::setMarkLabelSpacing(int spacing) {
    if (d->m_style.mark.labelSpacing == spacing)
        return;
    d->m_style.mark.labelSpacing = spacing;
    applyStyleUpdate(true);
}

QColor RangeSlider::tickNormal() const {
    return d->m_style.tick.normal;
}

void RangeSlider::setTickNormal(const QColor& color) {
    d->m_fieldTracker.tickNormal.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::tickColor(), color);
        }, true);
        return;
    }
    if (d->m_style.tick.normal == color)
        return;
    d->m_style.tick.normal = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::tickDisabled() const {
    return d->m_style.tick.disabled;
}

void RangeSlider::setTickDisabled(const QColor& color) {
    d->m_fieldTracker.tickDisabled.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::tickColor(), color);
        }, true);
        return;
    }
    if (d->m_style.tick.disabled == color)
        return;
    d->m_style.tick.disabled = color;
    applyStyleUpdate(false);
}

int RangeSlider::tickWidth() const {
    return d->m_style.tick.width;
}

void RangeSlider::setTickWidth(int width) {
    if (d->m_style.tick.width == width)
        return;
    d->m_style.tick.width = width;
    applyStyleUpdate(true);
}

int RangeSlider::tickHeight() const {
    return d->m_style.tick.height;
}

void RangeSlider::setTickHeight(int height) {
    if (d->m_style.tick.height == height)
        return;
    d->m_style.tick.height = height;
    applyStyleUpdate(true);
}

int RangeSlider::tickSpacing() const {
    return d->m_style.tick.spacing;
}

void RangeSlider::setTickSpacing(int spacing) {
    if (d->m_style.tick.spacing == spacing)
        return;
    d->m_style.tick.spacing = spacing;
    applyStyleUpdate(true);
}

SliderTooltipTrigger RangeSlider::tooltipTrigger() const {
    return d->m_style.tooltip.trigger;
}

void RangeSlider::setTooltipTrigger(SliderTooltipTrigger trigger) {
    if (int(trigger) < int(SliderTooltipTrigger::Never) || int(trigger) > int(SliderTooltipTrigger::Always))
        return;
    if (d->m_style.tooltip.trigger == trigger)
        return;
    d->m_style.tooltip.trigger = trigger;
    applyStyleUpdate(false);
}

SliderTooltipPlacement RangeSlider::tooltipPlacement() const {
    return d->m_style.tooltip.placement;
}

void RangeSlider::setTooltipPlacement(SliderTooltipPlacement placement) {
    if (int(placement) < int(SliderTooltipPlacement::Auto) || int(placement) > int(SliderTooltipPlacement::Right))
        return;
    if (d->m_style.tooltip.placement == placement)
        return;
    d->m_style.tooltip.placement = placement;
    applyStyleUpdate(false);
}

QString RangeSlider::tooltipBackground() const {
    return d->m_style.tooltip.backgroundCss();
}

void RangeSlider::setTooltipBackground(const QString& css) {
    setTooltipBackgroundFill(SurfaceFill::fromCssString(css));
}

void RangeSlider::setTooltipBackground(const QColor& color) {
    setTooltipBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill RangeSlider::tooltipBackgroundFill() const {
    return d->m_style.tooltip.resolvedBackgroundFill();
}

void RangeSlider::setTooltipBackgroundFill(const SurfaceFill& fill) {
    d->m_fieldTracker.tooltipBackground.setDirect(fill);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::tooltipBackgroundColor(), QVariant::fromValue(fill));
        }, true);
        return;
    }
    if (d->m_style.tooltip.resolvedBackgroundFill() == fill && d->m_style.tooltip.hasBackgroundFill)
        return;
    d->m_style.tooltip.setBackgroundFillValue(fill);
    applyStyleUpdate(false);
}

QColor RangeSlider::tooltipTextColor() const {
    return d->m_style.tooltip.textColor;
}

void RangeSlider::setTooltipTextColor(const QColor& color) {
    d->m_fieldTracker.tooltipTextColor.setDirect(color);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& patch) {
            patch.setProperty(StylePropertyNames::tooltipTextColor(), color);
        }, true);
        return;
    }
    if (d->m_style.tooltip.textColor == color)
        return;
    d->m_style.tooltip.textColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::tooltipBorderColor() const {
    return d->m_style.tooltip.borderColor;
}

void RangeSlider::setTooltipBorderColor(const QColor& color) {
    if (d->m_style.tooltip.borderColor == color)
        return;
    d->m_style.tooltip.borderColor = color;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipBorderWidth() const {
    return d->m_style.tooltip.borderWidth;
}

void RangeSlider::setTooltipBorderWidth(int width) {
    if (d->m_style.tooltip.borderWidth == width)
        return;
    d->m_style.tooltip.borderWidth = width;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipCornerRadius() const {
    return d->m_style.tooltip.cornerRadius;
}

void RangeSlider::setTooltipCornerRadius(int radius) {
    if (d->m_style.tooltip.cornerRadius == radius)
        return;
    d->m_style.tooltip.cornerRadius = radius;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipPaddingLeft() const {
    return d->m_style.tooltip.padding.left();
}

void RangeSlider::setTooltipPaddingLeft(int padding) {
    if (d->m_style.tooltip.padding.left() == padding)
        return;
    d->m_style.tooltip.padding.setLeft(padding);
    applyStyleUpdate(false);
}

int RangeSlider::tooltipPaddingTop() const {
    return d->m_style.tooltip.padding.top();
}

void RangeSlider::setTooltipPaddingTop(int padding) {
    if (d->m_style.tooltip.padding.top() == padding)
        return;
    d->m_style.tooltip.padding.setTop(padding);
    applyStyleUpdate(false);
}

int RangeSlider::tooltipPaddingRight() const {
    return d->m_style.tooltip.padding.right();
}

void RangeSlider::setTooltipPaddingRight(int padding) {
    if (d->m_style.tooltip.padding.right() == padding)
        return;
    d->m_style.tooltip.padding.setRight(padding);
    applyStyleUpdate(false);
}

int RangeSlider::tooltipPaddingBottom() const {
    return d->m_style.tooltip.padding.bottom();
}

void RangeSlider::setTooltipPaddingBottom(int padding) {
    if (d->m_style.tooltip.padding.bottom() == padding)
        return;
    d->m_style.tooltip.padding.setBottom(padding);
    applyStyleUpdate(false);
}

QColor RangeSlider::tooltipShadowColor() const {
    return d->m_style.tooltip.shadowColor;
}

void RangeSlider::setTooltipShadowColor(const QColor& color) {
    if (d->m_style.tooltip.shadowColor == color)
        return;
    d->m_style.tooltip.shadowColor = color;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipShadowRadius() const {
    return d->m_style.tooltip.shadowRadius;
}

void RangeSlider::setTooltipShadowRadius(int radius) {
    if (d->m_style.tooltip.shadowRadius == radius)
        return;
    d->m_style.tooltip.shadowRadius = radius;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipOffset() const {
    return d->m_style.tooltip.offset;
}

void RangeSlider::setTooltipOffset(int offset) {
    if (d->m_style.tooltip.offset == offset)
        return;
    d->m_style.tooltip.offset = offset;
    applyStyleUpdate(false);
}

int RangeSlider::tooltipArrowSize() const {
    return d->m_style.tooltip.arrowSize;
}

void RangeSlider::setTooltipArrowSize(int size) {
    if (d->m_style.tooltip.arrowSize == size)
        return;
    d->m_style.tooltip.arrowSize = size;
    applyStyleUpdate(false);
}

QIcon RangeSlider::decorationStartIcon() const {
    return d->m_style.decoration.startIcon;
}

void RangeSlider::setDecorationStartIcon(const QIcon& icon) {
    d->m_style.decoration.startIcon = icon;
    applyStyleUpdate(true);
}

QIcon RangeSlider::decorationEndIcon() const {
    return d->m_style.decoration.endIcon;
}

void RangeSlider::setDecorationEndIcon(const QIcon& icon) {
    d->m_style.decoration.endIcon = icon;
    applyStyleUpdate(true);
}

QSize RangeSlider::decorationIconSize() const {
    return d->m_style.decoration.iconSize;
}

void RangeSlider::setDecorationIconSize(const QSize& size) {
    if (d->m_style.decoration.iconSize == size)
        return;
    d->m_style.decoration.iconSize = size;
    applyStyleUpdate(true);
}

int RangeSlider::decorationSpacing() const {
    return d->m_style.decoration.spacing;
}

void RangeSlider::setDecorationSpacing(int spacing) {
    if (d->m_style.decoration.spacing == spacing)
        return;
    d->m_style.decoration.spacing = spacing;
    applyStyleUpdate(true);
}

int RangeSlider::decorationIconTextSpacing() const {
    return d->m_style.decoration.iconTextSpacing;
}

void RangeSlider::setDecorationIconTextSpacing(int spacing) {
    if (d->m_style.decoration.iconTextSpacing == spacing)
        return;
    d->m_style.decoration.iconTextSpacing = spacing;
    applyStyleUpdate(true);
}

QColor RangeSlider::decorationIconColor() const {
    return d->m_style.decoration.iconColor;
}

void RangeSlider::setDecorationIconColor(const QColor& color) {
    if (d->m_style.decoration.iconColor == color)
        return;
    d->m_style.decoration.iconColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::decorationActiveIconColor() const {
    return d->m_style.decoration.activeIconColor;
}

void RangeSlider::setDecorationActiveIconColor(const QColor& color) {
    if (d->m_style.decoration.activeIconColor == color)
        return;
    d->m_style.decoration.activeIconColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::decorationDisabledIconColor() const {
    return d->m_style.decoration.disabledIconColor;
}

void RangeSlider::setDecorationDisabledIconColor(const QColor& color) {
    if (d->m_style.decoration.disabledIconColor == color)
        return;
    d->m_style.decoration.disabledIconColor = color;
    applyStyleUpdate(false);
}

bool RangeSlider::decorationIconHint() const {
    return d->m_style.decoration.iconHint;
}

void RangeSlider::setDecorationIconHint(bool enabled) {
    if (d->m_style.decoration.iconHint == enabled)
        return;
    d->m_style.decoration.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor RangeSlider::decorationTextColor() const {
    return d->m_style.decoration.textColor;
}

void RangeSlider::setDecorationTextColor(const QColor& color) {
    if (d->m_style.decoration.textColor == color)
        return;
    d->m_style.decoration.textColor = color;
    applyStyleUpdate(false);
}

QColor RangeSlider::decorationDisabledTextColor() const {
    return d->m_style.decoration.disabledTextColor;
}

void RangeSlider::setDecorationDisabledTextColor(const QColor& color) {
    if (d->m_style.decoration.disabledTextColor == color)
        return;
    d->m_style.decoration.disabledTextColor = color;
    applyStyleUpdate(false);
}

SliderTooltipFormatter RangeSlider::tooltipFormatter() const {
    return d->m_tooltipFormatter;
}

void RangeSlider::setTooltipFormatter(SliderTooltipFormatter formatter) {
    d->m_tooltipFormatter = std::move(formatter);
    updateTooltips();
}

bool RangeSlider::animationEnabled() const {
    return d->m_animationEnabled;
}

void RangeSlider::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled) {
        syncHandleAnimations(true);
        refreshStateTargets(true);
    }
}

int RangeSlider::animationDuration() const {
    return d->m_animationDuration;
}

void RangeSlider::setAnimationDuration(int duration) {
    d->m_animationDuration = qMax(0, duration);
    for (auto& node : d->m_handles) {
        node->position.setDuration(d->m_animationDuration);
        if (d->m_animationDuration <= 0)
            node->position.setTarget(double(node->sliderPosition), true);
    }
}

QEasingCurve::Type RangeSlider::animationEasingCurve() const {
    return d->m_animationEasingCurve;
}

void RangeSlider::setAnimationEasingCurve(QEasingCurve::Type type) {
    d->m_animationEasingCurve = type;
    for (auto& node : d->m_handles)
        node->position.setEasingCurve(QEasingCurve(type));
}

QSize RangeSlider::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    return SliderStylePainter::sizeHint(*this, option, *renderer);
}

QSize RangeSlider::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    return SliderStylePainter::minimumSizeHint(*this, option, *renderer);
}

void RangeSlider::rebuildMarks() {
    d->m_sortedMarks = SliderMath::normalizeMarks(d->m_rawMarks, d->m_minimum, d->m_maximum);
}

void RangeSlider::updateLayoutCache() {
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    d->m_layout = SliderStylePainter::computeLayout(QRectF(contentsRect()), option, *renderer);
}

void RangeSlider::applyStyleUpdate(bool relayout) {
    if (relayout) {
        updateLayoutCache();
        updateGeometry();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    }
    refreshStateTargets(true);
    update();
    updateTooltips();
}

void RangeSlider::syncHandleAnimations(bool immediate) {
    const bool instant = immediate || !d->m_animationEnabled || d->m_animationDuration <= 0;
    for (auto& node : d->m_handles)
        node->position.setTarget(double(node->sliderPosition), instant);
}

void RangeSlider::refreshStateTargets(bool immediate) {
    const int duration = d->m_animationEnabled ? qMax(0, d->m_style.stateAnimationDuration) : 0;
    const bool instant = immediate || !d->m_animationEnabled || duration <= 0 || !isVisible();

    d->m_railFill.setDuration(duration);
    d->m_trackFill.setDuration(duration);

    const bool widgetEnabled = isEnabled();
    const bool anyPressed = widgetEnabled && (d->m_pressedHandle >= 0 || d->m_draggingSegment >= 0);
    const bool anyHovered = widgetEnabled && (d->m_hovered || d->m_hoveredHandle >= 0 || d->m_hoveredSegment >= 0);

    StateSet states = SliderThemeSync::interactionStates(*this, {});
    if (anyHovered)
        states |= StyleState::Hover;
    if (anyPressed)
        states |= StyleState::Pressed;
    const bool themed = d->m_liveStyle.statePlan != nullptr;
    const SurfaceFill railTarget = themed ? d->m_liveStyle.backgroundFill(states)
                                          : d->m_style.rail.resolveStateFill(widgetEnabled, anyHovered);
    const SurfaceFill trackTarget = themed ? d->m_liveStyle.fill(StylePropertyNames::trackColor(), states)
                                           : d->m_style.track.resolveStateFill(widgetEnabled, anyHovered, anyPressed);

    const qreal dpr = devicePixelRatioF();
    d->m_railFill.setTarget(railTarget, instant, d->m_layout.railRect.size(), dpr);
    d->m_trackFill.setTarget(trackTarget, instant, d->m_layout.railRect.size(), dpr);

    for (int i = 0; i < handleCount(); ++i) {
        auto& node = d->m_handles.at(static_cast<size_t>(i));
        node->fill.setDuration(duration);
        node->borderColor.setDuration(duration);
        node->iconColor.setDuration(duration);
        node->size.setDuration(duration);

        const bool hEnabled = widgetEnabled && node->enabled;
        const bool hPressed = hEnabled && d->isHandleDragging(i);
        const bool hHovered = hEnabled && d->m_hoveredHandle == i;

        StateSet handleStates = hEnabled ? StateSet() : StateSet(StyleState::Disabled);
        if (hHovered)
            handleStates |= StyleState::Hover;
        if (hPressed)
            handleStates |= StyleState::Pressed;
        if (hasFocus() && d->m_activeHandle == i)
            handleStates |= StyleState::Focus;
        const SurfaceFill fillTarget = themed ? d->m_liveStyle.fill(StylePropertyNames::handleColor(), handleStates)
            : d->m_style.handle.resolveStateFill(hEnabled, hHovered, hPressed);
        const QColor border = themed ? d->m_liveStyle.borderColor(handleStates)
            : d->m_style.handle.resolveBorderColor(hEnabled, hHovered, hPressed);
        const QColor iconCol = d->m_style.handle.resolveIconColor(hEnabled, hHovered, hPressed, border);
        const double size = !hEnabled ? double(d->m_style.handle.normalSize)
                                      : (hPressed ? double(d->m_style.handle.pressedSize)
                                                  : (hHovered ? double(d->m_style.handle.hoverSize) : double(d->m_style.handle.normalSize)));

        node->fill.setTarget(fillTarget, instant, QSizeF(size, size), dpr);
        ColorTransitionUtils::setTarget(node->borderColor, border, instant);
        ColorTransitionUtils::setTarget(node->iconColor, iconCol, instant);
        node->size.setTarget(size, instant);
    }
}

void RangeSlider::updateTooltips(bool forceHide) {
    const SliderTooltipTrigger trigger = d->m_style.tooltip.trigger;

    for (int i = 0; i < handleCount(); ++i) {
        auto& node = d->m_handles.at(static_cast<size_t>(i));
        bool shouldShow = false;
        if (!forceHide && isVisible() && isEnabled() && trigger != SliderTooltipTrigger::Never) {
            const bool isDragging = d->isHandleDragging(i);
            const bool isHovering = (d->m_hoveredHandle == i);
            switch (trigger) {
                case SliderTooltipTrigger::Never:
                    shouldShow = false;
                    break;
                case SliderTooltipTrigger::OnHover:
                    shouldShow = isHovering || isDragging;
                    break;
                case SliderTooltipTrigger::OnDrag:
                    shouldShow = isDragging;
                    break;
                case SliderTooltipTrigger::Always:
                    shouldShow = true;
                    break;
            }
        }

        if (!shouldShow) {
            if (node->tooltip)
                node->tooltip->hideTooltip();
            continue;
        }

        const bool isDraggingHandle = (d->m_pressedHandle == i);
        const bool isDraggingSeg = (d->m_draggingSegment >= 0) && (d->m_draggingSegment == i || d->m_draggingSegment + 1 == i);
        int displayVal = node->sliderPosition;
        if (isDraggingHandle) {
            const auto preview = SliderMath::moveHandle(currentPositions(), enabledFlags(), i, qRound(animatedHandlePosition(i)), d->constraints());
            if (preview.activeIndex >= 0 && preview.activeIndex < preview.values.size())
                displayVal = preview.values.at(preview.activeIndex);
        } else if (isDraggingSeg && d->m_dragStartPositions.size() == handleCount()) {
            const double leftDrop = d->m_handles.at(static_cast<size_t>(d->m_draggingSegment))->position.current().toDouble();
            const int deltaVal = qRound(leftDrop - double(d->m_dragStartPositions.at(d->m_draggingSegment)));
            const QVector<int> preview = SliderMath::dragTrackSegment(d->m_dragStartPositions, enabledFlags(), d->m_draggingSegment, deltaVal, d->constraints());
            if (i < preview.size())
                displayVal = preview.at(i);
        }
        const QString text = formatTooltip(displayVal, i);
        if (text.isEmpty()) {
            if (node->tooltip)
                node->tooltip->hideTooltip();
            continue;
        }

        if (!node->tooltip)
            node->tooltip = new SliderTooltipPopup(this);

        const QPointF center = handleCenterPoint(i);
        const qreal sz = node->size.current().isValid() ? node->size.current().toDouble() : double(d->m_style.handle.normalSize);
        QSizeF anchorSize(sz, sz);
        if (d->m_style.handle.shape == SliderHandleShape::None && !d->m_style.handle.icon.isNull()) {
            const qreal scale = d->m_style.handle.normalSize > 0 ? (sz / qreal(d->m_style.handle.normalSize)) : 1.0;
            anchorSize = QSizeF(qMax(1, d->m_style.handle.iconSize.width()) * scale,
                                qMax(1, d->m_style.handle.iconSize.height()) * scale);
        }
        node->tooltip->showForAnchor(this, mapToGlobal(center.toPoint()), anchorSize, d->m_orientation, text, d->m_style.tooltip);
    }
}

void RangeSlider::attachWindowFilter() {
    QWidget* top = window();
    if (top == this || top == d->m_watchedWindow)
        return;
    detachWindowFilter();
    if (top) {
        d->m_watchedWindow = top;
        top->installEventFilter(this);
    }
}

void RangeSlider::detachWindowFilter() {
    if (d->m_watchedWindow) {
        d->m_watchedWindow->removeEventFilter(this);
        d->m_watchedWindow = nullptr;
    }
}

void RangeSlider::applyNormalizedValues(const QVector<int>& newValues, bool immediate, bool emitSignals) {
    const int count = handleCount();
    if (newValues.size() != count)
        return;

    QVector<int> changedIndexes;
    for (int i = 0; i < count; ++i) {
        auto& node = d->m_handles.at(static_cast<size_t>(i));
        if (node->value != newValues.at(i) || node->sliderPosition != newValues.at(i)) {
            if (node->value != newValues.at(i))
                changedIndexes.append(i);
            node->value = newValues.at(i);
            node->sliderPosition = newValues.at(i);
        }
    }

    syncHandleAnimations(immediate);
    update();
    updateTooltips();

    if (emitSignals && !changedIndexes.isEmpty()) {
        for (int idx : changedIndexes)
            emit valueChanged(idx, newValues.at(idx));
        emit valuesChanged(newValues);
    }
}

void RangeSlider::applyMovedPositions(const QVector<int>& newPositions, bool commitValues, bool emitMoved) {
    const int count = handleCount();
    if (newPositions.size() != count)
        return;

    QVector<int> movedIndexes;
    QVector<int> changedValueIndexes;

    for (int i = 0; i < count; ++i) {
        auto& node = d->m_handles.at(static_cast<size_t>(i));
        if (node->sliderPosition != newPositions.at(i)) {
            node->sliderPosition = newPositions.at(i);
            movedIndexes.append(i);
        }
        if (commitValues && node->value != newPositions.at(i)) {
            node->value = newPositions.at(i);
            changedValueIndexes.append(i);
        }
    }

    syncHandleAnimations(true);
    update();
    updateTooltips();

    if (emitMoved) {
        for (int idx : movedIndexes)
            emit sliderMoved(idx, newPositions.at(idx));
    }
    if (commitValues && !changedValueIndexes.isEmpty()) {
        for (int idx : changedValueIndexes)
            emit valueChanged(idx, newPositions.at(idx));
        emit valuesChanged(values());
    }
}

void RangeSlider::normalizeAllHandles(bool immediate, bool emitSignals) {
    const QVector<int> current = values();
    const QVector<int> normalized = SliderMath::normalizeValues(current, d->constraints());
    applyNormalizedValues(normalized, immediate, emitSignals);
}

QVector<int> RangeSlider::currentPositions() const {
    QVector<int> result;
    result.reserve(handleCount());
    for (const auto& node : d->m_handles)
        result.append(node->sliderPosition);
    return result;
}

QVector<bool> RangeSlider::enabledFlags() const {
    QVector<bool> result;
    result.reserve(handleCount());
    for (const auto& node : d->m_handles)
        result.append(node->enabled);
    return result;
}

QVector<qreal> RangeSlider::handleCoordinates() const {
    QVector<qreal> coords;
    coords.reserve(handleCount());
    const SliderRange range = d->range();
    const SliderAxis axis = d->axis();
    for (int i = 0; i < handleCount(); ++i)
        coords.append(SliderMath::valueToCoordinate(animatedHandlePosition(i), range, axis));
    return coords;
}

QPointF RangeSlider::handleCenterPoint(int index) const {
    const qreal coord = SliderMath::valueToCoordinate(animatedHandlePosition(index), d->range(), d->axis());
    return d->m_orientation == Qt::Horizontal ? QPointF(coord, d->m_layout.crossCenter) : QPointF(d->m_layout.crossCenter, coord);
}

QVector<QPair<double, double>> RangeSlider::activeValueRanges() const {
    QVector<QPair<double, double>> ranges;
    const int count = handleCount();
    if (count == 0)
        return ranges;

    if (!d->m_included) {
        ranges.reserve(count);
        for (int i = 0; i < count; ++i) {
            const double pos = animatedHandlePosition(i);
            ranges.append({pos, pos});
        }
        return ranges;
    }

    if (count == 1) {
        const double pos = animatedHandlePosition(0);
        ranges.append({double(d->m_minimum), pos});
        return ranges;
    }

    ranges.reserve(count - 1);
    for (int i = 0; i + 1 < count; ++i)
        ranges.append({animatedHandlePosition(i), animatedHandlePosition(i + 1)});
    return ranges;
}

int RangeSlider::findNearestMovableHandle(int targetValue) const {
    const QVector<int> pos = currentPositions();
    const QVector<bool> flags = enabledFlags();
    int bestIndex = -1;
    qint64 bestDist = std::numeric_limits<qint64>::max();

    for (int i = 0; i < pos.size(); ++i) {
        if (!flags.at(i))
            continue;
        // Check if moving handle i toward targetValue is not blocked by a disabled barrier in between.
        bool blocked = false;
        if (targetValue > pos.at(i)) {
            for (int j = i + 1; j < pos.size(); ++j) {
                if (!flags.at(j) && pos.at(j) < targetValue) {
                    blocked = true;
                    break;
                }
            }
        } else if (targetValue < pos.at(i)) {
            for (int j = i - 1; j >= 0; --j) {
                if (!flags.at(j) && pos.at(j) > targetValue) {
                    blocked = true;
                    break;
                }
            }
        }
        if (blocked)
            continue;

        const qint64 dist = std::llabs(qint64(pos.at(i)) - qint64(targetValue));
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = i;
        }
    }

    if (bestIndex >= 0)
        return bestIndex;

    // Fallback: closest enabled handle even if clamped by a barrier.
    for (int i = 0; i < pos.size(); ++i) {
        if (!flags.at(i))
            continue;
        const qint64 dist = std::llabs(qint64(pos.at(i)) - qint64(targetValue));
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = i;
        }
    }
    return bestIndex;
}

int RangeSlider::firstEnabledHandle() const {
    for (int i = 0; i < handleCount(); ++i) {
        if (d->m_handles.at(static_cast<size_t>(i))->enabled)
            return i;
    }
    return -1;
}

int RangeSlider::nextEnabledHandle(int from, int direction) const {
    const int count = handleCount();
    int index = from + direction;
    while (index >= 0 && index < count) {
        if (d->m_handles.at(static_cast<size_t>(index))->enabled)
            return index;
        index += direction;
    }
    return -1;
}

double RangeSlider::animatedHandlePosition(int index) const {
    if (index < 0 || index >= handleCount())
        return double(d->m_minimum);
    const auto& node = d->m_handles.at(static_cast<size_t>(index));
    const bool isDragging = d->isHandleDragging(index);
    if (isDragging || node->position.isRunning())
        return node->position.current().toDouble();
    return double(node->sliderPosition);
}

bool RangeSlider::event(QEvent* event) {
    switch (event->type()) {
        case QEvent::HoverEnter:
        case QEvent::Enter:
            d->m_hovered = true;
            refreshStateTargets();
            break;
        case QEvent::HoverLeave:
        case QEvent::Leave:
            d->m_hovered = false;
            d->m_hoveredHandle = -1;
            d->m_hoveredSegment = -1;
            setCursor(Qt::ArrowCursor);
            refreshStateTargets();
            updateTooltips();
            break;
        case QEvent::EnabledChange:
            if (!isEnabled()) {
                d->m_hovered = false;
                d->m_hoveredHandle = -1;
                d->m_hoveredSegment = -1;
                d->m_pressedHandle = -1;
                d->m_draggingSegment = -1;
                updateTooltips(true);
            }
            refreshStateTargets(true);
            update();
            break;
        case QEvent::FontChange:
        case QEvent::StyleChange:
        case QEvent::LayoutDirectionChange:
            updateLayoutCache();
            updateGeometry();
            update();
            updateTooltips();
            break;
        case QEvent::ParentChange:
            attachWindowFilter();
            break;
        default:
            break;
    }
    return QWidget::event(event);
}

bool RangeSlider::eventFilter(QObject* watched, QEvent* event) {
    if (watched == d->m_watchedWindow) {
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize)
            updateTooltips();
        else if (event->type() == QEvent::Hide || event->type() == QEvent::WindowDeactivate)
            updateTooltips(true);
    }
    return QWidget::eventFilter(watched, event);
}

bool RangeSlider::focusNextPrevChild(bool next) {
    if (hasFocus() && handleCount() > 1) {
        const int nextIndex = nextEnabledHandle(d->m_activeHandle, next ? 1 : -1);
        if (nextIndex >= 0) {
            setActiveHandle(nextIndex);
            return true;
        }
    }
    return QWidget::focusNextPrevChild(next);
}

void RangeSlider::paintEvent(QPaintEvent*) {
    const RendererPtr renderer = sliderRenderer();
    SliderPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SliderStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    d->m_layout = SliderStylePainter::computeLayout(option.contentRect, option, *renderer);

    QVector<SurfaceFillTransition*> handleFills;
    handleFills.reserve(handleCount());
    for (auto& node : d->m_handles)
        handleFills.push_back(&node->fill);

    QPainter painter(this);
    SliderPaintResources resources{*this, *d->m_pipeline, d->m_railFill, d->m_trackFill, std::move(handleFills)};
    SliderStylePainter::draw(painter, option, *renderer, resources);
}

void RangeSlider::initLayoutOption(SliderLayoutOption& option) const {
    option.kind = SliderKind::Range;
    option.orientation = d->m_orientation;
    option.reverse = d->m_reverse;
    option.tickPosition = d->m_tickPosition;
    option.tickInterval = d->m_tickInterval;
    option.marks = d->m_sortedMarks;
    option.style = d->m_style;
    option.font = font();
    option.direction = layoutDirection();
}

void RangeSlider::initPaintOption(SliderPaintOption& option) const {
    const bool widgetEnabled = isEnabled();
    const int count = handleCount();
    const double mid = (double(d->m_minimum) + double(d->m_maximum)) / 2.0;

    option.rect = QRectF(rect());
    option.contentRect = QRectF(contentsRect());
    option.enabled = widgetEnabled;
    option.hovered = widgetEnabled && (d->m_hovered || d->m_hoveredHandle >= 0 || d->m_hoveredSegment >= 0);
    StateSet states = SliderThemeSync::interactionStates(*this, {});
    if (option.hovered)
        states |= StyleState::Hover;
    if (d->m_pressedHandle >= 0 || d->m_draggingSegment >= 0)
        states |= StyleState::Pressed;
    SliderThemeSync::applyMarkStates(d->m_liveStyle, states, option.style);
    option.included = d->m_included;
    option.showDots = d->m_showDots;
    option.draggableTrack = d->m_draggableTrack;
    option.minimum = d->m_minimum;
    option.maximum = d->m_maximum;
    option.singleStep = d->m_singleStep;
    option.pageStep = d->m_pageStep;
    option.startDecorationActive = count > 0 && animatedHandlePosition(0) <= mid;
    option.endDecorationActive = count > 0 && animatedHandlePosition(count - 1) >= mid;
    option.topHandleIndex = d->m_pressedHandle >= 0
        ? d->m_pressedHandle
        : (d->m_hoveredHandle >= 0 ? d->m_hoveredHandle : d->m_activeHandle);
    option.activeRanges = activeValueRanges();

    option.trackSegments.clear();
    if (d->m_included && count > 0) {
        const auto buildSegment = [&](int index, double startVal, double endVal) {
            SliderTrackSegmentState seg;
            seg.index = index;
            seg.startValue = startVal;
            seg.endValue = endVal;
            seg.hovered = widgetEnabled && d->m_hoveredSegment == index;
            seg.pressed = widgetEnabled && d->m_draggingSegment == index;
            if (!widgetEnabled || seg.pressed || (seg.hovered && d->m_draggableTrack)) {
                StateSet segmentStates = SliderThemeSync::interactionStates(*this, {});
                if (seg.hovered && d->m_draggableTrack)
                    segmentStates |= StyleState::Hover;
                if (seg.pressed)
                    segmentStates |= StyleState::Pressed;
                seg.overrideFill = d->m_liveStyle.statePlan
                    ? d->m_liveStyle.fill(StylePropertyNames::trackColor(), segmentStates)
                    : d->m_style.track.resolveStateFill(widgetEnabled, seg.hovered && d->m_draggableTrack, seg.pressed);
                seg.hasOverrideFill = true;
            }
            return seg;
        };

        if (count == 1) {
            option.trackSegments.push_back(buildSegment(0, double(d->m_minimum), animatedHandlePosition(0)));
        } else {
            option.trackSegments.reserve(count - 1);
            for (int i = 0; i + 1 < count; ++i)
                option.trackSegments.push_back(buildSegment(i, animatedHandlePosition(i), animatedHandlePosition(i + 1)));
        }
    }

    option.handles.clear();
    option.handles.reserve(count);
    for (int i = 0; i < count; ++i) {
        const auto& node = d->m_handles.at(static_cast<size_t>(i));
        const bool hEnabled = widgetEnabled && node->enabled;
        const QColor border = node->borderColor.current().isValid()
            ? node->borderColor.current().value<QColor>()
            : d->m_style.handle.borderNormal;
        const QColor iconCol = node->iconColor.current().isValid()
            ? node->iconColor.current().value<QColor>()
            : border;

        SliderHandlePaintState handle;
        handle.index = i;
        handle.value = animatedHandlePosition(i);
        handle.size = node->size.current().isValid() ? node->size.current().toDouble() : double(d->m_style.handle.normalSize);
        handle.enabled = hEnabled;
        handle.hovered = hEnabled && d->m_hoveredHandle == i;
        handle.pressed = hEnabled && d->isHandleDragging(i);
        handle.focused = hasFocus() && d->m_activeHandle == i;
        handle.borderColor = border;
        handle.iconColor = iconCol;
        option.handles.push_back(handle);
    }
}

QString RangeSlider::formatTooltip(int value, int handleIndex) const {
    if (d->m_tooltipFormatter)
        return d->m_tooltipFormatter(value, handleIndex);
    return QString::number(value);
}

void RangeSlider::mousePressEvent(QMouseEvent* event) {
    if (!isEnabled() || event->button() != Qt::LeftButton || handleCount() == 0) {
        QWidget::mousePressEvent(event);
        return;
    }

    event->accept();
    setFocus(Qt::MouseFocusReason);
    updateLayoutCache();

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif

    const qreal mainCoord = d->m_orientation == Qt::Horizontal ? pos.x() : pos.y();
    const qreal crossCoord = d->m_orientation == Qt::Horizontal ? pos.y() : pos.x();
    const qreal hitRadius = d->effectiveHitRadius();

    const QVector<qreal> coords = handleCoordinates();
    const QVector<bool> flags = enabledFlags();

    d->m_railJumpedOnPress = false;
    d->m_preRailJumpValues.clear();

    // 1. Check direct handle hit.
    if (std::abs(crossCoord - d->m_layout.crossCenter) <= hitRadius) {
        const SliderHitOptions hitOptions{hitRadius, d->m_activeHandle};
        const int hitIndex = SliderMath::findClosestHandle(coords, flags, mainCoord, d->axis(), hitOptions);
        if (hitIndex >= 0) {
            d->m_pressedHandle = hitIndex;
            d->m_hoveredHandle = hitIndex;
            setActiveHandle(hitIndex);
            syncHandleAnimations(true);
            refreshStateTargets();
            update();
            updateTooltips();
            emit sliderPressed(hitIndex);
            return;
        }
    }

    // 2. Check draggable track segment hit.
    if (d->m_draggableTrack && d->m_included && handleCount() >= 2
        && std::abs(crossCoord - d->m_layout.crossCenter) <= qMax(hitRadius, qreal(d->m_style.track.thickness) + 6.0)) {
        const int segIndex = SliderMath::findTrackSegment(coords, mainCoord);
        if (segIndex >= 0 && segIndex + 1 < handleCount() && flags.at(segIndex) && flags.at(segIndex + 1)) {
            d->m_draggingSegment = segIndex;
            d->m_hoveredSegment = segIndex;
            d->m_dragStartCoord = mainCoord;
            d->m_dragStartPositions = currentPositions();
            setActiveHandle(segIndex);
            syncHandleAnimations(true);
            setCursor(Qt::ClosedHandCursor);
            refreshStateTargets();
            update();
            updateTooltips();
            emit sliderPressed(segIndex);
            return;
        }
    }

    // 3. Click on rail: move nearest movable enabled handle to clicked raw value and allow free dragging.
    const double rawValue = SliderMath::coordinateToValue(mainCoord, d->range(), d->axis());
    const int targetHandle = findNearestMovableHandle(qRound(rawValue));
    if (targetHandle < 0)
        return;

    const QVector<int> beforeJump = currentPositions();
    if (d->m_editable) {
        d->m_preRailJumpValues = beforeJump;
        d->m_railJumpedOnPress = true;
    }

    int idx = targetHandle;
    const int count = handleCount();
    double clampedRaw = rawValue;
    if (d->m_crossingBehavior == CrossingBehavior::Clamp) {
        const double lower = idx > 0 ? double(d->m_handles.at(static_cast<size_t>(idx - 1))->sliderPosition) + d->m_minimumDistance : double(d->m_minimum);
        const double upper = idx + 1 < count ? double(d->m_handles.at(static_cast<size_t>(idx + 1))->sliderPosition) - d->m_minimumDistance : double(d->m_maximum);
        clampedRaw = lower <= upper ? qBound(lower, rawValue, upper) : animatedHandlePosition(idx);
    } else {
        int blockStart = idx;
        while (blockStart > 0 && d->m_handles.at(static_cast<size_t>(blockStart - 1))->enabled)
            --blockStart;
        int blockEnd = idx;
        while (blockEnd + 1 < count && d->m_handles.at(static_cast<size_t>(blockEnd + 1))->enabled)
            ++blockEnd;
        const double blockMin = blockStart > 0 ? double(d->m_handles.at(static_cast<size_t>(blockStart - 1))->sliderPosition) + d->m_minimumDistance : double(d->m_minimum);
        const double blockMax = blockEnd + 1 < count ? double(d->m_handles.at(static_cast<size_t>(blockEnd + 1))->sliderPosition) - d->m_minimumDistance : double(d->m_maximum);
        clampedRaw = blockMin <= blockMax ? qBound(blockMin, rawValue, blockMax) : animatedHandlePosition(idx);
        while (idx > blockStart && clampedRaw < double(d->m_handles.at(static_cast<size_t>(idx - 1))->sliderPosition)) {
            std::swap(d->m_handles[static_cast<size_t>(idx)], d->m_handles[static_cast<size_t>(idx - 1)]);
            --idx;
        }
        while (idx < blockEnd && clampedRaw > double(d->m_handles.at(static_cast<size_t>(idx + 1))->sliderPosition)) {
            std::swap(d->m_handles[static_cast<size_t>(idx)], d->m_handles[static_cast<size_t>(idx + 1)]);
            ++idx;
        }
    }

    d->m_pressedHandle = idx;
    d->m_hoveredHandle = idx;
    setActiveHandle(idx);
    d->m_handles.at(static_cast<size_t>(idx))->position.setTarget(clampedRaw, true);
    emit sliderPressed(idx);

    const bool discreteSnap = d->m_snapToMarksOnly || d->m_singleStep > 1 || (d->m_crossingBehavior == CrossingBehavior::Swap && d->m_minimumDistance > 0);
    if (!discreteSnap) {
        const int rounded = qBound(d->m_minimum, qRound(clampedRaw), d->m_maximum);
        auto& node = d->m_handles.at(static_cast<size_t>(idx));
        const bool posChanged = node->sliderPosition != rounded;
        const bool valChanged = d->m_tracking && node->value != rounded;
        node->sliderPosition = rounded;
        if (d->m_tracking)
            node->value = rounded;
        if (posChanged)
            emit sliderMoved(idx, rounded);
        if (valChanged) {
            emit valueChanged(idx, rounded);
            emit valuesChanged(values());
        }
    }

    refreshStateTargets();
    update();
    updateTooltips();
}

void RangeSlider::mouseMoveEvent(QMouseEvent* event) {
    if (!isEnabled() || handleCount() == 0) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    updateLayoutCache();

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif

    const qreal mainCoord = d->m_orientation == Qt::Horizontal ? pos.x() : pos.y();
    const qreal crossCoord = d->m_orientation == Qt::Horizontal ? pos.y() : pos.x();

    if (d->m_pressedHandle >= 0 && (event->buttons() & Qt::LeftButton)) {
        event->accept();
        const double rawValue = SliderMath::coordinateToValue(mainCoord, d->range(), d->axis());
        int idx = d->m_pressedHandle;
        const int count = handleCount();
        double clampedRaw = rawValue;

        if (d->m_crossingBehavior == CrossingBehavior::Clamp) {
            const double lower = idx > 0 ? double(d->m_handles.at(static_cast<size_t>(idx - 1))->sliderPosition) + d->m_minimumDistance : double(d->m_minimum);
            const double upper = idx + 1 < count ? double(d->m_handles.at(static_cast<size_t>(idx + 1))->sliderPosition) - d->m_minimumDistance : double(d->m_maximum);
            clampedRaw = lower <= upper ? qBound(lower, rawValue, upper) : animatedHandlePosition(idx);
        } else {
            int blockStart = idx;
            while (blockStart > 0 && d->m_handles.at(static_cast<size_t>(blockStart - 1))->enabled)
                --blockStart;
            int blockEnd = idx;
            while (blockEnd + 1 < count && d->m_handles.at(static_cast<size_t>(blockEnd + 1))->enabled)
                ++blockEnd;
            const double blockMin = blockStart > 0 ? double(d->m_handles.at(static_cast<size_t>(blockStart - 1))->sliderPosition) + d->m_minimumDistance : double(d->m_minimum);
            const double blockMax = blockEnd + 1 < count ? double(d->m_handles.at(static_cast<size_t>(blockEnd + 1))->sliderPosition) - d->m_minimumDistance : double(d->m_maximum);
            clampedRaw = blockMin <= blockMax ? qBound(blockMin, rawValue, blockMax) : animatedHandlePosition(idx);
            while (idx > blockStart && clampedRaw < double(d->m_handles.at(static_cast<size_t>(idx - 1))->sliderPosition)) {
                std::swap(d->m_handles[static_cast<size_t>(idx)], d->m_handles[static_cast<size_t>(idx - 1)]);
                --idx;
            }
            while (idx < blockEnd && clampedRaw > double(d->m_handles.at(static_cast<size_t>(idx + 1))->sliderPosition)) {
                std::swap(d->m_handles[static_cast<size_t>(idx)], d->m_handles[static_cast<size_t>(idx + 1)]);
                ++idx;
            }
            if (idx != d->m_pressedHandle) {
                d->m_pressedHandle = idx;
                d->m_hoveredHandle = idx;
                setActiveHandle(idx);
            }
        }

        auto& node = d->m_handles.at(static_cast<size_t>(idx));
        node->position.setTarget(clampedRaw, true);

        const bool discreteSnap = d->m_snapToMarksOnly || d->m_singleStep > 1 || (d->m_crossingBehavior == CrossingBehavior::Swap && d->m_minimumDistance > 0);
        if (!discreteSnap) {
            const int rounded = qBound(d->m_minimum, qRound(clampedRaw), d->m_maximum);
            const bool posChanged = node->sliderPosition != rounded;
            const bool valChanged = d->m_tracking && node->value != rounded;
            node->sliderPosition = rounded;
            if (d->m_tracking)
                node->value = rounded;
            if (posChanged)
                emit sliderMoved(idx, rounded);
            if (valChanged) {
                emit valueChanged(idx, rounded);
                emit valuesChanged(values());
            }
        }

        update();
        updateTooltips();
        return;
    }

    if (d->m_draggingSegment >= 0 && (event->buttons() & Qt::LeftButton)) {
        event->accept();
        const int left = d->m_draggingSegment;
        const int right = left + 1;
        const int count = handleCount();
        if (left >= 0 && right < count && d->m_dragStartPositions.size() == count) {
            const SliderRange range = d->range();
            const SliderAxis axis = d->axis();
            const double startVal = SliderMath::coordinateToValue(d->m_dragStartCoord, range, axis);
            const double currVal = SliderMath::coordinateToValue(mainCoord, range, axis);
            const double span = double(d->m_dragStartPositions.at(right) - d->m_dragStartPositions.at(left));
            const double minLeft = left > 0 ? double(d->m_dragStartPositions.at(left - 1)) + d->m_minimumDistance : double(d->m_minimum);
            const double maxRight = right + 1 < count ? double(d->m_dragStartPositions.at(right + 1)) - d->m_minimumDistance : double(d->m_maximum);
            const double maxLeft = maxRight - span;
            if (minLeft <= maxLeft) {
                const double newLeftRaw = qBound(minLeft, double(d->m_dragStartPositions.at(left)) + (currVal - startVal), maxLeft);
                const double newRightRaw = newLeftRaw + span;
                d->m_handles.at(static_cast<size_t>(left))->position.setTarget(newLeftRaw, true);
                d->m_handles.at(static_cast<size_t>(right))->position.setTarget(newRightRaw, true);

                const bool discreteSnap = d->m_snapToMarksOnly || d->m_singleStep > 1;
                if (!discreteSnap) {
                    const int newLeft = qRound(newLeftRaw);
                    const int newRight = newLeft + qRound(span);
                    QVector<int> updated = currentPositions();
                    updated[left] = newLeft;
                    updated[right] = newRight;
                    bool anyChanged = false;
                    for (int idx : {left, right}) {
                        auto& node = d->m_handles.at(static_cast<size_t>(idx));
                        if (node->sliderPosition != updated.at(idx)) {
                            node->sliderPosition = updated.at(idx);
                            emit sliderMoved(idx, updated.at(idx));
                        }
                        if (d->m_tracking && node->value != updated.at(idx)) {
                            node->value = updated.at(idx);
                            emit valueChanged(idx, updated.at(idx));
                            anyChanged = true;
                        }
                    }
                    if (anyChanged)
                        emit valuesChanged(values());
                }
                update();
                updateTooltips();
            }
        }
        return;
    }

    const qreal hitRadius = d->effectiveHitRadius();
    const QVector<qreal> coords = handleCoordinates();
    const QVector<bool> flags = enabledFlags();

    int newHoveredHandle = -1;
    int newHoveredSegment = -1;
    if (std::abs(crossCoord - d->m_layout.crossCenter) <= hitRadius) {
        const SliderHitOptions hitOptions{hitRadius, d->m_activeHandle};
        newHoveredHandle = SliderMath::findClosestHandle(coords, flags, mainCoord, d->axis(), hitOptions);
        if (newHoveredHandle < 0 && d->m_draggableTrack && d->m_included && handleCount() >= 2) {
            const int seg = SliderMath::findTrackSegment(coords, mainCoord);
            if (seg >= 0 && seg + 1 < handleCount() && flags.at(seg) && flags.at(seg + 1))
                newHoveredSegment = seg;
        }
    }

    if (d->m_hoveredHandle != newHoveredHandle || d->m_hoveredSegment != newHoveredSegment) {
        d->m_hoveredHandle = newHoveredHandle;
        d->m_hoveredSegment = newHoveredSegment;
        if (newHoveredHandle >= 0)
            setCursor(Qt::PointingHandCursor);
        else if (newHoveredSegment >= 0)
            setCursor(Qt::OpenHandCursor);
        else
            setCursor(Qt::ArrowCursor);
        refreshStateTargets();
        update();
        updateTooltips();
    }
}

void RangeSlider::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || (d->m_pressedHandle < 0 && d->m_draggingSegment < 0)) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    event->accept();
    const int pressedIdx = d->m_pressedHandle;
    const int dragSeg = d->m_draggingSegment;
    const QVector<int> dragStart = d->m_dragStartPositions;

    d->m_pressedHandle = -1;
    d->m_draggingSegment = -1;
    d->m_dragStartPositions.clear();

    int releasedHandle = pressedIdx >= 0 ? pressedIdx : dragSeg;
    if (pressedIdx >= 0 && pressedIdx < handleCount()) {
        const double dropValue = d->m_handles.at(static_cast<size_t>(pressedIdx))->position.current().toDouble();
        const auto moved = SliderMath::moveHandle(currentPositions(), enabledFlags(), pressedIdx, qRound(dropValue), d->constraints());
        releasedHandle = moved.activeIndex;
        if (moved.activeIndex != d->m_activeHandle) {
            d->m_activeHandle = moved.activeIndex;
            emit activeHandleChanged(d->m_activeHandle);
        }
        applyNormalizedValues(moved.values, !d->m_animationEnabled, true);
    } else if (dragSeg >= 0 && dragSeg + 1 < handleCount() && dragStart.size() == handleCount()) {
        const double leftDrop = d->m_handles.at(static_cast<size_t>(dragSeg))->position.current().toDouble();
        const int deltaVal = qRound(leftDrop - double(dragStart.at(dragSeg)));
        const QVector<int> snapped = SliderMath::dragTrackSegment(dragStart, enabledFlags(), dragSeg, deltaVal, d->constraints());
        applyNormalizedValues(snapped, !d->m_animationEnabled, true);
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF releasePos = event->position();
#else
    const QPointF releasePos = event->localPos();
#endif
    const qreal releaseMain = d->m_orientation == Qt::Horizontal ? releasePos.x() : releasePos.y();
    const qreal releaseCross = d->m_orientation == Qt::Horizontal ? releasePos.y() : releasePos.x();
    const qreal hitRadius = d->effectiveHitRadius();
    const QVector<qreal> coords = handleCoordinates();
    const QVector<bool> flags = enabledFlags();

    int newHoveredHandle = -1;
    int newHoveredSegment = -1;
    if (rect().contains(releasePos.toPoint()) && std::abs(releaseCross - d->m_layout.crossCenter) <= hitRadius) {
        const SliderHitOptions hitOptions{hitRadius, d->m_activeHandle};
        newHoveredHandle = SliderMath::findClosestHandle(coords, flags, releaseMain, d->axis(), hitOptions);
        if (newHoveredHandle < 0 && d->m_draggableTrack && d->m_included && handleCount() >= 2) {
            const int seg = SliderMath::findTrackSegment(coords, releaseMain);
            if (seg >= 0 && seg + 1 < handleCount() && flags.at(seg) && flags.at(seg + 1))
                newHoveredSegment = seg;
        }
    }
    d->m_hoveredHandle = newHoveredHandle;
    d->m_hoveredSegment = newHoveredSegment;

    setCursor(d->m_hoveredHandle >= 0 ? Qt::PointingHandCursor : (d->m_hoveredSegment >= 0 ? Qt::OpenHandCursor : Qt::ArrowCursor));
    refreshStateTargets();
    update();
    updateTooltips();
    emit sliderReleased(releasedHandle);
}

void RangeSlider::mouseDoubleClickEvent(QMouseEvent* event) {
    if (!isEnabled() || !d->m_editable || event->button() != Qt::LeftButton) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    updateLayoutCache();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif

    const qreal mainCoord = d->m_orientation == Qt::Horizontal ? pos.x() : pos.y();
    const qreal crossCoord = d->m_orientation == Qt::Horizontal ? pos.y() : pos.x();
    const qreal hitRadius = d->effectiveHitRadius() + 1.0;
    if (std::abs(crossCoord - d->m_layout.crossCenter) > hitRadius + 4.0) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    event->accept();
    if (d->m_railJumpedOnPress && d->m_preRailJumpValues.size() == handleCount()) {
        applyNormalizedValues(d->m_preRailJumpValues, true, true);
        d->m_railJumpedOnPress = false;
        d->m_preRailJumpValues.clear();
    }
    const double rawValue = SliderMath::coordinateToValue(mainCoord, d->range(), d->axis());
    addHandle(qRound(rawValue));
}

void RangeSlider::keyPressEvent(QKeyEvent* event) {
    if (!isEnabled() || handleCount() == 0) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (d->m_activeHandle < 0 || d->m_activeHandle >= handleCount())
        d->m_activeHandle = firstEnabledHandle();
    if (d->m_activeHandle < 0) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (d->m_editable && (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)) {
        if (removeHandle(d->m_activeHandle)) {
            event->accept();
            return;
        }
    }

    if (!isHandleEnabled(d->m_activeHandle)) {
        QWidget::keyPressEvent(event);
        return;
    }

    int deltaSteps = 0;
    bool usePageStep = false;
    bool jumpToEnd = false;
    int endValue = handleValue(d->m_activeHandle);

    switch (event->key()) {
        case Qt::Key_Left:
            deltaSteps = (d->m_orientation == Qt::Horizontal && d->m_reverse) ? 1 : -1;
            break;
        case Qt::Key_Right:
            deltaSteps = (d->m_orientation == Qt::Horizontal && d->m_reverse) ? -1 : 1;
            break;
        case Qt::Key_Up:
            deltaSteps = (d->m_orientation == Qt::Vertical && d->m_reverse) ? -1 : 1;
            break;
        case Qt::Key_Down:
            deltaSteps = (d->m_orientation == Qt::Vertical && d->m_reverse) ? 1 : -1;
            break;
        case Qt::Key_PageUp:
            deltaSteps = d->m_reverse ? -1 : 1;
            usePageStep = true;
            break;
        case Qt::Key_PageDown:
            deltaSteps = d->m_reverse ? 1 : -1;
            usePageStep = true;
            break;
        case Qt::Key_Home:
            jumpToEnd = true;
            endValue = d->m_minimum;
            break;
        case Qt::Key_End:
            jumpToEnd = true;
            endValue = d->m_maximum;
            break;
        default:
            QWidget::keyPressEvent(event);
            return;
    }

    event->accept();
    const int currentVal = handleValue(d->m_activeHandle);
    int targetVal = currentVal;
    if (jumpToEnd) {
        targetVal = endValue;
    } else if (d->m_snapToMarksOnly) {
        targetVal = SliderMath::stepValue(currentVal, deltaSteps, d->constraints(true));
    } else if (usePageStep) {
        const qint64 raw = qBound(qint64(d->m_minimum), qint64(currentVal) + qint64(deltaSteps) * d->m_pageStep, qint64(d->m_maximum));
        targetVal = SliderMath::snapValue(static_cast<int>(raw), d->constraints(false));
    } else {
        targetVal = SliderMath::stepValue(currentVal, deltaSteps, d->constraints(false));
    }

    const QVector<int> current = values();
    const auto moved = SliderMath::moveHandle(current, enabledFlags(), d->m_activeHandle, targetVal, d->constraints());
    if (moved.activeIndex != d->m_activeHandle) {
        d->m_activeHandle = moved.activeIndex;
        emit activeHandleChanged(d->m_activeHandle);
    }
    if (moved.values != current)
        applyNormalizedValues(moved.values, !d->m_animationEnabled, true);
}

void RangeSlider::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateLayoutCache();
    updateTooltips();
}

void RangeSlider::moveEvent(QMoveEvent* event) {
    QWidget::moveEvent(event);
    updateTooltips();
}

void RangeSlider::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    attachWindowFilter();
    updateLayoutCache();
    refreshStateTargets(true);
    updateTooltips();
}

void RangeSlider::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    syncHandleAnimations(true);
    refreshStateTargets(true);
    updateTooltips(true);
}

void RangeSlider::focusInEvent(QFocusEvent* event) {
    QWidget::focusInEvent(event);
    if (d->m_activeHandle < 0 || d->m_activeHandle >= handleCount() || !isHandleEnabled(d->m_activeHandle)) {
        const int first = firstEnabledHandle();
        if (first >= 0)
            setActiveHandle(first);
    }
    refreshStateTargets();
    update();
}

void RangeSlider::focusOutEvent(QFocusEvent* event) {
    QWidget::focusOutEvent(event);
    refreshStateTargets();
    update();
}

} // namespace animatedwidgets
