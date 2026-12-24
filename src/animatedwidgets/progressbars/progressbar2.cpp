#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/progressbars/internal/progressbarstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QLocale>
#include <QPainter>
#include <QPointer>
#include <QVariantAnimation>
#include <QtMath>

#include <cmath>
#include <memory>
#include <utility>

namespace animatedwidgets {

namespace {

ProgressBarTextPlacement toOptionTextPlacement(ProgressBar2::TextPlacement placement) {
    switch (placement) {
        case ProgressBar2::TextPlacement::Inside:
            return ProgressBarTextPlacement::Inside;
        case ProgressBar2::TextPlacement::InsideFollow:
            return ProgressBarTextPlacement::InsideFollow;
        case ProgressBar2::TextPlacement::Outside:
            break;
    }
    return ProgressBarTextPlacement::Outside;
}

ProgressBarStatus toOptionStatus(ProgressBar2::Status status) {
    switch (status) {
        case ProgressBar2::Status::Success:
            return ProgressBarStatus::Success;
        case ProgressBar2::Status::Warning:
            return ProgressBarStatus::Warning;
        case ProgressBar2::Status::Error:
            return ProgressBarStatus::Error;
        case ProgressBar2::Status::Normal:
            break;
    }
    return ProgressBarStatus::Normal;
}

ProgressBarMotionEffect toOptionMotionEffect(ProgressBar2::MotionEffect effect) {
    switch (effect) {
        case ProgressBar2::MotionEffect::Shimmer:
            return ProgressBarMotionEffect::Shimmer;
        case ProgressBar2::MotionEffect::Stripes:
            return ProgressBarMotionEffect::Stripes;
        case ProgressBar2::MotionEffect::None:
            break;
    }
    return ProgressBarMotionEffect::None;
}

QColor representativeColor(const SurfaceFill& fill, const QColor& fallback) {
    switch (fill.type()) {
        case SurfaceFill::Type::Solid:
            if (fill.solidColor().isValid())
                return fill.solidColor();
            break;
        case SurfaceFill::Type::LinearGradient:
        case SurfaceFill::Type::RadialGradient:
        case SurfaceFill::Type::ConicalGradient:
            if (!fill.stops().isEmpty() && fill.stops().first().second.isValid())
                return fill.stops().first().second;
            break;
        case SurfaceFill::Type::MeshGradient:
            if (!fill.meshPoints().isEmpty() && fill.meshPoints().first().color.isValid())
                return fill.meshPoints().first().color;
            break;
        case SurfaceFill::Type::AuroraGradient:
            if (!fill.auroraRibbons().isEmpty() && fill.auroraRibbons().first().color.isValid())
                return fill.auroraRibbons().first().color;
            if (fill.auroraBaseColor().isValid())
                return fill.auroraBaseColor();
            break;
        case SurfaceFill::Type::Image:
        case SurfaceFill::Type::None:
            break;
    }
    return fallback;
}

bool extractProgressFillExtra(const QVariant& value, SurfaceFill* out) {
    if (value.userType() == qMetaTypeId<SurfaceFill>()) {
        *out = value.value<SurfaceFill>();
        return true;
    }
    if (value.userType() == QMetaType::QColor) {
        const QColor c = value.value<QColor>();
        *out = c.isValid() ? SurfaceFill::solid(c) : SurfaceFill::none();
        return true;
    }
    return false;
}

struct ProgressBarFieldTracker {
    LayeredOverrideSlot<SurfaceFill> trackNormal;
    LayeredOverrideSlot<SurfaceFill> trackDisabled;
    LayeredOverrideSlot<QColor> trackBorder;
    LayeredOverrideSlot<QColor> trackDisabledBorder;
    LayeredOverrideSlot<int> trackBorderWidth;
    LayeredOverrideSlot<int> trackCornerRadius;
    LayeredOverrideSlot<QColor> textNormal;
    LayeredOverrideSlot<QColor> textInside;
    LayeredOverrideSlot<QColor> textDisabled;
    LayeredOverrideSlot<SurfaceFill> fillNormal;
    LayeredOverrideSlot<SurfaceFill> fillSuccess;
    LayeredOverrideSlot<SurfaceFill> fillWarning;
    LayeredOverrideSlot<SurfaceFill> fillError;
    LayeredOverrideSlot<SurfaceFill> fillDisabled;
    LayeredOverrideSlot<SurfaceFill> fillBuffer;
    LayeredOverrideSlot<int> stateAnimationDuration;

