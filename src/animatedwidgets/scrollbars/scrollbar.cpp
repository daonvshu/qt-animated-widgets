#include "animatedwidgets/scrollbars/scrollbar.h"

#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h"
#include "animatedwidgets/scrollbars/internal/scrollbarstylepainter.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QEvent>
#include <QPlainTextEdit>
#include <QPointer>
#include <QRegularExpression>
#include <QTimer>

#include <memory>
#include <typeinfo>

namespace animatedwidgets {

namespace {

bool hasNativeHandleSelector(const QString& customStyleSheet) {
    static const QRegularExpression handleSelector(QStringLiteral(R"(::\s*handle\b)"), QRegularExpression::CaseInsensitiveOption);
    return handleSelector.match(customStyleSheet).hasMatch();
}

struct ScrollBarFieldTracker {
    LayeredOverrideSlot<SurfaceFill> handleNormal;
    LayeredOverrideSlot<SurfaceFill> handleHover;
    LayeredOverrideSlot<SurfaceFill> handlePressed;
    LayeredOverrideSlot<SurfaceFill> handleDisabled;
    LayeredOverrideSlot<int> cornerRadius;
    LayeredOverrideSlot<int> animationDuration;

    void clearAll() {
        *this = {};
    }
};

} // namespace

struct ScrollBar::Private : public IThemeStyleAdapter {
    explicit Private(ScrollBar* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return QRectF(owner->rect());
            });
        });
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        opts.glassSupported = false;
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

    ResolvedStyle captureThemeDefaults() const override {
        ResolvedStyle defaults;
        defaults.surface.background.normal = m_scrollBarStyle.resolvedHandleNormalFill();
        defaults.surface.background.hover = m_scrollBarStyle.resolvedHandleHoverFill();
        defaults.surface.background.pressed = m_scrollBarStyle.resolvedHandlePressedFill();
        defaults.surface.background.disabled = m_scrollBarStyle.resolvedHandleDisabledFill();
        defaults.surface.cornerRadius = m_scrollBarStyle.cornerRadius;
        defaults.surface.animationDuration = m_scrollBarStyle.animationDuration;
        defaults.renderer = RendererSpec::defaultRenderer();
        return defaults;
    }

    quint64 pipelineTopologyVersion() const override {
        return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff, bool immediate,
                                          bool forceFullSync, bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
        const ThemeApplyContext applyCtx{
            target, diff, immediate, forceFullSync, forceRendererRebind, forceEffectsRebind, errorOut
        };
        QPointer<ScrollBar> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            if (applyCtx.target.renderer.runtimeIdentity != 0) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createScrollBarRenderer(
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
                if (!ResolvedSurface::fillsEqual(m_scrollBarStyle.resolvedHandleNormalFill(), applyCtx.target.surface.background.normal)) {
                    m_scrollBarStyle.setHandleNormalFillValue(applyCtx.target.surface.background.normal);
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.hover.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_scrollBarStyle.resolvedHandleHoverFill(), applyCtx.target.surface.background.hover)) {
                    m_scrollBarStyle.setHandleHoverFillValue(applyCtx.target.surface.background.hover);
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.pressed.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_scrollBarStyle.resolvedHandlePressedFill(), applyCtx.target.surface.background.pressed)) {
                    m_scrollBarStyle.setHandlePressedFillValue(applyCtx.target.surface.background.pressed);
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.disabled.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_scrollBarStyle.resolvedHandleDisabledFill(), applyCtx.target.surface.background.disabled)) {
                    m_scrollBarStyle.setHandleDisabledFillValue(applyCtx.target.surface.background.disabled);
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.cornerRadius.has_value()) {
                const int cr = qMax(0, applyCtx.target.surface.cornerRadius);
                if (m_scrollBarStyle.cornerRadius != cr) {
                    m_scrollBarStyle.cornerRadius = cr;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.animationDuration.has_value()) {
                const int dur = qMax(0, applyCtx.target.surface.animationDuration);
                if (m_scrollBarStyle.animationDuration != dur) {
                    m_scrollBarStyle.animationDuration = dur;
                    changes.visualChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->scrollBarRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->scrollBarRenderer())
                    changes.visualChanged = true;
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (changes.visualChanged) {
            if (m_managedByMultilineInput) {
                emit m_owner->scrollBarStyleChanged();
            } else {
                ScrollBar::applyStyleSheet(*m_owner, m_scrollBarStyle);
                emit m_owner->scrollBarStyleChanged();
            }
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            m_owner->update();
        }

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    ScrollBar* m_owner = nullptr;
    ScrollBarStyle m_scrollBarStyle;
    ScrollBarFieldTracker m_fieldTracker;
    QString m_customStyleSheet;
    QString m_generatedStyleSheet;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    RendererPtr m_inheritedBaseRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    bool m_managedByMultilineInput = false;
    bool m_styleUpdatePending = false;
};

ScrollBar::ScrollBar(QWidget* parent)
    : ScrollBar(Qt::Vertical, parent)
{
}

ScrollBar::ScrollBar(Qt::Orientation orientation, QWidget* parent)
    : QScrollBar(orientation, parent)
    , d(new Private(this))
{
    connect(d->m_pipeline.get(), &SurfacePipeline::effectsChanged, this, [this] {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    });
    applyStyleSheet(*this, d->m_scrollBarStyle);
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("scrollbar")), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
}

