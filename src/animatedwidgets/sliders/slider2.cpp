#include "animatedwidgets/sliders/slider2.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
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
#include <QWheelEvent>

#include <cmath>
#include <memory>
#include <utility>

namespace animatedwidgets {

struct Slider2::Private : public IThemeStyleAdapter {
    explicit Private(Slider2* owner)
        : m_owner(owner)
        , m_position(owner)
        , m_railFill(owner)
        , m_trackFill(owner)
        , m_handleFill(owner)
        , m_handleBorderColor(owner)
        , m_handleIconColor(owner)
        , m_handleSize(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                if (owner->d->m_layout.railRect.isEmpty())
                    owner->updateLayoutCache();
                return owner->d->m_layout.railRect;
            });
        });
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

    ResolvedStyle captureThemeDefaults() const override {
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

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff, bool immediate,
                                          bool forceFullSync, bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
        const ThemeApplyContext applyCtx{
            target, diff, immediate, forceFullSync, forceRendererRebind, forceEffectsRebind, errorOut
        };
        QPointer<Slider2> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            if (applyCtx.target.renderer.runtimeIdentity != 0) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createSliderRenderer(
                    applyCtx.target.renderer, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
            }
            rendererUpdated = true;
        }

        PipelineEffectSync::EffectSyncPlan effectPlan;
        const bool shouldSyncEffects = applyCtx.forceFullSync || applyCtx.forceEffectsRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects)
            || m_effectSync.hasAnyOverrides();
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.effects, effectRegistry(),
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

            SliderThemeSync::applyStyleFields(applyCtx, m_style, changes);

            if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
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
            m_owner->refreshStateTargets(applyCtx.immediate || !m_owner->isVisible() || m_style.stateAnimationDuration == 0);
        if (changes.visualChanged || changes.geometryChanged) {
            m_owner->update();
            m_owner->updateTooltip();
        }

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    SliderRange range() const {
        return {m_owner->minimum(), m_owner->maximum(), m_owner->singleStep()};
    }

    SliderAxis axis() const {
        return {m_owner->orientation(), m_owner->invertedAppearance(), m_layout.grooveStart, m_layout.grooveEnd};
    }

    SliderMath::Constraints constraints(bool snapToMarks) const {
        return {range(), &m_sortedMarks, snapToMarks, 0, SliderMath::CrossingPolicy::Clamp};
    }

    SliderMath::Constraints constraints() const {
        return constraints(m_snapToMarksOnly);
    }

    Slider2* m_owner = nullptr;
    ValueTransition m_position;
    SurfaceFillTransition m_railFill;
    SurfaceFillTransition m_trackFill;
    SurfaceFillTransition m_handleFill;
    ValueTransition m_handleBorderColor;
    ValueTransition m_handleIconColor;
    ValueTransition m_handleSize;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;

    SliderStyle m_style;
    SliderStyleFieldTracker m_fieldTracker;
    QVector<SliderMark> m_rawMarks;
    QVector<SliderMark> m_sortedMarks;
    SliderTooltipFormatter m_tooltipFormatter;
    QPointer<SliderTooltipPopup> m_tooltip;
    QPointer<QWidget> m_watchedWindow;
    SliderLayout m_layout;

    bool m_animationEnabled = true;
    bool m_included = true;
    bool m_showDots = false;
    bool m_snapToMarksOnly = false;
    bool m_hasStartPoint = false;
    int m_startPoint = 0;

    bool m_pointerInput = false;
    bool m_draggingFree = false;
    bool m_hovered = false;
    bool m_handleHovered = false;
    bool m_suppressValueSnap = false;
    bool m_suppressPositionSync = false;
    int m_lastMinimum = 0;
    int m_lastMaximum = 99;
};

Slider2::Slider2(QWidget* parent)
    : QSlider(parent)
    , d(new Private(this))
{
    initialize();
}

Slider2::Slider2(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent)
    , d(new Private(this))
{
    initialize();
}

Slider2::~Slider2() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
    detachWindowFilter();
    if (d->m_tooltip)
        d->m_tooltip->hideTooltip();
}

void Slider2::setSliderRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            if (renderer)
                patch.setRenderer(RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererSpec::defaultRenderer());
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
        updateTooltip();
    }
}

Slider2::RendererPtr Slider2::sliderRenderer() const {
    return d->m_renderer ? d->m_renderer : SliderStylePainter::defaultRenderer();
}

void Slider2::resetSliderRenderer() {
    setSliderRenderer({});
}

QString Slider2::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void Slider2::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* Slider2::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void Slider2::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* Slider2::themeBinding() const {
    return d->m_themeBinding;
}

void Slider2::resetThemeOverrides() {
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void Slider2::clearStateAnimationDurationOverride() {
    d->m_fieldTracker.stateAnimationDuration.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void Slider2::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.glass() = GlassPatch{};
        });
        d->m_themeBinding->syncNow(true);
    }
}

void Slider2::clearRendererOverride() {
    const auto previous = sliderRenderer();
    d->m_explicitRenderer.clear();
    d->m_renderer.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.renderer() = PatchValue<RendererSpec>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        if (d->m_themeBinding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed)
            return;
    }
    if (previous != sliderRenderer()) {
        updateLayoutCache();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
        updateTooltip();
    }
}

void Slider2::resetEffectOverrides(const QString& effectId) {
    if (d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId) && d->m_themeBinding)
        d->m_themeBinding->syncNow(true);
}

void Slider2::initialize() {
    setMouseTracking(true);
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::StrongFocus);

    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();

    d->m_position.setDuration(300);
    d->m_position.setEasingCurve(QEasingCurve::OutCubic);
    d->m_position.setTarget(double(value()), true);

    d->m_railFill.setDuration(300);
    d->m_trackFill.setDuration(300);
    d->m_handleFill.setDuration(300);
    ColorTransitionUtils::configure(d->m_handleBorderColor);
    ColorTransitionUtils::configure(d->m_handleIconColor);
    d->m_handleSize.setEasingCurve(QEasingCurve::OutCubic);

    const auto onStateAnim = [this] {
        update();
        if (d->m_tooltip && d->m_tooltip->isVisible())
            updateTooltip();
    };
    connect(&d->m_position, &ValueTransition::valueChanged, this, onStateAnim);
    connect(&d->m_railFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_handleFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_handleBorderColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_handleIconColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_handleSize, &ValueTransition::valueChanged, this, onStateAnim);

    connect(this, &QSlider::valueChanged, this, [this](int currentValue) {
        if (!d->m_suppressValueSnap && d->m_snapToMarksOnly) {
            const int snapped = SliderMath::snapValue(currentValue, d->constraints(true));
            if (snapped != currentValue) {
                d->m_suppressValueSnap = true;
                setValue(snapped);
                d->m_suppressValueSnap = false;
                return;
            }
        }
        const bool rangeChanged = d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum();
        d->m_lastMinimum = minimum();
        d->m_lastMaximum = maximum();
        if (!d->m_draggingFree && !d->m_suppressPositionSync)
            d->m_position.setTarget(double(currentValue), rangeChanged || !d->m_animationEnabled || d->m_pointerInput || isSliderDown());
        updateTooltip();
    });
    connect(this, &QSlider::sliderMoved, this, [this](int position) {
        if (isSliderDown() && !d->m_draggingFree && !d->m_suppressPositionSync) {
            d->m_position.setTarget(double(position), true);
            updateTooltip();
        }
    });

    updateLayoutCache();
    refreshStateTargets(true);
    d->m_themeBinding = new ThemeBinding(
        this, StyleSelector::make(QStringLiteral("slider"), QStringLiteral("single")), d.get());
}

bool Slider2::animationEnabled() const {
    return d->m_animationEnabled;
}

void Slider2::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled) {
        d->m_position.setTarget(double(sliderPosition()), true);
        refreshStateTargets(true);
    }
}

int Slider2::animationDuration() const {
    return d->m_position.duration();
}

