#include "animatedwidgets/inputs/internal/multilineinputappearance.h"

#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/inputthemesync.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractScrollArea>
#include <QCoreApplication>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPointer>
#include <QStyle>
#include <QTimer>
#include <QtMath>

#include <utility>

namespace animatedwidgets {

MultilineInputAppearance::MultilineInputAppearance(QAbstractScrollArea* owner, std::function<void(const QMargins&)> applyMargin)
    : m_owner(owner)
    , m_applyMargin(std::move(applyMargin))
    , m_backgroundFill(owner, [this] {
        if (!m_owner)
            return;
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    })
    , m_pipeline(std::make_unique<SurfacePipeline>(owner))
{
    QObject::connect(m_pipeline.get(), &SurfacePipeline::updated, &m_connections, [this] {
        if (!m_owner)
            return;
        m_owner->update();
        if (m_owner->viewport())
            m_owner->viewport()->update();
    });
}

MultilineInputAppearance::~MultilineInputAppearance() {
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
    m_owner->viewport()->setAutoFillBackground(false);
    m_owner->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);

    initializeScrollBars();
    updateContentMargins();
    ColorTransitionUtils::configure(m_borderTransition);
    m_borderTransition.setDuration(m_animationDuration);
    m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(&m_borderTransition, &ValueTransition::valueChanged, &m_connections, [this] {
        m_owner->update();
        m_owner->viewport()->update();
    });
    m_backgroundFill.setAnimationDuration(m_animationDuration);

    updateTextPalette();
    refreshInputState(true);
    m_themeBinding = new ThemeBinding(m_owner, StyleSelector::make(QStringLiteral("input"), QStringLiteral("multiline")), this);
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

GlassSurface* MultilineInputAppearance::ensureGlassInitialized() {
    return PipelineEffectSync::ensureGlassInitialized(m_pipeline.get(), m_themeBinding);
}

void MultilineInputAppearance::updateVisuals() {
    if (!m_owner)
        return;
    m_owner->update();
    if (m_owner->viewport())
        m_owner->viewport()->update();
}

ResolvedStyle MultilineInputAppearance::captureThemeDefaults() const {
    InputThemeDefaultsInput input;
    input.backgroundFill = &m_backgroundFill;
    input.normalBorderColor = m_normalBorderColor;
    input.hoverBorderColor = m_hoverBorderColor;
    input.focusBorderColor = m_focusBorderColor;
    input.errorBorderColor = m_errorBorderColor;
    input.disabledBorderColor = m_disabledBorderColor;
    input.textColor = m_textColor;
    input.disabledTextColor = m_disabledTextColor;
    input.borderWidth = m_borderWidth;
    input.cornerRadius = m_cornerRadius;
    input.animationDuration = m_animationDuration;
    input.pipeline = m_pipeline.get();
    return InputThemeSync::captureDefaults(input);
}

AdapterApplyResult MultilineInputAppearance::applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                                                bool immediate, bool forceFullSync,
                                                                bool forceRendererRebind, bool forceEffectsRebind,
                                                                QString* errorOut) {
    const ThemeApplyContext applyCtx{
        target, diff, immediate, forceFullSync, forceRendererRebind, forceEffectsRebind, errorOut
    };
    bool rendererUpdated = false;
    RendererPtr nextRenderer = m_renderer;
    if (applyCtx.forceFullSync || applyCtx.forceRendererRebind || applyCtx.diff.renderer.has_value()) {
        if (applyCtx.target.renderer.isDefault()) {
            nextRenderer.reset();
            rendererUpdated = true;
        } else if (applyCtx.target.renderer.runtimeIdentity != 0) {
            if (m_explicitRenderer
                && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == applyCtx.target.renderer.runtimeIdentity) {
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
            const RendererPtr created = ctx->rendererRegistry().createInputRenderer(
                applyCtx.target.renderer, &ok, applyCtx.errorOut);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            if (!ok)
                return AdapterApplyResult::PrecheckFailed;
            nextRenderer = created;
            rendererUpdated = true;
        }
    }

    const bool shouldSyncEffects =
        applyCtx.forceFullSync || applyCtx.forceEffectsRebind
        || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects);
    PipelineEffectSync::EffectSyncPlan effectPlan;
    if (shouldSyncEffects) {
        if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.effects, effectRegistry(),
                                          &effectPlan, applyCtx.errorOut)) {
            return AdapterApplyResult::PrecheckFailed;
        }
    }

    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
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

        InputThemeStateRefs stateRefs{
            m_backgroundFill, m_borderTransition, m_normalBorderColor, m_hoverBorderColor,
            m_focusBorderColor, m_errorBorderColor, m_disabledBorderColor, m_textColor,
            m_disabledTextColor, m_borderWidth, m_cornerRadius, m_animationDuration
        };
        InputThemeSync::applySurfaceFields(applyCtx, stateRefs, changes);

        if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
            if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync))
                changes.visualChanged = true;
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

    if (changes.paletteChanged)
        updateTextPalette();
    if (changes.geometryChanged) {
        updateContentMargins();
        if (changes.scrollBarLayoutChanged)
            updateScrollBarStyles();
        m_owner->updateGeometry();
    }
    if (changes.stateRefreshNeeded)
        refreshInputState(applyCtx.immediate || !m_owner->isVisible() || m_animationDuration == 0);
    if (changes.visualChanged || changes.geometryChanged)
        updateVisuals();

    return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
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
            QObject::connect(scrollBar, &ScrollBar::scrollBarStyleChanged, &m_connections, [this] { updateScrollBarStyles(); });
        }

        auto* container = bar->parentWidget();
        if (container && container != m_owner && container != m_owner->viewport())
            makeScrollSurfaceTransparent(container);
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::updateScrollBarStyles() {
    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    bool extentChanged = false;
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        const auto* scrollBar = qobject_cast<ScrollBar*>(bar);
        // The native vertical bar in QPlainTextEdit shares the theme of the custom horizontal bar.
        if (!scrollBar && bar->orientation() == Qt::Vertical)
            scrollBar = horizontal;

        const ScrollBarStyle& style = scrollBar ? scrollBar->scrollBarStyle() : m_scrollBarStyle;
        const Qt::Orientation orientation = bar->orientation();
        const QSize oldSizeHint = bar->sizeHint();
        ScrollBar::applyStyleSheet(*bar, fitScrollBarStyle(style, orientation));
        const QSize newSizeHint = bar->sizeHint();
        extentChanged |= orientation == Qt::Vertical ? oldSizeHint.width() != newSizeHint.width() : oldSizeHint.height() != newSizeHint.height();
    }

    if (extentChanged)
        QCoreApplication::postEvent(m_owner, new QEvent(QEvent::LayoutRequest));
}

