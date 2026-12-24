#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/inputs/internal/inputthemesync.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPointer>

#include <memory>

namespace animatedwidgets {

struct LineEdit::Private : public IThemeStyleAdapter {
    explicit Private(LineEdit* owner)
        : m_owner(owner)
        , m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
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
        m_owner->refreshGlassBackdrop();
    }

    GlassSurface* ensureGlassInitialized() {
        return PipelineEffectSync::ensureGlassInitialized(m_pipeline.get(), m_themeBinding);
    }

    ResolvedStyle captureThemeDefaults() const override {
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

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool immediate, bool forceFullSync,
                                          bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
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
                        *applyCtx.errorOut = QStringLiteral("Runtime input renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<LineEdit> ownerGuard(m_owner);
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

        QPointer<LineEdit> ownerGuard(m_owner);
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
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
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

        if (changes.paletteChanged)
            m_owner->updateTextPalette();
        if (changes.geometryChanged) {
            m_owner->updateContentMargins();
            m_owner->updateGeometry();
        }
        if (changes.stateRefreshNeeded)
            m_owner->refreshInputState(applyCtx.immediate || !m_owner->isVisible() || m_animationDuration == 0);
        if (changes.glassChanged) {
            m_owner->onThemeGlassChanged();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    LineEdit* m_owner = nullptr;
    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    ThemeBinding* m_themeBinding = nullptr;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));
    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));
    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    bool m_hasError = false;
    bool m_hovered = false;
};

LineEdit::LineEdit(QWidget* parent)
    : QLineEdit(parent)
    , d(new Private(this))
{
    setFrame(false);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::ClickFocus);
    setAttribute(Qt::WA_Hover, true);
    QSizePolicy policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    setSizePolicy(policy);
    LineEdit::updateContentMargins();
    InputContextMenu::install(this);
    connect(this, &QLineEdit::returnPressed, this, &QLineEdit::clearFocus, Qt::QueuedConnection);
    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    updateTextPalette();
    refreshInputState(true);
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("input"), QStringLiteral("line")), d.data());
}

LineEdit::~LineEdit() {
    if (d) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
}

void LineEdit::setInputRenderer(const RendererPtr& renderer) {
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
    const auto previous = inputRenderer();
    d->m_renderer = renderer;
    if (previous != inputRenderer()) {
        updateContentMargins();
        updateGeometry();
        update();
    }
}

LineEdit::RendererPtr LineEdit::inputRenderer() const {
    return d->m_renderer ? d->m_renderer : InputStylePainter::defaultRenderer();
}

void LineEdit::resetInputRenderer() {
    setInputRenderer({});
}

QString LineEdit::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void LineEdit::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* LineEdit::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void LineEdit::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* LineEdit::themeBinding() const {
    return d->m_themeBinding;
}

void LineEdit::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<LineEdit> selfGuard(this);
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

void LineEdit::clearCornerRadiusOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().cornerRadius = StylePatchValue<int>::inherit(); }, true);
    }
}

void LineEdit::clearBorderWidthOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().borderWidth = StylePatchValue<qreal>::inherit(); }, true);
    }
}

void LineEdit::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().animationDuration = StylePatchValue<int>::inherit(); }, true);
    }
}

void LineEdit::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; }, true);
    }
}

void LineEdit::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.renderer() = PatchValue<RendererSpec>::inherit(); }, true);
    }
}

void LineEdit::resetEffectOverrides(const QString& effectId) {
    const bool cleared = d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId);
    QPointer<LineEdit> selfGuard(this);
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

bool LineEdit::hasError() const {
    return d->m_hasError;
}

void LineEdit::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    refreshInputState();
    emit hasErrorChanged(error);
}

QColor LineEdit::borderNormal() const {
    return d->m_normalBorderColor;
}

void LineEdit::setBorderNormal(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.normal = color; }, false);
    }
    d->m_normalBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderHover() const {
    return d->m_hoverBorderColor;
}

void LineEdit::setBorderHover(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.hover = color; }, false);
    }
    d->m_hoverBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderFocus() const {
    return d->m_focusBorderColor;
}

void LineEdit::setBorderFocus(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.pressed = color; }, false);
    }
    d->m_focusBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderError() const {
    return d->m_errorBorderColor;
}

void LineEdit::setBorderError(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.checked = color; }, false);
    }
    d->m_errorBorderColor = color;
    refreshInputState();
}

QColor LineEdit::borderDisabled() const {
    return d->m_disabledBorderColor;
}

void LineEdit::setBorderDisabled(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.disabled = color; }, false);
    }
    d->m_disabledBorderColor = color;
    refreshInputState();
}

QString LineEdit::backgroundNormal() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Normal);
}

void LineEdit::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundNormal(fill);
}