void Slider2::setAnimationDuration(int duration) {
    d->m_position.setDuration(qMax(0, duration));
    if (duration <= 0)
        d->m_position.setTarget(double(sliderPosition()), true);
}

QEasingCurve::Type Slider2::animationEasingCurve() const {
    return d->m_position.easingCurve().type();
}

void Slider2::setAnimationEasingCurve(QEasingCurve::Type type) {
    d->m_position.setEasingCurve(QEasingCurve(type));
}

bool Slider2::isIncluded() const {
    return d->m_included;
}

void Slider2::setIncluded(bool included) {
    if (d->m_included == included)
        return;
    d->m_included = included;
    update();
}

bool Slider2::showDots() const {
    return d->m_showDots;
}

void Slider2::setShowDots(bool show) {
    if (d->m_showDots == show)
        return;
    d->m_showDots = show;
    update();
}

bool Slider2::snapToMarksOnly() const {
    return d->m_snapToMarksOnly;
}

void Slider2::setSnapToMarksOnly(bool enabled) {
    if (d->m_snapToMarksOnly == enabled)
        return;
    d->m_snapToMarksOnly = enabled;
    if (enabled) {
        const int snapped = SliderMath::snapValue(value(), d->constraints(true));
        if (snapped != value())
            setValue(snapped);
    }
    update();
}

bool Slider2::hasStartPoint() const {
    return d->m_hasStartPoint;
}

void Slider2::setHasStartPoint(bool enabled) {
    if (d->m_hasStartPoint == enabled)
        return;
    d->m_hasStartPoint = enabled;
    update();
}

int Slider2::startPoint() const {
    return d->m_startPoint;
}

void Slider2::setStartPoint(int point) {
    if (d->m_startPoint == point)
        return;
    d->m_startPoint = point;
    if (d->m_hasStartPoint)
        update();
}

void Slider2::clearStartPoint() {
    if (!d->m_hasStartPoint)
        return;
    d->m_hasStartPoint = false;
    update();
}

bool Slider2::isReverse() const {
    return invertedAppearance();
}

void Slider2::setReverse(bool reverse) {
    if (invertedAppearance() == reverse && invertedControls() == reverse)
        return;
    setInvertedAppearance(reverse);
    setInvertedControls(reverse);
    updateLayoutCache();
    update();
    updateTooltip();
}

QVector<SliderMark> Slider2::marks() const {
    return d->m_sortedMarks;
}

void Slider2::setMarks(const QVector<SliderMark>& marks) {
    d->m_rawMarks = marks;
    rebuildMarks();
    if (d->m_snapToMarksOnly) {
        const int snapped = SliderMath::snapValue(value(), d->constraints(true));
        if (snapped != value())
            setValue(snapped);
    }
    updateLayoutCache();
    updateGeometry();
    update();
}

void Slider2::clearMarks() {
    if (d->m_rawMarks.isEmpty() && d->m_sortedMarks.isEmpty())
        return;
    d->m_rawMarks.clear();
    d->m_sortedMarks.clear();
    updateLayoutCache();
    updateGeometry();
    update();
}

const SliderStyle& Slider2::sliderStyle() const {
    return d->m_style;
}

void Slider2::setSliderStyle(const SliderStyle& style) {
    d->m_style = style;
    if (SliderThemeSync::syncStyleObjectOverrides(d->m_style, d->m_fieldTracker, d->m_themeBinding)
        == ThemeBinding::SyncOutcome::Destroyed) {
        return;
    }
    applyStyleUpdate(true);
}

int Slider2::stateAnimationDuration() const {
    return d->m_style.stateAnimationDuration;
}

void Slider2::setStateAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    d->m_fieldTracker.stateAnimationDuration.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::set(clamped);
        });
    }
    if (d->m_style.stateAnimationDuration == clamped)
        return;
    d->m_style.stateAnimationDuration = clamped;
    applyStyleUpdate(false);
}

QString Slider2::railNormal() const {
    return d->m_style.rail.normalCss();
}

void Slider2::setRailNormal(const QString& css) {
    setRailNormalFill(SurfaceFill::fromCssString(css));
}

void Slider2::setRailNormal(const QColor& color) {
    setRailNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::railNormalFill() const {
    return d->m_style.rail.resolvedNormalFill();
}

void Slider2::setRailNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.normal = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_style.rail.resolvedNormalFill() == fill && d->m_style.rail.hasNormalFill)
        return;
    d->m_style.rail.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::railHover() const {
    return d->m_style.rail.hoverCss();
}

void Slider2::setRailHover(const QString& css) {
    setRailHoverFill(SurfaceFill::fromCssString(css));
}

void Slider2::setRailHover(const QColor& color) {
    setRailHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::railHoverFill() const {
    return d->m_style.rail.resolvedHoverFill();
}

void Slider2::setRailHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railHover.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.hover = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_style.rail.resolvedHoverFill() == fill && d->m_style.rail.hasHoverFill)
        return;
    d->m_style.rail.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::railDisabled() const {
    return d->m_style.rail.disabledCss();
}

void Slider2::setRailDisabled(const QString& css) {
    setRailDisabledFill(SurfaceFill::fromCssString(css));
}

void Slider2::setRailDisabled(const QColor& color) {
    setRailDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::railDisabledFill() const {
    return d->m_style.rail.resolvedDisabledFill();
}

void Slider2::setRailDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.railDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.disabled = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_style.rail.resolvedDisabledFill() == fill && d->m_style.rail.hasDisabledFill)
        return;
    d->m_style.rail.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

int Slider2::railThickness() const {
    return d->m_style.rail.thickness;
}

void Slider2::setRailThickness(int thickness) {
    if (d->m_style.rail.thickness == thickness)
        return;
    d->m_style.rail.thickness = thickness;
    applyStyleUpdate(true);
}

int Slider2::railCornerRadius() const {
    return d->m_style.rail.cornerRadius;
}

void Slider2::setRailCornerRadius(int radius) {
    if (d->m_style.rail.cornerRadius == radius)
        return;
    d->m_style.rail.cornerRadius = radius;
    applyStyleUpdate(false);
}

QString Slider2::trackNormal() const {
    return d->m_style.track.normalCss();
}

void Slider2::setTrackNormal(const QString& css) {
    setTrackNormalFill(SurfaceFill::fromCssString(css));
}