    void clearAll() {
        *this = {};
    }
};

} // namespace

struct ProgressBar2::Private : public IThemeStyleAdapter {
    explicit Private(ProgressBar2* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return owner->currentTrackRect();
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
        ResolvedStyle defaults;
        defaults.surface.background.normal = m_style.track.resolvedNormalFill();
        defaults.surface.background.disabled = m_style.track.resolvedDisabledFill();
        defaults.surface.border.normal = m_style.track.border;
        defaults.surface.border.disabled = m_style.track.disabledBorder;
        defaults.surface.borderWidth = qreal(m_style.track.borderWidth);
        defaults.surface.cornerRadius = m_style.track.cornerRadius;
        defaults.surface.content.normal = m_style.text.normal;
        defaults.surface.content.disabled = m_style.text.disabled;
        defaults.surface.animationDuration = m_style.stateAnimationDuration;
        defaults.extras.insert(QStringLiteral("fillNormal"), QVariant::fromValue(m_style.fill.resolvedNormalFill()));
        defaults.extras.insert(QStringLiteral("fillSuccess"), QVariant::fromValue(m_style.fill.resolvedSuccessFill()));
        defaults.extras.insert(QStringLiteral("fillWarning"), QVariant::fromValue(m_style.fill.resolvedWarningFill()));
        defaults.extras.insert(QStringLiteral("fillError"), QVariant::fromValue(m_style.fill.resolvedErrorFill()));
        defaults.extras.insert(QStringLiteral("fillDisabled"), QVariant::fromValue(m_style.fill.resolvedDisabledFill()));
        defaults.extras.insert(QStringLiteral("fillBuffer"), QVariant::fromValue(m_style.fill.resolvedBufferFill()));
        defaults.extras.insert(QStringLiteral("textInside"), m_style.text.inside);
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        defaults.renderer = RendererSpec::defaultRenderer();
        return defaults;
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
        QPointer<ProgressBar2> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            if (applyCtx.target.renderer.runtimeIdentity != 0) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createProgressBarRenderer(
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

            if (applyCtx.forceFullSync || applyCtx.diff.background.normal.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_style.track.resolvedNormalFill(), applyCtx.target.surface.background.normal)) {
                    m_style.track.setNormalFillValue(applyCtx.target.surface.background.normal);
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.disabled.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_style.track.resolvedDisabledFill(), applyCtx.target.surface.background.disabled)) {
                    m_style.track.setDisabledFillValue(applyCtx.target.surface.background.disabled);
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.border.normal.has_value()) {
                if (m_style.track.border != applyCtx.target.surface.border.normal) {
                    m_style.track.border = applyCtx.target.surface.border.normal;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.border.disabled.has_value()) {
                if (m_style.track.disabledBorder != applyCtx.target.surface.border.disabled) {
                    m_style.track.disabledBorder = applyCtx.target.surface.border.disabled;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.borderWidth.has_value()) {
                const int bw = qMax(0, qRound(applyCtx.target.surface.borderWidth));
                if (m_style.track.borderWidth != bw) {
                    m_style.track.borderWidth = bw;
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.cornerRadius.has_value()) {
                const int cr = qMax(-1, applyCtx.target.surface.cornerRadius);
                if (m_style.track.cornerRadius != cr) {
                    m_style.track.cornerRadius = cr;
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.content.normal.has_value()) {
                if (m_style.text.normal != applyCtx.target.surface.content.normal) {
                    m_style.text.normal = applyCtx.target.surface.content.normal;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.content.disabled.has_value()) {
                if (m_style.text.disabled != applyCtx.target.surface.content.disabled) {
                    m_style.text.disabled = applyCtx.target.surface.content.disabled;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.animationDuration.has_value()) {
                const int dur = qMax(0, applyCtx.target.surface.animationDuration);
                if (m_style.stateAnimationDuration != dur) {
                    m_style.stateAnimationDuration = dur;
                    changes.stateRefreshNeeded = true;
                }
            }

            const auto applyExtraFill = [&](const QString& key, auto getCurrent, auto setFill) {
                if (!applyCtx.forceFullSync && !applyCtx.diff.updatedExtras.contains(key)
                    && !applyCtx.diff.removedExtras.contains(key)) {
                    return;
                }
                const auto it = applyCtx.target.extras.constFind(key);
                if (it != applyCtx.target.extras.cend()) {
                    SurfaceFill parsed;
                    if (extractProgressFillExtra(it.value(), &parsed)
                        && !ResolvedSurface::fillsEqual(getCurrent(), parsed)) {
                        setFill(parsed);
                        changes.stateRefreshNeeded = true;
                        changes.visualChanged = true;
                    }
                }
            };

            applyExtraFill(QStringLiteral("fillNormal"),
                           [&] { return m_style.fill.resolvedNormalFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setNormalFillValue(f); });
            applyExtraFill(QStringLiteral("fillSuccess"),
                           [&] { return m_style.fill.resolvedSuccessFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setSuccessFillValue(f); });
            applyExtraFill(QStringLiteral("fillWarning"),
                           [&] { return m_style.fill.resolvedWarningFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setWarningFillValue(f); });
            applyExtraFill(QStringLiteral("fillError"),
                           [&] { return m_style.fill.resolvedErrorFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setErrorFillValue(f); });
            applyExtraFill(QStringLiteral("fillDisabled"),
                           [&] { return m_style.fill.resolvedDisabledFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setDisabledFillValue(f); });
            applyExtraFill(QStringLiteral("fillBuffer"),
                           [&] { return m_style.fill.resolvedBufferFill(); },
                           [&](const SurfaceFill& f) { m_style.fill.setBufferFillValue(f); });

            if (applyCtx.forceFullSync || applyCtx.diff.updatedExtras.contains(QStringLiteral("textInside"))
                || applyCtx.diff.removedExtras.contains(QStringLiteral("textInside"))) {
                const auto it = applyCtx.target.extras.constFind(QStringLiteral("textInside"));
                if (it != applyCtx.target.extras.cend() && it.value().userType() == QMetaType::QColor) {
                    const QColor color = it.value().value<QColor>();
                    if (m_style.text.inside != color) {
                        m_style.text.inside = color;
                        changes.stateRefreshNeeded = true;
                        changes.visualChanged = true;
                    }
                }
            }

            if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->progressBarRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->progressBarRenderer()) {
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (changes.geometryChanged) {
            if (m_pipeline->isGlassEnabled())
                PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
            m_owner->updateGeometry();
        }
        if (changes.stateRefreshNeeded)
            m_owner->refreshStateTargets(applyCtx.immediate || !m_owner->isVisible() || m_style.stateAnimationDuration == 0);
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    ProgressBar2* m_owner = nullptr;
    ValueTransition m_valueTransition;
    ValueTransition m_secondaryTransition;
    SurfaceFillTransition m_trackFill;
    ValueTransition m_borderColor;
    SurfaceFillTransition m_fill;
    SurfaceFillTransition m_bufferFill;
    ValueTransition m_textColor;
    QVariantAnimation m_motion;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;

    ProgressBarStyle m_style;
    ProgressBarFieldTracker m_fieldTracker;
    ProgressBarTextFormatter m_textFormatter;

    bool m_animationEnabled = true;
    bool m_settingRealValue = false;
    double m_realValue = 0.0;
    int m_valueDecimals = 0;
    double m_secondaryValue = 0.0;
    bool m_secondaryValueVisible = false;

    Status m_status = Status::Normal;
    bool m_statusIconVisible = false;
    TextPlacement m_textPlacement = TextPlacement::Outside;
    MotionEffect m_motionEffect = MotionEffect::None;
    int m_stepCount = 0;
    int m_stepSpacing = 4;

    int m_lastMinimum = 0;
    int m_lastMaximum = 100;
    double m_motionPhase = 0.0;
};

ProgressBar2::ProgressBar2(QWidget* parent)
    : QProgressBar(parent)
    , d(new Private(this))
{
    d->m_valueTransition.setParent(this);
    d->m_secondaryTransition.setParent(this);
    d->m_trackFill.setParent(this);
    d->m_borderColor.setParent(this);
    d->m_fill.setParent(this);
    d->m_bufferFill.setParent(this);
    d->m_textColor.setParent(this);
    d->m_motion.setParent(this);

    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = qMax(double(minimum()), double(value()));
    d->m_secondaryValue = double(minimum());

    d->m_valueTransition.setDuration(300);
    d->m_valueTransition.setEasingCurve(QEasingCurve::OutCubic);
    d->m_valueTransition.setTarget(d->m_realValue, true);

    d->m_secondaryTransition.setDuration(300);
    d->m_secondaryTransition.setEasingCurve(QEasingCurve::OutCubic);
    d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);

    d->m_trackFill.setDuration(300);
    d->m_fill.setDuration(300);
    d->m_bufferFill.setDuration(300);
    ColorTransitionUtils::configure(d->m_borderColor);
    ColorTransitionUtils::configure(d->m_textColor);

    d->m_motion.setStartValue(0.0);
    d->m_motion.setEndValue(1.0);
    d->m_motion.setLoopCount(-1);

    connect(&d->m_valueTransition, &ValueTransition::valueChanged, this, [this] {
        updateMotionState();
        update();
    });
    connect(&d->m_secondaryTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_borderColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_fill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_bufferFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_textColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        d->m_motionPhase = value.toDouble();
        update();
    });

    connect(this, &QProgressBar::valueChanged, this, [this](int newValue) {
        if (d->m_settingRealValue)
            return;
        if (d->m_realValue != double(newValue)) {
            d->m_realValue = double(newValue);
            emit realValueChanged(d->m_realValue);
        }
        if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum()) {
            synchronizeRange();
        } else {
            d->m_valueTransition.setTarget(d->m_realValue, !d->m_animationEnabled || isIndeterminate() || !isVisible());
            updateMotionState();
        }
    });

    refreshStateTargets(true);
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("progressbar")), d.get());
}

ProgressBar2::~ProgressBar2() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void ProgressBar2::setProgressBarRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            if (renderer)
                patch.setRenderer(RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererSpec::defaultRenderer());
        });
    }

    const auto previous = progressBarRenderer();
    d->m_renderer = renderer;
    if (previous != progressBarRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

ProgressBar2::RendererPtr ProgressBar2::progressBarRenderer() const {
    return d->m_renderer ? d->m_renderer : ProgressBarStylePainter::defaultRenderer();
}

void ProgressBar2::resetProgressBarRenderer() {
    setProgressBarRenderer({});
}

QString ProgressBar2::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void ProgressBar2::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* ProgressBar2::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void ProgressBar2::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* ProgressBar2::themeBinding() const {
    return d->m_themeBinding;
}

void ProgressBar2::resetThemeOverrides() {
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void ProgressBar2::clearTrackBorderWidthOverride() {
    d->m_fieldTracker.trackBorderWidth.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().borderWidth = StylePatchValue<qreal>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void ProgressBar2::clearTrackCornerRadiusOverride() {
    d->m_fieldTracker.trackCornerRadius.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void ProgressBar2::clearStateAnimationDurationOverride() {
    d->m_fieldTracker.stateAnimationDuration.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void ProgressBar2::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.glass() = GlassPatch{};
        });
        d->m_themeBinding->syncNow(true);
    }
}

void ProgressBar2::clearRendererOverride() {
    const auto previous = progressBarRenderer();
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
    if (previous != progressBarRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

void ProgressBar2::resetEffectOverrides(const QString& effectId) {
    if (d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId) && d->m_themeBinding)
        d->m_themeBinding->syncNow(true);
}

bool ProgressBar2::animationEnabled() const {
    return d->m_animationEnabled;
}

void ProgressBar2::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled) {
        d->m_valueTransition.setTarget(d->m_realValue, true);
        d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
        refreshStateTargets(true);
    }
    updateMotionState();
}

