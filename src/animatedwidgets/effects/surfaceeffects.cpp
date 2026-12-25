#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"

#include <QMetaObject>
#include <QMetaProperty>
#include <QPointer>
#include <QSet>
#include <QWidget>

#include <utility>

namespace animatedwidgets {

namespace {

class GlassPatchApplyUtils final {
public:
    static StylePatchValue<qreal> clampPatchReal(const StylePatchValue<qreal>& source,
                                                 qreal (*clampFn)(double)) {
        if (source.isSet() && source.value().isFixed())
            return StylePatchValue<qreal>::set(clampFn(source.value().value()));
        return source;
    }

    static GlassPatch sanitizePatch(const GlassPatch& patch) {
        GlassPatch out = patch;
        out.blurRadius = clampPatchReal(patch.blurRadius, &PipelineEffectSync::clampGlassBlurRadius);
        out.downsampleRatio = clampPatchReal(patch.downsampleRatio, &PipelineEffectSync::clampGlassDownsampleRatio);
        out.saturation = clampPatchReal(patch.saturation, &PipelineEffectSync::clampGlassSaturation);
        out.brightness = clampPatchReal(patch.brightness, &PipelineEffectSync::clampGlassBrightness);
        out.hueDegrees = clampPatchReal(patch.hueDegrees, &PipelineEffectSync::clampGlassHueDegrees);
        return out;
    }

    static bool hasAnyClear(const GlassPatch& patch) {
        return patch.enabled.isClear() || patch.blurRadius.isClear() || patch.downsampleRatio.isClear()
            || patch.tint.isClear() || patch.saturation.isClear() || patch.brightness.isClear()
            || patch.hueDegrees.isClear() || patch.edgeHighlight.isClear()
            || patch.edgeHighlightColor.isClear() || patch.realtime.isClear();
    }

    static bool hasAnyTokenRef(const GlassPatch& patch) {
        const auto isToken = [](const auto& field) {
            return field.isSet() && field.value().isToken();
        };
        return isToken(patch.enabled) || isToken(patch.blurRadius) || isToken(patch.downsampleRatio)
            || isToken(patch.tint) || isToken(patch.saturation) || isToken(patch.brightness)
            || isToken(patch.hueDegrees) || isToken(patch.edgeHighlight)
            || isToken(patch.edgeHighlightColor) || isToken(patch.realtime);
    }

    static bool setsEnabledTrue(const GlassPatch& patch) {
        return patch.enabled.isSet() && patch.enabled.value().isFixed() && patch.enabled.value().value();
    }

    static bool matchesDefaultFixedGlass(const GlassPatch& patch) {
        const GlassStyle def;
        const auto matchesBool = [](const StylePatchValue<bool>& v, bool defVal) {
            if (!v.isSet() || !v.value().isFixed())
                return true;
            return v.value().value() == defVal;
        };
        const auto matchesReal = [](const StylePatchValue<qreal>& v, qreal defVal) {
            if (!v.isSet() || !v.value().isFixed())
                return true;
            return qFuzzyCompare(v.value().value() + 1.0, defVal + 1.0);
        };
        const auto matchesColor = [](const StylePatchValue<QColor>& v, const QColor& defVal) {
            if (!v.isSet() || !v.value().isFixed())
                return true;
            return v.value().value() == defVal;
        };
        return matchesBool(patch.enabled, def.enabled)
            && matchesReal(patch.blurRadius, def.blurRadius)
            && matchesReal(patch.downsampleRatio, def.downsampleRatio)
            && matchesColor(patch.tint, def.tint)
            && matchesReal(patch.saturation, def.saturation)
            && matchesReal(patch.brightness, def.brightness)
            && matchesReal(patch.hueDegrees, def.hueDegrees)
            && matchesBool(patch.edgeHighlight, def.edgeHighlight)
            && matchesColor(patch.edgeHighlightColor, def.edgeHighlightColor)
            && matchesBool(patch.realtime, def.realtime);
    }

