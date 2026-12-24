#include "animatedwidgets/shadow/shadowwidget.h"

#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/shadow/internal/shadowsurfacestylepainter.h"
#include "animatedwidgets/style/glasspatch.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/shadowpatch.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QtMath>

#include <memory>

namespace animatedwidgets {

struct ShadowWidget::Private : public IThemeStyleAdapter {
    explicit Private(ShadowWidget* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                const QMargins margins = owner->shadowMargins();
                return QRectF(owner->rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
            });
        });
    }

    const EffectRegistry& effectRegistry() const {
        ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
            ? m_themeBinding->context()
            : &ThemeContext::defaultContext();
        return ctx->effectRegistry();
    }

    bool supportsShadowPatch() const override {
        return true;
    }

    quint64 pipelineTopologyVersion() const override {
        return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
    }

    bool hasActiveGlass() const override {
        return m_pipeline && m_pipeline->isGlassEnabled();
    }

    void refreshGlassBackdrop() override {
        m_owner->refreshGlassBackdrop();
    }

    GlassSurface* ensureGlassInitialized() {
        return PipelineEffectSync::ensureGlassInitialized(m_pipeline.get(), m_themeBinding);
    }

    void setEffectEnabledWithThemeSync(const QString& effectId, bool enabled) {
        if (enabled && m_pipeline->isThemeEffectSuppressed(effectId))
            return;

        if (enabled && !m_pipeline->effect(effectId)
            && m_themeBinding && !m_themeBinding->isApplying()
            && (m_themeBinding->hasAppliedStyle() || m_themeBinding->isDirty())) {
            const std::optional<bool> previousEnabled = m_effectSync.enabledOverride(effectId);
            m_effectSync.recordEnabledOverride(effectId, true);
            m_themeBinding->markEffectsDirty();
            const ThemeBinding::SyncOutcome outcome = m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed)
                return;
            if (outcome == ThemeBinding::SyncOutcome::Failed) {
                m_effectSync.restoreEnabledOverride(effectId, previousEnabled);
                return;
            }
            if (m_pipeline->effect(effectId) || m_themeBinding->hasAppliedStyle())
                return;
        }

        m_effectSync.setEnabledOverride(m_pipeline.get(), effectId, enabled, effectRegistry());
    }

    ResolvedStyle captureThemeDefaults() const override {
        ResolvedStyle defaults;
        defaults.shadow.visible = m_owner->isShadowVisible();
        defaults.shadow.color = m_owner->shadowColor();
        defaults.shadow.radius = m_owner->shadowRadius();
        defaults.shadow.offset = m_owner->shadowOffset();
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        defaults.renderer = RendererSpec::defaultRenderer();
        m_owner->captureSurfaceThemeDefaults(defaults);
        return defaults;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool, bool forceFullSync,
                                          bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (forceFullSync || forceRendererRebind || diff.renderer.has_value()) {
            if (target.renderer.isDefault()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (target.renderer.runtimeIdentity != 0) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == target.renderer.runtimeIdentity) {
                    nextRenderer = m_explicitRenderer;
                    rendererUpdated = true;
                } else {
                    if (errorOut)
                        *errorOut = QStringLiteral("Runtime shadow surface renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<ShadowWidget> ownerGuard(m_owner);
                bool ok = false;
                const RendererPtr created = ctx->rendererRegistry().createShadowSurfaceRenderer(
                    target.renderer, &ok, errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        const bool shouldSyncEffects =
            forceFullSync || forceEffectsRebind || diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), target.effects, effectRegistry(),
                                              &effectPlan, errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
        }

        if (!m_owner->precheckSurfaceTheme(target, diff, forceFullSync, errorOut))
            return AdapterApplyResult::PrecheckFailed;

        QPointer<ShadowWidget> ownerGuard(m_owner);
        bool geometryChanged = false;
        bool visualChanged = false;
        bool glassChanged = false;
        const QMargins beforeShadowMargins = m_owner->shadowMargins();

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

            if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Shadow)) {
                DropShadowEffect* shadow = ensureShadowEffect(target.shadow.visible);
                if (shadow) {
                    const bool prevEnabled = shadow->isEnabled();
                    const QColor prevColor = shadow->color();
                    const qreal prevRadius = shadow->blurRadius();
                    const QPointF prevOffset = shadow->offset();

                    shadow->setColor(target.shadow.color);
                    shadow->setBlurRadius(qMax(0, target.shadow.radius));
                    shadow->setOffset(QPointF(target.shadow.offset));
                    shadow->setEnabled(target.shadow.visible);

                    if (prevEnabled != shadow->isEnabled() || prevColor != shadow->color()
                        || !qFuzzyCompare(prevRadius + 1.0, shadow->blurRadius() + 1.0)
                        || prevOffset != shadow->offset()) {
                        visualChanged = true;
                    }
                }
            }

            m_owner->applySurfaceTheme(target, diff, forceFullSync, geometryChanged, visualChanged);

            if (forceFullSync || diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), target.glass, forceFullSync)) {
                    visualChanged = true;
                    glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->surfaceRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->surfaceRenderer()) {
                    geometryChanged = true;
                    visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (m_owner->shadowMargins() != beforeShadowMargins)
            geometryChanged = true;

        if (geometryChanged) {
            m_owner->syncShadowLayout();
            m_owner->updateShadowLayoutMargins();
            m_owner->onThemeGeometryChanged();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (glassChanged) {
            m_owner->onThemeGlassChanged();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (visualChanged || geometryChanged)
            m_owner->update();

        return (geometryChanged || visualChanged)
            ? AdapterApplyResult::Applied
            : AdapterApplyResult::Unchanged;
    }

    void configureShadowEffect(DropShadowEffect& effect) const {
        ShadowWidget* owner = m_owner;
        effect.setShapePathProvider([owner](const SurfaceGeometry& geometry) {
            QPainterPath path = geometry.outerClipPath();
            if (owner && owner->isArrowVisible()) {
                const QPainterPath arrow = owner->createArrowPath();
                if (!arrow.isEmpty())
                    path.addPath(arrow);
            }
            return path;
        });
    }

    DropShadowEffect* ensureShadowEffect(bool enableIfCreated) const {
        if (auto* existing = m_pipeline->effect<DropShadowEffect>())
            return existing;

        auto created = std::make_unique<DropShadowEffect>();
        configureShadowEffect(*created);
        created->setEnabled(enableIfCreated);
        return qobject_cast<DropShadowEffect*>(m_pipeline->addEffect(std::move(created)));
    }

    ShadowWidget* m_owner = nullptr;
    int m_shadowCornerRadius = 8;
    bool m_showArrow = false;
    bool m_autoExpandShadowSize = true;
    bool m_autoAdjustShadowPosition = true;
    bool m_shadowSizeExpanded = false;
    QMargins m_expandedShadowMargins;
    QMargins m_lastShadowMargins;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    bool m_suppressShadowOverrideRecording = false;
};

ShadowWidget::ShadowWidget(QWidget* parent)
    : ShadowWidget(parent, false)
{
}

ShadowWidget::ShadowWidget(QWidget* parent, bool deferThemeInit)
    : QWidget(parent)
    , d(new Private(this))
{
    d->ensureShadowEffect(true);
    d->m_lastShadowMargins = shadowMargins();
    setContentsMargins(d->m_lastShadowMargins);
    connect(d->m_pipeline.get(), &SurfacePipeline::effectsChanged, this, &ShadowWidget::syncShadowLayout);
    if (!deferThemeInit)
        initThemeBinding();
}

ShadowWidget::~ShadowWidget() {
    if (d && d->m_themeBinding) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
}

void ShadowWidget::initThemeBinding() {
    if (d->m_themeBinding)
        return;
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(themeFamily(), themeVariant()), d.get());
}