void MultilineInputAppearance::syncHiddenScrollBarTheme(bool repolish) {
    if (qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    auto* horizontal = qobject_cast<ScrollBar*>(m_owner->horizontalScrollBar());
    if (!horizontal)
        return;

    if (repolish && !horizontal->isVisible() && horizontal->testAttribute(Qt::WA_WState_Polished)) {
        if (auto* widgetStyle = horizontal->style()) {
            widgetStyle->unpolish(horizontal);
            widgetStyle->polish(horizontal);
        }
    } else {
        horizontal->ensurePolished();
    }

    updateScrollBarStyles();
}

void MultilineInputAppearance::scheduleHiddenScrollBarThemeSync() {
    if (m_hiddenScrollBarSyncPending || qobject_cast<ScrollBar*>(m_owner->verticalScrollBar()))
        return;

    m_hiddenScrollBarSyncPending = true;
    QTimer::singleShot(0, &m_connections, [this] {
        m_hiddenScrollBarSyncPending = false;
        syncHiddenScrollBarTheme(true);
    });
}

ScrollBarStyle MultilineInputAppearance::fitScrollBarStyle(const ScrollBarStyle& style, Qt::Orientation orientation) const {
    const QSize size = m_owner->size();
    if (size.isEmpty())
        return style;

    const int extent = qMax(1, style.extent);
    const int thickness = qBound(1, style.handleThickness, extent);
    const int availableBorder = qMax(0, (qMin(size.width(), size.height()) - thickness) / 2);
    const int border = m_borderVisible ? qMin(availableBorder, m_borderWidth) : 0;
    const int minimumSideInset = qMin(availableBorder, border + (m_cornerRadius > 0 ? 1 : 0));

    ScrollBarStyle effectiveStyle = style;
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
    const auto previous = inputRenderer();
    m_renderer = renderer;
    if (previous != inputRenderer()) {
        updateContentMargins();
        m_owner->updateGeometry();
        updateVisuals();
    }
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
    if (m_themeBinding)
        m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* MultilineInputAppearance::themeBinding() const {
    return m_themeBinding;
}

void MultilineInputAppearance::resetThemeOverrides() {
    const bool hadRenderer = !m_explicitRenderer.isNull();
    m_explicitRenderer.reset();
    const bool hadEffectOverrides = m_effectSync.resetAllOverrides(m_pipeline.get());
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (m_themeBinding) {
        if (hadEffectOverrides)
            m_themeBinding->markEffectsDirty();
        const bool hadPatchOverrides = !m_themeBinding->explicitOverrides().isEmpty();
        if (hadPatchOverrides) {
            m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && m_themeBinding->hasAppliedStyle()) {
            m_themeBinding->markLocalDirty();
            m_themeBinding->syncNow(true);
        }
        if (!ownerGuard)
            return;
    }
    if (hadEffectOverrides && (!m_themeBinding || !m_themeBinding->hasAppliedStyle())) {
        const QVector<VisualEffect*> current = m_pipeline->effects();
        for (VisualEffect* effect : current) {
            if (effect && m_pipeline->isThemeManagedEffect(effect->effectId()))
                m_pipeline->removeThemeManagedEffect(effect->effectId());
        }
    }
}

void MultilineInputAppearance::clearCornerRadiusOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().cornerRadius = StylePatchValue<int>::inherit(); }, true);
    }
}