int ProgressBar2::animationDuration() const {
    return d->m_valueTransition.duration();
}

void ProgressBar2::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    d->m_valueTransition.setDuration(clamped);
    d->m_secondaryTransition.setDuration(clamped);
    if (clamped <= 0) {
        d->m_valueTransition.setTarget(d->m_realValue, true);
        d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
    }
}

QEasingCurve::Type ProgressBar2::animationEasingCurve() const {
    return d->m_valueTransition.easingCurve().type();
}

void ProgressBar2::setAnimationEasingCurve(QEasingCurve::Type type) {
    const QEasingCurve curve(type);
    d->m_valueTransition.setEasingCurve(curve);
    d->m_secondaryTransition.setEasingCurve(curve);
}

double ProgressBar2::realValue() const {
    return d->m_realValue;
}

void ProgressBar2::setRealValue(double value) {
    if (!std::isfinite(value) || isIndeterminate())
        return;
    const double bounded = qBound(double(minimum()), value, double(maximum()));
    if (d->m_realValue == bounded)
        return;
    d->m_realValue = bounded;
    d->m_settingRealValue = true;
    QProgressBar::setValue(int(qRound64(bounded)));
    d->m_settingRealValue = false;
    d->m_valueTransition.setTarget(bounded, !d->m_animationEnabled || !isVisible());
    updateMotionState();
    emit realValueChanged(bounded);
}

int ProgressBar2::valueDecimals() const {
    return d->m_valueDecimals;
}

void ProgressBar2::setValueDecimals(int decimals) {
    const int clamped = qBound(0, decimals, 6);
    if (d->m_valueDecimals == clamped)
        return;
    d->m_valueDecimals = clamped;
    updateGeometry();
    update();
}

double ProgressBar2::secondaryValue() const {
    return d->m_secondaryValue;
}

void ProgressBar2::setSecondaryValue(double value) {
    if (!std::isfinite(value))
        return;
    const double bounded = isIndeterminate() ? value : qBound(double(minimum()), value, double(maximum()));
    if (d->m_secondaryValue == bounded)
        return;
    d->m_secondaryValue = bounded;
    d->m_secondaryTransition.setTarget(bounded, !d->m_animationEnabled || !isVisible());
    update();
    emit secondaryValueChanged(bounded);
}

bool ProgressBar2::isSecondaryValueVisible() const {
    return d->m_secondaryValueVisible;
}

void ProgressBar2::setSecondaryValueVisible(bool visible) {
    if (d->m_secondaryValueVisible == visible)
        return;
    d->m_secondaryValueVisible = visible;
    update();
}

ProgressBar2::Status ProgressBar2::status() const {
    return d->m_status;
}

void ProgressBar2::setStatus(Status status) {
    if (int(status) < int(Status::Normal) || int(status) > int(Status::Error))
        return;
    if (d->m_status == status)
        return;
    const bool hadIcon = showsStatusIcon();
    d->m_status = status;
    refreshStateTargets();
    updateMotionState();
    if (hadIcon != showsStatusIcon())
        updateGeometry();
    update();
    emit statusChanged(status);
}

bool ProgressBar2::isStatusIconVisible() const {
    return d->m_statusIconVisible;
}

void ProgressBar2::setStatusIconVisible(bool visible) {
    if (d->m_statusIconVisible == visible)
        return;
    d->m_statusIconVisible = visible;
    updateGeometry();
    update();
}

ProgressBar2::TextPlacement ProgressBar2::textPlacement() const {
    return d->m_textPlacement;
}

void ProgressBar2::setTextPlacement(TextPlacement placement) {
    if (int(placement) < int(TextPlacement::Outside) || int(placement) > int(TextPlacement::InsideFollow))
        return;
    if (d->m_textPlacement == placement)
        return;
    d->m_textPlacement = placement;
    updateGeometry();
    update();
}

ProgressBar2::MotionEffect ProgressBar2::motionEffect() const {
    return d->m_motionEffect;
}

void ProgressBar2::setMotionEffect(MotionEffect effect) {
    if (int(effect) < int(MotionEffect::None) || int(effect) > int(MotionEffect::Stripes))
        return;
    if (d->m_motionEffect == effect)
        return;
    d->m_motionEffect = effect;
    updateMotionState();
    update();
}

int ProgressBar2::stepCount() const {
    return d->m_stepCount;
}

void ProgressBar2::setStepCount(int count) {
    const int clamped = qMax(0, count);
    if (d->m_stepCount == clamped)
        return;
    d->m_stepCount = clamped;
    updateGeometry();
    update();
}

int ProgressBar2::stepSpacing() const {
    return d->m_stepSpacing;
}

void ProgressBar2::setStepSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (d->m_stepSpacing == clamped)
        return;
    d->m_stepSpacing = clamped;
    updateGeometry();
    update();
}