bool ShadowWidget::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

ThemeBinding* ShadowWidget::mutableThemeBinding() const {
    return d->m_themeBinding;
}

void ShadowWidget::setThemeAnchorWidget(QWidget* anchor) {
    if (d->m_themeBinding)
        d->m_themeBinding->setAnchorWidget(anchor);
}

bool ShadowWidget::ensureThemeCurrent(bool immediate) const {
    if (!d->m_themeBinding)
        return true;
    return d->m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
}

void ShadowWidget::setSuppressShadowOverrideRecording(bool suppress) {
    d->m_suppressShadowOverrideRecording = suppress;
}

bool ShadowWidget::isManagedEffectEnabled(const QString& effectId) const {
    return d->m_effectSync.isEffectEnabled(d->m_pipeline.get(), effectId);
}

void ShadowWidget::setManagedEffectEnabled(const QString& effectId, bool enabled) {
    d->setEffectEnabledWithThemeSync(effectId, enabled);
}

QVariant ShadowWidget::managedEffectProperty(const QString& effectId, const QString& propertyName,
                                             const QVariant& defaultValue) const {
    return d->m_effectSync.propertyValue(d->m_pipeline.get(), effectId, propertyName, defaultValue);
}

bool ShadowWidget::setManagedEffectProperty(const QString& effectId, const QString& propertyName,
                                            const QVariant& value) {
    return d->m_effectSync.setPropertyOverride(d->m_pipeline.get(), effectId, propertyName, value,
                                               d->effectRegistry());
}

