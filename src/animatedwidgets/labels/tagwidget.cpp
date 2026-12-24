#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/labels/internal/tagstylepainter.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/widgetmarginutils.h"
#include "animatedwidgets/utils/widgetresources.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>

#include <cmath>
#include <memory>

namespace animatedwidgets {

namespace {

// Tracks direct single-field locks separately from setTagStyle() contributions (S5-05).
struct TagStyleFieldTracker {
    LayeredOverrideSlot<SurfaceFill> background;
    LayeredOverrideSlot<QColor> border;
    LayeredOverrideSlot<QColor> content;
    LayeredOverrideSlot<QColor> disabledContent;
    LayeredOverrideSlot<int> borderWidth;
    LayeredOverrideSlot<int> cornerRadius;

    void clearAll() {
        background.clear();
        border.clear();
        content.clear();
        disabledContent.clear();
        borderWidth.clear();
        cornerRadius.clear();
    }
};

} // namespace

struct TagWidget::Private : public IThemeStyleAdapter {
    explicit Private(TagWidget* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
    }

    IconTextOptions contentOptions(const TagWidget& owner) const {
        IconTextOptions options;
        options.icon = m_icon;
        options.iconSize = m_style.iconSize;
        options.text = m_text;
        options.font = owner.font();
        options.spacing = m_style.iconSpacing;
        options.iconVisible = m_iconVisible;
        options.direction = owner.layoutDirection();
        if (options.direction == Qt::RightToLeft)
            options.placement = IconTextOptions::Placement::AfterText;
        return options;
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
        defaults.surface.background.normal = m_style.resolvedBackgroundFill();
        defaults.surface.border.normal = m_style.border;
        defaults.surface.content.normal = m_style.content;
        defaults.surface.content.disabled = m_style.disabledContent;
        defaults.surface.borderWidth = qreal(m_style.borderWidth);
        defaults.surface.cornerRadius = m_style.cornerRadius;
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
        QPointer<TagWidget> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            if (applyCtx.target.renderer.runtimeIdentity != 0) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createTagRenderer(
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
                if (!ResolvedSurface::fillsEqual(m_style.resolvedBackgroundFill(), applyCtx.target.surface.background.normal)) {
                    m_style.setBackgroundFillValue(applyCtx.target.surface.background.normal);
                    m_fillCache.clear();
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.border.normal.has_value()) {
                if (m_style.border != applyCtx.target.surface.border.normal) {
                    m_style.border = applyCtx.target.surface.border.normal;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.content.normal.has_value()) {
                if (m_style.content != applyCtx.target.surface.content.normal) {
                    m_style.content = applyCtx.target.surface.content.normal;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.content.disabled.has_value()) {
                if (m_style.disabledContent != applyCtx.target.surface.content.disabled) {
                    m_style.disabledContent = applyCtx.target.surface.content.disabled;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.borderWidth.has_value()) {
                const int bw = qMax(0, qRound(applyCtx.target.surface.borderWidth));
                if (m_style.borderWidth != bw) {
                    m_style.borderWidth = bw;
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.cornerRadius.has_value()) {
                const int cr = qMax(0, applyCtx.target.surface.cornerRadius);
                if (m_style.cornerRadius != cr) {
                    m_style.cornerRadius = cr;
                    changes.visualChanged = true;
                }
            }

            if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->tagRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->tagRenderer()) {
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (changes.visualChanged || changes.geometryChanged)
            m_owner->applyStyle();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    TagWidget* m_owner = nullptr;
    IconSpin m_iconSpin;
    double m_iconRotation = 0.0;
    bool m_iconVisible = true;

    TagStyle m_style;
    TagStyleFieldTracker m_fieldTracker;
    SurfaceFillPainter::Cache m_fillCache;
    QString m_text;
    QIcon m_icon;
    HoverIconButton* m_closeButton = nullptr;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
};

TagWidget::TagWidget(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    WidgetResources::initializeInputs();
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    d->m_closeButton = new HoverIconButton(this);
    d->m_closeButton->setFocusPolicy(Qt::NoFocus);
    d->m_closeButton->setCursor(Qt::PointingHandCursor);
    d->m_closeButton->setAnimateContentColor(true);
    connect(d->m_closeButton, &QPushButton::clicked, this, &TagWidget::closeRequested);
    applyStyle();
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("tag")), d.get());
}

TagWidget::~TagWidget() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void TagWidget::setTagRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            if (renderer)
                patch.setRenderer(RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererSpec::defaultRenderer());
        });
    }