    static GlassStyle mergePatchIntoStyle(GlassStyle style, const GlassPatch& patch) {
        const GlassStyle def;
        const auto applyBool = [](bool& target, const StylePatchValue<bool>& v, bool defVal) {
            if (v.isClear())
                target = defVal;
            else if (v.isSet() && v.value().isFixed())
                target = v.value().value();
        };
        const auto applyReal = [](qreal& target, const StylePatchValue<qreal>& v, qreal defVal) {
            if (v.isClear())
                target = defVal;
            else if (v.isSet() && v.value().isFixed())
                target = v.value().value();
        };
        const auto applyColor = [](QColor& target, const StylePatchValue<QColor>& v, const QColor& defVal) {
            if (v.isClear())
                target = defVal;
            else if (v.isSet() && v.value().isFixed())
                target = v.value().value();
        };

        applyBool(style.enabled, patch.enabled, def.enabled);
        applyReal(style.blurRadius, patch.blurRadius, def.blurRadius);
        applyReal(style.downsampleRatio, patch.downsampleRatio, def.downsampleRatio);
        applyColor(style.tint, patch.tint, def.tint);
        applyReal(style.saturation, patch.saturation, def.saturation);
        applyReal(style.brightness, patch.brightness, def.brightness);
        applyReal(style.hueDegrees, patch.hueDegrees, def.hueDegrees);
        applyBool(style.edgeHighlight, patch.edgeHighlight, def.edgeHighlight);
        applyColor(style.edgeHighlightColor, patch.edgeHighlightColor, def.edgeHighlightColor);
        applyBool(style.realtime, patch.realtime, def.realtime);
        return style;
    }

    static GlassPatch diffStyles(const GlassStyle& before, const GlassStyle& after) {
        GlassPatch patch;
        if (before.enabled != after.enabled)
            patch.enabled = after.enabled;
        if (!qFuzzyCompare(before.blurRadius + 1.0, after.blurRadius + 1.0))
            patch.blurRadius = after.blurRadius;
        if (!qFuzzyCompare(before.downsampleRatio + 1.0, after.downsampleRatio + 1.0))
            patch.downsampleRatio = after.downsampleRatio;
        if (before.tint != after.tint)
            patch.tint = after.tint;
        if (!qFuzzyCompare(before.saturation + 1.0, after.saturation + 1.0))
            patch.saturation = after.saturation;
        if (!qFuzzyCompare(before.brightness + 1.0, after.brightness + 1.0))
            patch.brightness = after.brightness;
        if (!qFuzzyCompare(before.hueDegrees + 1.0, after.hueDegrees + 1.0))
            patch.hueDegrees = after.hueDegrees;
        if (before.edgeHighlight != after.edgeHighlight)
            patch.edgeHighlight = after.edgeHighlight;
        if (before.edgeHighlightColor != after.edgeHighlightColor)
            patch.edgeHighlightColor = after.edgeHighlightColor;
        if (before.realtime != after.realtime)
            patch.realtime = after.realtime;
        return patch;
    }
};

} // namespace

struct SurfaceEffects::Private {
    explicit Private(SurfaceEffects* owner, SurfacePipeline* pipeline)
        : m_owner(owner)
        , m_pipeline(pipeline)
    {
    }

    PipelineEffectSync& effectSync() {
        if (m_effectSync)
            return *m_effectSync;
        if (!m_ownedEffectSync)
            m_ownedEffectSync = std::make_unique<PipelineEffectSync>();
        return *m_ownedEffectSync;
    }

    const PipelineEffectSync* existingEffectSync() const {
        return m_effectSync ? m_effectSync : m_ownedEffectSync.get();
    }

    const EffectRegistry& effectRegistry() const {
        if (m_effectRegistry)
            return m_effectRegistry();
        ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
            ? m_themeBinding->context()
            : &ThemeContext::defaultContext();
        return ctx->effectRegistry();
    }

    bool isProtected(const QString& id) const {
        return !id.isEmpty() && m_protectedEffectIds.contains(id);
    }