ProgressBarTextFormatter ProgressBar2::textFormatter() const {
    return d->m_textFormatter;
}

void ProgressBar2::setTextFormatter(ProgressBarTextFormatter formatter) {
    d->m_textFormatter = std::move(formatter);
    updateGeometry();
    update();
}

const ProgressBarStyle& ProgressBar2::progressBarStyle() const {
    return d->m_style;
}

void ProgressBar2::setProgressBarStyle(const ProgressBarStyle& style) {
    const ProgressBarStyle defaults;
    const int clampedBorderWidth = qMax(0, style.track.borderWidth);
    const int clampedCornerRadius = qMax(-1, style.track.cornerRadius);
    const int clampedAnimDuration = qMax(0, style.stateAnimationDuration);

    d->m_style = style;
    d->m_style.track.borderWidth = clampedBorderWidth;
    d->m_style.track.cornerRadius = clampedCornerRadius;
    d->m_style.stateAnimationDuration = clampedAnimDuration;

    auto& ft = d->m_fieldTracker;
    const auto trackNormal = style.track.resolvedNormalFill();
    const auto trackDisabled = style.track.resolvedDisabledFill();
    const auto fillNormal = style.fill.resolvedNormalFill();
    const auto fillSuccess = style.fill.resolvedSuccessFill();
    const auto fillWarning = style.fill.resolvedWarningFill();
    const auto fillError = style.fill.resolvedErrorFill();
    const auto fillDisabled = style.fill.resolvedDisabledFill();
    const auto fillBuffer = style.fill.resolvedBufferFill();

    ft.trackNormal.setFromStyle(trackNormal, !ResolvedSurface::fillsEqual(trackNormal, defaults.track.resolvedNormalFill()));
    ft.trackDisabled.setFromStyle(trackDisabled, !ResolvedSurface::fillsEqual(trackDisabled, defaults.track.resolvedDisabledFill()));
    ft.trackBorder.setFromStyle(style.track.border, style.track.border != defaults.track.border);
    ft.trackDisabledBorder.setFromStyle(style.track.disabledBorder, style.track.disabledBorder != defaults.track.disabledBorder);
    ft.trackBorderWidth.setFromStyle(clampedBorderWidth, clampedBorderWidth != defaults.track.borderWidth);
    ft.trackCornerRadius.setFromStyle(clampedCornerRadius, clampedCornerRadius != defaults.track.cornerRadius);
    ft.textNormal.setFromStyle(style.text.normal, style.text.normal != defaults.text.normal);
    ft.textInside.setFromStyle(style.text.inside, style.text.inside != defaults.text.inside);
    ft.textDisabled.setFromStyle(style.text.disabled, style.text.disabled != defaults.text.disabled);
    ft.fillNormal.setFromStyle(fillNormal, !ResolvedSurface::fillsEqual(fillNormal, defaults.fill.resolvedNormalFill()));
    ft.fillSuccess.setFromStyle(fillSuccess, !ResolvedSurface::fillsEqual(fillSuccess, defaults.fill.resolvedSuccessFill()));
    ft.fillWarning.setFromStyle(fillWarning, !ResolvedSurface::fillsEqual(fillWarning, defaults.fill.resolvedWarningFill()));
    ft.fillError.setFromStyle(fillError, !ResolvedSurface::fillsEqual(fillError, defaults.fill.resolvedErrorFill()));
    ft.fillDisabled.setFromStyle(fillDisabled, !ResolvedSurface::fillsEqual(fillDisabled, defaults.fill.resolvedDisabledFill()));
    ft.fillBuffer.setFromStyle(fillBuffer, !ResolvedSurface::fillsEqual(fillBuffer, defaults.fill.resolvedBufferFill()));
    ft.stateAnimationDuration.setFromStyle(clampedAnimDuration, clampedAnimDuration != defaults.stateAnimationDuration);

    // Apply surviving direct locks immediately for non-themed widgets.
    if (const auto eff = ft.trackNormal.effective())
        d->m_style.track.setNormalFillValue(*eff);
    if (const auto eff = ft.trackDisabled.effective())
        d->m_style.track.setDisabledFillValue(*eff);
    if (const auto eff = ft.trackBorder.effective())
        d->m_style.track.border = *eff;
    if (const auto eff = ft.trackDisabledBorder.effective())
        d->m_style.track.disabledBorder = *eff;
    if (const auto eff = ft.trackBorderWidth.effective())
        d->m_style.track.borderWidth = *eff;
    if (const auto eff = ft.trackCornerRadius.effective())
        d->m_style.track.cornerRadius = *eff;
    if (const auto eff = ft.textNormal.effective())
        d->m_style.text.normal = *eff;
    if (const auto eff = ft.textInside.effective())
        d->m_style.text.inside = *eff;
    if (const auto eff = ft.textDisabled.effective())
        d->m_style.text.disabled = *eff;
    if (const auto eff = ft.fillNormal.effective())
        d->m_style.fill.setNormalFillValue(*eff);
    if (const auto eff = ft.fillSuccess.effective())
        d->m_style.fill.setSuccessFillValue(*eff);
    if (const auto eff = ft.fillWarning.effective())
        d->m_style.fill.setWarningFillValue(*eff);
    if (const auto eff = ft.fillError.effective())
        d->m_style.fill.setErrorFillValue(*eff);
    if (const auto eff = ft.fillDisabled.effective())
        d->m_style.fill.setDisabledFillValue(*eff);
    if (const auto eff = ft.fillBuffer.effective())
        d->m_style.fill.setBufferFillValue(*eff);
    if (const auto eff = ft.stateAnimationDuration.effective())
        d->m_style.stateAnimationDuration = *eff;

    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            const auto writeFill = [](StylePatchValue<SurfaceFill>& slot, const std::optional<SurfaceFill>& eff) {
                slot = eff.has_value() ? StylePatchValue<SurfaceFill>::set(*eff) : StylePatchValue<SurfaceFill>::inherit();
            };
            const auto writeColor = [](StylePatchValue<QColor>& slot, const std::optional<QColor>& eff) {
                slot = eff.has_value() ? StylePatchValue<QColor>::set(*eff) : StylePatchValue<QColor>::inherit();
            };
            const auto writeExtraFill = [&](const QString& key, const std::optional<SurfaceFill>& eff) {
                if (eff.has_value())
                    patch.setExtraValue(key, QVariant::fromValue(*eff));
                else
                    patch.setExtra(key, StylePatchValue<QVariant>::inherit());
            };

            writeFill(patch.surface().background.normal, ft.trackNormal.effective());
            writeFill(patch.surface().background.disabled, ft.trackDisabled.effective());
            writeColor(patch.surface().border.normal, ft.trackBorder.effective());
            writeColor(patch.surface().border.disabled, ft.trackDisabledBorder.effective());
            patch.surface().borderWidth = ft.trackBorderWidth.effective().has_value()
                ? StylePatchValue<qreal>::set(qreal(*ft.trackBorderWidth.effective()))
                : StylePatchValue<qreal>::inherit();
            patch.surface().cornerRadius = ft.trackCornerRadius.effective().has_value()
                ? StylePatchValue<int>::set(*ft.trackCornerRadius.effective())
                : StylePatchValue<int>::inherit();
            writeColor(patch.surface().content.normal, ft.textNormal.effective());
            writeColor(patch.surface().content.disabled, ft.textDisabled.effective());
            patch.surface().animationDuration = ft.stateAnimationDuration.effective().has_value()
                ? StylePatchValue<int>::set(*ft.stateAnimationDuration.effective())
                : StylePatchValue<int>::inherit();

            writeExtraFill(QStringLiteral("fillNormal"), ft.fillNormal.effective());
            writeExtraFill(QStringLiteral("fillSuccess"), ft.fillSuccess.effective());
            writeExtraFill(QStringLiteral("fillWarning"), ft.fillWarning.effective());
            writeExtraFill(QStringLiteral("fillError"), ft.fillError.effective());
            writeExtraFill(QStringLiteral("fillDisabled"), ft.fillDisabled.effective());
            writeExtraFill(QStringLiteral("fillBuffer"), ft.fillBuffer.effective());
            if (const auto eff = ft.textInside.effective())
                patch.setExtraValue(QStringLiteral("textInside"), *eff);
            else
                patch.setExtra(QStringLiteral("textInside"), StylePatchValue<QVariant>::inherit());
        });
        if (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty()) {
            d->m_themeBinding->markLocalDirty();
            if (d->m_themeBinding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed)
                return;
        }
    }

    applyStyleUpdate(true);
}

