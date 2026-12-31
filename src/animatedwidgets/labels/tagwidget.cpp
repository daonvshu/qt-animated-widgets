#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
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
    LayeredOverrideSlot<bool> iconHint;

    void clearAll() {
        background.clear();
        border.clear();
        content.clear();
        disabledContent.clear();
        borderWidth.clear();
        cornerRadius.clear();
        iconHint.clear();
    }
};

} // namespace

struct TagWidget::Private : public IThemeStyleAdapter {
    explicit Private(TagWidget* owner)
        : m_owner(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));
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

    static WidgetThemeSpec buildWidgetSpec() {
        WidgetThemeSpec spec;
        spec.typeChain = QStringList{QStringLiteral("TagWidget"), QStringLiteral("Tag")};
        spec.supportedStates = StateSet(StyleState::Disabled);
        spec.semanticBindings = {
            {StylePropertyNames::backgroundColor(), StylePropertyNames::surfaceColor(),
             StylePropertyNames::backgroundColor(), true},
            {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false},
            {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false},
            {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false},
            {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false},
        };
        return spec;
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(m_style.resolvedBackgroundFill()));
        if (m_style.border.isValid())
            defaults.style.setProperty(StylePropertyNames::borderColor(), m_style.border);
        if (m_style.content.isValid())
            defaults.style.setProperty(StylePropertyNames::textColor(), m_style.content);
        if (m_style.disabledContent.isValid()) {
            defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                            m_style.disabledContent);
        }
        defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(m_style.borderWidth));
        defaults.style.setProperty(StylePropertyNames::cornerRadius(), m_style.cornerRadius);
        defaults.style.setProperty(StylePropertyNames::iconHint(), m_style.iconHint);
        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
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

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override {
        const ThemeApplyContext applyCtx{target, diff, options, errorOut};
        QPointer<TagWidget> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync() || applyCtx.forceRendererRebind()
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            const RendererRef ref = applyCtx.target.renderer.value_or(RendererRef::none());
            if (ref.isRuntimeHandle()) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createTagRenderer(
                    ref, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
            }
            rendererUpdated = true;
        }

        PipelineEffectSync::EffectSyncPlan effectPlan;
        const bool shouldSyncEffects = applyCtx.forceFullSync() || applyCtx.forceEffectsRebind()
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

            m_resolvedStyle = target;
            if (applyCtx.diff.statePlanChanged || applyCtx.diff.replaceStates)
                changes.visualChanged = true;
            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Fill)) {
                const SurfaceFill nextBg = applyCtx.target.backgroundFill();
                if (!ResolvedSurface::fillsEqual(m_style.resolvedBackgroundFill(), nextBg)) {
                    m_style.setBackgroundFillValue(nextBg);
                    m_fillCache.clear();
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Color)) {
                const QColor nextBorder = applyCtx.target.borderColor();
                if (nextBorder.isValid() && m_style.border != nextBorder) {
                    m_style.border = nextBorder;
                    changes.visualChanged = true;
                }
                const QColor nextContent = applyCtx.target.textColor();
                if (nextContent.isValid() && m_style.content != nextContent) {
                    m_style.content = nextContent;
                    changes.visualChanged = true;
                }
                const QColor nextDisabled = applyCtx.target.textColor(StateSet(StyleState::Disabled));
                if (nextDisabled.isValid() && m_style.disabledContent != nextDisabled) {
                    m_style.disabledContent = nextDisabled;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)) {
                if (m_style.iconHint != target.iconHint(false)) {
                    m_style.iconHint = target.iconHint(false);
                    changes.visualChanged = true;
                }
                const int bw = qMax(0, qRound(applyCtx.target.borderWidth({}, qreal(m_style.borderWidth))));
                if (m_style.borderWidth != bw) {
                    m_style.borderWidth = bw;
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
                const int cr = qMax(0, applyCtx.target.cornerRadius(m_style.cornerRadius));
                if (m_style.cornerRadius != cr) {
                    m_style.cornerRadius = cr;
                    changes.visualChanged = true;
                }
            }

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync())) {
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

    TagAppearance m_style;
    ResolvedStyleV2 m_resolvedStyle;
    TagStyleFieldTracker m_fieldTracker;
    SurfaceFillPainter::Cache m_fillCache;
    QString m_text;
    QIcon m_icon;
    HoverIconButton* m_closeButton = nullptr;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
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
    d->m_themeBinding = new ThemeBinding(this, Private::buildWidgetSpec(), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
}

TagWidget::~TagWidget() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void TagWidget::setTagRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            if (renderer)
                overrides.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                overrides.setRenderer(RendererRef::none());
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
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.clear();
    d->m_fieldTracker.clearAll();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<TagWidget> selfGuard(this);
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

void TagWidget::clearBorderWidthOverride() {
    d->m_fieldTracker.borderWidth.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::borderWidth()); },
            true);
    }
}