void LineEdit::setBackgroundNormal(const QColor& color) {
    setBackgroundNormal(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundNormal(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.normal = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshInputState();
}

QString LineEdit::backgroundHover() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Hover);
}

void LineEdit::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundHover(fill);
}

void LineEdit::setBackgroundHover(const QColor& color) {
    setBackgroundHover(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundHover(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.hover = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshInputState();
}

QString LineEdit::backgroundFocus() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Focus);
}

void LineEdit::setBackgroundFocus(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFocus(fill);
}

void LineEdit::setBackgroundFocus(const QColor& color) {
    setBackgroundFocus(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundFocus(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.pressed = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshInputState();
}

QString LineEdit::backgroundError() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Error);
}

void LineEdit::setBackgroundError(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundError(fill);
}

void LineEdit::setBackgroundError(const QColor& color) {
    setBackgroundError(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundError(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.checked = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshInputState();
}

QString LineEdit::backgroundDisabled() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
}

void LineEdit::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundDisabled(fill);
}

void LineEdit::setBackgroundDisabled(const QColor& color) {
    setBackgroundDisabled(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void LineEdit::setBackgroundDisabled(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.disabled = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshInputState();
}

QColor LineEdit::textColor() const {
    return d->m_textColor;
}

void LineEdit::setTextColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.normal = color; }, false);
    }
    d->m_textColor = color;
    updateTextPalette();
}

QColor LineEdit::disabledTextColor() const {
    return d->m_disabledTextColor;
}

void LineEdit::setDisabledTextColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.disabled = color; }, false);
    }
    d->m_disabledTextColor = color;
    updateTextPalette();
}

int LineEdit::borderWidth() const {
    return d->m_borderWidth;
}

void LineEdit::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().borderWidth = qreal(clamped); }, false);
    }
    d->m_borderWidth = clamped;
    updateContentMargins();
    updateGeometry();
    update();
}

bool LineEdit::isBorderVisible() const {
    return d->m_borderVisible;
}

void LineEdit::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateContentMargins();
    updateGeometry();
    update();
}

int LineEdit::cornerRadius() const {
    return d->m_cornerRadius;
}

void LineEdit::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().cornerRadius = clamped; }, false);
    }
    d->m_cornerRadius = clamped;
    updateContentMargins();
    updateGeometry();
    update();
}

int LineEdit::contentPadding() const {
    return d->m_contentPadding;
}

void LineEdit::setContentPadding(int padding) {
    d->m_contentPadding = qMax(0, padding);
    updateContentMargins();
    updateGeometry();
}

QMargins LineEdit::rendererInsets() const {
    const auto renderer = inputRenderer();
    InputLayoutOption option;
    initLayoutOption(option);
    return InputStylePainter::roundedInsets(InputStylePainter::contentInsets(option, *renderer));
}

void LineEdit::updateContentMargins() {
    const QMargins extra = rendererInsets();
    setTextMargins(d->m_contentPadding + extra.left(), extra.top(),
                   d->m_contentPadding + extra.right(), extra.bottom());
}

void LineEdit::onThemeGlassChanged() {
}

int LineEdit::animationDuration() const {
    return d->m_animationDuration;
}

void LineEdit::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().animationDuration = clamped; }, false);
    }
    d->m_animationDuration = clamped;
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshInputState(true);
}

GlassStyle LineEdit::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void LineEdit::setGlassStyle(const GlassStyle& style) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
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
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool LineEdit::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void LineEdit::setGlassEnabled(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().enabled = enabled; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEnabled(enabled);
    onThemeGlassChanged();
}

double LineEdit::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void LineEdit::setGlassBlurRadius(double radius) {
    const qreal clamped = PipelineEffectSync::clampGlassBlurRadius(radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().blurRadius = clamped; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBlurRadius(clamped);
    onThemeGlassChanged();
}

double LineEdit::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void LineEdit::setGlassDownsampleRatio(double ratio) {
    const qreal clamped = PipelineEffectSync::clampGlassDownsampleRatio(ratio);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().downsampleRatio = clamped; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setDownsampleRatio(clamped);
    onThemeGlassChanged();
}

QColor LineEdit::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void LineEdit::setGlassTint(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().tint = color; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setTint(color);
    onThemeGlassChanged();
}

double LineEdit::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void LineEdit::setGlassSaturation(double saturation) {
    const qreal clamped = PipelineEffectSync::clampGlassSaturation(saturation);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().saturation = clamped; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setSaturation(clamped);
    onThemeGlassChanged();
}

double LineEdit::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void LineEdit::setGlassBrightness(double brightness) {
    const qreal clamped = PipelineEffectSync::clampGlassBrightness(brightness);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().brightness = clamped; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBrightness(clamped);
    onThemeGlassChanged();
}

double LineEdit::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void LineEdit::setGlassHue(double degrees) {
    const qreal clamped = PipelineEffectSync::clampGlassHueDegrees(degrees);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().hueDegrees = clamped; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setHueDegrees(clamped);
    onThemeGlassChanged();
}

bool LineEdit::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void LineEdit::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().edgeHighlight = enabled; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlight(enabled);
    onThemeGlassChanged();
}