int ProgressBar2::stateAnimationDuration() const {
    return d->m_style.stateAnimationDuration;
}

void ProgressBar2::setStateAnimationDuration(int duration) {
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

QString ProgressBar2::trackNormal() const {
    return d->m_style.track.normalCss();
}

void ProgressBar2::setTrackNormal(const QString& css) {
    setTrackNormalFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setTrackNormal(const QColor& color) {
    setTrackNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::trackNormalFill() const {
    return d->m_style.track.resolvedNormalFill();
}

void ProgressBar2::setTrackNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.normal = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_style.track.resolvedNormalFill() == fill && d->m_style.track.hasNormalFill)
        return;
    d->m_style.track.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::trackDisabled() const {
    return d->m_style.track.disabledCss();
}

void ProgressBar2::setTrackDisabled(const QString& css) {
    setTrackDisabledFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setTrackDisabled(const QColor& color) {
    setTrackDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::trackDisabledFill() const {
    return d->m_style.track.resolvedDisabledFill();
}

void ProgressBar2::setTrackDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.trackDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.disabled = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_style.track.resolvedDisabledFill() == fill && d->m_style.track.hasDisabledFill)
        return;
    d->m_style.track.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QColor ProgressBar2::trackBorder() const {
    return d->m_style.track.border;
}

void ProgressBar2::setTrackBorder(const QColor& color) {
    d->m_fieldTracker.trackBorder.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.normal = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.track.border == color)
        return;
    d->m_style.track.border = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::trackDisabledBorder() const {
    return d->m_style.track.disabledBorder;
}

void ProgressBar2::setTrackDisabledBorder(const QColor& color) {
    d->m_fieldTracker.trackDisabledBorder.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.disabled = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.track.disabledBorder == color)
        return;
    d->m_style.track.disabledBorder = color;
    applyStyleUpdate(false);
}

int ProgressBar2::trackBorderWidth() const {
    return d->m_style.track.borderWidth;
}

void ProgressBar2::setTrackBorderWidth(int width) {
    const int clamped = qMax(0, width);
    d->m_fieldTracker.trackBorderWidth.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().borderWidth = StylePatchValue<qreal>::set(qreal(clamped));
        });
    }
    if (d->m_style.track.borderWidth == clamped)
        return;
    d->m_style.track.borderWidth = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::trackThickness() const {
    return d->m_style.track.thickness;
}

void ProgressBar2::setTrackThickness(int thickness) {
    const int clamped = qMax(2, thickness);
    if (d->m_style.track.thickness == clamped)
        return;
    d->m_style.track.thickness = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::trackCornerRadius() const {
    return d->m_style.track.cornerRadius;
}

void ProgressBar2::setTrackCornerRadius(int radius) {
    const int clamped = qMax(-1, radius);
    d->m_fieldTracker.trackCornerRadius.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::set(clamped);
        });
    }
    if (d->m_style.track.cornerRadius == clamped)
        return;
    d->m_style.track.cornerRadius = clamped;
    applyStyleUpdate(true);
}

QString ProgressBar2::fillNormal() const {
    return d->m_style.fill.normalCss();
}

