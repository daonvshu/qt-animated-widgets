#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/switches/internal/switchstylepainter.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>
#include <QShowEvent>
#include <QtMath>

#include <memory>

namespace animatedwidgets {

struct Switch::Private : public IThemeStyleAdapter {
    IconSpin m_iconSpin;

    explicit Private(Switch* owner)
        : m_owner(owner)
        , m_position(owner)
        , m_trackFill(owner)
        , m_thumbFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return owner->currentGeometry().trackRect;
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

    static WidgetThemeSpec buildWidgetSpec() {
        WidgetThemeSpec spec;
        spec.typeChain = QStringList{QStringLiteral("Switch")};
        spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
            | StyleState::Checked | StyleState::Focus | StyleState::Disabled;
        spec.semanticBindings = StyleResolverV2::standardSwitchBindings();
        spec.stateProperties << StylePropertyNames::thumbColor();
        return spec;
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(m_uncheckedTrackFill));
        defaults.style.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_checkedTrackFill));
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_disabledTrackFill));
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_position.duration());
        defaults.style.setProperty(StylePropertyNames::thumbColor(), QVariant::fromValue(m_uncheckedThumbFill));
        defaults.style.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::thumbColor(), QVariant::fromValue(m_checkedThumbFill));
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::thumbColor(), QVariant::fromValue(m_disabledThumbFill));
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
        QPointer<Switch> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync() || applyCtx.forceRendererRebind()
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            const RendererRef ref = applyCtx.target.renderer.value_or(RendererRef::none());
            if (ref.isRuntimeHandle()) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createSwitchRenderer(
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

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Fill)) {
                const SurfaceFill nextNormal = applyCtx.target.backgroundFill();
                if (!ResolvedSurface::fillsEqual(m_uncheckedTrackFill, nextNormal)) {
                    m_uncheckedTrackFill = nextNormal;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
                const SurfaceFill nextChecked = applyCtx.target.backgroundFill(StateSet(StyleState::Checked));
                if (!ResolvedSurface::fillsEqual(m_checkedTrackFill, nextChecked)) {
                    m_checkedTrackFill = nextChecked;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
                const SurfaceFill nextDisabled = applyCtx.target.backgroundFill(StateSet(StyleState::Disabled));
                if (!ResolvedSurface::fillsEqual(m_disabledTrackFill, nextDisabled)) {
                    m_disabledTrackFill = nextDisabled;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }

            m_style = target;
            m_uncheckedThumbFill = target.fill(StylePropertyNames::thumbColor());
            m_checkedThumbFill = target.fill(StylePropertyNames::thumbColor(), StateSet(StyleState::Checked));
            m_disabledThumbFill = target.fill(StylePropertyNames::thumbColor(), StateSet(StyleState::Disabled));
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)) {
                const int bounded = qMax(0, applyCtx.target.animationDuration(m_position.duration()));
                if (m_position.duration() != bounded) {
                    m_position.setDuration(bounded);
                    m_trackFill.setDuration(bounded);
                    m_thumbFill.setDuration(bounded);
                    changes.stateRefreshNeeded = true;
                }
            }

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync())) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->switchRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->switchRenderer()) {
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
            m_owner->updateTargets(applyCtx.immediate() || !m_owner->isVisible() || m_position.duration() <= 0);
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    Switch* m_owner = nullptr;
    SurfaceFill m_uncheckedTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#c8ccd4")));
    SurfaceFill m_checkedTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    SurfaceFill m_disabledTrackFill = SurfaceFill::solid(QColor(QStringLiteral("#e5e7eb")));
    SurfaceFill m_uncheckedThumbFill = SurfaceFill::solid(Qt::white);
    SurfaceFill m_checkedThumbFill = SurfaceFill::solid(Qt::white);
    SurfaceFill m_disabledThumbFill = SurfaceFill::solid(QColor(QStringLiteral("#a8adb7")));
    QSize m_trackSize = QSize(44, 24);
    int m_thumbMargin = 3;
    int m_handleRadius = 0;
    QIcon m_handleIcon;
    bool m_handleIconVisible = true;
    double m_handleIconRotation = 0.0;
    bool m_iconHint = false;
    int m_textSpacing = 8;
    Qt::Alignment m_contentAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    ValueTransition m_position;
    SurfaceFillTransition m_trackFill;
    SurfaceFillTransition m_thumbFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;

    ResolvedStyleV2 m_style;
    StateSet m_lastStates;

    StateSet states() const {
        StateSet current;
        if (m_owner->isChecked())
            current |= StyleState::Checked;
        if (!m_owner->isEnabled())
            return current | StyleState::Disabled;
        if (m_owner->isDown())
            current |= StyleState::Pressed;
        if (m_owner->underMouse())
            current |= StyleState::Hover;
        if (m_owner->hasFocus())
            current |= StyleState::Focus;
        return current;
    }

    static QColor solidFromFill(const SurfaceFill& fill) {
        if (fill.type() != SurfaceFill::Type::Solid)
            return {};
        QColor color = fill.solidColor();
        if (color.isValid() && fill.opacity() < 1.0 - 1e-4)
            color.setAlpha(qBound(0, qRound(color.alpha() * fill.opacity()), 255));
        return color;
    }
};