ScrollBar::~ScrollBar() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void ScrollBar::setScrollBarRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            if (renderer)
                patch.setRenderer(RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererSpec::defaultRenderer());
        });
    }

    const auto previous = scrollBarRenderer();
    d->m_renderer = renderer;
    if (previous != scrollBarRenderer()) {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    }
}

ScrollBar::RendererPtr ScrollBar::scrollBarRenderer() const {
    if (d->m_renderer)
        return d->m_renderer;
    if (d->m_inheritedBaseRenderer)
        return d->m_inheritedBaseRenderer;
    return ScrollBarStylePainter::defaultRenderer();
}

void ScrollBar::resetScrollBarRenderer() {
    setScrollBarRenderer({});
}

QString ScrollBar::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void ScrollBar::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* ScrollBar::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void ScrollBar::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* ScrollBar::themeBinding() const {
    return d->m_themeBinding;
}

void ScrollBar::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<ScrollBar> selfGuard(this);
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
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle()))
        d->m_pipeline->clearThemeManagedEffects();
}

void ScrollBar::clearCornerRadiusOverride() {
    d->m_fieldTracker.cornerRadius.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void ScrollBar::clearAnimationDurationOverride() {
    d->m_fieldTracker.animationDuration.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void ScrollBar::clearRendererOverride() {
    const auto previous = scrollBarRenderer();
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
    if (previous != scrollBarRenderer()) {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    }
}

SurfaceEffects* ScrollBar::effects() const {
    return d->m_effects.get();
}

void ScrollBar::setManagedByMultilineInput() {
    d->m_managedByMultilineInput = true;
}

void ScrollBar::applyInheritedBaseStyle(const ScrollBar& source) {
    const ScrollBarStyle& srcStyle = source.d->m_scrollBarStyle;
    // Non-themeable geometry and auto-hide fields inherit directly from the source ScrollBar.
    d->m_scrollBarStyle.extent = srcStyle.extent;
    d->m_scrollBarStyle.handleThickness = srcStyle.handleThickness;
    d->m_scrollBarStyle.minimumHandleLength = srcStyle.minimumHandleLength;
    d->m_scrollBarStyle.endInset = srcStyle.endInset;
    d->m_scrollBarStyle.autoHideEnabled = srcStyle.autoHideEnabled;
    d->m_scrollBarStyle.autoHideDelay = srcStyle.autoHideDelay;
    d->m_scrollBarStyle.autoHideAnimationDuration = srcStyle.autoHideAnimationDuration;
    d->m_scrollBarStyle.idleOpacity = qBound(0.0, srcStyle.idleOpacity, 1.0);

    // Build base defaults from the source's explicit overrides (or unthemed values) without
    // creating explicit theme locks on this bar, so this bar's own theme/role/context still wins.
    const bool sourceThemed = source.d->m_themeBinding && source.d->m_themeBinding->hasAppliedStyle();
    ScrollBarStyle inheritedBase;
    const auto& srcFt = source.d->m_fieldTracker;

    if (const auto eff = srcFt.handleNormal.effective())
        inheritedBase.setHandleNormalFillValue(*eff);
    else if (!sourceThemed)
        inheritedBase.setHandleNormalFillValue(srcStyle.resolvedHandleNormalFill());

    if (const auto eff = srcFt.handleHover.effective())
        inheritedBase.setHandleHoverFillValue(*eff);
    else if (!sourceThemed)
        inheritedBase.setHandleHoverFillValue(srcStyle.resolvedHandleHoverFill());

    if (const auto eff = srcFt.handlePressed.effective())
        inheritedBase.setHandlePressedFillValue(*eff);
    else if (!sourceThemed)
        inheritedBase.setHandlePressedFillValue(srcStyle.resolvedHandlePressedFill());

    if (const auto eff = srcFt.handleDisabled.effective())
        inheritedBase.setHandleDisabledFillValue(*eff);
    else if (!sourceThemed)
        inheritedBase.setHandleDisabledFillValue(srcStyle.resolvedHandleDisabledFill());

    if (const auto eff = srcFt.cornerRadius.effective())
        inheritedBase.cornerRadius = *eff;
    else if (!sourceThemed)
        inheritedBase.cornerRadius = qMax(0, srcStyle.cornerRadius);

    if (const auto eff = srcFt.animationDuration.effective())
        inheritedBase.animationDuration = *eff;
    else if (!sourceThemed)
        inheritedBase.animationDuration = qMax(0, srcStyle.animationDuration);

    ResolvedStyle nextDefaults;
    nextDefaults.surface.background.normal = inheritedBase.resolvedHandleNormalFill();
    nextDefaults.surface.background.hover = inheritedBase.resolvedHandleHoverFill();
    nextDefaults.surface.background.pressed = inheritedBase.resolvedHandlePressedFill();
    nextDefaults.surface.background.disabled = inheritedBase.resolvedHandleDisabledFill();
    nextDefaults.surface.cornerRadius = inheritedBase.cornerRadius;
    nextDefaults.surface.animationDuration = inheritedBase.animationDuration;
    nextDefaults.renderer = RendererSpec::defaultRenderer();

    const bool selfThemed = d->m_themeBinding && d->m_themeBinding->hasAppliedStyle();
    if (!selfThemed) {
        const auto& ft = d->m_fieldTracker;
        d->m_scrollBarStyle.setHandleNormalFillValue(
            ft.handleNormal.effective().value_or(inheritedBase.resolvedHandleNormalFill()));
        d->m_scrollBarStyle.setHandleHoverFillValue(
            ft.handleHover.effective().value_or(inheritedBase.resolvedHandleHoverFill()));
        d->m_scrollBarStyle.setHandlePressedFillValue(
            ft.handlePressed.effective().value_or(inheritedBase.resolvedHandlePressedFill()));
        d->m_scrollBarStyle.setHandleDisabledFillValue(
            ft.handleDisabled.effective().value_or(inheritedBase.resolvedHandleDisabledFill()));
        d->m_scrollBarStyle.cornerRadius = ft.cornerRadius.effective().value_or(inheritedBase.cornerRadius);
        d->m_scrollBarStyle.animationDuration = ft.animationDuration.effective().value_or(inheritedBase.animationDuration);
    }

    if (d->m_themeBinding) {
        d->m_themeBinding->setDefaults(nextDefaults);
        if (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty()) {
            if (d->m_themeBinding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed)
                return;
        }
    }

    if (d->m_managedByMultilineInput) {
        scheduleStyleUpdate();
    } else {
        applyStyleSheet(*this, d->m_scrollBarStyle);
        emit scrollBarStyleChanged();
    }
}

void ScrollBar::setInheritedBaseRenderer(const RendererPtr& renderer) {
    const auto previous = scrollBarRenderer();
    d->m_inheritedBaseRenderer = renderer;
    if (previous != scrollBarRenderer()) {
        if (d->m_managedByMultilineInput)
            emit scrollBarStyleChanged();
        else
            syncHandleAnimation();
        update();
    }
}

ScrollBar::RendererPtr ScrollBar::explicitScrollBarRenderer() const {
    return d->m_explicitRenderer;
}

void ScrollBar::syncHandleAnimation() {
    ScrollBarHandleAnimation::apply(*this, d->m_scrollBarStyle, hasNativeHandleSelector(d->m_customStyleSheet),
                                    scrollBarRenderer(), d->m_pipeline.get());
}

const ScrollBarStyle& ScrollBar::scrollBarStyle() const {
    return d->m_scrollBarStyle;
}

void ScrollBar::setScrollBarStyle(const ScrollBarStyle& style) {
    const ScrollBarStyle defaults;
    const int clampedCornerRadius = qMax(0, style.cornerRadius);
    const int clampedAnimDuration = qMax(0, style.animationDuration);

    d->m_scrollBarStyle = style;
    d->m_scrollBarStyle.cornerRadius = clampedCornerRadius;
    d->m_scrollBarStyle.animationDuration = clampedAnimDuration;
    d->m_scrollBarStyle.idleOpacity = qBound(0.0, style.idleOpacity, 1.0);

    auto& ft = d->m_fieldTracker;
    const auto handleNormal = style.resolvedHandleNormalFill();
    const auto handleHover = style.resolvedHandleHoverFill();
    const auto handlePressed = style.resolvedHandlePressedFill();
    const auto handleDisabled = style.resolvedHandleDisabledFill();

    ft.handleNormal.setFromStyle(handleNormal, !ResolvedSurface::fillsEqual(handleNormal, defaults.resolvedHandleNormalFill()));
    ft.handleHover.setFromStyle(handleHover, !ResolvedSurface::fillsEqual(handleHover, defaults.resolvedHandleHoverFill()));
    ft.handlePressed.setFromStyle(handlePressed, !ResolvedSurface::fillsEqual(handlePressed, defaults.resolvedHandlePressedFill()));
    ft.handleDisabled.setFromStyle(handleDisabled, !ResolvedSurface::fillsEqual(handleDisabled, defaults.resolvedHandleDisabledFill()));
    ft.cornerRadius.setFromStyle(clampedCornerRadius, clampedCornerRadius != defaults.cornerRadius);
    ft.animationDuration.setFromStyle(clampedAnimDuration, clampedAnimDuration != defaults.animationDuration);

    // Apply surviving direct locks immediately for non-themed widgets.
    if (const auto eff = ft.handleNormal.effective())
        d->m_scrollBarStyle.setHandleNormalFillValue(*eff);
    if (const auto eff = ft.handleHover.effective())
        d->m_scrollBarStyle.setHandleHoverFillValue(*eff);
    if (const auto eff = ft.handlePressed.effective())
        d->m_scrollBarStyle.setHandlePressedFillValue(*eff);
    if (const auto eff = ft.handleDisabled.effective())
        d->m_scrollBarStyle.setHandleDisabledFillValue(*eff);
    if (const auto eff = ft.cornerRadius.effective())
        d->m_scrollBarStyle.cornerRadius = *eff;
    if (const auto eff = ft.animationDuration.effective())
        d->m_scrollBarStyle.animationDuration = *eff;

    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            const auto writeFill = [](StylePatchValue<SurfaceFill>& slot, const std::optional<SurfaceFill>& eff) {
                slot = eff.has_value() ? StylePatchValue<SurfaceFill>::set(*eff) : StylePatchValue<SurfaceFill>::inherit();
            };

            writeFill(patch.surface().background.normal, ft.handleNormal.effective());
            writeFill(patch.surface().background.hover, ft.handleHover.effective());
            writeFill(patch.surface().background.pressed, ft.handlePressed.effective());
            writeFill(patch.surface().background.disabled, ft.handleDisabled.effective());
            patch.surface().cornerRadius = ft.cornerRadius.effective().has_value()
                ? StylePatchValue<int>::set(*ft.cornerRadius.effective())
                : StylePatchValue<int>::inherit();
            patch.surface().animationDuration = ft.animationDuration.effective().has_value()
                ? StylePatchValue<int>::set(*ft.animationDuration.effective())
                : StylePatchValue<int>::inherit();
        });
        if (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty()) {
            d->m_themeBinding->markLocalDirty();
            if (d->m_themeBinding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed)
                return;
        }
    }

    if (d->m_managedByMultilineInput) {
        scheduleStyleUpdate();
    } else {
        applyStyleSheet(*this, d->m_scrollBarStyle);
        emit scrollBarStyleChanged();
    }
}