void ProgressBar2::setFillNormal(const QString& css) {
    setFillNormalFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillNormal(const QColor& color) {
    setFillNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillNormalFill() const {
    return d->m_style.fill.resolvedNormalFill();
}

void ProgressBar2::setFillNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillNormal"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedNormalFill() == fill && d->m_style.fill.hasNormalFill)
        return;
    d->m_style.fill.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillSuccess() const {
    return d->m_style.fill.successCss();
}

void ProgressBar2::setFillSuccess(const QString& css) {
    setFillSuccessFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillSuccess(const QColor& color) {
    setFillSuccessFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillSuccessFill() const {
    return d->m_style.fill.resolvedSuccessFill();
}

void ProgressBar2::setFillSuccessFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillSuccess.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillSuccess"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedSuccessFill() == fill && d->m_style.fill.hasSuccessFill)
        return;
    d->m_style.fill.setSuccessFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillWarning() const {
    return d->m_style.fill.warningCss();
}

void ProgressBar2::setFillWarning(const QString& css) {
    setFillWarningFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillWarning(const QColor& color) {
    setFillWarningFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillWarningFill() const {
    return d->m_style.fill.resolvedWarningFill();
}

void ProgressBar2::setFillWarningFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillWarning.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillWarning"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedWarningFill() == fill && d->m_style.fill.hasWarningFill)
        return;
    d->m_style.fill.setWarningFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillError() const {
    return d->m_style.fill.errorCss();
}

void ProgressBar2::setFillError(const QString& css) {
    setFillErrorFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillError(const QColor& color) {
    setFillErrorFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillErrorFill() const {
    return d->m_style.fill.resolvedErrorFill();
}

void ProgressBar2::setFillErrorFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillError.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillError"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedErrorFill() == fill && d->m_style.fill.hasErrorFill)
        return;
    d->m_style.fill.setErrorFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillDisabled() const {
    return d->m_style.fill.disabledCss();
}

void ProgressBar2::setFillDisabled(const QString& css) {
    setFillDisabledFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillDisabled(const QColor& color) {
    setFillDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillDisabledFill() const {
    return d->m_style.fill.resolvedDisabledFill();
}

void ProgressBar2::setFillDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillDisabled"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedDisabledFill() == fill && d->m_style.fill.hasDisabledFill)
        return;
    d->m_style.fill.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillBuffer() const {
    return d->m_style.fill.bufferCss();
}

void ProgressBar2::setFillBuffer(const QString& css) {
    setFillBufferFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillBuffer(const QColor& color) {
    setFillBufferFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillBufferFill() const {
    return d->m_style.fill.resolvedBufferFill();
}

void ProgressBar2::setFillBufferFill(const SurfaceFill& fill) {
    d->m_fieldTracker.fillBuffer.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("fillBuffer"), QVariant::fromValue(fill));
        });
    }
    if (d->m_style.fill.resolvedBufferFill() == fill && d->m_style.fill.hasBufferFill)
        return;
    d->m_style.fill.setBufferFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillDisabledBuffer() const {
    return d->m_style.fill.disabledBufferCss();
}

void ProgressBar2::setFillDisabledBuffer(const QString& css) {
    setFillDisabledBufferFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillDisabledBuffer(const QColor& color) {
    setFillDisabledBufferFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillDisabledBufferFill() const {
    return d->m_style.fill.resolvedDisabledBufferFill();
}

void ProgressBar2::setFillDisabledBufferFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedDisabledBufferFill() == fill && d->m_style.fill.hasDisabledBufferFill)
        return;
    d->m_style.fill.setDisabledBufferFillValue(fill);
    applyStyleUpdate(false);
}

QColor ProgressBar2::textNormal() const {
    return d->m_style.text.normal;
}

void ProgressBar2::setTextNormal(const QColor& color) {
    d->m_fieldTracker.textNormal.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.normal = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.text.normal == color)
        return;
    d->m_style.text.normal = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::textInside() const {
    return d->m_style.text.inside;
}

void ProgressBar2::setTextInside(const QColor& color) {
    d->m_fieldTracker.textInside.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("textInside"), color);
        });
    }
    if (d->m_style.text.inside == color)
        return;
    d->m_style.text.inside = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::textDisabled() const {
    return d->m_style.text.disabled;
}

void ProgressBar2::setTextDisabled(const QColor& color) {
    d->m_fieldTracker.textDisabled.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.disabled = StylePatchValue<QColor>::set(color);
        });
    }
    if (d->m_style.text.disabled == color)
        return;
    d->m_style.text.disabled = color;
    applyStyleUpdate(false);
}

int ProgressBar2::textSpacing() const {
    return d->m_style.text.spacing;
}

void ProgressBar2::setTextSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (d->m_style.text.spacing == clamped)
        return;
    d->m_style.text.spacing = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::textInsidePadding() const {
    return d->m_style.text.insidePadding;
}

void ProgressBar2::setTextInsidePadding(int padding) {
    const int clamped = qMax(0, padding);
    if (d->m_style.text.insidePadding == clamped)
        return;
    d->m_style.text.insidePadding = clamped;
    applyStyleUpdate(true);
}

QIcon ProgressBar2::iconSuccess() const {
    return d->m_style.icon.successIcon;
}

void ProgressBar2::setIconSuccess(const QIcon& icon) {
    d->m_style.icon.successIcon = icon;
    applyStyleUpdate(false);
}

QIcon ProgressBar2::iconWarning() const {
    return d->m_style.icon.warningIcon;
}

void ProgressBar2::setIconWarning(const QIcon& icon) {
    d->m_style.icon.warningIcon = icon;
    applyStyleUpdate(false);
}

QIcon ProgressBar2::iconError() const {
    return d->m_style.icon.errorIcon;
}

void ProgressBar2::setIconError(const QIcon& icon) {
    d->m_style.icon.errorIcon = icon;
    applyStyleUpdate(false);
}

QSize ProgressBar2::iconSize() const {
    return d->m_style.icon.size;
}

void ProgressBar2::setIconSize(const QSize& size) {
    if (d->m_style.icon.size == size)
        return;
    d->m_style.icon.size = size;
    applyStyleUpdate(true);
}

bool ProgressBar2::iconHint() const {
    return d->m_style.icon.iconHint;
}

void ProgressBar2::setIconHint(bool enabled) {
    if (d->m_style.icon.iconHint == enabled)
        return;
    d->m_style.icon.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor ProgressBar2::motionHighlightColor() const {
    return d->m_style.motion.highlightColor;
}

void ProgressBar2::setMotionHighlightColor(const QColor& color) {
    if (d->m_style.motion.highlightColor == color)
        return;
    d->m_style.motion.highlightColor = color;
    applyStyleUpdate(false);
}

int ProgressBar2::motionShimmerDuration() const {
    return d->m_style.motion.shimmerDuration;
}

void ProgressBar2::setMotionShimmerDuration(int duration) {
    const int clamped = qMax(100, duration);
    if (d->m_style.motion.shimmerDuration == clamped)
        return;
    d->m_style.motion.shimmerDuration = clamped;
    updateMotionState();
}

int ProgressBar2::motionStripeWidth() const {
    return d->m_style.motion.stripeWidth;
}

void ProgressBar2::setMotionStripeWidth(int width) {
    const int clamped = qMax(4, width);
    if (d->m_style.motion.stripeWidth == clamped)
        return;
    d->m_style.motion.stripeWidth = clamped;
    update();
}

int ProgressBar2::motionStripeDuration() const {
    return d->m_style.motion.stripeDuration;
}

void ProgressBar2::setMotionStripeDuration(int duration) {
    const int clamped = qMax(100, duration);
    if (d->m_style.motion.stripeDuration == clamped)
        return;
    d->m_style.motion.stripeDuration = clamped;
    updateMotionState();
}

int ProgressBar2::motionIndeterminateDuration() const {
    return d->m_style.motion.indeterminateDuration;
}

void ProgressBar2::setMotionIndeterminateDuration(int duration) {
    const int clamped = qMax(200, duration);
    if (d->m_style.motion.indeterminateDuration == clamped)
        return;
    d->m_style.motion.indeterminateDuration = clamped;
    updateMotionState();
}

double ProgressBar2::motionIndeterminateSpan() const {
    return d->m_style.motion.indeterminateSpan;
}

void ProgressBar2::setMotionIndeterminateSpan(double span) {
    if (!std::isfinite(span))
        return;
    const double clamped = qBound(0.1, span, 0.8);
    if (qFuzzyCompare(d->m_style.motion.indeterminateSpan, clamped))
        return;
    d->m_style.motion.indeterminateSpan = clamped;
    update();
}

GlassStyle ProgressBar2::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void ProgressBar2::setGlassStyle(const GlassStyle& style) {
    const ResolvedGlass clamped = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass() = GlassPatch::replace(clamped);
        });
    }
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool ProgressBar2::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void ProgressBar2::setGlassEnabled(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().enabled = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassEnabledOverride(d->m_pipeline.get(), d->m_themeBinding, enabled);
}

double ProgressBar2::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void ProgressBar2::setGlassBlurRadius(double radius) {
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

double ProgressBar2::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void ProgressBar2::setGlassDownsampleRatio(double ratio) {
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

QColor ProgressBar2::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void ProgressBar2::setGlassTint(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().tint = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.tint,
        [&] { PipelineGlassUtils::setTint(d->m_pipeline.get(), color); });
}

double ProgressBar2::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void ProgressBar2::setGlassSaturation(double saturation) {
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

double ProgressBar2::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void ProgressBar2::setGlassBrightness(double brightness) {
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

double ProgressBar2::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void ProgressBar2::setGlassHue(double degrees) {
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

bool ProgressBar2::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void ProgressBar2::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().edgeHighlight = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, enabled == GlassStyle{}.edgeHighlight,
        [&] { PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled); });
}

QColor ProgressBar2::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void ProgressBar2::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().edgeHighlightColor = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.edgeHighlightColor,
        [&] { PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color); });
}