QString ShadowWidget::themeFamily() const {
    return QStringLiteral("shadow");
}

QString ShadowWidget::themeVariant() const {
    return {};
}

void ShadowWidget::captureSurfaceThemeDefaults(ResolvedStyle&) const {
}

bool ShadowWidget::precheckSurfaceTheme(const ResolvedStyle&, const StyleDiff&, bool, QString*) const {
    return true;
}

void ShadowWidget::applySurfaceTheme(const ResolvedStyle&, const StyleDiff&, bool, bool&, bool&) {
}

void ShadowWidget::onThemeGeometryChanged() {
}

void ShadowWidget::onThemeGlassChanged() {
}

void ShadowWidget::onThemeOverridesReset() {
}

QString ShadowWidget::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void ShadowWidget::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* ShadowWidget::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void ShadowWidget::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* ShadowWidget::themeBinding() const {
    return d->m_themeBinding;
}

void ShadowWidget::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    onThemeOverridesReset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<ShadowWidget> selfGuard(this);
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
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle())) {
        const QVector<VisualEffect*> current = d->m_pipeline->effects();
        for (VisualEffect* effect : current) {
            if (effect && d->m_pipeline->isThemeManagedEffect(effect->effectId()))
                d->m_pipeline->removeThemeManagedEffect(effect->effectId());
        }
    }
}

void ShadowWidget::clearShadowOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.shadow() = ShadowPatch{}; }, true);
}

void ShadowWidget::clearGlassOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; }, true);
}

void ShadowWidget::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](StyleRulePatch& patch) { patch.renderer() = PatchValue<RendererSpec>::inherit(); }, true);
}

void ShadowWidget::resetEffectOverrides(const QString& effectId) {
    const bool cleared = d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId);
    QPointer<ShadowWidget> selfGuard(this);
    if (d->m_themeBinding && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            d->m_themeBinding->markEffectsDirty();
        if (d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->syncNow(true);
            return;
        }
        if (d->m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard)
                return;
            if (d->m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && d->m_pipeline && d->m_pipeline->isThemeManagedEffect(effectId))
        d->m_pipeline->removeThemeManagedEffect(effectId);
}

void ShadowWidget::setSurfaceRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides(
            [&renderer](StyleRulePatch& patch) {
                if (renderer) {
                    patch.setRenderer(
                        RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                } else {
                    patch.setRenderer(RendererSpec::defaultRenderer());
                }
            },
            false);
    }

    const auto previous = surfaceRenderer();
    d->m_renderer = renderer;
    if (previous != surfaceRenderer()) {
        updateShadowLayoutMargins();
        update();
    }
}

ShadowWidget::RendererPtr ShadowWidget::surfaceRenderer() const {
    return d->m_renderer ? d->m_renderer : ShadowSurfaceStylePainter::defaultRenderer();
}

void ShadowWidget::resetSurfaceRenderer() {
    setSurfaceRenderer({});
}

QColor ShadowWidget::shadowColor() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->color() : DropShadowEffect::defaultColor();
}

void ShadowWidget::setShadowColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying() && !d->m_suppressShadowOverrideRecording) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.shadow().color = color; }, false);
    }
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setColor(color);
}