Switch::Switch(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    setTristate(false);
    setAttribute(Qt::WA_Hover);
    d->m_position.setDuration(300);
    d->m_trackFill.setDuration(300);
    d->m_thumbFill.setDuration(300);
    connect(&d->m_position, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_thumbFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(this, &QCheckBox::toggled, this, [this] { updateTargets(); });
    d->m_themeBinding = new ThemeBinding(this, Private::buildWidgetSpec(), d.get());
    d->m_style = d->m_themeBinding->resolveStyleForCurrentOverrides();
    updateTargets(true);
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
}

Switch::~Switch() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void Switch::setSwitchRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            if (renderer)
                overrides.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                overrides.setRenderer(RendererRef::none());
        });
    }

    const auto previous = switchRenderer();
    d->m_renderer = renderer;
    if (previous != switchRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

Switch::RendererPtr Switch::switchRenderer() const {
    return d->m_renderer ? d->m_renderer : SwitchStylePainter::defaultRenderer();
}

void Switch::resetSwitchRenderer() {
    setSwitchRenderer({});
}

QString Switch::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void Switch::setStyleRole(const QString& role) {
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* Switch::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void Switch::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* Switch::themeBinding() const {
    return d->m_themeBinding;
}

void Switch::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.clear();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<Switch> selfGuard(this);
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

void Switch::clearTrackColorOverride(StateSet states) {
    d->m_themeBinding->editExplicitOverrides([states](WidgetStyleData& overrides) {
        if (states.isEmpty())
            overrides.clearProperty(StylePropertyNames::backgroundColor());
        else
            overrides.clearStateProperty(states, StylePropertyNames::backgroundColor());
    }, true);
}

void Switch::clearThumbColorOverride(StateSet states) {
    d->m_themeBinding->editExplicitOverrides([states](WidgetStyleData& overrides) {
        if (states.isEmpty())
            overrides.clearProperty(StylePropertyNames::thumbColor());
        else
            overrides.clearStateProperty(states, StylePropertyNames::thumbColor());
    }, true);
}

void Switch::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); },
            true);
    }
}

void Switch::clearRendererOverride() {
    const auto previous = switchRenderer();
    d->m_explicitRenderer.clear();
    d->m_renderer.clear();
    if (d->m_themeBinding) {
        if (d->m_themeBinding->editExplicitOverrides(
                [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true)
            == ThemeBinding::SyncOutcome::Destroyed) {
            return;
        }
    }
    if (previous != switchRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

SurfaceEffects* Switch::effects() const {
    return d->m_effects.get();
}

double Switch::handleIconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void Switch::setHandleIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool Switch::handleIconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void Switch::setHandleIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_handleIconVisible && !d->m_handleIcon.isNull());
}

QString Switch::uncheckedTrackColor() const {
    return d->m_uncheckedTrackFill.toCssString();
}

void Switch::setUncheckedTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setUncheckedTrackFill(fill);
}

void Switch::setUncheckedTrackColor(const QColor& color) {
    setUncheckedTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::uncheckedTrackFill() const {
    return d->m_uncheckedTrackFill;
}

void Switch::setUncheckedTrackFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        }, true);
    }
}

QString Switch::checkedTrackColor() const {
    return d->m_checkedTrackFill.toCssString();
}

void Switch::setCheckedTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setCheckedTrackFill(fill);
}