void Slider2::setTrackNormal(const QColor& color) {
    setTrackNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::trackNormalFill() const {
    return d->m_style.track.resolvedNormalFill();
}

void Slider2::setTrackNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("trackNormal"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.track.resolvedNormalFill() == fill && d->m_style.track.hasNormalFill)
        return;
    d->m_style.track.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::trackHover() const {
    return d->m_style.track.hoverCss();
}

void Slider2::setTrackHover(const QString& css) {
    setTrackHoverFill(SurfaceFill::fromCssString(css));
}

void Slider2::setTrackHover(const QColor& color) {
    setTrackHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::trackHoverFill() const {
    return d->m_style.track.resolvedHoverFill();
}

void Slider2::setTrackHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackHover.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("trackHover"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.track.resolvedHoverFill() == fill && d->m_style.track.hasHoverFill)
        return;
    d->m_style.track.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::trackPressed() const {
    return d->m_style.track.pressedCss();
}

void Slider2::setTrackPressed(const QString& css) {
    setTrackPressedFill(SurfaceFill::fromCssString(css));
}

void Slider2::setTrackPressed(const QColor& color) {
    setTrackPressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::trackPressedFill() const {
    return d->m_style.track.resolvedPressedFill();
}

void Slider2::setTrackPressedFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackPressed.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("trackPressed"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.track.resolvedPressedFill() == fill && d->m_style.track.hasPressedFill)
        return;
    d->m_style.track.setPressedFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::trackDisabled() const {
    return d->m_style.track.disabledCss();
}

void Slider2::setTrackDisabled(const QString& css) {
    setTrackDisabledFill(SurfaceFill::fromCssString(css));
}

void Slider2::setTrackDisabled(const QColor& color) {
    setTrackDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::trackDisabledFill() const {
    return d->m_style.track.resolvedDisabledFill();
}

void Slider2::setTrackDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("trackDisabled"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.track.resolvedDisabledFill() == fill && d->m_style.track.hasDisabledFill)
        return;
    d->m_style.track.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

int Slider2::trackThickness() const {
    return d->m_style.track.thickness;
}

void Slider2::setTrackThickness(int thickness) {
    if (d->m_style.track.thickness == thickness)
        return;
    d->m_style.track.thickness = thickness;
    applyStyleUpdate(true);
}

int Slider2::trackCornerRadius() const {
    return d->m_style.track.cornerRadius;
}

void Slider2::setTrackCornerRadius(int radius) {
    if (d->m_style.track.cornerRadius == radius)
        return;
    d->m_style.track.cornerRadius = radius;
    applyStyleUpdate(false);
}

QString Slider2::handleNormal() const {
    return d->m_style.handle.normalCss();
}

void Slider2::setHandleNormal(const QString& css) {
    setHandleNormalFill(SurfaceFill::fromCssString(css));
}

void Slider2::setHandleNormal(const QColor& color) {
    setHandleNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::handleNormalFill() const {
    return d->m_style.handle.resolvedNormalFill();
}

void Slider2::setHandleNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("handleNormal"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.handle.resolvedNormalFill() == fill && d->m_style.handle.hasNormalFill)
        return;
    d->m_style.handle.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::handleHover() const {
    return d->m_style.handle.hoverCss();
}

void Slider2::setHandleHover(const QString& css) {
    setHandleHoverFill(SurfaceFill::fromCssString(css));
}

void Slider2::setHandleHover(const QColor& color) {
    setHandleHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::handleHoverFill() const {
    return d->m_style.handle.resolvedHoverFill();
}

void Slider2::setHandleHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleHover.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("handleHover"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.handle.resolvedHoverFill() == fill && d->m_style.handle.hasHoverFill)
        return;
    d->m_style.handle.setHoverFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::handlePressed() const {
    return d->m_style.handle.pressedCss();
}

void Slider2::setHandlePressed(const QString& css) {
    setHandlePressedFill(SurfaceFill::fromCssString(css));
}

void Slider2::setHandlePressed(const QColor& color) {
    setHandlePressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::handlePressedFill() const {
    return d->m_style.handle.resolvedPressedFill();
}

void Slider2::setHandlePressedFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handlePressed.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("handlePressed"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.handle.resolvedPressedFill() == fill && d->m_style.handle.hasPressedFill)
        return;
    d->m_style.handle.setPressedFillValue(fill);
    applyStyleUpdate(false);
}

QString Slider2::handleDisabled() const {
    return d->m_style.handle.disabledCss();
}

void Slider2::setHandleDisabled(const QString& css) {
    setHandleDisabledFill(SurfaceFill::fromCssString(css));
}

void Slider2::setHandleDisabled(const QColor& color) {
    setHandleDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::handleDisabledFill() const {
    return d->m_style.handle.resolvedDisabledFill();
}

void Slider2::setHandleDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("handleDisabled"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.handle.resolvedDisabledFill() == fill && d->m_style.handle.hasDisabledFill)
        return;
    d->m_style.handle.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QColor Slider2::handleBorderNormal() const {
    return d->m_style.handle.borderNormal;
}

void Slider2::setHandleBorderNormal(const QColor& color) {
    d->m_fieldTracker.handleBorderNormal.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.normal = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.handle.borderNormal == color)
        return;
    d->m_style.handle.borderNormal = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleBorderHover() const {
    return d->m_style.handle.borderHover;
}

void Slider2::setHandleBorderHover(const QColor& color) {
    d->m_fieldTracker.handleBorderHover.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.hover = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.handle.borderHover == color)
        return;
    d->m_style.handle.borderHover = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleBorderPressed() const {
    return d->m_style.handle.borderPressed;
}

void Slider2::setHandleBorderPressed(const QColor& color) {
    d->m_fieldTracker.handleBorderPressed.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.pressed = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.handle.borderPressed == color)
        return;
    d->m_style.handle.borderPressed = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleBorderDisabled() const {
    return d->m_style.handle.borderDisabled;
}

void Slider2::setHandleBorderDisabled(const QColor& color) {
    d->m_fieldTracker.handleBorderDisabled.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.disabled = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.handle.borderDisabled == color)
        return;
    d->m_style.handle.borderDisabled = color;
    applyStyleUpdate(false);
}

int Slider2::handleBorderWidth() const {
    return d->m_style.handle.borderWidth;
}

void Slider2::setHandleBorderWidth(int width) {
    if (d->m_style.handle.borderWidth == width)
        return;
    d->m_style.handle.borderWidth = width;
    applyStyleUpdate(true);
}

QColor Slider2::handleFocusRingColor() const {
    return d->m_style.handle.focusRingColor;
}

void Slider2::setHandleFocusRingColor(const QColor& color) {
    d->m_fieldTracker.handleFocusRing.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("handleFocusRing"), color);
        });
    }
    if (d->m_style.handle.focusRingColor == color)
        return;
    d->m_style.handle.focusRingColor = color;
    applyStyleUpdate(false);
}

int Slider2::handleFocusRingWidth() const {
    return d->m_style.handle.focusRingWidth;
}

void Slider2::setHandleFocusRingWidth(int width) {
    if (d->m_style.handle.focusRingWidth == width)
        return;
    d->m_style.handle.focusRingWidth = width;
    applyStyleUpdate(true);
}

int Slider2::handleNormalSize() const {
    return d->m_style.handle.normalSize;
}

void Slider2::setHandleNormalSize(int size) {
    if (d->m_style.handle.normalSize == size)
        return;
    d->m_style.handle.normalSize = size;
    applyStyleUpdate(true);
}

int Slider2::handleHoverSize() const {
    return d->m_style.handle.hoverSize;
}

void Slider2::setHandleHoverSize(int size) {
    if (d->m_style.handle.hoverSize == size)
        return;
    d->m_style.handle.hoverSize = size;
    applyStyleUpdate(true);
}

int Slider2::handlePressedSize() const {
    return d->m_style.handle.pressedSize;
}

void Slider2::setHandlePressedSize(int size) {
    if (d->m_style.handle.pressedSize == size)
        return;
    d->m_style.handle.pressedSize = size;
    applyStyleUpdate(true);
}

SliderHandleShape Slider2::handleShape() const {
    return d->m_style.handle.shape;
}

void Slider2::setHandleShape(SliderHandleShape shape) {
    if (int(shape) < int(SliderHandleShape::Circle) || int(shape) > int(SliderHandleShape::None))
        return;
    if (d->m_style.handle.shape == shape)
        return;
    d->m_style.handle.shape = shape;
    applyStyleUpdate(true);
}

int Slider2::handleCornerRadius() const {
    return d->m_style.handle.cornerRadius;
}

void Slider2::setHandleCornerRadius(int radius) {
    if (d->m_style.handle.cornerRadius == radius)
        return;
    d->m_style.handle.cornerRadius = radius;
    applyStyleUpdate(false);
}

QIcon Slider2::handleIcon() const {
    return d->m_style.handle.icon;
}

void Slider2::setHandleIcon(const QIcon& icon) {
    d->m_style.handle.icon = icon;
    applyStyleUpdate(true);
}

QSize Slider2::handleIconSize() const {
    return d->m_style.handle.iconSize;
}

void Slider2::setHandleIconSize(const QSize& size) {
    if (d->m_style.handle.iconSize == size)
        return;
    d->m_style.handle.iconSize = size;
    applyStyleUpdate(true);
}

bool Slider2::handleIconHint() const {
    return d->m_style.handle.iconHint;
}

void Slider2::setHandleIconHint(bool enabled) {
    if (d->m_style.handle.iconHint == enabled)
        return;
    d->m_style.handle.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor Slider2::handleIconNormal() const {
    return d->m_style.handle.iconNormal;
}

void Slider2::setHandleIconNormal(const QColor& color) {
    if (d->m_style.handle.iconNormal == color)
        return;
    d->m_style.handle.iconNormal = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleIconHover() const {
    return d->m_style.handle.iconHover;
}

void Slider2::setHandleIconHover(const QColor& color) {
    if (d->m_style.handle.iconHover == color)
        return;
    d->m_style.handle.iconHover = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleIconPressed() const {
    return d->m_style.handle.iconPressed;
}

void Slider2::setHandleIconPressed(const QColor& color) {
    if (d->m_style.handle.iconPressed == color)
        return;
    d->m_style.handle.iconPressed = color;
    applyStyleUpdate(false);
}

QColor Slider2::handleIconDisabled() const {
    return d->m_style.handle.iconDisabled;
}

void Slider2::setHandleIconDisabled(const QColor& color) {
    if (d->m_style.handle.iconDisabled == color)
        return;
    d->m_style.handle.iconDisabled = color;
    applyStyleUpdate(false);
}

int Slider2::handleHitRadius() const {
    return d->m_style.handle.hitRadius;
}

void Slider2::setHandleHitRadius(int radius) {
    if (d->m_style.handle.hitRadius == radius)
        return;
    d->m_style.handle.hitRadius = radius;
    applyStyleUpdate(false);
}

QColor Slider2::markDotNormal() const {
    return d->m_style.mark.dotNormal;
}

void Slider2::setMarkDotNormal(const QColor& color) {
    if (d->m_style.mark.dotNormal == color)
        return;
    d->m_style.mark.dotNormal = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDotActive() const {
    return d->m_style.mark.dotActive;
}

void Slider2::setMarkDotActive(const QColor& color) {
    if (d->m_style.mark.dotActive == color)
        return;
    d->m_style.mark.dotActive = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDotDisabled() const {
    return d->m_style.mark.dotDisabled;
}

void Slider2::setMarkDotDisabled(const QColor& color) {
    if (d->m_style.mark.dotDisabled == color)
        return;
    d->m_style.mark.dotDisabled = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDotBorderNormal() const {
    return d->m_style.mark.dotBorderNormal;
}

void Slider2::setMarkDotBorderNormal(const QColor& color) {
    if (d->m_style.mark.dotBorderNormal == color)
        return;
    d->m_style.mark.dotBorderNormal = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDotBorderActive() const {
    return d->m_style.mark.dotBorderActive;
}

void Slider2::setMarkDotBorderActive(const QColor& color) {
    if (d->m_style.mark.dotBorderActive == color)
        return;
    d->m_style.mark.dotBorderActive = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDotBorderDisabled() const {
    return d->m_style.mark.dotBorderDisabled;
}

void Slider2::setMarkDotBorderDisabled(const QColor& color) {
    if (d->m_style.mark.dotBorderDisabled == color)
        return;
    d->m_style.mark.dotBorderDisabled = color;
    applyStyleUpdate(false);
}

int Slider2::markDotSize() const {
    return d->m_style.mark.dotSize;
}

void Slider2::setMarkDotSize(int size) {
    if (d->m_style.mark.dotSize == size)
        return;
    d->m_style.mark.dotSize = size;
    applyStyleUpdate(true);
}

int Slider2::markDotBorderWidth() const {
    return d->m_style.mark.dotBorderWidth;
}

void Slider2::setMarkDotBorderWidth(int width) {
    if (d->m_style.mark.dotBorderWidth == width)
        return;
    d->m_style.mark.dotBorderWidth = width;
    applyStyleUpdate(true);
}

QColor Slider2::markLabelColor() const {
    return d->m_style.mark.labelColor;
}

void Slider2::setMarkLabelColor(const QColor& color) {
    d->m_fieldTracker.markLabelColor.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.normal = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.mark.labelColor == color)
        return;
    d->m_style.mark.labelColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::markActiveLabelColor() const {
    return d->m_style.mark.activeLabelColor;
}

void Slider2::setMarkActiveLabelColor(const QColor& color) {
    d->m_fieldTracker.markActiveLabelColor.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.checked = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.mark.activeLabelColor == color)
        return;
    d->m_style.mark.activeLabelColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::markDisabledLabelColor() const {
    return d->m_style.mark.disabledLabelColor;
}

void Slider2::setMarkDisabledLabelColor(const QColor& color) {
    d->m_fieldTracker.markDisabledLabelColor.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.disabled = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.mark.disabledLabelColor == color)
        return;
    d->m_style.mark.disabledLabelColor = color;
    applyStyleUpdate(false);
}

int Slider2::markLabelSpacing() const {
    return d->m_style.mark.labelSpacing;
}

void Slider2::setMarkLabelSpacing(int spacing) {
    if (d->m_style.mark.labelSpacing == spacing)
        return;
    d->m_style.mark.labelSpacing = spacing;
    applyStyleUpdate(true);
}

QColor Slider2::tickNormal() const {
    return d->m_style.tick.normal;
}

void Slider2::setTickNormal(const QColor& color) {
    if (d->m_style.tick.normal == color)
        return;
    d->m_style.tick.normal = color;
    applyStyleUpdate(false);
}

QColor Slider2::tickDisabled() const {
    return d->m_style.tick.disabled;
}

void Slider2::setTickDisabled(const QColor& color) {
    if (d->m_style.tick.disabled == color)
        return;
    d->m_style.tick.disabled = color;
    applyStyleUpdate(false);
}

int Slider2::tickWidth() const {
    return d->m_style.tick.width;
}

void Slider2::setTickWidth(int width) {
    if (d->m_style.tick.width == width)
        return;
    d->m_style.tick.width = width;
    applyStyleUpdate(true);
}

int Slider2::tickHeight() const {
    return d->m_style.tick.height;
}

void Slider2::setTickHeight(int height) {
    if (d->m_style.tick.height == height)
        return;
    d->m_style.tick.height = height;
    applyStyleUpdate(true);
}

int Slider2::tickSpacing() const {
    return d->m_style.tick.spacing;
}

void Slider2::setTickSpacing(int spacing) {
    if (d->m_style.tick.spacing == spacing)
        return;
    d->m_style.tick.spacing = spacing;
    applyStyleUpdate(true);
}

SliderTooltipTrigger Slider2::tooltipTrigger() const {
    return d->m_style.tooltip.trigger;
}

void Slider2::setTooltipTrigger(SliderTooltipTrigger trigger) {
    if (int(trigger) < int(SliderTooltipTrigger::Never) || int(trigger) > int(SliderTooltipTrigger::Always))
        return;
    if (d->m_style.tooltip.trigger == trigger)
        return;
    d->m_style.tooltip.trigger = trigger;
    applyStyleUpdate(false);
}

SliderTooltipPlacement Slider2::tooltipPlacement() const {
    return d->m_style.tooltip.placement;
}

void Slider2::setTooltipPlacement(SliderTooltipPlacement placement) {
    if (int(placement) < int(SliderTooltipPlacement::Auto) || int(placement) > int(SliderTooltipPlacement::Right))
        return;
    if (d->m_style.tooltip.placement == placement)
        return;
    d->m_style.tooltip.placement = placement;
    applyStyleUpdate(false);
}

QString Slider2::tooltipBackground() const {
    return d->m_style.tooltip.backgroundCss();
}

void Slider2::setTooltipBackground(const QString& css) {
    setTooltipBackgroundFill(SurfaceFill::fromCssString(css));
}

void Slider2::setTooltipBackground(const QColor& color) {
    setTooltipBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Slider2::tooltipBackgroundFill() const {
    return d->m_style.tooltip.resolvedBackgroundFill();
}

void Slider2::setTooltipBackgroundFill(const SurfaceFill& fill) {
    d->m_fieldTracker.tooltipBackground.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("tooltipBackground"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.tooltip.resolvedBackgroundFill() == fill && d->m_style.tooltip.hasBackgroundFill)
        return;
    d->m_style.tooltip.setBackgroundFillValue(fill);
    applyStyleUpdate(false);
}

QColor Slider2::tooltipTextColor() const {
    return d->m_style.tooltip.textColor;
}

void Slider2::setTooltipTextColor(const QColor& color) {
    d->m_fieldTracker.tooltipTextColor.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("tooltipText"), color);
        });
    }
    if (d->m_style.tooltip.textColor == color)
        return;
    d->m_style.tooltip.textColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::tooltipBorderColor() const {
    return d->m_style.tooltip.borderColor;
}

void Slider2::setTooltipBorderColor(const QColor& color) {
    if (d->m_style.tooltip.borderColor == color)
        return;
    d->m_style.tooltip.borderColor = color;
    applyStyleUpdate(false);
}

int Slider2::tooltipBorderWidth() const {
    return d->m_style.tooltip.borderWidth;
}

void Slider2::setTooltipBorderWidth(int width) {
    if (d->m_style.tooltip.borderWidth == width)
        return;
    d->m_style.tooltip.borderWidth = width;
    applyStyleUpdate(false);
}

int Slider2::tooltipCornerRadius() const {
    return d->m_style.tooltip.cornerRadius;
}

void Slider2::setTooltipCornerRadius(int radius) {
    if (d->m_style.tooltip.cornerRadius == radius)
        return;
    d->m_style.tooltip.cornerRadius = radius;
    applyStyleUpdate(false);
}

int Slider2::tooltipPaddingLeft() const {
    return d->m_style.tooltip.padding.left();
}

void Slider2::setTooltipPaddingLeft(int padding) {
    if (d->m_style.tooltip.padding.left() == padding)
        return;
    d->m_style.tooltip.padding.setLeft(padding);
    applyStyleUpdate(false);
}

int Slider2::tooltipPaddingTop() const {
    return d->m_style.tooltip.padding.top();
}

void Slider2::setTooltipPaddingTop(int padding) {
    if (d->m_style.tooltip.padding.top() == padding)
        return;
    d->m_style.tooltip.padding.setTop(padding);
    applyStyleUpdate(false);
}

int Slider2::tooltipPaddingRight() const {
    return d->m_style.tooltip.padding.right();
}

void Slider2::setTooltipPaddingRight(int padding) {
    if (d->m_style.tooltip.padding.right() == padding)
        return;
    d->m_style.tooltip.padding.setRight(padding);
    applyStyleUpdate(false);
}

int Slider2::tooltipPaddingBottom() const {
    return d->m_style.tooltip.padding.bottom();
}

void Slider2::setTooltipPaddingBottom(int padding) {
    if (d->m_style.tooltip.padding.bottom() == padding)
        return;
    d->m_style.tooltip.padding.setBottom(padding);
    applyStyleUpdate(false);
}

QColor Slider2::tooltipShadowColor() const {
    return d->m_style.tooltip.shadowColor;
}

void Slider2::setTooltipShadowColor(const QColor& color) {
    if (d->m_style.tooltip.shadowColor == color)
        return;
    d->m_style.tooltip.shadowColor = color;
    applyStyleUpdate(false);
}

int Slider2::tooltipShadowRadius() const {
    return d->m_style.tooltip.shadowRadius;
}

void Slider2::setTooltipShadowRadius(int radius) {
    if (d->m_style.tooltip.shadowRadius == radius)
        return;
    d->m_style.tooltip.shadowRadius = radius;
    applyStyleUpdate(false);
}

int Slider2::tooltipOffset() const {
    return d->m_style.tooltip.offset;
}

void Slider2::setTooltipOffset(int offset) {
    if (d->m_style.tooltip.offset == offset)
        return;
    d->m_style.tooltip.offset = offset;
    applyStyleUpdate(false);
}

int Slider2::tooltipArrowSize() const {
    return d->m_style.tooltip.arrowSize;
}

void Slider2::setTooltipArrowSize(int size) {
    if (d->m_style.tooltip.arrowSize == size)
        return;
    d->m_style.tooltip.arrowSize = size;
    applyStyleUpdate(false);
}

QIcon Slider2::decorationStartIcon() const {
    return d->m_style.decoration.startIcon;
}

void Slider2::setDecorationStartIcon(const QIcon& icon) {
    d->m_style.decoration.startIcon = icon;
    applyStyleUpdate(true);
}

QIcon Slider2::decorationEndIcon() const {
    return d->m_style.decoration.endIcon;
}

void Slider2::setDecorationEndIcon(const QIcon& icon) {
    d->m_style.decoration.endIcon = icon;
    applyStyleUpdate(true);
}

QSize Slider2::decorationIconSize() const {
    return d->m_style.decoration.iconSize;
}

void Slider2::setDecorationIconSize(const QSize& size) {
    if (d->m_style.decoration.iconSize == size)
        return;
    d->m_style.decoration.iconSize = size;
    applyStyleUpdate(true);
}

int Slider2::decorationSpacing() const {
    return d->m_style.decoration.spacing;
}

void Slider2::setDecorationSpacing(int spacing) {
    if (d->m_style.decoration.spacing == spacing)
        return;
    d->m_style.decoration.spacing = spacing;
    applyStyleUpdate(true);
}

int Slider2::decorationIconTextSpacing() const {
    return d->m_style.decoration.iconTextSpacing;
}

void Slider2::setDecorationIconTextSpacing(int spacing) {
    if (d->m_style.decoration.iconTextSpacing == spacing)
        return;
    d->m_style.decoration.iconTextSpacing = spacing;
    applyStyleUpdate(true);
}

QColor Slider2::decorationIconColor() const {
    return d->m_style.decoration.iconColor;
}

void Slider2::setDecorationIconColor(const QColor& color) {
    if (d->m_style.decoration.iconColor == color)
        return;
    d->m_style.decoration.iconColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::decorationActiveIconColor() const {
    return d->m_style.decoration.activeIconColor;
}

void Slider2::setDecorationActiveIconColor(const QColor& color) {
    if (d->m_style.decoration.activeIconColor == color)
        return;
    d->m_style.decoration.activeIconColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::decorationDisabledIconColor() const {
    return d->m_style.decoration.disabledIconColor;
}

void Slider2::setDecorationDisabledIconColor(const QColor& color) {
    if (d->m_style.decoration.disabledIconColor == color)
        return;
    d->m_style.decoration.disabledIconColor = color;
    applyStyleUpdate(false);
}

bool Slider2::decorationIconHint() const {
    return d->m_style.decoration.iconHint;
}

void Slider2::setDecorationIconHint(bool enabled) {
    if (d->m_style.decoration.iconHint == enabled)
        return;
    d->m_style.decoration.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor Slider2::decorationTextColor() const {
    return d->m_style.decoration.textColor;
}

void Slider2::setDecorationTextColor(const QColor& color) {
    if (d->m_style.decoration.textColor == color)
        return;
    d->m_style.decoration.textColor = color;
    applyStyleUpdate(false);
}

QColor Slider2::decorationDisabledTextColor() const {
    return d->m_style.decoration.disabledTextColor;
}

void Slider2::setDecorationDisabledTextColor(const QColor& color) {
    if (d->m_style.decoration.disabledTextColor == color)
        return;
    d->m_style.decoration.disabledTextColor = color;
    applyStyleUpdate(false);
}

SliderTooltipFormatter Slider2::tooltipFormatter() const {
    return d->m_tooltipFormatter;
}

void Slider2::setTooltipFormatter(SliderTooltipFormatter formatter) {
    d->m_tooltipFormatter = std::move(formatter);
    updateTooltip();
}

QSize Slider2::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    return SliderStylePainter::sizeHint(*this, option, *renderer);
}

QSize Slider2::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    return SliderStylePainter::minimumSizeHint(*this, option, *renderer);
}

void Slider2::rebuildMarks() {
    d->m_sortedMarks = SliderMath::normalizeMarks(d->m_rawMarks, minimum(), maximum());
}

void Slider2::updateLayoutCache() {
    const RendererPtr renderer = sliderRenderer();
    SliderLayoutOption option;
    initLayoutOption(option);
    d->m_layout = SliderStylePainter::computeLayout(QRectF(contentsRect()), option, *renderer);
}

void Slider2::applyStyleUpdate(bool relayout) {
    if (relayout) {
        updateLayoutCache();
        updateGeometry();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    }
    refreshStateTargets(true);
    update();
    updateTooltip();
}

GlassStyle Slider2::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void Slider2::setGlassStyle(const GlassStyle& style) {
    const ResolvedGlass clamped = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass() = GlassPatch::replace(clamped);
        });
    }
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool Slider2::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void Slider2::setGlassEnabled(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().enabled = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassEnabledOverride(d->m_pipeline.get(), d->m_themeBinding, enabled);
}

double Slider2::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void Slider2::setGlassBlurRadius(double radius) {
    const qreal clamped = PipelineEffectSync::clampGlassBlurRadius(radius);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.glass().blurRadius = StylePatchValue<qreal>::set(clamped);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding,
        qFuzzyCompare(clamped + 1.0, GlassStyle{}.blurRadius + 1.0),
        [&] { PipelineGlassUtils::setBlurRadius(d->m_pipeline.get(), clamped); });
}

double Slider2::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void Slider2::setGlassDownsampleRatio(double ratio) {
    const qreal clamped = PipelineEffectSync::clampGlassDownsampleRatio(ratio);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.glass().downsampleRatio = StylePatchValue<qreal>::set(clamped);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding,
        qFuzzyCompare(clamped + 1.0, GlassStyle{}.downsampleRatio + 1.0),
        [&] { PipelineGlassUtils::setDownsampleRatio(d->m_pipeline.get(), clamped); });
}

QColor Slider2::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void Slider2::setGlassTint(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().tint = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.tint,
        [&] { PipelineGlassUtils::setTint(d->m_pipeline.get(), color); });
}

double Slider2::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void Slider2::setGlassSaturation(double saturation) {
    const qreal clamped = PipelineEffectSync::clampGlassSaturation(saturation);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.glass().saturation = StylePatchValue<qreal>::set(clamped);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding,
        qFuzzyCompare(clamped + 1.0, GlassStyle{}.saturation + 1.0),
        [&] { PipelineGlassUtils::setSaturation(d->m_pipeline.get(), clamped); });
}

double Slider2::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void Slider2::setGlassBrightness(double brightness) {
    const qreal clamped = PipelineEffectSync::clampGlassBrightness(brightness);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.glass().brightness = StylePatchValue<qreal>::set(clamped);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding,
        qFuzzyCompare(clamped + 1.0, GlassStyle{}.brightness + 1.0),
        [&] { PipelineGlassUtils::setBrightness(d->m_pipeline.get(), clamped); });
}

double Slider2::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void Slider2::setGlassHue(double degrees) {
    const qreal clamped = PipelineEffectSync::clampGlassHueDegrees(degrees);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.glass().hueDegrees = StylePatchValue<qreal>::set(clamped);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding,
        qFuzzyCompare(clamped + 1.0, GlassStyle{}.hueDegrees + 1.0),
        [&] { PipelineGlassUtils::setHueDegrees(d->m_pipeline.get(), clamped); });
}