    void notifyGlassChanged() {
        QPointer<SurfaceEffects> selfGuard(m_owner);
        if (m_onGlassChanged) {
            m_onGlassChanged();
            if (!selfGuard)
                return;
        }
        emit m_owner->glassChanged();
    }

    SurfaceEffects* m_owner = nullptr;
    QPointer<SurfacePipeline> m_pipeline;
    QPointer<ThemeBinding> m_themeBinding;
    PipelineEffectSync* m_effectSync = nullptr;
    std::unique_ptr<PipelineEffectSync> m_ownedEffectSync;
    std::function<const EffectRegistry&()> m_effectRegistry;
    std::function<void()> m_onGlassChanged;
    QSet<QString> m_protectedEffectIds;
    bool m_glassSupported = true;
};

SurfaceEffects::SurfaceEffects(SurfacePipeline* pipeline, QObject* parent)
    : QObject(parent ? parent : pipeline)
    , d(new Private(this, pipeline))
{
    if (pipeline) {
        connect(pipeline, &SurfacePipeline::effectsChanged, this, &SurfaceEffects::effectsChanged);
        connect(pipeline, &SurfacePipeline::updated, this, &SurfaceEffects::updated);
    }
}

SurfaceEffects::~SurfaceEffects() = default;

VisualEffect* SurfaceEffects::add(std::unique_ptr<VisualEffect> effect) {
    if (!d->m_pipeline || !effect)
        return nullptr;
    if (d->isProtected(effect->effectId()))
        return nullptr;
    return d->m_pipeline->addEffect(std::move(effect));
}

bool SurfaceEffects::remove(const QString& id) {
    if (!d->m_pipeline || d->isProtected(id))
        return false;
    return d->m_pipeline->removeEffect(id);
}

void SurfaceEffects::clear() {
    if (!d->m_pipeline)
        return;
    if (d->m_protectedEffectIds.isEmpty()) {
        d->m_pipeline->clearEffects();
        return;
    }

    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    SurfacePipeline::BatchGuard batch(d->m_pipeline);
    QStringList idsToRemove;
    const QVector<VisualEffect*> current = d->m_pipeline->effects();
    idsToRemove.reserve(current.size());
    for (VisualEffect* eff : current) {
        if (!eff)
            continue;
        const QString id = eff->effectId();
        if (!d->isProtected(id))
            idsToRemove.append(id);
    }
    for (const QString& id : idsToRemove) {
        if (!pipelineGuard)
            return;
        d->m_pipeline->removeEffect(id);
    }
}

VisualEffect* SurfaceEffects::effect(const QString& id) const {
    return d->m_pipeline ? d->m_pipeline->effect(id) : nullptr;
}

bool SurfaceEffects::has(const QString& id) const {
    return effect(id) != nullptr;
}

QVector<VisualEffect*> SurfaceEffects::all() const {
    return d->m_pipeline ? d->m_pipeline->effects() : QVector<VisualEffect*>{};
}

bool SurfaceEffects::hasActive() const {
    return d->m_pipeline && d->m_pipeline->hasActiveEffects();
}

bool SurfaceEffects::isEnabled(const QString& id) const {
    if (!d->m_pipeline)
        return false;
    if (const PipelineEffectSync* sync = d->existingEffectSync())
        return sync->isEffectEnabled(d->m_pipeline, id);
    const VisualEffect* existing = d->m_pipeline->effect(id);
    return existing && existing->isEnabled();
}

void SurfaceEffects::setEnabled(const QString& id, bool enabled) {
    if (!d->m_pipeline || id.isEmpty() || d->isProtected(id))
        return;

    PipelineEffectSync& sync = d->effectSync();
    if (enabled && d->m_pipeline->isThemeEffectSuppressed(id))
        return;

    if (enabled && !d->m_pipeline->effect(id)
        && d->m_themeBinding && !d->m_themeBinding->isApplying()
        && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty())) {
        QPointer<SurfaceEffects> selfGuard(this);
        const std::optional<bool> previousEnabled = sync.enabledOverride(id);
        sync.recordEnabledOverride(id, true);
        d->m_themeBinding->markEffectsDirty();
        const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
        if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard)
            return;
        if (outcome == ThemeBinding::SyncOutcome::Failed) {
            sync.restoreEnabledOverride(id, previousEnabled);
            return;
        }
        if (!d->m_pipeline || d->m_pipeline->effect(id) || (d->m_themeBinding && d->m_themeBinding->hasAppliedStyle()))
            return;
    }

    sync.setEnabledOverride(d->m_pipeline, id, enabled, d->effectRegistry());
}