void Switch::setCheckedTrackColor(const QColor& color) {
    setCheckedTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::checkedTrackFill() const {
    return d->m_checkedTrackFill;
}

void Switch::setCheckedTrackFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::backgroundColor(),
                                       QVariant::fromValue(fill));
        }, true);
    }
}

QString Switch::disabledTrackColor() const {
    return d->m_disabledTrackFill.toCssString();
}

void Switch::setDisabledTrackColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setDisabledTrackFill(fill);
}

void Switch::setDisabledTrackColor(const QColor& color) {
    setDisabledTrackFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::disabledTrackFill() const {
    return d->m_disabledTrackFill;
}

void Switch::setDisabledTrackFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                       QVariant::fromValue(fill));
        }, true);
    }
}

QString Switch::uncheckedThumbColor() const {
    return d->m_uncheckedThumbFill.toCssString();
}

void Switch::setUncheckedThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setUncheckedThumbFill(fill);
}

void Switch::setUncheckedThumbColor(const QColor& color) {
    setUncheckedThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::uncheckedThumbFill() const {
    return d->m_uncheckedThumbFill;
}

void Switch::setUncheckedThumbFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::thumbColor(), QVariant::fromValue(fill));
        }, true);
    }
}

QString Switch::checkedThumbColor() const {
    return d->m_checkedThumbFill.toCssString();
}

void Switch::setCheckedThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setCheckedThumbFill(fill);
}

void Switch::setCheckedThumbColor(const QColor& color) {
    setCheckedThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::checkedThumbFill() const {
    return d->m_checkedThumbFill;
}

void Switch::setCheckedThumbFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::thumbColor(), QVariant::fromValue(fill));
        }, true);
    }
}

QString Switch::disabledThumbColor() const {
    return d->m_disabledThumbFill.toCssString();
}

void Switch::setDisabledThumbColor(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setDisabledThumbFill(fill);
}

void Switch::setDisabledThumbColor(const QColor& color) {
    setDisabledThumbFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill Switch::disabledThumbFill() const {
    return d->m_disabledThumbFill;
}

void Switch::setDisabledThumbFill(const SurfaceFill& fill) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([&](WidgetStyleData& overrides) {
            overrides.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::thumbColor(), QVariant::fromValue(fill));
        }, true);
    }
}

QSize Switch::trackSize() const {
    return d->m_trackSize;
}

void Switch::setTrackSize(const QSize& size) {
    const int height = qMax(2, size.height());
    d->m_trackSize = QSize(qMax(height, size.width()), height);
    if (d->m_pipeline->isGlassEnabled())
        PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    updateGeometry();
    update();
}

int Switch::thumbMargin() const {
    return d->m_thumbMargin;
}

void Switch::setThumbMargin(int margin) {
    d->m_thumbMargin = qMax(0, margin);
    update();
}

int Switch::handleRadius() const {
    return d->m_handleRadius > 0 ? d->m_handleRadius : qMax(1, (d->m_trackSize.height() - 2 * d->m_thumbMargin) / 2);
}

void Switch::setHandleRadius(int radius) {
    d->m_handleRadius = qMax(0, radius);
    update();
}

QIcon Switch::handleIcon() const {
    return d->m_handleIcon;
}

void Switch::setHandleIcon(const QIcon& icon) {
    d->m_handleIcon = icon;
    update();
}

bool Switch::handleIconVisible() const {
    return d->m_handleIconVisible;
}

void Switch::setHandleIconVisible(bool visible) {
    if (d->m_handleIconVisible == visible)
        return;
    d->m_handleIconVisible = visible;
    update();
}

double Switch::handleIconRotation() const {
    return d->m_handleIconRotation;
}

void Switch::setHandleIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_handleIconRotation == degrees)
        return;
    d->m_handleIconRotation = degrees;
    update();
}

bool Switch::iconHint() const {
    return d->m_iconHint;
}

void Switch::setIconHint(bool enabled) {
    if (d->m_iconHint == enabled)
        return;
    d->m_iconHint = enabled;
    update();
}

int Switch::textSpacing() const {
    return d->m_textSpacing;
}

void Switch::setTextSpacing(int spacing) {
    d->m_textSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

int Switch::animationDuration() const {
    return d->m_position.duration();
}

void Switch::setAnimationDuration(int duration) {
    const int bounded = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides([bounded](WidgetStyleData& overrides) {
            overrides.setProperty(StylePropertyNames::animationDuration(), bounded);
        });
    }
    d->m_position.setDuration(bounded);
    d->m_trackFill.setDuration(bounded);
    d->m_thumbFill.setDuration(bounded);
    if (bounded <= 0)
        updateTargets(true);
}