void MultilineInputAppearance::clearBorderWidthOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().borderWidth = StylePatchValue<qreal>::inherit(); }, true);
    }
}

void MultilineInputAppearance::clearAnimationDurationOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().animationDuration = StylePatchValue<int>::inherit(); }, true);
    }
}

void MultilineInputAppearance::clearGlassOverride() {
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; }, true);
    }
}

void MultilineInputAppearance::clearRendererOverride() {
    m_explicitRenderer.reset();
    if (m_themeBinding) {
        m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.renderer() = PatchValue<RendererSpec>::inherit(); }, true);
    }
}

void MultilineInputAppearance::resetEffectOverrides(const QString& effectId) {
    const bool cleared = m_effectSync.resetEffectOverrides(m_pipeline.get(), effectId);
    QPointer<QAbstractScrollArea> ownerGuard(m_owner);
    if (m_themeBinding && (m_themeBinding->hasAppliedStyle() || m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            m_themeBinding->markEffectsDirty();
        if (m_themeBinding->hasAppliedStyle()) {
            m_themeBinding->syncNow(true);
            return;
        }
        if (m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !ownerGuard)
                return;
            if (m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && m_pipeline && m_pipeline->isThemeManagedEffect(effectId))
        m_pipeline->removeThemeManagedEffect(effectId);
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
    const bool enabled = m_owner && m_owner->isEnabled();
    const bool focused = m_owner && m_owner->hasFocus();
    option.state = InputStylePainter::resolveState(enabled, m_hasError, focused, m_hovered);
    option.surface.border = currentBorderColor();
    option.surface.drawBorder = m_borderVisible;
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
    refreshInputState();
    return true;
}

QColor MultilineInputAppearance::borderNormal() const {
    return m_normalBorderColor;
}

void MultilineInputAppearance::setBorderNormal(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.normal = color; }, false);
    }
    m_normalBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderHover() const {
    return m_hoverBorderColor;
}

void MultilineInputAppearance::setBorderHover(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.hover = color; }, false);
    }
    m_hoverBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderFocus() const {
    return m_focusBorderColor;
}

void MultilineInputAppearance::setBorderFocus(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.pressed = color; }, false);
    }
    m_focusBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderError() const {
    return m_errorBorderColor;
}

void MultilineInputAppearance::setBorderError(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.checked = color; }, false);
    }
    m_errorBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderDisabled() const {
    return m_disabledBorderColor;
}

void MultilineInputAppearance::setBorderDisabled(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.disabled = color; }, false);
    }
    m_disabledBorderColor = color;
    refreshInputState();
}

QString MultilineInputAppearance::backgroundNormal() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Normal);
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
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.normal = fill; }, false);
    }
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundHover() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Hover);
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
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.hover = fill; }, false);
    }
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundFocus() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Focus);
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
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.pressed = fill; }, false);
    }
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundError() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Error);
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
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.checked = fill; }, false);
    }
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshInputState();
}

QString MultilineInputAppearance::backgroundDisabled() const {
    return m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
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
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.disabled = fill; }, false);
    }
    if (m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshInputState();
}

QColor MultilineInputAppearance::textColor() const {
    return m_textColor;
}

void MultilineInputAppearance::setTextColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.normal = color; }, false);
    }
    m_textColor = color;
    updateTextPalette();
}