QColor LineEdit::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void LineEdit::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().edgeHighlightColor = color; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlightColor(color);
    onThemeGlassChanged();
}

bool LineEdit::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void LineEdit::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [realtime](StyleRulePatch& patch) { patch.glass().realtime = realtime; }, false);
    }
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setRealtime(realtime);
    onThemeGlassChanged();
}

GlassSurface* LineEdit::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* LineEdit::surfacePipeline() const {
    return d->m_pipeline.get();
}

void LineEdit::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize LineEdit::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QString content = !text().isEmpty() ? displayText() : placeholderText();
    const int textWidth = content.isEmpty() ? 0 : QFontMetrics(font()).horizontalAdvance(content);
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = textWidth + textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    const int height = QLineEdit::sizeHint().height() + textInset.top() + textInset.bottom();
    return QSize(qMax(1, width), height);
}

QSize LineEdit::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QMargins textInset = textMargins();
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
    const int width = textInset.left() + textInset.right() + margins.left() + margins.right() + border + 4;
    const int height = QLineEdit::minimumSizeHint().height() + textInset.top() + textInset.bottom();
    return QSize(qMax(1, width), height);
}

QColor LineEdit::targetBorderColor() const {
    if (!isEnabled())
        return d->m_disabledBorderColor;
    if (d->m_hasError)
        return d->m_errorBorderColor;
    if (hasFocus())
        return d->m_focusBorderColor;
    if (d->m_hovered)
        return d->m_hoverBorderColor;
    return d->m_normalBorderColor;
}

QColor LineEdit::targetBackgroundColor() const {
    const SurfaceFill fill = d->m_backgroundFill.resolve(isEnabled(), d->m_hasError, hasFocus(), d->m_hovered);
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void LineEdit::refreshInputState(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, targetBorderColor(), immediate || !isVisible());
    d->m_backgroundFill.refresh(isEnabled(), d->m_hasError, hasFocus(), d->m_hovered, immediate);
}

void LineEdit::updateTextPalette() {
    QPalette colors = palette();
    const QColor transparent(0, 0, 0, 0);
    colors.setColor(QPalette::Active, QPalette::Base, transparent);
    colors.setColor(QPalette::Inactive, QPalette::Base, transparent);
    colors.setColor(QPalette::Disabled, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, d->m_disabledTextColor);
    setPalette(colors);
}

bool LineEdit::event(QEvent* event) {
    if (event->type() == QEvent::Enter)
        d->m_hovered = true;
    if (event->type() == QEvent::Leave)
        d->m_hovered = false;
    const bool handled = QLineEdit::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshInputState();
            break;
        case QEvent::LayoutDirectionChange:
            updateContentMargins();
            updateGeometry();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            updateTextPalette();
            updateContentMargins();
            break;
        default:
            break;
    }
    return handled;
}

void LineEdit::initLayoutOption(InputLayoutOption& option) const {
    option.kind = InputKind::SingleLine;
    option.borderWidth = d->m_borderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_contentPadding;
    option.direction = layoutDirection();
}

void LineEdit::initPaintOption(InputPaintOption& option) const {
    option.rect = rect();
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.state = InputStylePainter::resolveState(isEnabled(), d->m_hasError, hasFocus(), d->m_hovered);
    option.surface.border = animatedBorderColor();
    option.surface.drawBorder = d->m_borderVisible;
}

void LineEdit::paintEvent(QPaintEvent* event) {
    const auto renderer = inputRenderer();
    InputPaintOption option;
    initLayoutOption(option);
    option.contentInsets = InputStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    const InputPaintResources resources{*this, *d->m_pipeline, d->m_backgroundFill};
    InputGeometry geometry;
    {
        QPainter painter(this);
        geometry = InputStylePainter::drawBeforeContent(painter, option, *renderer, resources);
    }

    QLineEdit::paintEvent(event);

    const bool hasForegroundEffects = d->m_pipeline && d->m_pipeline->hasEffectInPass(VisualEffect::RenderPass::Foreground);
    if (!geometry.surface.isEmpty() && (hasForegroundEffects || d->m_renderer)) {
        QPainter foregroundPainter(this);
        InputStylePainter::drawAfterContent(foregroundPainter, option, geometry, *renderer, resources);
    }
}

QColor LineEdit::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor LineEdit::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

} // namespace animatedwidgets