void TagWidget::clearCornerRadiusOverride() {
    d->m_fieldTracker.cornerRadius.clear();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); },
            true);
    }
}

void TagWidget::clearRendererOverride() {
    const auto previous = tagRenderer();
    d->m_explicitRenderer.clear();
    d->m_renderer.clear();
    if (d->m_themeBinding) {
        if (d->m_themeBinding->editExplicitOverrides(
                [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true)
            == ThemeBinding::SyncOutcome::Destroyed) {
            return;
        }
    }
    if (previous != tagRenderer()) {
        updateCloseGeometry();
        updateGeometry();
        update();
    }
}

SurfaceEffects* TagWidget::effects() const {
    return d->m_effects.get();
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
    d->m_fieldTracker.iconHint.setDirect(enabled);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([enabled](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::iconHint(), enabled);
        }, false);
    }
    if (d->m_style.iconHint == enabled)
        return;
    d->m_style.iconHint = enabled;
    applyStyle();
}

TagAppearance TagWidget::tagStyle() const {
    return d->m_style;
}

void TagWidget::setTagStyle(const TagAppearance& style) {
    const TagAppearance defaults;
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
    ft.iconHint.setFromStyle(style.iconHint, style.iconHint != defaults.iconHint);
    if (const auto eff = ft.iconHint.effective())
        d->m_style.iconHint = *eff;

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

    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            if (const auto eff = ft.iconHint.effective())
                overrides.setProperty(StylePropertyNames::iconHint(), *eff);
            else
                overrides.clearProperty(StylePropertyNames::iconHint());
            if (const auto eff = ft.background.effective())
                overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(*eff));
            else
                overrides.clearProperty(StylePropertyNames::backgroundColor());

            if (const auto eff = ft.border.effective())
                overrides.setProperty(StylePropertyNames::borderColor(), *eff);
            else
                overrides.clearProperty(StylePropertyNames::borderColor());

            if (const auto eff = ft.content.effective())
                overrides.setProperty(StylePropertyNames::textColor(), *eff);
            else
                overrides.clearProperty(StylePropertyNames::textColor());

            if (const auto eff = ft.disabledContent.effective())
                overrides.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), *eff);
            else
                overrides.clearStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor());

            if (const auto eff = ft.borderWidth.effective())
                overrides.setProperty(StylePropertyNames::borderWidth(), qreal(*eff));
            else
                overrides.clearProperty(StylePropertyNames::borderWidth());

            if (const auto eff = ft.cornerRadius.effective())
                overrides.setProperty(StylePropertyNames::cornerRadius(), *eff);
            else
                overrides.clearProperty(StylePropertyNames::cornerRadius());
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::borderColor(), color);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::textColor(), color);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), color);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([clamped](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::borderWidth(), qreal(clamped));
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([clamped](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::cornerRadius(), clamped);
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
    d->m_closeButton->setVisible(d->m_style.closeButtonVisible);
    if (ThemeBinding* binding = ThemeBinding::find(d->m_closeButton)) {
        WidgetStyleData managed;
        managed.setProperty(StylePropertyNames::iconHint(), d->m_style.iconHint);
        managed.setProperty(StylePropertyNames::textColor(), d->m_style.content);
        managed.setStateProperty(StyleState::Hover, StylePropertyNames::textColor(), d->m_style.content);
        managed.setStateProperty(StyleState::Disabled, StylePropertyNames::textColor(), d->m_style.disabledContent);
        managed.setStateProperty(StyleState::Hover, StylePropertyNames::backgroundColor(),
                                 WidgetStyleData::encodeFillColor(QColor(0, 0, 0, 16)));
        binding->setHostManagedProperties(managed, true);
    }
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
    if (!option.enabled) {
        const auto& style = d->m_resolvedStyle;
        if (style.matchedStatesForProperty(StylePropertyNames::backgroundColor(), StyleState::Disabled).contains(StyleState::Disabled))
            option.surface.backgroundFill = style.backgroundFill(StyleState::Disabled);
        if (style.matchedStatesForProperty(StylePropertyNames::borderColor(), StyleState::Disabled).contains(StyleState::Disabled))
            option.surface.border = style.borderColor(StyleState::Disabled);
    }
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
