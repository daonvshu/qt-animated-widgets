#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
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

namespace {

bool extractFillFromExtra(const QVariant& value, SurfaceFill* out) {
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

} // namespace

struct Switch::Private : public IThemeStyleAdapter {
    IconSpin m_iconSpin;

    explicit Private(Switch* owner)
        : m_owner(owner)
        , m_position(owner)
        , m_trackFill(owner)
        , m_thumbFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return owner->currentGeometry().trackRect;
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
        defaults.surface.background.normal = m_uncheckedTrackFill;
        defaults.surface.background.checked = m_checkedTrackFill;
        defaults.surface.background.disabled = m_disabledTrackFill;
        defaults.surface.animationDuration = m_position.duration();
        defaults.extras.insert(QStringLiteral("thumbNormal"), QVariant::fromValue(m_uncheckedThumbFill));
        defaults.extras.insert(QStringLiteral("thumbChecked"), QVariant::fromValue(m_checkedThumbFill));
        defaults.extras.insert(QStringLiteral("thumbDisabled"), QVariant::fromValue(m_disabledThumbFill));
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
        QPointer<Switch> ownerGuard(m_owner);

        bool rendererUpdated = false;
        RendererPtr nextRenderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Renderer)) {
            if (applyCtx.target.renderer.runtimeIdentity != 0) {
                nextRenderer = m_explicitRenderer;
            } else {
                bool ok = false;
                nextRenderer = activeThemeContext().rendererRegistry().createSwitchRenderer(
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
                if (!ResolvedSurface::fillsEqual(m_uncheckedTrackFill, applyCtx.target.surface.background.normal)) {
                    m_uncheckedTrackFill = applyCtx.target.surface.background.normal;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.checked.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_checkedTrackFill, applyCtx.target.surface.background.checked)) {
                    m_checkedTrackFill = applyCtx.target.surface.background.checked;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }
            if (applyCtx.forceFullSync || applyCtx.diff.background.disabled.has_value()) {
                if (!ResolvedSurface::fillsEqual(m_disabledTrackFill, applyCtx.target.surface.background.disabled)) {
                    m_disabledTrackFill = applyCtx.target.surface.background.disabled;
                    changes.stateRefreshNeeded = true;
                    changes.visualChanged = true;
                }
            }

            const auto applyExtraFill = [&](const QString& key, SurfaceFill& dest) {
                if (!applyCtx.forceFullSync && !applyCtx.diff.updatedExtras.contains(key)
                    && !applyCtx.diff.removedExtras.contains(key)) {
                    return;
                }
                const auto it = applyCtx.target.extras.constFind(key);
                if (it != applyCtx.target.extras.cend()) {
                    SurfaceFill parsed;
                    if (extractFillFromExtra(it.value(), &parsed) && !ResolvedSurface::fillsEqual(dest, parsed)) {
                        dest = parsed;
                        changes.stateRefreshNeeded = true;
                        changes.visualChanged = true;
                    }
                }
            };
            applyExtraFill(QStringLiteral("thumbNormal"), m_uncheckedThumbFill);
            applyExtraFill(QStringLiteral("thumbChecked"), m_checkedThumbFill);
            applyExtraFill(QStringLiteral("thumbDisabled"), m_disabledThumbFill);

            if (applyCtx.forceFullSync || applyCtx.diff.animationDuration.has_value()) {
                const int bounded = qMax(0, applyCtx.target.surface.animationDuration);
                if (m_position.duration() != bounded) {
                    m_position.setDuration(bounded);
                    m_trackFill.setDuration(bounded);
                    m_thumbFill.setDuration(bounded);
                    changes.stateRefreshNeeded = true;
                }
            }

            if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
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
            m_owner->updateTargets(applyCtx.immediate || !m_owner->isVisible() || m_position.duration() <= 0);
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
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;

    SurfaceFill resolveTrackFill(bool enabled, bool checked) const {
        const SurfaceFill base = checked
            ? (!m_checkedTrackFill.isEmpty() ? m_checkedTrackFill
                                             : (!m_uncheckedTrackFill.isEmpty() ? m_uncheckedTrackFill.adjusted(115) : SurfaceFill::none()))
            : m_uncheckedTrackFill;
        if (!enabled) {
            if (!m_disabledTrackFill.isEmpty())
                return m_disabledTrackFill;
            return !base.isEmpty() ? base.adjusted(100, 0.45) : SurfaceFill::none();
        }
        return base;
    }

    SurfaceFill resolveThumbFill(bool enabled, bool checked) const {
        const SurfaceFill& base = checked
            ? (!m_checkedThumbFill.isEmpty() ? m_checkedThumbFill : m_uncheckedThumbFill)
            : m_uncheckedThumbFill;
        if (!enabled) {
            if (!m_disabledThumbFill.isEmpty())
                return m_disabledThumbFill;
            return !base.isEmpty() ? base.adjusted(100, 0.45) : SurfaceFill::none();
        }
        return base;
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
    d->m_position.setDuration(300);
    d->m_trackFill.setDuration(300);
    d->m_thumbFill.setDuration(300);
    connect(&d->m_position, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_thumbFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(this, &QCheckBox::toggled, this, [this] { updateTargets(); });
    updateTargets(true);
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("switch")), d.get());
}

Switch::~Switch() {
    delete d->m_themeBinding;
    d->m_themeBinding = nullptr;
}

void Switch::setSwitchRenderer(const RendererPtr& renderer) {
    d->m_explicitRenderer = renderer;
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            if (renderer)
                patch.setRenderer(RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
            else
                patch.setRenderer(RendererSpec::defaultRenderer());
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
    d->m_explicitRenderer.clear();
    d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    if (d->m_themeBinding)
        d->m_themeBinding->resetExplicitOverrides();
}

void Switch::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::inherit();
        });
        d->m_themeBinding->syncNow(true);
    }
}