    const auto previous = tagRenderer();
    d->m_renderer = renderer;
    if (previous != tagRenderer()) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
}

TagWidget::RendererPtr TagWidget::tagRenderer() const {
    return d->m_renderer ? d->m_renderer : TagStylePainter::defaultRenderer();
}

void TagWidget::resetTagRenderer() {
    setTagRenderer({});
}

QString TagWidget::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void TagWidget::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* TagWidget::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void TagWidget::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
    if (d->m_closeButton)
        d->m_closeButton->setThemeContext(context);
}

const ThemeBinding* TagWidget::themeBinding() const {
    return d->m_themeBinding;
}

void TagWidget::resetThemeOverrides() {
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void TagWidget::clearBorderWidthOverride() {
    d->m_fieldTracker.borderWidth.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().borderWidth = StylePatchValue<qreal>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void TagWidget::clearCornerRadiusOverride() {
    d->m_fieldTracker.cornerRadius.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->markLocalDirty();
        d->m_themeBinding->syncNow(true);
    }
}

void TagWidget::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.glass() = GlassPatch{};
        });
        d->m_themeBinding->syncNow(true);
    }
}

void TagWidget::clearRendererOverride() {
    const auto previous = tagRenderer();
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
    if (previous != tagRenderer()) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
}

void TagWidget::resetEffectOverrides(const QString& effectId) {
    if (d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId) && d->m_themeBinding)
        d->m_themeBinding->syncNow(true);
}

double TagWidget::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void TagWidget::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool TagWidget::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void TagWidget::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !d->m_icon.isNull());
}

bool TagWidget::iconVisible() const {
    return d->m_iconVisible;
}

void TagWidget::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double TagWidget::iconRotation() const {
    return d->m_iconRotation;
}

void TagWidget::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

QString TagWidget::text() const {
    return d->m_text;
}

void TagWidget::setText(const QString& text) {
    d->m_text = text;
    setAccessibleName(text);
    d->m_closeButton->setAccessibleName(tr("Remove %1").arg(text));
    updateGeometry();
    update();
}

QIcon TagWidget::icon() const {
    return d->m_icon;
}

void TagWidget::setIcon(const QIcon& icon) {
    d->m_icon = icon;
    updateGeometry();
    update();
}

bool TagWidget::iconHint() const {
    return d->m_style.iconHint;
}

void TagWidget::setIconHint(bool enabled) {
    if (d->m_style.iconHint == enabled)
        return;
    d->m_style.iconHint = enabled;
    applyStyle();
}

TagStyle TagWidget::tagStyle() const {
    return d->m_style;
}