QString ScrollBar::handleNormal() const {
    return d->m_scrollBarStyle.handleNormalCss();
}

void ScrollBar::setHandleNormal(const QString& css) {
    setHandleNormalFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleNormal(const QColor& color) {
    setHandleNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleNormalFill() const {
    return d->m_scrollBarStyle.resolvedHandleNormalFill();
}

void ScrollBar::setHandleNormalFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleNormal.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.normal = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_scrollBarStyle.resolvedHandleNormalFill() == fill && d->m_scrollBarStyle.hasHandleNormalFill)
        return;

    d->m_scrollBarStyle.setHandleNormalFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handleHover() const {
    return d->m_scrollBarStyle.handleHoverCss();
}

void ScrollBar::setHandleHover(const QString& css) {
    setHandleHoverFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleHover(const QColor& color) {
    setHandleHoverFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleHoverFill() const {
    return d->m_scrollBarStyle.resolvedHandleHoverFill();
}

void ScrollBar::setHandleHoverFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleHover.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.hover = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_scrollBarStyle.resolvedHandleHoverFill() == fill && d->m_scrollBarStyle.hasHandleHoverFill)
        return;

    d->m_scrollBarStyle.setHandleHoverFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handlePressed() const {
    return d->m_scrollBarStyle.handlePressedCss();
}

void ScrollBar::setHandlePressed(const QString& css) {
    setHandlePressedFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandlePressed(const QColor& color) {
    setHandlePressedFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handlePressedFill() const {
    return d->m_scrollBarStyle.resolvedHandlePressedFill();
}

void ScrollBar::setHandlePressedFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handlePressed.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.pressed = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_scrollBarStyle.resolvedHandlePressedFill() == fill && d->m_scrollBarStyle.hasHandlePressedFill)
        return;

    d->m_scrollBarStyle.setHandlePressedFillValue(fill);
    scheduleStyleUpdate();
}

QString ScrollBar::handleDisabled() const {
    return d->m_scrollBarStyle.handleDisabledCss();
}

void ScrollBar::setHandleDisabled(const QString& css) {
    setHandleDisabledFill(SurfaceFill::fromCssString(css));
}

void ScrollBar::setHandleDisabled(const QColor& color) {
    setHandleDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ScrollBar::handleDisabledFill() const {
    return d->m_scrollBarStyle.resolvedHandleDisabledFill();
}

void ScrollBar::setHandleDisabledFill(const SurfaceFill& fill) {
    d->m_fieldTracker.handleDisabled.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.disabled = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_scrollBarStyle.resolvedHandleDisabledFill() == fill && d->m_scrollBarStyle.hasHandleDisabledFill)
        return;

    d->m_scrollBarStyle.setHandleDisabledFillValue(fill);
    scheduleStyleUpdate();
}

int ScrollBar::extent() const {
    return d->m_scrollBarStyle.extent;
}

void ScrollBar::setExtent(int value) {
    setStyleValue(d->m_scrollBarStyle.extent, value);
}

int ScrollBar::handleThickness() const {
    return d->m_scrollBarStyle.handleThickness;
}

void ScrollBar::setHandleThickness(int value) {
    setStyleValue(d->m_scrollBarStyle.handleThickness, value);
}

int ScrollBar::minimumHandleLength() const {
    return d->m_scrollBarStyle.minimumHandleLength;
}

void ScrollBar::setMinimumHandleLength(int value) {
    setStyleValue(d->m_scrollBarStyle.minimumHandleLength, value);
}

int ScrollBar::cornerRadius() const {
    return d->m_scrollBarStyle.cornerRadius;
}

void ScrollBar::setCornerRadius(int value) {
    const int clamped = qMax(0, value);
    d->m_fieldTracker.cornerRadius.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::set(clamped);
        });
    }
    setStyleValue(d->m_scrollBarStyle.cornerRadius, clamped);
}