bool ProgressBar2::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void ProgressBar2::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([realtime](StyleRulePatch& patch) {
            patch.glass().realtime = StylePatchValue<bool>::set(realtime);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, realtime == GlassStyle{}.realtime,
        [&] { PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime); });
}

GlassSurface* ProgressBar2::glassSurface() const {
    return PipelineEffectSync::ensureGlassInitialized(d->m_pipeline.get(), d->m_themeBinding);
}

SurfacePipeline* ProgressBar2::surfacePipeline() const {
    return d->m_pipeline.get();
}

void ProgressBar2::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize ProgressBar2::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarLayoutOption option;
    initLayoutOption(option);
    return ProgressBarStylePainter::sizeHint(*this, option, *renderer);
}

QSize ProgressBar2::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarLayoutOption option;
    initLayoutOption(option);
    return ProgressBarStylePainter::minimumSizeHint(*this, option, *renderer);
}

bool ProgressBar2::event(QEvent* event) {
    if (d) {
        switch (event->type()) {
            case QEvent::EnabledChange:
                refreshStateTargets();
                updateMotionState();
                update();
                break;
            case QEvent::FontChange:
            case QEvent::StyleChange:
            case QEvent::LayoutDirectionChange:
                updateGeometry();
                update();
                break;
            default:
                break;
        }
    }
    return QProgressBar::event(event);
}

void ProgressBar2::showEvent(QShowEvent* event) {
    QProgressBar::showEvent(event);
    refreshStateTargets(true);
    updateMotionState();
}

void ProgressBar2::hideEvent(QHideEvent* event) {
    QProgressBar::hideEvent(event);
    d->m_motion.stop();
}

void ProgressBar2::paintEvent(QPaintEvent*) {
    if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum())
        synchronizeRange();

    const RendererPtr renderer = progressBarRenderer();
    ProgressBarPaintOption option;
    initLayoutOption(option);
    option.contentInsets = ProgressBarStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    ProgressBarPaintResources resources{*this, *d->m_pipeline, d->m_trackFill, d->m_bufferFill, d->m_fill};
    ProgressBarStylePainter::draw(painter, option, *renderer, resources);
}

void ProgressBar2::initLayoutOption(ProgressBarLayoutOption& option) const {
    const bool indeterminate = isIndeterminate();
    const bool outsideText = isTextVisible() && !indeterminate && d->m_textPlacement == TextPlacement::Outside;

    option.orientation = orientation();
    option.invertedAppearance = invertedAppearance();
    option.indeterminate = indeterminate;
    option.textVisible = isTextVisible();
    option.statusIconVisible = showsStatusIcon();
    option.textPlacement = toOptionTextPlacement(d->m_textPlacement);
    option.stepCount = d->m_stepCount;
    option.stepSpacing = d->m_stepSpacing;
    option.trackThickness = d->m_style.track.thickness;
    option.trackCornerRadius = d->m_style.track.cornerRadius;
    option.trackBorderWidth = d->m_style.track.borderWidth;
    option.textSpacing = d->m_style.text.spacing;
    option.textInsidePadding = d->m_style.text.insidePadding;
    option.iconSize = d->m_style.icon.size;
    option.outsideTextSize = outsideText ? measureOutsideText() : QSize();
    option.font = font();
    option.direction = layoutDirection();
}

void ProgressBar2::initPaintOption(ProgressBarPaintOption& option) const {
    const bool indeterminate = option.indeterminate;
    const double displayed = indeterminate ? 0.0 : qBound(double(minimum()), animatedValue(), double(maximum()));
    const double span = double(maximum()) - double(minimum());
    const double ratio = (!indeterminate && span > 0.0) ? qBound(0.0, (displayed - double(minimum())) / span, 1.0) : 0.0;
    const double bufVal = (!indeterminate && d->m_secondaryValueVisible)
        ? qBound(double(minimum()), animatedSecondaryValue(), double(maximum()))
        : double(minimum());
    const double bufRatio = (!indeterminate && d->m_secondaryValueVisible && span > 0.0)
        ? qBound(0.0, (bufVal - double(minimum())) / span, 1.0)
        : 0.0;

    option.rect = QRectF(rect());
    option.contentRect = QRectF(contentsRect());
    option.enabled = isEnabled();
    option.status = toOptionStatus(d->m_status);
    option.motionEffect = toOptionMotionEffect(d->m_motionEffect);
    option.bufferVisible = d->m_secondaryValueVisible;
    option.progressRatio = ratio;
    option.bufferRatio = bufRatio;
    option.motionPhase = d->m_motionPhase;
    option.indeterminateSpan = d->m_style.motion.indeterminateSpan;
    option.displayText = (option.textVisible && !indeterminate) ? formatDisplayText(displayed) : QString();
    option.borderColor = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    option.textColor = d->m_textColor.current().isValid() ? d->m_textColor.current().value<QColor>() : d->m_style.text.normal;
    option.textInsideColor = option.enabled ? d->m_style.text.inside : d->m_style.text.disabled;
    option.statusColor = representativeColor(d->m_fill.currentFill(), d->m_style.fill.normal);
    option.iconHint = d->m_style.icon.iconHint;
    option.motionHighlightColor = d->m_style.motion.highlightColor;
    option.motionStripeWidth = d->m_style.motion.stripeWidth;

    switch (d->m_status) {
        case Status::Success:
            option.statusIcon = d->m_style.icon.successIcon;
            break;
        case Status::Warning:
            option.statusIcon = d->m_style.icon.warningIcon;
            break;
        case Status::Error:
            option.statusIcon = d->m_style.icon.errorIcon;
            break;
        case Status::Normal:
            option.statusIcon = QIcon();
            break;
    }
}

QRectF ProgressBar2::currentTrackRect() const {
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarPaintOption option;
    initLayoutOption(option);
    option.contentInsets = ProgressBarStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);
    return ProgressBarStylePainter::layout(option).trackRect;
}

QString ProgressBar2::formatDisplayText(double displayedValue) const {
    const double span = double(maximum()) - double(minimum());
    const double percent = span > 0.0 ? (displayedValue - double(minimum())) * 100.0 / span : 0.0;
    if (d->m_textFormatter)
        return d->m_textFormatter(displayedValue, percent);

    QString result = format();
    result.replace(QStringLiteral("%p"), locale().toString(percent, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%v"), locale().toString(displayedValue, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%m"), locale().toString(qint64(maximum()) - qint64(minimum())));
    return result;
}