QColor MultilineInputAppearance::disabledTextColor() const {
    return m_disabledTextColor;
}

void MultilineInputAppearance::setDisabledTextColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.disabled = color; }, false);
    }
    m_disabledTextColor = color;
    updateTextPalette();
}

int MultilineInputAppearance::borderWidth() const {
    return m_borderWidth;
}

void MultilineInputAppearance::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().borderWidth = qreal(clamped); }, false);
    }
    m_borderWidth = clamped;
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

bool MultilineInputAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void MultilineInputAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

int MultilineInputAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void MultilineInputAppearance::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().cornerRadius = clamped; }, false);
    }
    m_cornerRadius = clamped;
    updateContentMargins();
    updateScrollBarStyles();
    m_owner->updateGeometry();
    m_owner->update();
}

int MultilineInputAppearance::contentPadding() const {
    return m_contentPadding;
}

void MultilineInputAppearance::setContentPadding(int padding) {
    m_contentPadding = qMax(0, padding);
    updateContentMargins();
    m_owner->updateGeometry();
}

int MultilineInputAppearance::animationDuration() const {
    return m_animationDuration;
}

void MultilineInputAppearance::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().animationDuration = clamped; }, false);
    }
    m_animationDuration = clamped;
    m_borderTransition.setDuration(m_animationDuration);
    m_backgroundFill.setAnimationDuration(m_animationDuration);
    if (m_animationDuration == 0)
        refreshInputState(true);
}

const ScrollBarStyle& MultilineInputAppearance::scrollBarStyle() const {
    return m_scrollBarStyle;
}

void MultilineInputAppearance::setScrollBarStyle(const ScrollBarStyle& style) {
    m_scrollBarStyle = style;
    for (auto* bar : {m_owner->verticalScrollBar(), m_owner->horizontalScrollBar()}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(bar))
            scrollBar->setScrollBarStyle(style);
    }

    updateScrollBarStyles();
}

GlassStyle MultilineInputAppearance::glassStyle() const {
    return PipelineGlassUtils::glassStyle(m_pipeline.get());
}

void MultilineInputAppearance::setGlassStyle(const GlassStyle& style) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [style](StyleRulePatch& patch) {
                auto& g = patch.glass();
                g.enabled = style.enabled;
                g.blurRadius = PipelineEffectSync::clampGlassBlurRadius(style.blurRadius);
                g.downsampleRatio = PipelineEffectSync::clampGlassDownsampleRatio(style.downsampleRatio);
                g.tint = style.tint;
                g.saturation = PipelineEffectSync::clampGlassSaturation(style.saturation);
                g.brightness = PipelineEffectSync::clampGlassBrightness(style.brightness);
                g.hueDegrees = PipelineEffectSync::clampGlassHueDegrees(style.hueDegrees);
                g.edgeHighlight = style.edgeHighlight;
                g.edgeHighlightColor = style.edgeHighlightColor;
                g.realtime = style.realtime;
            },
            false);
    }
    PipelineGlassUtils::setGlassStyle(m_pipeline.get(), style);
    updateVisuals();
}

bool MultilineInputAppearance::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(m_pipeline.get());
}

void MultilineInputAppearance::setGlassEnabled(bool enabled) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().enabled = enabled; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEnabled(enabled);
    updateVisuals();
}

double MultilineInputAppearance::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(m_pipeline.get());
}

void MultilineInputAppearance::setGlassBlurRadius(double radius) {
    const qreal clamped = PipelineEffectSync::clampGlassBlurRadius(radius);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().blurRadius = clamped; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBlurRadius(clamped);
    updateVisuals();
}

double MultilineInputAppearance::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(m_pipeline.get());
}

void MultilineInputAppearance::setGlassDownsampleRatio(double ratio) {
    const qreal clamped = PipelineEffectSync::clampGlassDownsampleRatio(ratio);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().downsampleRatio = clamped; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setDownsampleRatio(clamped);
    updateVisuals();
}

QColor MultilineInputAppearance::glassTint() const {
    return PipelineGlassUtils::tint(m_pipeline.get());
}

void MultilineInputAppearance::setGlassTint(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().tint = color; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setTint(color);
    updateVisuals();
}

double MultilineInputAppearance::glassSaturation() const {
    return PipelineGlassUtils::saturation(m_pipeline.get());
}

void MultilineInputAppearance::setGlassSaturation(double saturation) {
    const qreal clamped = PipelineEffectSync::clampGlassSaturation(saturation);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().saturation = clamped; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setSaturation(clamped);
    updateVisuals();
}