QVariant SurfaceEffects::property(const QString& id, const QString& propertyName,
                                  const QVariant& defaultValue) const {
    if (!d->m_pipeline || id.isEmpty() || propertyName.isEmpty())
        return defaultValue;
    if (const PipelineEffectSync* sync = d->existingEffectSync())
        return sync->propertyValue(d->m_pipeline, id, propertyName, defaultValue);
    if (const VisualEffect* existing = d->m_pipeline->effect(id)) {
        const QMetaObject* meta = existing->metaObject();
        const int idx = meta->indexOfProperty(propertyName.toLatin1().constData());
        if (idx >= VisualEffect::staticMetaObject.propertyCount())
            return meta->property(idx).read(existing);
    }
    return defaultValue;
}

bool SurfaceEffects::setProperty(const QString& id, const QString& propertyName, const QVariant& value) {
    if (!d->m_pipeline || id.isEmpty() || propertyName.isEmpty() || d->isProtected(id))
        return false;
    return d->effectSync().setPropertyOverride(d->m_pipeline, id, propertyName, value, d->effectRegistry());
}

bool SurfaceEffects::isThemeManaged(const QString& id) const {
    return d->m_pipeline && d->m_pipeline->isThemeManagedEffect(id);
}

bool SurfaceEffects::takeOwnership(const QString& id) {
    if (!d->m_pipeline || d->isProtected(id))
        return false;
    return d->m_pipeline->takeEffectOwnership(id);
}

void SurfaceEffects::suppress(const QString& id) {
    if (!d->m_pipeline || d->isProtected(id))
        return;
    d->m_pipeline->suppressThemeEffect(id);
}

void SurfaceEffects::unsuppress(const QString& id) {
    if (!d->m_pipeline || d->isProtected(id))
        return;
    d->m_pipeline->unsuppressThemeEffect(id);
}

bool SurfaceEffects::isSuppressed(const QString& id) const {
    return d->m_pipeline && d->m_pipeline->isThemeEffectSuppressed(id);
}