bool Slider2::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void Slider2::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().edgeHighlight = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, enabled == GlassStyle{}.edgeHighlight,
        [&] { PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled); });
}

QColor Slider2::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void Slider2::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().edgeHighlightColor = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.edgeHighlightColor,
        [&] { PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color); });
}

bool Slider2::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void Slider2::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([realtime](StyleRulePatch& patch) {
            patch.glass().realtime = StylePatchValue<bool>::set(realtime);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, realtime == GlassStyle{}.realtime,
        [&] { PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime); });
}

GlassSurface* Slider2::glassSurface() const {
    return PipelineEffectSync::ensureGlassInitialized(d->m_pipeline.get(), d->m_themeBinding);
}

SurfacePipeline* Slider2::surfacePipeline() const {
    return d->m_pipeline.get();
}

void Slider2::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

void Slider2::refreshStateTargets(bool immediate) {
    const int duration = d->m_animationEnabled ? qMax(0, d->m_style.stateAnimationDuration) : 0;
    const bool instant = immediate || !d->m_animationEnabled || duration <= 0 || !isVisible();

    d->m_railFill.setDuration(duration);
    d->m_trackFill.setDuration(duration);
    d->m_handleFill.setDuration(duration);
    for (auto* transition : {&d->m_handleBorderColor, &d->m_handleIconColor, &d->m_handleSize})
        transition->setDuration(duration);

    const bool enabled = isEnabled();
    const bool pressed = enabled && isSliderDown();
    const bool hovered = enabled && (d->m_hovered || d->m_handleHovered);
    const bool handleHovered = enabled && d->m_handleHovered;

    const SurfaceFill railTarget = d->m_style.rail.resolveStateFill(enabled, hovered);
    const SurfaceFill trackTarget = d->m_style.track.resolveStateFill(enabled, hovered, pressed);
    const SurfaceFill handleFill = d->m_style.handle.resolveStateFill(enabled, handleHovered, pressed);
    const QColor handleBorder = d->m_style.handle.resolveBorderColor(enabled, handleHovered, pressed);
    const QColor handleIcon = d->m_style.handle.resolveIconColor(enabled, handleHovered, pressed, handleBorder);
    const double handleSize = !enabled ? double(d->m_style.handle.normalSize)
                                       : (pressed ? double(d->m_style.handle.pressedSize)
                                                  : (handleHovered ? double(d->m_style.handle.hoverSize) : double(d->m_style.handle.normalSize)));

    const qreal dpr = devicePixelRatioF();
    d->m_railFill.setTarget(railTarget, instant, d->m_layout.railRect.size(), dpr);
    d->m_trackFill.setTarget(trackTarget, instant, d->m_layout.railRect.size(), dpr);
    d->m_handleFill.setTarget(handleFill, instant, QSizeF(handleSize, handleSize), dpr);
    ColorTransitionUtils::setTarget(d->m_handleBorderColor, handleBorder, instant);
    ColorTransitionUtils::setTarget(d->m_handleIconColor, handleIcon, instant);
    d->m_handleSize.setTarget(handleSize, instant);
}