void TagWidget::setTagStyle(const TagStyle& style) {
    const TagStyle defaults;
    const SurfaceFill incomingBg = style.resolvedBackgroundFill();
    const int clampedBorderWidth = qMax(0, style.borderWidth);
    const int clampedCornerRadius = qMax(0, style.cornerRadius);

    d->m_style = style;
    d->m_style.borderWidth = clampedBorderWidth;
    d->m_style.cornerRadius = clampedCornerRadius;
    d->m_style.contentPadding = qMax(0, style.contentPadding);
    d->m_style.iconSize = QSize(qMax(1, style.iconSize.width()), qMax(1, style.iconSize.height()));
    d->m_style.iconSpacing = qMax(0, style.iconSpacing);
    d->m_style.closeIconSize = QSize(qMax(1, style.closeIconSize.width()), qMax(1, style.closeIconSize.height()));
    d->m_style.closeButtonSize = qMax(1, style.closeButtonSize);
    d->m_fillCache.clear();

    auto& ft = d->m_fieldTracker;
    ft.background.setFromStyle(incomingBg, !ResolvedSurface::fillsEqual(incomingBg, defaults.resolvedBackgroundFill()));
    ft.border.setFromStyle(style.border, style.border != defaults.border);
    ft.content.setFromStyle(style.content, style.content != defaults.content);
    ft.disabledContent.setFromStyle(style.disabledContent, style.disabledContent != defaults.disabledContent);
    ft.borderWidth.setFromStyle(clampedBorderWidth, clampedBorderWidth != defaults.borderWidth);
    ft.cornerRadius.setFromStyle(clampedCornerRadius, clampedCornerRadius != defaults.cornerRadius);

    // Apply any surviving direct locks immediately for non-themed widgets.
    if (const auto eff = ft.background.effective())
        d->m_style.setBackgroundFillValue(*eff);
    if (const auto eff = ft.border.effective())
        d->m_style.border = *eff;
    if (const auto eff = ft.content.effective())
        d->m_style.content = *eff;
    if (const auto eff = ft.disabledContent.effective())
        d->m_style.disabledContent = *eff;
    if (const auto eff = ft.borderWidth.effective())
        d->m_style.borderWidth = *eff;
    if (const auto eff = ft.cornerRadius.effective())
        d->m_style.cornerRadius = *eff;

    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            const auto writeFill = [](StylePatchValue<SurfaceFill>& slot, const std::optional<SurfaceFill>& eff) {
                slot = eff.has_value() ? StylePatchValue<SurfaceFill>::set(*eff) : StylePatchValue<SurfaceFill>::inherit();
            };
            const auto writeColor = [](StylePatchValue<QColor>& slot, const std::optional<QColor>& eff) {
                slot = eff.has_value() ? StylePatchValue<QColor>::set(*eff) : StylePatchValue<QColor>::inherit();
            };
            writeFill(patch.surface().background.normal, ft.background.effective());
            writeColor(patch.surface().border.normal, ft.border.effective());
            writeColor(patch.surface().content.normal, ft.content.effective());
            writeColor(patch.surface().content.disabled, ft.disabledContent.effective());
            patch.surface().borderWidth = ft.borderWidth.effective().has_value()
                ? StylePatchValue<qreal>::set(qreal(*ft.borderWidth.effective()))
                : StylePatchValue<qreal>::inherit();
            patch.surface().cornerRadius = ft.cornerRadius.effective().has_value()
                ? StylePatchValue<int>::set(*ft.cornerRadius.effective())
                : StylePatchValue<int>::inherit();
        });
        if (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty()) {
            d->m_themeBinding->markLocalDirty();
            if (d->m_themeBinding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed)
                return;
        }
    }

    applyStyle();
}

QString TagWidget::background() const {
    return d->m_style.resolvedBackgroundFill().toCssString();
}

QColor TagWidget::backgroundColor() const {
    const SurfaceFill fill = d->m_style.resolvedBackgroundFill();
    return fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
}

void TagWidget::setBackground(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (!ok)
        return;
    setBackgroundFill(fill);
}

void TagWidget::setBackground(const QColor& color) {
    setBackgroundFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill TagWidget::backgroundFill() const {
    return d->m_style.resolvedBackgroundFill();
}

void TagWidget::setBackgroundFill(const SurfaceFill& fill) {
    d->m_fieldTracker.background.setDirect(fill);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.normal = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    d->m_style.setBackgroundFillValue(fill);
    d->m_fillCache.clear();
    applyStyle();
}

QColor TagWidget::border() const {
    return d->m_style.border;
}

void TagWidget::setBorder(const QColor& color) {
    d->m_fieldTracker.border.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().border.normal = StylePatchValue<QColor>::set(color);
        });
    }
    d->m_style.border = color;
    applyStyle();
}

QColor TagWidget::content() const {
    return d->m_style.content;
}

void TagWidget::setContent(const QColor& color) {
    d->m_fieldTracker.content.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.normal = StylePatchValue<QColor>::set(color);
        });
    }
    d->m_style.content = color;
    applyStyle();
}