int ScrollBar::endInset() const {
    return d->m_scrollBarStyle.endInset;
}

void ScrollBar::setEndInset(int value) {
    setStyleValue(d->m_scrollBarStyle.endInset, value);
}

int ScrollBar::animationDuration() const {
    return d->m_scrollBarStyle.animationDuration;
}

void ScrollBar::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    d->m_fieldTracker.animationDuration.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::set(clamped);
        });
    }
    setStyleValue(d->m_scrollBarStyle.animationDuration, clamped);
}

bool ScrollBar::isAutoHideEnabled() const {
    return d->m_scrollBarStyle.autoHideEnabled;
}

void ScrollBar::setAutoHideEnabled(bool enabled) {
    setStyleValue(d->m_scrollBarStyle.autoHideEnabled, enabled);
}

int ScrollBar::autoHideDelay() const {
    return d->m_scrollBarStyle.autoHideDelay;
}

void ScrollBar::setAutoHideDelay(int delay) {
    setStyleValue(d->m_scrollBarStyle.autoHideDelay, qMax(0, delay));
}

int ScrollBar::autoHideAnimationDuration() const {
    return d->m_scrollBarStyle.autoHideAnimationDuration;
}

void ScrollBar::setAutoHideAnimationDuration(int duration) {
    setStyleValue(d->m_scrollBarStyle.autoHideAnimationDuration, qMax(0, duration));
}