int ShadowWidget::shadowRadius() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? qRound(effect->blurRadius()) : 0;
}

void ShadowWidget::setShadowRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying() && !d->m_suppressShadowOverrideRecording) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.shadow().radius = clamped; }, false);
    }
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setBlurRadius(clamped);
}

bool ShadowWidget::isShadowVisible() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect && effect->isEnabled();
}

void ShadowWidget::setShadowVisible(bool visible) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying() && !d->m_suppressShadowOverrideRecording) {
        d->m_themeBinding->editExplicitOverrides(
            [visible](StyleRulePatch& patch) { patch.shadow().visible = visible; }, false);
    }
    if (visible) {
        if (DropShadowEffect* effect = ensureDropShadowEffect(true))
            effect->setEnabled(true);
        return;
    }

    if (DropShadowEffect* effect = dropShadowEffect())
        effect->setEnabled(false);
}

QPoint ShadowWidget::shadowOffset() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->offset().toPoint() : QPoint();
}

void ShadowWidget::setShadowOffset(const QPoint& offset) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying() && !d->m_suppressShadowOverrideRecording) {
        d->m_themeBinding->editExplicitOverrides(
            [offset](StyleRulePatch& patch) { patch.shadow().offset = offset; }, false);
    }
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setOffset(QPointF(offset));
}

int ShadowWidget::shadowCornerRadius() const {
    return d->m_shadowCornerRadius;
}

void ShadowWidget::setShadowCornerRadius(int radius) {
    const int bounded = qMax(0, radius);
    if (d->m_shadowCornerRadius == bounded)
        return;

    d->m_shadowCornerRadius = bounded;
    updateShadowLayoutMargins();
    update();
}

Qt::Edges ShadowWidget::shadowEdges() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->edges() : Qt::Edges();
}

DropShadowEffect* ShadowWidget::dropShadowEffect() const {
    return d->m_pipeline->effect<DropShadowEffect>();
}

GlassStyle ShadowWidget::glassStyle() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->glassStyle() : GlassStyle{};
}

void ShadowWidget::setGlassStyle(const GlassStyle& style) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const ResolvedGlass sanitized = PipelineEffectSync::sanitizedResolvedGlass(style);
        d->m_themeBinding->editExplicitOverrides(
            [sanitized](StyleRulePatch& patch) { patch.glass() = GlassPatch::replace(sanitized); }, false);
    }
    if (!d->m_pipeline->hasGlass() && style == GlassStyle{})
        return;
    d->m_pipeline->glass(true)->setGlassStyle(style);
}

void ShadowWidget::setInheritedGlassBase(const GlassStyle& style) {
    const GlassStyle previousGlass = glassStyle();
    const ResolvedGlass sanitized = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->setDefaultGlass(sanitized);
        if (d->m_themeBinding->hasAppliedStyle()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Applied && isVisible() && isGlassEnabled())
                d->m_themeBinding->scheduleDeferredGlassRefresh();
            return;
        }
        const ResolvedGlass merged = PipelineEffectSync::mergeGlassPatch(
            sanitized, d->m_themeBinding->explicitOverrides().glass());
        if (PipelineEffectSync::applyGlass(d->m_pipeline.get(), merged, true) || glassStyle() != previousGlass)
            onThemeGlassChanged();
        return;
    }
    if (PipelineEffectSync::applyGlass(d->m_pipeline.get(), sanitized, true) || glassStyle() != previousGlass)
        onThemeGlassChanged();
}

bool ShadowWidget::isGlassEnabled() const {
    return d->m_pipeline->isGlassEnabled();
}

void ShadowWidget::setGlassEnabled(bool enabled) {
    const bool needsInitialSync =
        enabled && !d->m_pipeline->hasGlass()
        && d->m_themeBinding && !d->m_themeBinding->isApplying()
        && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty());
    QPointer<ShadowWidget> selfGuard(this);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().enabled = enabled; },
            needsInitialSync);
        if (!selfGuard)
            return;
    }
    if (!enabled && !d->m_pipeline->hasGlass())
        return;
    if (needsInitialSync && d->m_pipeline->hasGlass() && d->m_pipeline->isGlassEnabled() == enabled)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEnabled(enabled);
}