QColor TagWidget::disabledContent() const {
    return d->m_style.disabledContent;
}

void TagWidget::setDisabledContent(const QColor& color) {
    d->m_fieldTracker.disabledContent.setDirect(color);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().content.disabled = StylePatchValue<QColor>::set(color);
        });
    }
    d->m_style.disabledContent = color;
    applyStyle();
}

int TagWidget::borderWidth() const {
    return d->m_style.borderWidth;
}

void TagWidget::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    d->m_fieldTracker.borderWidth.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().borderWidth = StylePatchValue<qreal>::set(qreal(clamped));
        });
    }
    d->m_style.borderWidth = clamped;
    applyStyle();
}

int TagWidget::cornerRadius() const {
    return d->m_style.cornerRadius;
}

void TagWidget::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    d->m_fieldTracker.cornerRadius.setDirect(clamped);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([clamped](StyleRulePatch& patch) {
            patch.surface().cornerRadius = StylePatchValue<int>::set(clamped);
        });
    }
    d->m_style.cornerRadius = clamped;
    applyStyle();
}

int TagWidget::contentPadding() const {
    return d->m_style.contentPadding;
}

void TagWidget::setContentPadding(int padding) {
    d->m_style.contentPadding = qMax(0, padding);
    applyStyle();
}

QSize TagWidget::iconSize() const {
    return d->m_style.iconSize;
}

void TagWidget::setIconSize(const QSize& size) {
    d->m_style.iconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    applyStyle();
}

int TagWidget::iconSpacing() const {
    return d->m_style.iconSpacing;
}

void TagWidget::setIconSpacing(int spacing) {
    d->m_style.iconSpacing = qMax(0, spacing);
    applyStyle();
}

QIcon TagWidget::closeIcon() const {
    return d->m_style.closeIcon;
}

void TagWidget::setCloseIcon(const QIcon& icon) {
    d->m_style.closeIcon = icon;
    applyStyle();
}

QSize TagWidget::closeIconSize() const {
    return d->m_style.closeIconSize;
}

void TagWidget::setCloseIconSize(const QSize& size) {
    d->m_style.closeIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    applyStyle();
}

int TagWidget::closeButtonSize() const {
    return d->m_style.closeButtonSize;
}

void TagWidget::setCloseButtonSize(int size) {
    d->m_style.closeButtonSize = qMax(1, size);
    applyStyle();
}

bool TagWidget::closeButtonVisible() const {
    return d->m_style.closeButtonVisible;
}

void TagWidget::setCloseButtonVisible(bool visible) {
    d->m_style.closeButtonVisible = visible;
    applyStyle();
}

GlassStyle TagWidget::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void TagWidget::setGlassStyle(const GlassStyle& style) {
    const ResolvedGlass clamped = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass() = GlassPatch::replace(clamped);
        });
    }
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool TagWidget::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void TagWidget::setGlassEnabled(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().enabled = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassEnabledOverride(d->m_pipeline.get(), d->m_themeBinding, enabled);
}

double TagWidget::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void TagWidget::setGlassBlurRadius(double radius) {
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

double TagWidget::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void TagWidget::setGlassDownsampleRatio(double ratio) {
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

QColor TagWidget::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void TagWidget::setGlassTint(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().tint = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.tint,
        [&] { PipelineGlassUtils::setTint(d->m_pipeline.get(), color); });
}

double TagWidget::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void TagWidget::setGlassSaturation(double saturation) {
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

double TagWidget::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void TagWidget::setGlassBrightness(double brightness) {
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

double TagWidget::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void TagWidget::setGlassHue(double degrees) {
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

bool TagWidget::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void TagWidget::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().edgeHighlight = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, enabled == GlassStyle{}.edgeHighlight,
        [&] { PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled); });
}

QColor TagWidget::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void TagWidget::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().edgeHighlightColor = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.edgeHighlightColor,
        [&] { PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color); });
}