double ScrollBar::idleOpacity() const {
    return d->m_scrollBarStyle.idleOpacity;
}

void ScrollBar::setIdleOpacity(double opacity) {
    setStyleValue(d->m_scrollBarStyle.idleOpacity, qBound(0.0, opacity, 1.0));
}

void ScrollBar::setCustomStyleSheet(const QString& styleSheet) {
    if (d->m_customStyleSheet == styleSheet && this->styleSheet() == d->m_generatedStyleSheet + d->m_customStyleSheet)
        return;

    d->m_customStyleSheet = styleSheet;
    if (d->m_managedByMultilineInput) {
        scheduleStyleUpdate();
        return;
    }

    applyStyleSheet(*this, d->m_scrollBarStyle);
    emit scrollBarStyleChanged();
}

bool ScrollBar::event(QEvent* event) {
    const bool handled = QScrollBar::event(event);
    if ((event->type() == QEvent::StyleChange || event->type() == QEvent::Polish)
        && styleSheet() != d->m_generatedStyleSheet + d->m_customStyleSheet) {
        // The Style Editor appends user rules to the current stylesheet before the first polish.
        const QString incoming = styleSheet();
        d->m_customStyleSheet = incoming.startsWith(d->m_generatedStyleSheet) ? incoming.mid(d->m_generatedStyleSheet.size()) : incoming;
        scheduleStyleUpdate();
    }
    return handled;
}