double ShadowWidget::glassBlurRadius() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->blurRadius() : GlassStyle{}.blurRadius;
}

void ShadowWidget::setGlassBlurRadius(double radius) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassBlurRadius(radius);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().blurRadius = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(radius + 1.0, GlassStyle{}.blurRadius + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setBlurRadius(radius);
}

double ShadowWidget::glassDownsampleRatio() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->downsampleRatio() : GlassStyle{}.downsampleRatio;
}

void ShadowWidget::setGlassDownsampleRatio(double ratio) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassDownsampleRatio(ratio);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().downsampleRatio = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(ratio + 1.0, GlassStyle{}.downsampleRatio + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setDownsampleRatio(ratio);
}

QColor ShadowWidget::glassTint() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->tint() : GlassStyle{}.tint;
}

void ShadowWidget::setGlassTint(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().tint = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.tint)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setTint(color);
}

double ShadowWidget::glassSaturation() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->saturation() : GlassStyle{}.saturation;
}

void ShadowWidget::setGlassSaturation(double saturation) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassSaturation(saturation);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().saturation = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(saturation + 1.0, GlassStyle{}.saturation + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setSaturation(saturation);
}

double ShadowWidget::glassBrightness() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->brightness() : GlassStyle{}.brightness;
}

void ShadowWidget::setGlassBrightness(double brightness) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassBrightness(brightness);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().brightness = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(brightness + 1.0, GlassStyle{}.brightness + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setBrightness(brightness);
}

double ShadowWidget::glassHue() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->hueDegrees() : GlassStyle{}.hueDegrees;
}

void ShadowWidget::setGlassHue(double degrees) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassHueDegrees(degrees);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().hueDegrees = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(degrees + 1.0, GlassStyle{}.hueDegrees + 1.0))
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setHueDegrees(degrees);
}

bool ShadowWidget::glassEdgeHighlight() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlight() : GlassStyle{}.edgeHighlight;
}

void ShadowWidget::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().edgeHighlight = enabled; }, false);
    }
    if (!d->m_pipeline->hasGlass() && enabled == GlassStyle{}.edgeHighlight)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEdgeHighlight(enabled);
}

QColor ShadowWidget::glassEdgeHighlightColor() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->edgeHighlightColor() : GlassStyle{}.edgeHighlightColor;
}

void ShadowWidget::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().edgeHighlightColor = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.edgeHighlightColor)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setEdgeHighlightColor(color);
}

bool ShadowWidget::isGlassRealtime() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->isRealtime() : GlassStyle{}.realtime;
}

void ShadowWidget::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [realtime](StyleRulePatch& patch) { patch.glass().realtime = realtime; }, false);
    }
    if (!d->m_pipeline->hasGlass() && realtime == GlassStyle{}.realtime)
        return;
    if (GlassSurface* glass = d->ensureGlassInitialized())
        glass->setRealtime(realtime);
}

GlassSurface* ShadowWidget::glassSurface() const {
    return d->ensureGlassInitialized();
}

SurfacePipeline* ShadowWidget::surfacePipeline() const {
    return d->m_pipeline.get();
}

QWidget* ShadowWidget::glassBackdropOwner() const {
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->backdropOwner() : nullptr;
}

void ShadowWidget::setGlassBackdropOwner(QWidget* owner) {
    if (!owner && !d->m_pipeline->hasGlass())
        return;
    d->m_pipeline->glass(true)->setBackdropOwner(owner);
}

void ShadowWidget::refreshGlassBackdrop() {
    if (GlassSurface* glass = d->m_pipeline->glass(false))
        glass->refreshBackdrop();
}

bool ShadowWidget::isArrowVisible() const {
    return d->m_showArrow;
}

void ShadowWidget::showArrow(bool show) {
    if (d->m_showArrow == show)
        return;

    d->m_showArrow = show;
    updateShadowLayoutMargins();
    if (DropShadowEffect* effect = dropShadowEffect())
        effect->invalidateCache();
    else
        update();
}