void SurfaceEffects::resetOverride(const QString& id) {
    if (!d->m_pipeline || id.isEmpty())
        return;

    const bool cleared = d->effectSync().resetEffectOverrides(d->m_pipeline, id);
    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    if (d->m_themeBinding && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            d->m_themeBinding->markEffectsDirty();
        if (d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->syncNow(true);
            return;
        }
        if (d->m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard || !pipelineGuard)
                return;
            if (d->m_themeBinding && d->m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && pipelineGuard && d->m_pipeline->isThemeManagedEffect(id))
        d->m_pipeline->removeThemeManagedEffect(id);
}

void SurfaceEffects::resetOverrides() {
    if (!d->m_pipeline)
        return;

    const bool cleared = d->effectSync().resetAllOverrides(d->m_pipeline);
    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    if (d->m_themeBinding && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            d->m_themeBinding->markEffectsDirty();
        if (d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->syncNow(true);
            return;
        }
        if (d->m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard || !pipelineGuard)
                return;
            if (d->m_themeBinding && d->m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && pipelineGuard)
        d->m_pipeline->clearThemeManagedEffects();
}

bool SurfaceEffects::isGlassSupported() const {
    return d->m_glassSupported && d->m_pipeline != nullptr;
}

bool SurfaceEffects::hasGlass() const {
    return d->m_glassSupported && d->m_pipeline && d->m_pipeline->hasGlass();
}

bool SurfaceEffects::isGlassEnabled() const {
    return d->m_glassSupported && d->m_pipeline && d->m_pipeline->isGlassEnabled();
}

void SurfaceEffects::setGlassEnabled(bool enabled) {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;

    GlassPatch patch;
    patch.enabled = enabled;
    setGlass(patch);
}

GlassStyle SurfaceEffects::glassStyle() const {
    if (!d->m_glassSupported || !d->m_pipeline)
        return {};
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->glassStyle() : GlassStyle{};
}

void SurfaceEffects::setGlass(const GlassStyle& style) {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;

    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    const GlassStyle previousStyle = glassStyle();

    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const ResolvedGlass sanitized = PipelineEffectSync::sanitizedResolvedGlass(style);
        d->m_themeBinding->editExplicitOverrides(
            [sanitized](StyleRulePatch& patch) { patch.glass() = GlassPatch::replace(sanitized); }, false);
        if (!selfGuard || !pipelineGuard)
            return;
    }

    if (!d->m_pipeline->hasGlass() && style == GlassStyle{})
        return;

    if (GlassSurface* glass = d->m_pipeline->glass(true)) {
        glass->setGlassStyle(style);
        if (!selfGuard || !pipelineGuard)
            return;
    }

    if (glassStyle() != previousStyle || style.enabled)
        d->notifyGlassChanged();
}

void SurfaceEffects::setGlass(const GlassPatch& patch) {
    if (!d->m_glassSupported || !d->m_pipeline || patch.isEmpty())
        return;

    const GlassPatch sanitized = GlassPatchApplyUtils::sanitizePatch(patch);
    const bool enablingFromNone = GlassPatchApplyUtils::setsEnabledTrue(sanitized) && !d->m_pipeline->hasGlass();
    const bool hasClear = GlassPatchApplyUtils::hasAnyClear(sanitized);
    const bool hasTokenRef = GlassPatchApplyUtils::hasAnyTokenRef(sanitized);
    const bool needsThemeSync =
        (enablingFromNone || hasClear || hasTokenRef)
        && d->m_themeBinding && !d->m_themeBinding->isApplying()
        && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty());

    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    const GlassStyle previousStyle = glassStyle();

    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [sanitized](StyleRulePatch& rulePatch) { rulePatch.glass().mergeFrom(sanitized); },
            needsThemeSync);
        if (!selfGuard || !pipelineGuard)
            return;
    }

    const bool syncedByTheme = needsThemeSync && d->m_themeBinding && d->m_themeBinding->hasAppliedStyle();
    if (!syncedByTheme) {
        // Preserve lazy GlassSurface allocation when glass does not exist and no fixed field deviates from defaults.
        if (!d->m_pipeline->hasGlass() && !enablingFromNone && GlassPatchApplyUtils::matchesDefaultFixedGlass(sanitized))
            return;

        GlassSurface* glass = PipelineEffectSync::ensureGlassInitialized(d->m_pipeline, d->m_themeBinding);
        if (!selfGuard || !pipelineGuard || !glass)
            return;
        const GlassStyle nextStyle = GlassPatchApplyUtils::mergePatchIntoStyle(glass->glassStyle(), sanitized);
        if (nextStyle != glass->glassStyle()) {
            glass->setGlassStyle(nextStyle);
            if (!selfGuard || !pipelineGuard)
                return;
        }
    }

    if (glassStyle() != previousStyle)
        d->notifyGlassChanged();
}

void SurfaceEffects::clearGlassOverrides() {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;

    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);
    const GlassStyle previousStyle = glassStyle();

    bool resetUnthemedGlass = true;
    if (d->m_themeBinding) {
        const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; }, true);
        if (!selfGuard || !pipelineGuard || outcome == ThemeBinding::SyncOutcome::Destroyed)
            return;
        resetUnthemedGlass = (outcome == ThemeBinding::SyncOutcome::Unchanged)
            && !d->m_themeBinding->hasAppliedStyle();
    }

    if (resetUnthemedGlass) {
        if (GlassSurface* glass = d->m_pipeline->glass(false)) {
            glass->setGlassStyle(GlassStyle{});
            if (!selfGuard || !pipelineGuard)
                return;
        }
    }

    if (glassStyle() != previousStyle)
        d->notifyGlassChanged();
}

