#include "animatedwidgets/shadow/shadowwidget.h"

#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/shadow/internal/shadowsurfacestylepainter.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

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
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                const QMargins margins = owner->shadowMargins();
                return QRectF(owner->rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
            });
        });

        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        opts.onGlassChanged = [owner] { owner->onThemeGlassChanged(); };
        opts.protectedEffectIds.insert(DropShadowEffect::staticEffectId());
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
        defaults.shadow.visible = m_owner->isShadowVisible();
        defaults.shadow.color = m_owner->shadowColor();
        defaults.shadow.blurRadius = qreal(m_owner->shadowRadius());
        defaults.shadow.offset = QPointF(m_owner->shadowOffset());
        defaults.shadow.edges = m_owner->shadowEdges();
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        m_owner->captureSurfaceThemeDefaults(defaults);
        return defaults;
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
                        *errorOut = QStringLiteral("Runtime shadow surface renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<ShadowWidget> ownerGuard(m_owner);
                bool ok = false;
                const RendererPtr created = ctx->rendererRegistry().createShadowSurfaceRenderer(ref, &ok, errorOut);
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

        if (!m_owner->precheckSurfaceTheme(target, diff, options.forceFullSync, errorOut))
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

            if (options.forceFullSync || diff.categories.testFlag(StyleChangeCategory::Shadow)) {
                QPointer<DropShadowEffect> shadow = ensureShadowEffect(target.shadow.visible);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (shadow) {
                    const bool prevEnabled = shadow->isEnabled();
                    const QColor prevColor = shadow->color();
                    const qreal prevRadius = shadow->blurRadius();
                    const QPointF prevOffset = shadow->offset();
                    const Qt::Edges prevEdges = shadow->edges();

                    shadow->setColor(target.shadow.color);
                    if (!ownerGuard)
                        return AdapterApplyResult::Destroyed;
                    if (shadow)
                        shadow->setBlurRadius(qMax<qreal>(0.0, target.shadow.blurRadius));
                    if (!ownerGuard)
                        return AdapterApplyResult::Destroyed;
                    if (shadow)
                        shadow->setOffset(target.shadow.offset);
                    if (!ownerGuard)
                        return AdapterApplyResult::Destroyed;
                    if (shadow)
                        shadow->setEdges(target.shadow.edges);
                    if (!ownerGuard)
                        return AdapterApplyResult::Destroyed;
                    if (shadow)
                        shadow->setEnabled(target.shadow.visible);
                    if (!ownerGuard)
                        return AdapterApplyResult::Destroyed;

                    if (shadow
                        && (prevEnabled != shadow->isEnabled() || prevColor != shadow->color()
                            || !qFuzzyCompare(prevRadius + 1.0, shadow->blurRadius() + 1.0)
                            || prevOffset != shadow->offset() || prevEdges != shadow->edges())) {
                        visualChanged = true;
                    }
                }
            }

            m_resolvedStyle = target;
            m_owner->applySurfaceTheme(target, diff, options.forceFullSync, geometryChanged, visualChanged);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;

            if (options.forceFullSync || diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), target.glass, options.forceFullSync)) {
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
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    ResolvedStyleV2 m_resolvedStyle;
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
    d->m_themeBinding = new ThemeBinding(this, buildSurfaceWidgetSpec(), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
    d->m_resolvedStyle = d->m_themeBinding->resolveStyleForCurrentOverrides();
}

bool ShadowWidget::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

ThemeBinding* ShadowWidget::mutableThemeBinding() const {
    return d->m_themeBinding;
}

void ShadowWidget::setThemeAnchorWidget(QWidget* anchor) {
    QPointer<ShadowWidget> selfGuard(this);
    if (d->m_themeBinding)
        d->m_themeBinding->setAnchorWidget(anchor);
    if (selfGuard)
        onThemeAnchorChanged(anchor);
}

bool ShadowWidget::ensureThemeCurrent(bool immediate) const {
    if (!d->m_themeBinding)
        return true;
    return d->m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
}

void ShadowWidget::setSuppressShadowOverrideRecording(bool suppress) {
    d->m_suppressShadowOverrideRecording = suppress;
}

WidgetThemeSpec ShadowWidget::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec;
    spec.handlesShadowBuiltIn = true;
    const QString variant = themeVariant();
    spec.typeChain = variant.isEmpty()
        ? QStringList{QStringLiteral("ShadowWidget")}
        : QStringList{themeFamily() + QLatin1Char(':') + variant, QStringLiteral("ShadowWidget")};
    spec.supportedStates = StateSet(StyleState::Disabled);
    return spec;
}

QString ShadowWidget::themeFamily() const {
    return QStringLiteral("shadow");
}

QString ShadowWidget::themeVariant() const {
    return {};
}

void ShadowWidget::captureSurfaceThemeDefaults(ThemeWidgetDefaults&) const {
}