void ShadowWidget::resizeContent(int width, int height) {
    resize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedSize(int width, int height) {
    setFixedSize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedWidth(int width) {
    setFixedWidth(outerSizeForContent(QSize(width, 0)).width());
}

void ShadowWidget::setContentFixedHeight(int height) {
    setFixedHeight(outerSizeForContent(QSize(0, height)).height());
}

void ShadowWidget::setShadowEdges(Qt::Edges edges) {
    if (DropShadowEffect* effect = ensureDropShadowEffect(false))
        effect->setEdges(edges);
}

void ShadowWidget::setAutoExpandShadowSize(bool enabled) {
    d->m_autoExpandShadowSize = enabled;
}

void ShadowWidget::setAutoAdjustShadowPosition(bool enabled) {
    d->m_autoAdjustShadowPosition = enabled;
}

void ShadowWidget::updateShadowLayoutMargins() {
    setContentsMargins(effectiveContentsMargins());
    if (!d->m_autoExpandShadowSize)
        updateGeometry();
}

QMargins ShadowWidget::effectiveContentsMargins() const {
    return shadowMargins() + rendererInsets();
}

qreal ShadowWidget::glassEdgeHighlightBorderWidth() const {
    return 1.0;
}

bool ShadowWidget::event(QEvent* event) {
    if (d && event->type() == QEvent::Show)
        ensureShadowSizeExpanded();
    const bool handled = QWidget::event(event);
    if (d && event->type() == QEvent::LayoutDirectionChange) {
        updateShadowLayoutMargins();
        update();
    }
    return handled;
}

void ShadowWidget::paintEvent(QPaintEvent*) {
    const auto renderer = surfaceRenderer();
    ShadowSurfacePaintOption option;
    initLayoutOption(option);
    option.contentInsets = ShadowSurfaceStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    const QPainterPath arrow = option.arrowVisible ? createArrowPath() : QPainterPath();
    QPainter painter(this);
    const ShadowSurfacePaintResources resources{
        *this,
        *d->m_pipeline,
        surfaceFillCache(),
        arrow.isEmpty() ? nullptr : &arrow,
        glassEdgeHighlightBorderWidth()
    };
    ShadowSurfaceStylePainter::draw(painter, option, *renderer, resources);
}

void ShadowWidget::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    option.kind = ShadowSurfaceKind::Plain;
    option.borderWidth = 0;
    option.borderVisible = false;
    option.cornerRadius = d->m_shadowCornerRadius;
    option.contentPadding = 0;
    option.arrowVisible = d->m_showArrow;
    option.arrowEdge = arrowEdgeAlign;
    option.arrowAlignment = arrowPosAlign;
    option.direction = layoutDirection();
}

void ShadowWidget::initPaintOption(ShadowSurfacePaintOption& option) const {
    const QMargins margins = shadowMargins();
    option.rect = QRectF(rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
    const QMargins baseMargins = effectiveContentsMargins() - ShadowSurfaceStylePainter::roundedInsets(option.contentInsets);
    option.contentRect = QRectF(rect().marginsRemoved(baseMargins));
    option.surface.useSurfaceFill = false;
    option.surface.drawBorder = false;
    option.surface.arrowColor = arrowFilledColor;
}

SurfaceFillPainter::Cache* ShadowWidget::surfaceFillCache() const {
    return nullptr;
}

QPainterPath ShadowWidget::createArrowPath() const {
    QPainterPath path;
    if (!d->m_showArrow)
        return path;

    const QMargins margins = shadowMargins();
    const QRectF content = QRectF(rect()).adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    const qreal inset = d->m_shadowCornerRadius + 12;
    const qreal halfWidth = 7;
    const qreal tipRadius = 2;
    QPointF base;

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
    case Qt::BottomEdge:
        base.setY(arrowEdgeAlign == Qt::TopEdge ? content.top() : content.bottom());
        base.setX(arrowPosAlign & Qt::AlignLeft ? content.left() + inset
                  : arrowPosAlign & Qt::AlignRight ? content.right() - inset : content.center().x());
        break;
    case Qt::LeftEdge:
    case Qt::RightEdge:
        base.setX(arrowEdgeAlign == Qt::LeftEdge ? content.left() : content.right());
        base.setY(arrowPosAlign & Qt::AlignTop ? content.top() + inset
                  : arrowPosAlign & Qt::AlignBottom ? content.bottom() - inset : content.center().y());
        break;
    }

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() - halfWidth + tipRadius);
        path.quadTo(base.x(), base.y() - halfWidth, base.x() + tipRadius, base.y() - halfWidth + tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::BottomEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() + halfWidth - tipRadius);
        path.quadTo(base.x(), base.y() + halfWidth, base.x() + tipRadius, base.y() + halfWidth - tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::LeftEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() - halfWidth + tipRadius, base.y());
        path.quadTo(base.x() - halfWidth, base.y(), base.x() - halfWidth + tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    case Qt::RightEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() + halfWidth - tipRadius, base.y());
        path.quadTo(base.x() + halfWidth, base.y(), base.x() + halfWidth - tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    }
    path.closeSubpath();
    return path;
}