double MultilineInputAppearance::glassBrightness() const {
    return PipelineGlassUtils::brightness(m_pipeline.get());
}

void MultilineInputAppearance::setGlassBrightness(double brightness) {
    const qreal clamped = PipelineEffectSync::clampGlassBrightness(brightness);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().brightness = clamped; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBrightness(clamped);
    updateVisuals();
}

double MultilineInputAppearance::glassHue() const {
    return PipelineGlassUtils::hueDegrees(m_pipeline.get());
}

void MultilineInputAppearance::setGlassHue(double degrees) {
    const qreal clamped = PipelineEffectSync::clampGlassHueDegrees(degrees);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().hueDegrees = clamped; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setHueDegrees(clamped);
    updateVisuals();
}

bool MultilineInputAppearance::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(m_pipeline.get());
}

void MultilineInputAppearance::setGlassEdgeHighlight(bool enabled) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().edgeHighlight = enabled; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlight(enabled);
    updateVisuals();
}

QColor MultilineInputAppearance::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(m_pipeline.get());
}

void MultilineInputAppearance::setGlassEdgeHighlightColor(const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().edgeHighlightColor = color; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlightColor(color);
    updateVisuals();
}

bool MultilineInputAppearance::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(m_pipeline.get());
}

void MultilineInputAppearance::setGlassRealtime(bool realtime) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [realtime](StyleRulePatch& patch) { patch.glass().realtime = realtime; }, false);
    }
    GlassSurface* glass = ensureGlassInitialized();
    if (!glass)
        return;
    glass->setRealtime(realtime);
    updateVisuals();
}

GlassSurface* MultilineInputAppearance::glassSurface() const {
    return PipelineGlassUtils::glassSurface(m_pipeline.get());
}

SurfacePipeline* MultilineInputAppearance::surfacePipeline() const {
    return m_pipeline.get();
}

void MultilineInputAppearance::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(m_pipeline.get());
}

QColor MultilineInputAppearance::targetBorderColor() const {
    if (!m_owner->isEnabled())
        return m_disabledBorderColor;
    if (m_hasError)
        return m_errorBorderColor;
    if (m_owner->hasFocus())
        return m_focusBorderColor;
    if (m_hovered)
        return m_hoverBorderColor;
    return m_normalBorderColor;
}

void MultilineInputAppearance::refreshInputState(bool immediate) {
    ColorTransitionUtils::setTarget(m_borderTransition, targetBorderColor(), immediate || !m_owner->isVisible());
    m_backgroundFill.refresh(m_owner->isEnabled(), m_hasError, m_owner->hasFocus(), m_hovered, immediate);
}

void MultilineInputAppearance::updateTextPalette() {
    QPalette colors = m_owner->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, m_disabledTextColor);
    m_owner->setPalette(colors);
    m_owner->viewport()->setPalette(colors);
}

void MultilineInputAppearance::updateContentMargins() {
    const int base = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins extra = rendererInsets();
    m_applyMargin(QMargins(base + extra.left(), base + extra.top(), base + extra.right(), base + extra.bottom()));
}

void MultilineInputAppearance::handleEvent(QEvent* event) {
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
            m_hovered = event->type() == QEvent::Enter;
            refreshInputState();
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshInputState();
            break;
        case QEvent::LayoutDirectionChange:
            updateContentMargins();
            m_owner->updateGeometry();
            break;
        case QEvent::Resize:
            updateScrollBarStyles();
            break;
        case QEvent::Polish:
            updateTextPalette();
            syncHiddenScrollBarTheme(false);
            break;
        case QEvent::StyleChange:
            updateTextPalette();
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
    if (m_renderer || m_pipeline->isGlassEnabled() || m_pipeline->hasActiveEffects() || !m_backgroundFill.isOpaqueSolid())
        return;
    painter.fillRect(rect, currentBackgroundColor());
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
    const int frameInset = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = textWidth + 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

QSize MultilineInputAppearance::minimumSizeHint(const QSize& baseHint) const {
    const QMargins extra = rendererInsets();
    const int frameInset = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    const QMargins margins = WidgetMarginUtils::contentMargins(*m_owner);
    const int width = 2 * frameInset + margins.left() + margins.right() + extra.left() + extra.right() + 4;
    const int height = baseHint.height() + extra.top() + extra.bottom();
    return QSize(qMax(1, width), height);
}

} // namespace animatedwidgets