void Slider2::updateTooltip(bool forceHide) {
    const SliderTooltipTrigger trigger = d->m_style.tooltip.trigger;
    bool shouldShow = false;
    if (!forceHide && isVisible() && isEnabled() && trigger != SliderTooltipTrigger::Never) {
        switch (trigger) {
            case SliderTooltipTrigger::Never:
                shouldShow = false;
                break;
            case SliderTooltipTrigger::OnHover:
                shouldShow = d->m_handleHovered || isSliderDown();
                break;
            case SliderTooltipTrigger::OnDrag:
                shouldShow = isSliderDown();
                break;
            case SliderTooltipTrigger::Always:
                shouldShow = true;
                break;
        }
    }

    if (!shouldShow) {
        if (d->m_tooltip)
            d->m_tooltip->hideTooltip();
        return;
    }

    const int displayValue = d->m_draggingFree
        ? SliderMath::snapValue(qRound(animatedPosition()), d->constraints())
        : (isSliderDown() ? sliderPosition() : value());
    const QString text = formatTooltip(displayValue);
    if (text.isEmpty()) {
        if (d->m_tooltip)
            d->m_tooltip->hideTooltip();
        return;
    }

    if (!d->m_tooltip)
        d->m_tooltip = new SliderTooltipPopup(this);

    const double posValue = animatedPosition();
    const QPointF center = handleCenterPoint(posValue);
    const qreal size = d->m_handleSize.current().isValid() ? d->m_handleSize.current().toDouble() : double(d->m_style.handle.normalSize);
    QSizeF anchorSize(size, size);
    if (d->m_style.handle.shape == SliderHandleShape::None && !d->m_style.handle.icon.isNull()) {
        const qreal scale = d->m_style.handle.normalSize > 0 ? (size / qreal(d->m_style.handle.normalSize)) : 1.0;
        anchorSize = QSizeF(qMax(1, d->m_style.handle.iconSize.width()) * scale,
                            qMax(1, d->m_style.handle.iconSize.height()) * scale);
    }
    d->m_tooltip->showForAnchor(this, mapToGlobal(center.toPoint()), anchorSize, orientation(), text, d->m_style.tooltip);
}