bool TagWidget::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void TagWidget::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([realtime](StyleRulePatch& patch) {
            patch.glass().realtime = StylePatchValue<bool>::set(realtime);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, realtime == GlassStyle{}.realtime,
        [&] { PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime); });
}

GlassSurface* TagWidget::glassSurface() const {
    return PipelineEffectSync::ensureGlassInitialized(d->m_pipeline.get(), d->m_themeBinding);
}

SurfacePipeline* TagWidget::surfacePipeline() const {
    return d->m_pipeline.get();
}

void TagWidget::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize TagWidget::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const auto renderer = tagRenderer();
    TagLayoutOption option;
    initLayoutOption(option);
    return TagStylePainter::sizeHint(*this, option, *renderer);
}

QSize TagWidget::minimumSizeHint() const {
    return sizeHint();
}

QMargins TagWidget::rendererInsets() const {
    const auto renderer = tagRenderer();
    TagLayoutOption option;
    initLayoutOption(option);
    return TagStylePainter::roundedInsets(TagStylePainter::contentInsets(option, *renderer));
}

void TagWidget::applyStyle() {
    d->m_closeButton->setIcon(d->m_style.closeIcon.isNull() ? QIcon(QStringLiteral(":/animatedwidgets/inputs/clear.svg")) : d->m_style.closeIcon);
    d->m_closeButton->setIconSize(d->m_style.closeIconSize);
    d->m_closeButton->setIconHint(d->m_style.iconHint);
    d->m_closeButton->setVisible(d->m_style.closeButtonVisible);
    d->m_closeButton->setContentNormal(d->m_style.content);
    d->m_closeButton->setContentHover(d->m_style.content);
    d->m_closeButton->setContentDisabled(d->m_style.disabledContent);
    d->m_closeButton->setBackgroundHover(QColor(0, 0, 0, 16));
    updateCloseGeometry();
    updateGeometry();
    update();
}

void TagWidget::updateCloseGeometry() {
    const QMargins extra = rendererInsets();
    const QRect inner = WidgetMarginUtils::contentRect(*this).adjusted(
        extra.left(), extra.top(), -extra.right(), -extra.bottom());
    const int inset = d->m_style.contentPadding + d->m_style.borderWidth;
    const int x = layoutDirection() == Qt::LeftToRight ? inner.right() + 1 - inset - d->m_style.closeButtonSize : inner.left() + inset;
    const int y = inner.top() + (inner.height() - d->m_style.closeButtonSize) / 2;
    d->m_closeButton->setGeometry(x, y, d->m_style.closeButtonSize, d->m_style.closeButtonSize);
}

bool TagWidget::event(QEvent* event) {
    const bool handled = QWidget::event(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange
        || event->type() == QEvent::StyleChange || event->type() == QEvent::ContentsRectChange) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
    return handled;
}

void TagWidget::initLayoutOption(TagLayoutOption& option) const {
    option.content = d->contentOptions(*this);
    option.borderWidth = d->m_style.borderWidth;
    option.cornerRadius = d->m_style.cornerRadius;
    option.contentPadding = d->m_style.contentPadding;
    option.closeButtonVisible = d->m_style.closeButtonVisible;
    option.closeButtonSize = d->m_style.closeButtonSize;
}

void TagWidget::initPaintOption(TagPaintOption& option) const {
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.enabled = isEnabled();
    option.surface.backgroundFill = d->m_style.resolvedBackgroundFill();
    option.surface.border = d->m_style.border;
    option.surface.drawBorder = d->m_style.borderWidth > 0;
    option.content.enabled = option.enabled;
    option.content.color = option.enabled ? d->m_style.content : d->m_style.disabledContent;
    option.content.iconHint = d->m_style.iconHint;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

void TagWidget::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !d->m_icon.isNull());
    const auto renderer = tagRenderer();
    TagPaintOption option;
    initLayoutOption(option);
    option.contentInsets = TagStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const TagPaintResources resources{*this, *d->m_pipeline, &d->m_fillCache};
    TagStylePainter::draw(painter, option, *renderer, resources);
}

void TagWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateCloseGeometry();
}

} // namespace animatedwidgets