QMargins ShadowWidget::shadowMargins() const {
    const DropShadowEffect* effect = dropShadowEffect();
    return effect ? effect->requiredMargins() : QMargins();
}

QMargins ShadowWidget::rendererInsets() const {
    const auto renderer = surfaceRenderer();
    ShadowSurfaceLayoutOption option;
    initLayoutOption(option);
    return ShadowSurfaceStylePainter::roundedInsets(ShadowSurfaceStylePainter::contentInsets(option, *renderer));
}

DropShadowEffect* ShadowWidget::ensureDropShadowEffect(bool enableIfCreated) const {
    return d->ensureShadowEffect(enableIfCreated);
}

void ShadowWidget::syncShadowLayout() {
    const QMargins newMargins = shadowMargins();
    if (newMargins == d->m_lastShadowMargins)
        return;

    const QMargins oldMargins = d->m_expandedShadowMargins;
    d->m_lastShadowMargins = newMargins;
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    if (GlassSurface* glass = d->m_pipeline->glass(false); glass && glass->isEnabled())
        glass->refreshBackdrop();
}

QSize ShadowWidget::outerSizeForContent(const QSize& contentSize) const {
    if (!d->m_shadowSizeExpanded)
        return contentSize;
    return contentSize + QSize(d->m_expandedShadowMargins.left() + d->m_expandedShadowMargins.right(),
                               d->m_expandedShadowMargins.top() + d->m_expandedShadowMargins.bottom());
}

void ShadowWidget::adjustSizeForShadowMargins(const QMargins& oldMargins, const QMargins& newMargins) {
    const QSize delta(newMargins.left() + newMargins.right() - oldMargins.left() - oldMargins.right(),
                      newMargins.top() + newMargins.bottom() - oldMargins.top() - oldMargins.bottom());
    const QPoint positionDelta(newMargins.left() - oldMargins.left(), newMargins.top() - oldMargins.top());
    if (delta.isNull() && positionDelta.isNull())
        return;

    const QSize oldSize = size();
    const QPoint oldPosition = pos();
    const QSize oldMinimum = minimumSize();
    const QSize oldMaximum = maximumSize();
    const QSize newMinimum(qBound(0, oldMinimum.width() + delta.width(), QWIDGETSIZE_MAX),
                           qBound(0, oldMinimum.height() + delta.height(), QWIDGETSIZE_MAX));
    const QSize newMaximum(oldMaximum.width() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.width(), oldMaximum.width() + delta.width(), QWIDGETSIZE_MAX),
                           oldMaximum.height() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.height(), oldMaximum.height() + delta.height(), QWIDGETSIZE_MAX));
    setMinimumSize(newMinimum);
    setMaximumSize(newMaximum);
    resize(qMax(newMinimum.width(), oldSize.width() + delta.width()),
           qMax(newMinimum.height(), oldSize.height() + delta.height()));
    if (d->m_autoAdjustShadowPosition)
        move(oldPosition - positionDelta);
}

void ShadowWidget::ensureShadowSizeExpanded() {
    if (d->m_shadowSizeExpanded || !d->m_autoExpandShadowSize)
        return;
    d->m_expandedShadowMargins = shadowMargins();
    d->m_shadowSizeExpanded = true;
    adjustSizeForShadowMargins(QMargins(), d->m_expandedShadowMargins);
}

} // namespace animatedwidgets