void ScrollBar::initLayoutOption(ScrollBarLayoutOption& option) const {
    option.orientation = orientation();
    option.extent = d->m_scrollBarStyle.extent;
    option.handleThickness = d->m_scrollBarStyle.handleThickness;
    option.minimumHandleLength = d->m_scrollBarStyle.minimumHandleLength;
    option.cornerRadius = d->m_scrollBarStyle.cornerRadius;
    option.endInset = d->m_scrollBarStyle.endInset;
    option.direction = layoutDirection();
}

void ScrollBar::initPaintOption(ScrollBarPaintOption&) const {
}

void ScrollBar::scheduleStyleUpdate() {
    if (d->m_styleUpdatePending)
        return;

    // Qt writes qproperties during polish. Defer replacing the generated stylesheet until polish is finished.
    d->m_styleUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_styleUpdatePending = false;
        if (!d->m_managedByMultilineInput)
            applyStyleSheet(*this, d->m_scrollBarStyle);
        emit scrollBarStyleChanged();
    });
}

void ScrollBar::installOn(QAbstractScrollArea& area, Qt::Orientations orientations) {
    auto* itemView = qobject_cast<QAbstractItemView*>(&area);
    for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
        if (!orientations.testFlag(orientation))
            continue;

        const bool vertical = orientation == Qt::Vertical;
        // QPlainTextEdit's original vertical bar is wired to its page navigation.
        if (vertical && qobject_cast<QPlainTextEdit*>(&area))
            continue;

        auto* current = vertical ? area.verticalScrollBar() : area.horizontalScrollBar();
        if (typeid(*current) != typeid(QScrollBar))
            continue;

        auto* bar = new ScrollBar(orientation, &area);
        bar->setObjectName(current->objectName());
        bar->setCustomStyleSheet(current->styleSheet());
        if (vertical)
            area.setVerticalScrollBar(bar);
        else
            area.setHorizontalScrollBar(bar);

        if (itemView) {
            // QAbstractScrollArea restores its own connections only after replacing a bar.
            connect(bar, SIGNAL(actionTriggered(int)), itemView, vertical ? SLOT(verticalScrollbarAction(int)) : SLOT(horizontalScrollbarAction(int)));
            connect(bar, SIGNAL(valueChanged(int)), itemView, vertical ? SLOT(verticalScrollbarValueChanged(int)) : SLOT(horizontalScrollbarValueChanged(int)));
        }

        connect(bar, &ScrollBar::scrollBarStyleChanged, &area, [&area] {
            QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
        });
        QCoreApplication::postEvent(&area, new QEvent(QEvent::LayoutRequest));
    }
}

void ScrollBar::applyStyle(QScrollBar& bar, const ScrollBarStyle& style) {
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar))
        scrollBar->setScrollBarStyle(style);
    else
        applyStyleSheet(bar, style);
}