void Slider2::attachWindowFilter() {
    QWidget* top = window();
    if (top == this || top == d->m_watchedWindow)
        return;
    detachWindowFilter();
    if (top) {
        d->m_watchedWindow = top;
        top->installEventFilter(this);
    }
}

void Slider2::detachWindowFilter() {
    if (d->m_watchedWindow) {
        d->m_watchedWindow->removeEventFilter(this);
        d->m_watchedWindow = nullptr;
    }
}

int Slider2::valueForPoint(const QPointF& pos) const {
    const qreal coord = orientation() == Qt::Horizontal ? pos.x() : pos.y();
    const double raw = SliderMath::coordinateToValue(coord, d->range(), d->axis());
    return SliderMath::snapValue(qRound(raw), d->constraints());
}

bool Slider2::hitTestHandle(const QPointF& pos) const {
    const QPointF center = handleCenterPoint(animatedPosition());
    const qreal size = d->m_handleSize.current().isValid() ? d->m_handleSize.current().toDouble() : double(d->m_style.handle.normalSize);
    qreal visualHalf = size / 2.0;
    if (d->m_style.handle.shape == SliderHandleShape::None && !d->m_style.handle.icon.isNull()) {
        const qreal scale = d->m_style.handle.normalSize > 0 ? (size / qreal(d->m_style.handle.normalSize)) : 1.0;
        visualHalf = qMax(qMax(1, d->m_style.handle.iconSize.width()), qMax(1, d->m_style.handle.iconSize.height())) * scale / 2.0;
    }
    const qreal radius = qMax(visualHalf + 2.0, qreal(d->m_style.handle.hitRadius));
    const qreal dx = pos.x() - center.x();
    const qreal dy = pos.y() - center.y();
    return (dx * dx + dy * dy) <= (radius * radius);
}