Qt::Alignment Switch::contentAlignment() const {
    return d->m_contentAlignment;
}

void Switch::setContentAlignment(Qt::Alignment alignment) {
    if (d->m_contentAlignment == alignment)
        return;
    d->m_contentAlignment = alignment;
    if (d->m_pipeline->isGlassEnabled())
        PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
    update();
}

QSize Switch::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const auto renderer = switchRenderer();
    SwitchLayoutOption option;
    initLayoutOption(option);
    return SwitchStylePainter::sizeHint(*this, option, *renderer);
}

void Switch::updateTargets(bool immediate) {
    const bool instant = immediate || !isVisible();
    const qreal dpr = devicePixelRatioF();
    d->m_position.setTarget(isChecked() ? 1.0 : 0.0, instant);
    d->m_lastStates = d->states();
    d->m_trackFill.setTarget(d->m_style.backgroundFill(d->m_lastStates),
                             instant, QSizeF(d->m_trackSize), dpr);
    const int thumbDiam = qMax(2, 2 * handleRadius());
    d->m_thumbFill.setTarget(d->m_style.fill(StylePropertyNames::thumbColor(), d->m_lastStates),
                             instant, QSizeF(thumbDiam, thumbDiam), dpr);
}

SwitchGeometry Switch::currentGeometry() const {
    const auto renderer = switchRenderer();
    SwitchPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SwitchStylePainter::contentInsets(option, *renderer);
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.position = animatedPosition();
    return SwitchStylePainter::layout(option);
}

bool Switch::hitButton(const QPoint& pos) const {
    const QRectF hitArea = currentGeometry().contentRect;
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void Switch::initLayoutOption(SwitchLayoutOption& option) const {
    option.trackSize = d->m_trackSize;
    option.thumbMargin = d->m_thumbMargin;
    option.handleRadius = handleRadius();
    option.textSpacing = d->m_textSpacing;
    option.text = text();
    option.font = font();
    option.alignment = d->m_contentAlignment;
    option.direction = layoutDirection();
}

void Switch::initPaintOption(SwitchPaintOption& option) const {
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    option.enabled = isEnabled();
    option.checked = isChecked();
    option.focused = hasFocus();
    option.textColor = d->m_style.textColor(d->m_lastStates);
    option.position = animatedPosition();
    option.handle.icon = d->m_handleIcon;
    option.handle.iconVisible = d->m_handleIconVisible;
    option.handle.iconHint = d->m_iconHint;
    option.handle.iconRotation = d->m_iconSpin.angle(d->m_handleIconRotation);
    option.handle.tintColor = animatedThumbColor();
}

void Switch::paintEvent(QPaintEvent*) {
    if (d->m_lastStates != d->states())
        updateTargets();
    d->m_iconSpin.setIconVisible(d->m_handleIconVisible && !d->m_handleIcon.isNull());
    const auto renderer = switchRenderer();
    SwitchPaintOption option;
    initLayoutOption(option);
    option.contentInsets = SwitchStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const SwitchPaintResources resources{*this, *d->m_pipeline, d->m_trackFill, d->m_thumbFill};
    SwitchStylePainter::draw(painter, option, *renderer, resources);
}

QColor Switch::animatedTrackColor() const {
    return Private::solidFromFill(d->m_trackFill.currentFill());
}

QColor Switch::animatedThumbColor() const {
    return Private::solidFromFill(d->m_thumbFill.currentFill());
}

qreal Switch::animatedPosition() const {
    return qBound(qreal(0), d->m_position.current().toReal(), qreal(1));
}

void Switch::changeEvent(QEvent* event) {
    QCheckBox::changeEvent(event);
    switch (event->type()) {
        case QEvent::EnabledChange:
            updateTargets(true);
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

void Switch::showEvent(QShowEvent* event) {
    QCheckBox::showEvent(event);
    updateTargets(true);
}

void Switch::checkStateSet() {
    QCheckBox::checkStateSet();
    updateTargets(!isVisible());
}

void Switch::nextCheckState() {
    setChecked(!isChecked());
}

} // namespace animatedwidgets