GlassSurface* SurfaceEffects::glassSurface(bool createIfMissing) const {
    if (!d->m_glassSupported || !d->m_pipeline)
        return nullptr;
    if (!createIfMissing)
        return d->m_pipeline->glass(false);
    return PipelineEffectSync::ensureGlassInitialized(d->m_pipeline, d->m_themeBinding);
}

QWidget* SurfaceEffects::glassBackdropOwner() const {
    if (!d->m_glassSupported || !d->m_pipeline)
        return nullptr;
    const GlassSurface* glass = d->m_pipeline->glass(false);
    return glass ? glass->backdropOwner() : nullptr;
}

void SurfaceEffects::setGlassBackdropOwner(QWidget* owner) {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;
    if (!owner && !d->m_pipeline->hasGlass())
        return;
    if (GlassSurface* glass = d->m_pipeline->glass(true))
        glass->setBackdropOwner(owner);
}

void SurfaceEffects::refreshGlassBackdrop() {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;
    if (GlassSurface* glass = d->m_pipeline->glass(false))
        glass->refreshBackdrop();
}

void SurfaceEffects::runInBatch(const std::function<void()>& fn) {
    if (!d->m_pipeline) {
        if (fn)
            fn();
        return;
    }
    SurfacePipeline::BatchGuard batch(d->m_pipeline);
    if (fn)
        fn();
}

void SurfaceEffects::applyGlassDiff(const GlassStyle& before, const GlassStyle& after) {
    if (!d->m_glassSupported || !d->m_pipeline)
        return;

    QPointer<SurfaceEffects> selfGuard(this);
    QPointer<SurfacePipeline> pipelineGuard(d->m_pipeline);

    const GlassPatch patch = GlassPatchApplyUtils::diffStyles(before, after);
    if (!patch.isEmpty()) {
        setGlass(patch);
        if (!selfGuard || !pipelineGuard)
            return;
    }

    if (before.blurAlgorithm != after.blurAlgorithm || before.blurOutput != after.blurOutput) {
        GlassSurface* glass = PipelineEffectSync::ensureGlassInitialized(d->m_pipeline, d->m_themeBinding);
        if (!selfGuard || !pipelineGuard || !glass)
            return;
        GlassStyle next = glass->glassStyle();
        next.blurAlgorithm = after.blurAlgorithm;
        next.blurOutput = after.blurOutput;
        if (next != glass->glassStyle()) {
            glass->setGlassStyle(next);
            if (!selfGuard || !pipelineGuard)
                return;
            d->notifyGlassChanged();
        }
    }
}

std::unique_ptr<SurfaceEffects> SurfaceEffectsBridge::create(SurfacePipeline* pipeline, QObject* parent) {
    return std::unique_ptr<SurfaceEffects>(new SurfaceEffects(pipeline, parent));
}

void SurfaceEffectsBridge::configure(SurfaceEffects* effects, Options options) {
    if (!effects)
        return;
    effects->d->m_themeBinding = options.themeBinding;
    effects->d->m_effectSync = options.effectSync;
    effects->d->m_effectRegistry = std::move(options.effectRegistry);
    effects->d->m_onGlassChanged = std::move(options.onGlassChanged);
    effects->d->m_protectedEffectIds = std::move(options.protectedEffectIds);
    effects->d->m_glassSupported = options.glassSupported;
}

void SurfaceEffectsBridge::setThemeBinding(SurfaceEffects* effects, ThemeBinding* binding) {
    if (!effects)
        return;
    effects->d->m_themeBinding = binding;
}

} // namespace animatedwidgets