QPointF Slider2::handleCenterPoint(double value) const {
    const qreal coord = SliderMath::valueToCoordinate(value, d->range(), d->axis());
    return orientation() == Qt::Horizontal ? QPointF(coord, d->m_layout.crossCenter) : QPointF(d->m_layout.crossCenter, coord);
}

QVector<QPair<double, double>> Slider2::activeValueRanges(double currentPos) const {
    if (!d->m_included)
        return {{currentPos, currentPos}};
    const double anchor = d->m_hasStartPoint ? double(qBound(minimum(), d->m_startPoint, maximum())) : double(minimum());
    return {{qMin(anchor, currentPos), qMax(anchor, currentPos)}};
}

bool Slider2::event(QEvent* event) {
    switch (event->type()) {
        case QEvent::HoverEnter:
        case QEvent::Enter:
            d->m_hovered = true;
            refreshStateTargets();
            break;
        case QEvent::HoverLeave:
        case QEvent::Leave:
            d->m_hovered = false;
            d->m_handleHovered = false;
            refreshStateTargets();
            updateTooltip();
            break;
        case QEvent::EnabledChange:
            if (!isEnabled()) {
                d->m_hovered = false;
                d->m_handleHovered = false;
                d->m_pointerInput = false;
                d->m_draggingFree = false;
                setSliderDown(false);
                updateTooltip(true);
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
            updateTooltip();
            break;
        case QEvent::ParentChange:
            attachWindowFilter();
            break;
        default:
            break;
    }
    return QSlider::event(event);
}

bool Slider2::eventFilter(QObject* watched, QEvent* event) {
    if (watched == d->m_watchedWindow) {
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize)
            updateTooltip();
        else if (event->type() == QEvent::Hide || event->type() == QEvent::WindowDeactivate)
            updateTooltip(true);
    }
    return QSlider::eventFilter(watched, event);
}

void Slider2::paintEvent(QPaintEvent*) {
    if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum()) {
        d->m_lastMinimum = minimum();
        d->m_lastMaximum = maximum();
        rebuildMarks();
        d->m_position.setTarget(double(sliderPosition()), true);
    }

    const RendererPtr renderer = sliderRenderer();
    SliderPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SliderStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    d->m_layout = SliderStylePainter::computeLayout(option.contentRect, option, *renderer);

    QPainter painter(this);
    SliderPaintResources resources{*this, *d->m_pipeline, d->m_railFill, d->m_trackFill, {&d->m_handleFill}};
    SliderStylePainter::draw(painter, option, *renderer, resources);
}

void Slider2::initLayoutOption(SliderLayoutOption& option) const {
    option.kind = SliderKind::Single;
    option.orientation = orientation();
    option.reverse = invertedAppearance();
    option.tickPosition = tickPosition();
    option.tickInterval = tickInterval();
    option.marks = d->m_sortedMarks;
    option.style = d->m_style;
    option.font = font();
    option.direction = layoutDirection();
}

void Slider2::initPaintOption(SliderPaintOption& option) const {
    const double posValue = animatedPosition();
    const double mid = (double(minimum()) + double(maximum())) / 2.0;
    const bool enabled = isEnabled();

    option.rect = QRectF(rect());
    option.contentRect = QRectF(contentsRect());
    option.enabled = enabled;
    option.hovered = enabled && (d->m_hovered || d->m_handleHovered);
    option.included = d->m_included;
    option.showDots = d->m_showDots;
    option.draggableTrack = false;
    option.minimum = minimum();
    option.maximum = maximum();
    option.singleStep = singleStep();
    option.pageStep = pageStep();
    option.startDecorationActive = posValue <= mid;
    option.endDecorationActive = posValue >= mid;
    option.topHandleIndex = 0;
    option.activeRanges = activeValueRanges(posValue);

    option.trackSegments.clear();
    if (d->m_included) {
        const double anchor = d->m_hasStartPoint ? double(qBound(minimum(), d->m_startPoint, maximum())) : double(minimum());
        SliderTrackSegmentState seg;
        seg.index = 0;
        seg.startValue = anchor;
        seg.endValue = posValue;
        seg.hovered = option.hovered;
        seg.pressed = enabled && isSliderDown();
        option.trackSegments.push_back(seg);
    }

    const QColor border = d->m_handleBorderColor.current().isValid()
        ? d->m_handleBorderColor.current().value<QColor>()
        : d->m_style.handle.borderNormal;
    const QColor iconColor = d->m_handleIconColor.current().isValid()
        ? d->m_handleIconColor.current().value<QColor>()
        : border;

    SliderHandlePaintState handle;
    handle.index = 0;
    handle.value = posValue;
    handle.size = d->m_handleSize.current().isValid() ? d->m_handleSize.current().toDouble() : double(d->m_style.handle.normalSize);
    handle.enabled = enabled;
    handle.hovered = enabled && d->m_handleHovered;
    handle.pressed = enabled && isSliderDown();
    handle.focused = hasFocus();
    handle.borderColor = border;
    handle.iconColor = iconColor;
    option.handles = {handle};
}

QString Slider2::formatTooltip(int value) const {
    if (d->m_tooltipFormatter)
        return d->m_tooltipFormatter(value, 0);
    return QString::number(value);
}

double Slider2::animatedPosition() const {
    if (d->m_draggingFree || d->m_position.isRunning())
        return d->m_position.current().toDouble();
    return double(sliderPosition());
}