bool ShadowWidget::precheckSurfaceTheme(const ResolvedStyleV2&, const StyleDiffV2&, bool, QString*) const {
    return true;
}

void ShadowWidget::applySurfaceTheme(const ResolvedStyleV2&, const StyleDiffV2&, bool, bool&, bool&) {
}

void ShadowWidget::onThemeGeometryChanged() {
}

void ShadowWidget::onThemeGlassChanged() {
}

void ShadowWidget::onThemeOverridesReset() {
}

void ShadowWidget::onThemeEnabledChanged() {
}

void ShadowWidget::onThemeContextChanged(ThemeContext*) {
}

void ShadowWidget::onThemeAnchorChanged(QWidget*) {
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
    QPointer<ShadowWidget> selfGuard(this);
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
    if (selfGuard)
        onThemeContextChanged(context);
}

const ThemeBinding* ShadowWidget::themeBinding() const {
    return d->m_themeBinding;
}

const ResolvedStyleV2& ShadowWidget::resolvedStyle() const {
    return d->m_resolvedStyle;
}

StateSet ShadowWidget::currentStyleStates() const {
    return isEnabled() ? StateSet() : StateSet(StyleState::Disabled);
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
        const bool hadOverrides = d->m_themeBinding->hasManagedProperties()
            || !d->m_themeBinding->explicitOverrides().isEmpty()
            || !d->m_themeBinding->explicitGlassOverrides().isEmpty()
            || !d->m_themeBinding->explicitShadowOverrides().isEmpty();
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

void ShadowWidget::clearShadowOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.clear(); }, true);
}

void ShadowWidget::clearShadowColorOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.color.reset(); }, true);
}

void ShadowWidget::clearShadowRadiusOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.blurRadius.reset(); }, true);
}

void ShadowWidget::clearShadowVisibleOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.visible.reset(); }, true);
}

void ShadowWidget::clearShadowOffsetOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.offset.reset(); }, true);
}

void ShadowWidget::clearShadowEdgesOverride() {
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitShadowOverrides(
        [](ShadowFieldOverrides& overrides) { overrides.edges.reset(); }, true);
}

void ShadowWidget::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (!d->m_themeBinding)
        return;
    d->m_themeBinding->editExplicitOverrides(
        [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true);
}

SurfaceEffects* ShadowWidget::effects() const {
    return d->m_effects.get();
}

void ShadowWidget::setSurfaceRenderer(const RendererPtr& renderer) {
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
        d->m_themeBinding->editExplicitShadowOverrides(
            [color](ShadowFieldOverrides& overrides) { overrides.color = color; }, false);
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
        d->m_themeBinding->editExplicitShadowOverrides(
            [clamped](ShadowFieldOverrides& overrides) { overrides.blurRadius = qreal(clamped); }, false);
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
        d->m_themeBinding->editExplicitShadowOverrides(
            [visible](ShadowFieldOverrides& overrides) { overrides.visible = visible; }, false);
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
        d->m_themeBinding->editExplicitShadowOverrides(
            [offset](ShadowFieldOverrides& overrides) { overrides.offset = QPointF(offset); }, false);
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

void ShadowWidget::setInheritedGlassBase(const GlassStyle& style) {
    const GlassStyle previousGlass = d->m_effects->glassStyle();
    const ResolvedGlass sanitized = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->setDefaultGlass(sanitized);
        if (d->m_themeBinding->hasAppliedStyle()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Applied && isVisible() && d->m_pipeline->isGlassEnabled())
                d->m_themeBinding->scheduleDeferredGlassRefresh();
            return;
        }
        const ResolvedGlass merged = PipelineEffectSync::resolveInheritedGlass(sanitized, d->m_themeBinding);
        if (PipelineEffectSync::applyGlass(d->m_pipeline.get(), merged, true) || d->m_effects->glassStyle() != previousGlass)
            onThemeGlassChanged();
        return;
    }
    if (PipelineEffectSync::applyGlass(d->m_pipeline.get(), sanitized, true) || d->m_effects->glassStyle() != previousGlass)
        onThemeGlassChanged();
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying() && !d->m_suppressShadowOverrideRecording) {
        d->m_themeBinding->editExplicitShadowOverrides(
            [edges](ShadowFieldOverrides& overrides) { overrides.edges = edges; }, false);
    }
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
    const QEvent::Type eventType = event->type();
    if (d && eventType == QEvent::Show)
        ensureShadowSizeExpanded();
    QPointer<ShadowWidget> selfGuard(this);
    const bool handled = QWidget::event(event);
    if (!selfGuard || !d)
        return handled;
    if (eventType == QEvent::LayoutDirectionChange) {
        updateShadowLayoutMargins();
        update();
    } else if (eventType == QEvent::ParentChange) {
        ThemeManager::notifySubtreeTopologyChanged(this);
    } else if (eventType == QEvent::EnabledChange) {
        onThemeEnabledChanged();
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