void Switch::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([](StyleRulePatch& patch) {
            patch.glass() = GlassPatch{};
        });
        d->m_themeBinding->syncNow(true);
    }
}

void Switch::clearRendererOverride() {
    const auto previous = switchRenderer();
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
    if (previous != switchRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

void Switch::resetEffectOverrides(const QString& effectId) {
    if (d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId) && d->m_themeBinding)
        d->m_themeBinding->syncNow(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.normal = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_uncheckedTrackFill == fill)
        return;
    d->m_uncheckedTrackFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.checked = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_checkedTrackFill == fill)
        return;
    d->m_checkedTrackFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.surface().background.disabled = StylePatchValue<SurfaceFill>::set(fill);
        });
    }
    if (d->m_disabledTrackFill == fill)
        return;
    d->m_disabledTrackFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("thumbNormal"), QVariant::fromValue(fill));
        });
    }
    if (d->m_uncheckedThumbFill == fill)
        return;
    d->m_uncheckedThumbFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("thumbChecked"), QVariant::fromValue(fill));
        });
    }
    if (d->m_checkedThumbFill == fill)
        return;
    d->m_checkedThumbFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.setExtraValue(QStringLiteral("thumbDisabled"), QVariant::fromValue(fill));
        });
    }
    if (d->m_disabledThumbFill == fill)
        return;
    d->m_disabledThumbFill = fill;
    updateTargets(true);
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
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([bounded](StyleRulePatch& patch) {
            patch.surface().animationDuration = StylePatchValue<int>::set(bounded);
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

GlassStyle Switch::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void Switch::setGlassStyle(const GlassStyle& style) {
    const ResolvedGlass clamped = PipelineEffectSync::sanitizedResolvedGlass(style);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass() = GlassPatch::replace(clamped);
        });
    }
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool Switch::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void Switch::setGlassEnabled(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().enabled = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassEnabledOverride(d->m_pipeline.get(), d->m_themeBinding, enabled);
}

double Switch::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void Switch::setGlassBlurRadius(double radius) {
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

double Switch::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void Switch::setGlassDownsampleRatio(double ratio) {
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

QColor Switch::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void Switch::setGlassTint(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().tint = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.tint,
        [&] { PipelineGlassUtils::setTint(d->m_pipeline.get(), color); });
}

double Switch::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void Switch::setGlassSaturation(double saturation) {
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

double Switch::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void Switch::setGlassBrightness(double brightness) {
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

double Switch::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void Switch::setGlassHue(double degrees) {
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

bool Switch::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void Switch::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([enabled](StyleRulePatch& patch) {
            patch.glass().edgeHighlight = StylePatchValue<bool>::set(enabled);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, enabled == GlassStyle{}.edgeHighlight,
        [&] { PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled); });
}

QColor Switch::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void Switch::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([&](StyleRulePatch& patch) {
            patch.glass().edgeHighlightColor = StylePatchValue<QColor>::set(color);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, color == GlassStyle{}.edgeHighlightColor,
        [&] { PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color); });
}

bool Switch::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void Switch::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides([realtime](StyleRulePatch& patch) {
            patch.glass().realtime = StylePatchValue<bool>::set(realtime);
        });
    }
    PipelineEffectSync::applyGlassFieldOverride(
        d->m_pipeline.get(), d->m_themeBinding, realtime == GlassStyle{}.realtime,
        [&] { PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime); });
}

GlassSurface* Switch::glassSurface() const {
    return PipelineEffectSync::ensureGlassInitialized(d->m_pipeline.get(), d->m_themeBinding);
}

SurfacePipeline* Switch::surfacePipeline() const {
    return d->m_pipeline.get();
}

void Switch::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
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
    d->m_trackFill.setTarget(d->resolveTrackFill(isEnabled(), isChecked()),
                             instant, QSizeF(d->m_trackSize), dpr);
    const int thumbDiam = qMax(2, 2 * handleRadius());
    d->m_thumbFill.setTarget(d->resolveThumbFill(isEnabled(), isChecked()),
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
    option.position = animatedPosition();
    option.handle.icon = d->m_handleIcon;
    option.handle.iconVisible = d->m_handleIconVisible;
    option.handle.iconHint = d->m_iconHint;
    option.handle.iconRotation = d->m_iconSpin.angle(d->m_handleIconRotation);
    option.handle.tintColor = animatedThumbColor();
}

void Switch::paintEvent(QPaintEvent*) {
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