void Slider2::mousePressEvent(QMouseEvent* event) {
    if (!isEnabled() || event->button() != Qt::LeftButton) {
        QSlider::mousePressEvent(event);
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

    d->m_pointerInput = true;
    d->m_draggingFree = true;
    d->m_handleHovered = true;
    const bool onHandle = hitTestHandle(pos);
    const qreal coord = orientation() == Qt::Horizontal ? pos.x() : pos.y();
    const double rawValue = onHandle
        ? animatedPosition()
        : SliderMath::coordinateToValue(coord, d->range(), d->axis());

    setSliderDown(true);
    d->m_position.setTarget(rawValue, true);

    const bool discreteSnap = d->m_snapToMarksOnly || singleStep() > 1;
    if (!onHandle && !discreteSnap) {
        const int rounded = qBound(minimum(), qRound(rawValue), maximum());
        d->m_suppressPositionSync = true;
        setSliderPosition(rounded);
        if (hasTracking())
            setValue(rounded);
        d->m_suppressPositionSync = false;
    }

    refreshStateTargets();
    update();
    updateTooltip();
}

void Slider2::mouseMoveEvent(QMouseEvent* event) {
    if (!isEnabled()) {
        QSlider::mouseMoveEvent(event);
        return;
    }

    updateLayoutCache();

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif

    if (isSliderDown() && (event->buttons() & Qt::LeftButton)) {
        event->accept();
        const qreal coord = orientation() == Qt::Horizontal ? pos.x() : pos.y();
        const double rawValue = SliderMath::coordinateToValue(coord, d->range(), d->axis());
        d->m_draggingFree = true;
        d->m_position.setTarget(rawValue, true);

        const bool discreteSnap = d->m_snapToMarksOnly || singleStep() > 1;
        if (!discreteSnap) {
            const int rounded = qBound(minimum(), qRound(rawValue), maximum());
            if (rounded != sliderPosition()) {
                d->m_suppressPositionSync = true;
                setSliderPosition(rounded);
                if (hasTracking())
                    setValue(rounded);
                d->m_suppressPositionSync = false;
            }
        }

        update();
        updateTooltip();
        return;
    }

    const bool nowHandleHovered = hitTestHandle(pos);
    if (d->m_handleHovered != nowHandleHovered) {
        d->m_handleHovered = nowHandleHovered;
        setCursor(nowHandleHovered ? Qt::PointingHandCursor : Qt::ArrowCursor);
        refreshStateTargets();
        updateTooltip();
    }
}

void Slider2::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !isSliderDown()) {
        QSlider::mouseReleaseEvent(event);
        return;
    }

    event->accept();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif

    const double dropValue = d->m_position.current().isValid() ? d->m_position.current().toDouble() : double(sliderPosition());
    const int snappedTarget = SliderMath::snapValue(qRound(dropValue), d->constraints());

    d->m_draggingFree = false;
    d->m_pointerInput = false;
    d->m_suppressPositionSync = true;
    setSliderDown(false);
    setSliderPosition(snappedTarget);
    setValue(snappedTarget);
    d->m_suppressPositionSync = false;

    const bool immediate = !d->m_animationEnabled || d->m_position.duration() <= 0;
    d->m_position.setTarget(double(snappedTarget), immediate);

    d->m_handleHovered = hitTestHandle(pos);
    setCursor(d->m_handleHovered ? Qt::PointingHandCursor : Qt::ArrowCursor);
    refreshStateTargets();
    update();
    updateTooltip();
}

void Slider2::keyPressEvent(QKeyEvent* event) {
    if (!isEnabled()) {
        QSlider::keyPressEvent(event);
        return;
    }

    const bool reverse = invertedAppearance();
    int deltaSteps = 0;
    bool usePageStep = false;
    bool jumpToEnd = false;
    int endValue = value();

    switch (event->key()) {
        case Qt::Key_Left:
            deltaSteps = (orientation() == Qt::Horizontal && reverse) ? 1 : -1;
            break;
        case Qt::Key_Right:
            deltaSteps = (orientation() == Qt::Horizontal && reverse) ? -1 : 1;
            break;
        case Qt::Key_Up:
            deltaSteps = (orientation() == Qt::Vertical && reverse) ? -1 : 1;
            break;
        case Qt::Key_Down:
            deltaSteps = (orientation() == Qt::Vertical && reverse) ? 1 : -1;
            break;
        case Qt::Key_PageUp:
            deltaSteps = reverse ? -1 : 1;
            usePageStep = true;
            break;
        case Qt::Key_PageDown:
            deltaSteps = reverse ? 1 : -1;
            usePageStep = true;
            break;
        case Qt::Key_Home:
            jumpToEnd = true;
            endValue = minimum();
            break;
        case Qt::Key_End:
            jumpToEnd = true;
            endValue = maximum();
            break;
        default:
            QSlider::keyPressEvent(event);
            return;
    }

    event->accept();
    int target = value();
    if (jumpToEnd) {
        target = endValue;
    } else if (d->m_snapToMarksOnly) {
        target = SliderMath::stepValue(value(), deltaSteps, d->constraints(true));
    } else if (usePageStep) {
        const qint64 raw = qBound(qint64(minimum()), qint64(value()) + qint64(deltaSteps) * qMax(1, pageStep()), qint64(maximum()));
        target = SliderMath::snapValue(static_cast<int>(raw), d->constraints(false));
    } else {
        target = SliderMath::stepValue(value(), deltaSteps, d->constraints(false));
    }

    if (target != value())
        setValue(target);
}

void Slider2::wheelEvent(QWheelEvent* event) {
    if (!isEnabled()) {
        event->ignore();
        return;
    }
    const QPoint delta = event->angleDelta();
    const int raw = delta.y() != 0 ? delta.y() : delta.x();
    if (raw == 0) {
        event->ignore();
        return;
    }
    const int sign = (raw > 0 ? 1 : -1) * (invertedAppearance() ? -1 : 1);
    const int target = SliderMath::stepValue(value(), sign, d->constraints());
    if (target != value())
        setValue(target);
    event->accept();
}

void Slider2::resizeEvent(QResizeEvent* event) {
    QSlider::resizeEvent(event);
    updateLayoutCache();
    updateTooltip();
}

void Slider2::moveEvent(QMoveEvent* event) {
    QSlider::moveEvent(event);
    updateTooltip();
}

void Slider2::showEvent(QShowEvent* event) {
    QSlider::showEvent(event);
    attachWindowFilter();
    updateLayoutCache();
    refreshStateTargets(true);
    updateTooltip();
}

void Slider2::hideEvent(QHideEvent* event) {
    QSlider::hideEvent(event);
    d->m_position.setTarget(double(sliderPosition()), true);
    refreshStateTargets(true);
    updateTooltip(true);
}

void Slider2::focusInEvent(QFocusEvent* event) {
    QSlider::focusInEvent(event);
    update();
}

void Slider2::focusOutEvent(QFocusEvent* event) {
    QSlider::focusOutEvent(event);
    update();
}

void Slider2::sliderChange(SliderChange change) {
    QSlider::sliderChange(change);
    if (change == SliderRangeChange) {
        d->m_lastMinimum = minimum();
        d->m_lastMaximum = maximum();
        rebuildMarks();
        if (d->m_snapToMarksOnly) {
            const int snapped = SliderMath::snapValue(value(), d->constraints(true));
            if (snapped != value()) {
                d->m_suppressValueSnap = true;
                setValue(snapped);
                d->m_suppressValueSnap = false;
            }
        }
        d->m_position.setTarget(double(sliderPosition()), true);
        updateLayoutCache();
        updateGeometry();
        updateTooltip();
    } else if (change == SliderOrientationChange) {
        updateLayoutCache();
        updateGeometry();
        updateTooltip();
    } else if (change == SliderValueChange) {
        updateTooltip();
    }
}

} // namespace animatedwidgets