double ProgressBar2::animatedValue() const {
    return d->m_valueTransition.current().isValid() ? d->m_valueTransition.current().toDouble() : d->m_realValue;
}

double ProgressBar2::animatedSecondaryValue() const {
    return d->m_secondaryTransition.current().isValid() ? d->m_secondaryTransition.current().toDouble() : d->m_secondaryValue;
}

void ProgressBar2::synchronizeRange() {
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = isIndeterminate() ? double(minimum()) : qBound(double(minimum()), double(value()), double(maximum()));
    d->m_secondaryValue = isIndeterminate() ? double(minimum()) : qBound(double(minimum()), d->m_secondaryValue, double(maximum()));
    d->m_valueTransition.setTarget(d->m_realValue, true);
    d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
    updateMotionState();
    updateGeometry();
}

void ProgressBar2::applyStyleUpdate(bool relayout) {
    if (relayout) {
        updateGeometry();
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    }
    refreshStateTargets(true);
    updateMotionState();
    update();
}

void ProgressBar2::refreshStateTargets(bool immediate) {
    const int duration = d->m_animationEnabled ? qMax(0, d->m_style.stateAnimationDuration) : 0;
    const bool instant = immediate || !d->m_animationEnabled || duration <= 0 || !isVisible();

    d->m_trackFill.setDuration(duration);
    d->m_fill.setDuration(duration);
    d->m_bufferFill.setDuration(duration);
    d->m_borderColor.setDuration(duration);
    d->m_textColor.setDuration(duration);

    const bool enabled = isEnabled();
    const SurfaceFill normalTrack = d->m_style.track.resolvedNormalFill();
    const SurfaceFill disabledTrack = d->m_style.track.resolvedDisabledFill();
    const SurfaceFill trackTarget = enabled
        ? normalTrack
        : (!disabledTrack.isEmpty() ? disabledTrack : (!normalTrack.isEmpty() ? normalTrack.adjusted(100, 0.45) : SurfaceFill::none()));

    const SurfaceFill normalFill = d->m_style.fill.resolvedNormalFill();
    SurfaceFill statusFill = normalFill;
    switch (d->m_status) {
        case Status::Success: {
            const SurfaceFill success = d->m_style.fill.resolvedSuccessFill();
            if (!success.isEmpty())
                statusFill = success;
            break;
        }
        case Status::Warning: {
            const SurfaceFill warning = d->m_style.fill.resolvedWarningFill();
            if (!warning.isEmpty())
                statusFill = warning;
            break;
        }
        case Status::Error: {
            const SurfaceFill error = d->m_style.fill.resolvedErrorFill();
            if (!error.isEmpty())
                statusFill = error;
            break;
        }
        case Status::Normal:
            break;
    }

    const SurfaceFill disabledFill = d->m_style.fill.resolvedDisabledFill();
    const SurfaceFill fillTarget = enabled
        ? statusFill
        : (!disabledFill.isEmpty() ? disabledFill : (!statusFill.isEmpty() ? statusFill.adjusted(100, 0.45) : SurfaceFill::none()));

    const SurfaceFill normalBuffer = d->m_style.fill.resolvedBufferFill();
    const SurfaceFill disabledBuffer = d->m_style.fill.resolvedDisabledBufferFill();
    SurfaceFill bufferTarget;
    if (enabled) {
        bufferTarget = !normalBuffer.isEmpty()
            ? normalBuffer
            : (!normalFill.isEmpty() ? normalFill.adjusted(100, 0.30) : SurfaceFill::none());
    } else if (!disabledBuffer.isEmpty()) {
        bufferTarget = disabledBuffer;
    } else if (!normalBuffer.isEmpty()) {
        bufferTarget = normalBuffer.adjusted(100, 0.45);
    } else if (!disabledFill.isEmpty()) {
        bufferTarget = disabledFill.adjusted(100, 0.38);
    } else if (!normalFill.isEmpty()) {
        bufferTarget = normalFill.adjusted(100, 0.20);
    }

    const QColor borderTarget = enabled ? d->m_style.track.border : d->m_style.track.disabledBorder;
    const QColor textTarget = enabled ? d->m_style.text.normal : d->m_style.text.disabled;

    const QSizeF snapshotSize = size();
    const qreal dpr = devicePixelRatioF();
    d->m_trackFill.setTarget(trackTarget, instant, snapshotSize, dpr);
    d->m_fill.setTarget(fillTarget, instant, snapshotSize, dpr);
    d->m_bufferFill.setTarget(bufferTarget, instant, snapshotSize, dpr);
    ColorTransitionUtils::setTarget(d->m_borderColor, borderTarget, instant);
    ColorTransitionUtils::setTarget(d->m_textColor, textTarget, instant);
}

void ProgressBar2::updateMotionState() {
    const bool indeterminate = isIndeterminate();
    const double span = double(maximum()) - double(minimum());
    const double ratio = (!indeterminate && span > 0.0) ? qBound(0.0, (animatedValue() - double(minimum())) / span, 1.0) : 0.0;
    const bool needEffect = !indeterminate && d->m_motionEffect != MotionEffect::None && ratio > 0.0
        && d->m_status != Status::Success && d->m_status != Status::Error;
    const bool shouldRun = isVisible() && isEnabled() && d->m_animationEnabled && (indeterminate || needEffect);

    if (!shouldRun) {
        if (d->m_motion.state() == QAbstractAnimation::Running)
            d->m_motion.stop();
        return;
    }

    int targetDuration = d->m_style.motion.shimmerDuration;
    QEasingCurve::Type curve = QEasingCurve::Linear;
    if (indeterminate) {
        targetDuration = d->m_style.motion.indeterminateDuration;
        curve = QEasingCurve::InOutCubic;
    } else if (d->m_motionEffect == MotionEffect::Stripes) {
        targetDuration = d->m_style.motion.stripeDuration;
    }

    if (d->m_motion.duration() != targetDuration)
        d->m_motion.setDuration(qMax(100, targetDuration));
    if (d->m_motion.easingCurve().type() != curve)
        d->m_motion.setEasingCurve(QEasingCurve(curve));
    if (d->m_motion.state() != QAbstractAnimation::Running)
        d->m_motion.start();
}

bool ProgressBar2::isIndeterminate() const {
    return minimum() == maximum();
}

bool ProgressBar2::showsStatusIcon() const {
    return d->m_statusIconVisible && d->m_status != Status::Normal;
}

QSize ProgressBar2::measureOutsideText() const {
    const QFontMetricsF fm(font());
    const QString sampleMax = formatDisplayText(double(maximum()));
    const QString sampleCur = formatDisplayText(qBound(double(minimum()), d->m_realValue, double(maximum())));
    const qreal w = qMax(fm.horizontalAdvance(sampleMax), fm.horizontalAdvance(sampleCur));
    return QSize(qCeil(w) + 2, qCeil(fm.height()));
}

} // namespace animatedwidgets