void ScrollBar::applyStyleSheet(QScrollBar& bar, const ScrollBarStyle& style) {
    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int handleInset = extent - thickness;
    const int leadingInset = handleInset / 2;
    const int trailingInset = handleInset - leadingInset;

    const auto fallbackCssColor = [](const SurfaceFill& fill, const QColor& fallback) {
        if (fill.type() == SurfaceFill::Type::Solid && fill.solidColor().isValid()) {
            QColor color = fill.solidColor();
            if (fill.opacity() < 1.0 - 1e-4)
                color.setAlpha(qBound(0, qRound(color.alpha() * fill.opacity()), 255));
            return color.name(QColor::HexArgb);
        }
        return fallback.isValid() ? fallback.name(QColor::HexArgb) : QStringLiteral("transparent");
    };
    const SurfaceFill normalFill = style.resolvedHandleNormalFill();
    const SurfaceFill explicitHover = style.resolvedHandleHoverFill();
    const SurfaceFill explicitPressed = style.resolvedHandlePressedFill();
    const SurfaceFill explicitDisabled = style.resolvedHandleDisabledFill();
    const SurfaceFill hoverFill = !explicitHover.isEmpty()
        ? explicitHover
        : (!normalFill.isEmpty() ? normalFill.adjusted(112) : SurfaceFill::none());
    const SurfaceFill pressedFill = !explicitPressed.isEmpty()
        ? explicitPressed
        : (!explicitHover.isEmpty() ? explicitHover.adjusted(112)
                                    : (!normalFill.isEmpty() ? normalFill.adjusted(124) : SurfaceFill::none()));
    const SurfaceFill disabledFill = !explicitDisabled.isEmpty()
        ? explicitDisabled
        : (!normalFill.isEmpty() ? normalFill.adjusted(100, 0.45) : SurfaceFill::none());

    QString sheet = QStringLiteral(R"(
QScrollBar {
    background: transparent;
    border: none;
}
QScrollBar:vertical {
    width: %1px;
    margin: %2px 0;
}
QScrollBar:horizontal {
    height: %1px;
    margin: 0 %2px;
}
QScrollBar::handle {
    background: %3;
    border: none;
    border-radius: %4px;
}
QScrollBar::handle:vertical {
    min-height: %5px;
    margin: 0 %6px 0 %7px;
}
QScrollBar::handle:horizontal {
    min-width: %5px;
    margin: %7px 0 %6px 0;
}
QScrollBar::handle:hover {
    background: %8;
}
QScrollBar::handle:pressed {
    background: %9;
}
QScrollBar::handle:disabled {
    background: %10;
}
QScrollBar::add-page,
QScrollBar::sub-page {
    background: transparent;
}
QScrollBar::add-line,
QScrollBar::sub-line {
    width: 0;
    height: 0;
    background: transparent;
    border: none;
}
)")
                              .arg(extent)
                              .arg(qMax(0, style.endInset))
                              .arg(fallbackCssColor(normalFill, style.handleNormal))
                              .arg(qBound(0, style.cornerRadius, thickness / 2))
                              .arg(qMax(1, style.minimumHandleLength))
                              .arg(trailingInset)
                              .arg(leadingInset)
                              .arg(fallbackCssColor(hoverFill, style.handleHover))
                              .arg(fallbackCssColor(pressedFill, style.handlePressed))
                              .arg(fallbackCssColor(disabledFill, style.handleDisabled));
    bool useNativeHandle = false;
    RendererPtr renderer = ScrollBarStylePainter::defaultRenderer();
    SurfacePipeline* pipeline = nullptr;
    if (auto* scrollBar = qobject_cast<ScrollBar*>(&bar)) {
        useNativeHandle = hasNativeHandleSelector(scrollBar->d->m_customStyleSheet);
        renderer = scrollBar->scrollBarRenderer();
        pipeline = scrollBar->d->m_pipeline.get();
        scrollBar->d->m_generatedStyleSheet = sheet;
        sheet += scrollBar->d->m_customStyleSheet;
    }

    if (bar.styleSheet() != sheet) {
        bar.setStyleSheet(sheet);
        bar.setAttribute(Qt::WA_OpaquePaintEvent, false);
        bar.updateGeometry();
    }
    ScrollBarHandleAnimation::apply(bar, style, useNativeHandle, renderer, pipeline);
}

} // namespace animatedwidgets
