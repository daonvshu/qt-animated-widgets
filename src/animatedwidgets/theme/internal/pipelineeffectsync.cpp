#include "animatedwidgets/theme/internal/pipelineeffectsync.h"

#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/glass/glasssurface.h"

#include <QMetaObject>
#include <QMetaProperty>
#include <QtMath>

namespace animatedwidgets {

namespace {

class PipelineEffectSyncDetail final {
public:
    template <typename T>
    static void applyGlassField(T& field, const StylePatchValue<T>& patchValue, const T& defaultValue) {
        if (patchValue.isClear()) {
            field = defaultValue;
        } else if (patchValue.isSet() && patchValue.value().isFixed()) {
            field = patchValue.value().value();
        }
    }

    static bool verifyWritableProperties(const VisualEffect* effect, const QVariantMap& properties,
                                         QString* errorOut) {
        const QMetaObject* meta = effect->metaObject();
        const int baseCount = VisualEffect::staticMetaObject.propertyCount();
        for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
            const int idx = meta->indexOfProperty(it.key().toLatin1().constData());
            if (idx < baseCount) {
                if (errorOut) {
                    *errorOut = QStringLiteral("Writable property '%1' not found on effect '%2'.")
                                    .arg(it.key(), effect->effectId());
                }
                return false;
            }
            const QMetaProperty prop = meta->property(idx);
            if (!prop.isReadable() || !prop.isWritable()) {
                if (errorOut) {
                    *errorOut = QStringLiteral("Property '%1' on effect '%2' is not readable and writable.")
                                    .arg(it.key(), effect->effectId());
                }
                return false;
            }
        }
        return true;
    }

    static std::unique_ptr<VisualEffect> buildPreparedInstance(const EffectRegistry& registry,
                                                               const QString& effectId,
                                                               int zOrder,
                                                               bool enabled,
                                                               const QVariantMap& normalizedProps,
                                                               QString* errorOut) {
        std::unique_ptr<VisualEffect> created = registry.createEffect(effectId, errorOut);
        if (!created)
            return {};
        created->setZOrder(zOrder);
        if (!registry.applyValidatedProperties(created.get(), normalizedProps, errorOut))
            return {};
        created->setEnabled(enabled);
        return created;
    }

    static SurfacePipeline::ThemeEffectOrigin originFor(const EffectRegistry& registry,
                                                        const QString& effectId) {
        return SurfacePipeline::ThemeEffectOrigin{
            registry.registryIdentity(),
            registry.effectGeneration(effectId),
        };
    }

    static bool isStillThemeManagedInstance(const SurfacePipeline* pipeline, const QString& effectId,
                                            const QPointer<VisualEffect>& expected) {
        return pipeline && expected
            && pipeline->effect(effectId) == expected.data()
            && pipeline->isThemeManagedEffect(effectId);
    }
};

} // namespace

ResolvedGlass PipelineEffectSync::glassToResolved(const GlassStyle& style) {
    ResolvedGlass resolved;
    resolved.enabled = style.enabled;
    resolved.blurRadius = style.blurRadius;
    resolved.downsampleRatio = style.downsampleRatio;
    resolved.tint = style.tint;
    resolved.saturation = style.saturation;
    resolved.brightness = style.brightness;
    resolved.hueDegrees = style.hueDegrees;
    resolved.edgeHighlight = style.edgeHighlight;
    resolved.edgeHighlightColor = style.edgeHighlightColor;
    resolved.realtime = style.realtime;
    resolved.blurAlgorithm = style.blurAlgorithm;
    resolved.blurOutput = style.blurOutput;
    return resolved;
}

ResolvedGlass PipelineEffectSync::captureGlassDefaults(const SurfacePipeline* pipeline) {
    if (pipeline && pipeline->hasGlass())
        return glassToResolved(pipeline->glass(false)->glassStyle());
    return glassToResolved(GlassStyle{});
}

ResolvedGlass PipelineEffectSync::mergeGlassPatch(ResolvedGlass base, const GlassPatch& patch) {
    const ResolvedGlass defaults = glassToResolved(GlassStyle{});
    PipelineEffectSyncDetail::applyGlassField(base.enabled, patch.enabled, defaults.enabled);
    PipelineEffectSyncDetail::applyGlassField(base.blurRadius, patch.blurRadius, defaults.blurRadius);
    PipelineEffectSyncDetail::applyGlassField(base.downsampleRatio, patch.downsampleRatio, defaults.downsampleRatio);
    PipelineEffectSyncDetail::applyGlassField(base.tint, patch.tint, defaults.tint);
    PipelineEffectSyncDetail::applyGlassField(base.saturation, patch.saturation, defaults.saturation);
    PipelineEffectSyncDetail::applyGlassField(base.brightness, patch.brightness, defaults.brightness);
    PipelineEffectSyncDetail::applyGlassField(base.hueDegrees, patch.hueDegrees, defaults.hueDegrees);
    PipelineEffectSyncDetail::applyGlassField(base.edgeHighlight, patch.edgeHighlight, defaults.edgeHighlight);
    PipelineEffectSyncDetail::applyGlassField(base.edgeHighlightColor, patch.edgeHighlightColor,
                                              defaults.edgeHighlightColor);
    PipelineEffectSyncDetail::applyGlassField(base.realtime, patch.realtime, defaults.realtime);
    PipelineEffectSyncDetail::applyGlassField(base.blurAlgorithm, patch.blurAlgorithm, defaults.blurAlgorithm);
    PipelineEffectSyncDetail::applyGlassField(base.blurOutput, patch.blurOutput, defaults.blurOutput);
    return base;
}

ResolvedGlass PipelineEffectSync::resolveInheritedGlass(const ResolvedGlass& base, const ThemeBinding* binding) {
    if (!binding)
        return base;
    return mergeGlassPatch(base, binding->explicitOverrides().glass());
}

qreal PipelineEffectSync::clampGlassBlurRadius(double value) {
    return qIsFinite(value)
        ? qBound(GlassConstraints::minBlurRadius, qreal(value), GlassConstraints::maxBlurRadius)
        : GlassStyle{}.blurRadius;
}

qreal PipelineEffectSync::clampGlassDownsampleRatio(double value) {
    return qIsFinite(value)
        ? qBound(GlassConstraints::minDownsampleRatio, qreal(value), GlassConstraints::maxDownsampleRatio)
        : GlassStyle{}.downsampleRatio;
}

qreal PipelineEffectSync::clampGlassSaturation(double value) {
    return qIsFinite(value)
        ? qBound(GlassConstraints::minSaturation, qreal(value), GlassConstraints::maxSaturation)
        : GlassStyle{}.saturation;
}

qreal PipelineEffectSync::clampGlassBrightness(double value) {
    return qIsFinite(value)
        ? qBound(GlassConstraints::minBrightness, qreal(value), GlassConstraints::maxBrightness)
        : GlassStyle{}.brightness;
}

qreal PipelineEffectSync::clampGlassHueDegrees(double value) {
    return qIsFinite(value)
        ? qBound(GlassConstraints::minHueDegrees, qreal(value), GlassConstraints::maxHueDegrees)
        : GlassStyle{}.hueDegrees;
}

ResolvedGlass PipelineEffectSync::sanitizedResolvedGlass(const GlassStyle& style) {
    return style.toResolved();
}

GlassSurface* PipelineEffectSync::ensureGlassInitialized(SurfacePipeline* pipeline, ThemeBinding* binding) {
    if (!pipeline)
        return nullptr;

    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    const bool existed = pipeline->hasGlass();
    if (!existed && binding && !binding->isApplying() && binding->isDirty()) {
        if (binding->syncNow(true) == ThemeBinding::SyncOutcome::Destroyed || !pipelineGuard)
            return nullptr;
    }

    const bool existsNow = pipeline->hasGlass();
    GlassSurface* glass = pipeline->glass(true);
    if (!existsNow && glass && binding) {
        ResolvedGlass initial = binding->hasAppliedStyle()
            ? binding->lastAppliedStyle().glass
            : binding->defaults().glass;
        initial = mergeGlassPatch(initial, binding->explicitOverrides().glass());
        applyGlass(pipeline, initial, true);
        if (!pipelineGuard)
            return nullptr;
    }
    return glass;
}

void PipelineEffectSync::applyGlassEnabledOverride(SurfacePipeline* pipeline,
                                                   ThemeBinding* binding,
                                                   bool enabled) {
    if (!pipeline)
        return;
    // Preserve lazy GlassSurface allocation when disabling glass before any instance exists (S5-13).
    if (!enabled && !pipeline->hasGlass())
        return;
    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    if (enabled && !ensureGlassInitialized(pipeline, binding))
        return;
    if (!pipelineGuard)
        return;
    PipelineGlassUtils::setGlassEnabled(pipeline, enabled);
}

void PipelineEffectSync::applyGlassFieldOverride(SurfacePipeline* pipeline,
                                                 ThemeBinding* binding,
                                                 bool matchesDefault,
                                                 const std::function<void()>& applyToPipeline) {
    if (!pipeline)
        return;
    // Defer allocation while glass has not been created and the explicit value equals the default (S5-13).
    if (!pipeline->hasGlass() && matchesDefault)
        return;
    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    if (!pipeline->hasGlass() && !ensureGlassInitialized(pipeline, binding))
        return;
    if (!pipelineGuard)
        return;
    if (applyToPipeline)
        applyToPipeline();
}

bool PipelineEffectSync::applyGlass(SurfacePipeline* pipeline, const ResolvedGlass& target, bool forceSync) {
    if (!pipeline)
        return false;

    if (!target.enabled && !pipeline->hasGlass())
        return false;

    GlassSurface* glass = pipeline->glass(true);
    if (!glass)
        return false;

    GlassStyle nextStyle = glass->glassStyle();
    const GlassStyle previousStyle = nextStyle;

    nextStyle.enabled = target.enabled;
    nextStyle.blurRadius = target.blurRadius;
    nextStyle.downsampleRatio = target.downsampleRatio;
    nextStyle.tint = target.tint;
    nextStyle.saturation = target.saturation;
    nextStyle.brightness = target.brightness;
    nextStyle.hueDegrees = target.hueDegrees;
    nextStyle.edgeHighlight = target.edgeHighlight;
    nextStyle.edgeHighlightColor = target.edgeHighlightColor;
    nextStyle.realtime = target.realtime;
    nextStyle.blurAlgorithm = target.blurAlgorithm;
    nextStyle.blurOutput = target.blurOutput;

    if (!forceSync && nextStyle == previousStyle)
        return false;

    glass->setGlassStyle(nextStyle);
    return nextStyle != previousStyle;
}

std::optional<bool> PipelineEffectSync::enabledOverride(const QString& effectId) const {
    const auto it = m_overrides.constFind(effectId);
    return it != m_overrides.cend() ? it.value().enabled : std::nullopt;
}

void PipelineEffectSync::recordEnabledOverride(const QString& effectId, bool enabled) {
    if (effectId.isEmpty())
        return;
    m_overrides[effectId].enabled = enabled;
}

void PipelineEffectSync::restoreEnabledOverride(const QString& effectId, std::optional<bool> previous) {
    if (effectId.isEmpty())
        return;
    auto it = m_overrides.find(effectId);
    if (it == m_overrides.end()) {
        if (previous.has_value())
            m_overrides[effectId].enabled = previous;
        return;
    }
    it.value().enabled = previous;
    if (it.value().isEmpty())
        m_overrides.erase(it);
}

void PipelineEffectSync::setEnabledOverride(SurfacePipeline* pipeline, const QString& effectId,
                                            bool enabled, const EffectRegistry& registry) {
    if (!pipeline || effectId.isEmpty() || pipeline->isEffectProtected(effectId))
        return;
    if (enabled && pipeline->isThemeEffectSuppressed(effectId))
        return;

    FieldOverride& entry = m_overrides[effectId];
    entry.enabled = enabled;

    VisualEffect* existing = pipeline->effect(effectId);
    if (!existing) {
        // Explicit disable on an uncreated effect stays deferred without instantiating.
        if (!enabled)
            return;

        QVariantMap normalized;
        if (!registry.validateAndNormalizeProperties(effectId, entry.properties, &normalized))
            return;

        const EffectSchema* schema = registry.schemaTable().find(effectId);
        const int zOrder = schema ? schema->defaultZOrder : 0;
        std::unique_ptr<VisualEffect> created =
            PipelineEffectSyncDetail::buildPreparedInstance(registry, effectId, zOrder, true, normalized, nullptr);
        if (!created)
            return;
        pipeline->addThemeManagedEffect(std::move(created),
                                        PipelineEffectSyncDetail::originFor(registry, effectId));
        return;
    }

    existing->setEnabled(enabled);
}

bool PipelineEffectSync::setPropertyOverride(SurfacePipeline* pipeline, const QString& effectId,
                                             const QString& propertyName, const QVariant& value,
                                             const EffectRegistry& registry) {
    if (!pipeline || effectId.isEmpty() || propertyName.isEmpty() || pipeline->isEffectProtected(effectId))
        return false;

    const EffectSchema* schema = registry.schemaTable().find(effectId);
    if (!schema) {
        // Allow direct Q_PROPERTY writes only for already-mounted unregistered custom effects.
        VisualEffect* existing = pipeline->effect(effectId);
        if (!existing)
            return false;
        const QMetaObject* meta = existing->metaObject();
        const int idx = meta->indexOfProperty(propertyName.toLatin1().constData());
        if (idx < VisualEffect::staticMetaObject.propertyCount())
            return false;
        return meta->property(idx).write(existing, value);
    }

    QVariant candidate = value;
    if (const EffectPropertySchema* propSchema = schema->findProperty(propertyName)) {
        if (propSchema->hasRange && value.userType() != QMetaType::QString && value.userType() != QMetaType::Bool) {
            if (propSchema->type == EffectPropertyType::Int) {
                bool ok = false;
                const int raw = value.toInt(&ok);
                if (ok) {
                    const int minV = qRound(propSchema->minValue);
                    const int maxV = qRound(propSchema->maxValue);
                    candidate = qBound(minV, raw, maxV);
                }
            } else if (propSchema->type == EffectPropertyType::Double) {
                bool ok = false;
                const double raw = value.toDouble(&ok);
                if (ok) {
                    candidate = qIsFinite(raw) ? qBound(propSchema->minValue, raw, propSchema->maxValue)
                                               : propSchema->defaultValue.toDouble();
                }
            }
        }
    }

    QVariant validated;
    if (!registry.schemaTable().validateProperty(effectId, propertyName, candidate, &validated))
        return false;

    // Publish the override before invoking the live setter so nested direct-slot setters or resets
    // take precedence in true call order and never get overwritten on unwind (LR-02, LR-07).
    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    FieldOverride& entry = m_overrides[effectId];
    const auto prevIt = entry.properties.constFind(propertyName);
    const bool hadPrevious = (prevIt != entry.properties.cend());
    const QVariant previousValue = hadPrevious ? prevIt.value() : QVariant();
    const quint64 previousToken = entry.propertyWriteTokens.value(propertyName, 0);
    const quint64 writeToken = ++m_propertyWriteSerial;

    entry.properties.insert(propertyName, validated);
    entry.propertyWriteTokens.insert(propertyName, writeToken);

    if (VisualEffect* existing = pipeline->effect(effectId)) {
        const bool applied = registry.applyValidatedProperties(existing, {{propertyName, validated}});
        if (!pipelineGuard)
            return false;
        if (!applied) {
            auto currentEntry = m_overrides.find(effectId);
            if (currentEntry != m_overrides.end()
                && currentEntry.value().propertyWriteTokens.value(propertyName, 0) == writeToken) {
                if (hadPrevious) {
                    currentEntry.value().properties.insert(propertyName, previousValue);
                    currentEntry.value().propertyWriteTokens.insert(propertyName, previousToken);
                } else {
                    currentEntry.value().properties.remove(propertyName);
                    currentEntry.value().propertyWriteTokens.remove(propertyName);
                    if (currentEntry.value().isEmpty())
                        m_overrides.erase(currentEntry);
                }
            }
            return false;
        }
    }

    return true;
}

bool PipelineEffectSync::isEffectEnabled(const SurfacePipeline* pipeline, const QString& effectId) const {
    if (const VisualEffect* existing = pipeline ? pipeline->effect(effectId) : nullptr)
        return existing->isEnabled();
    return false;
}

QVariant PipelineEffectSync::propertyValue(const SurfacePipeline* pipeline, const QString& effectId,
                                           const QString& propertyName, const QVariant& defaultValue) const {
    if (const VisualEffect* existing = pipeline ? pipeline->effect(effectId) : nullptr) {
        const QMetaObject* meta = existing->metaObject();
        const int idx = meta->indexOfProperty(propertyName.toLatin1().constData());
        if (idx >= VisualEffect::staticMetaObject.propertyCount())
            return meta->property(idx).read(existing);
    }

    const auto it = m_overrides.constFind(effectId);
    if (it != m_overrides.cend()) {
        const auto propIt = it.value().properties.constFind(propertyName);
        if (propIt != it.value().properties.cend())
            return propIt.value();
    }

    return defaultValue;
}

bool PipelineEffectSync::hasOverrides(const QString& effectId) const {
    const auto it = m_overrides.constFind(effectId);
    return it != m_overrides.cend() && !it.value().isEmpty();
}

bool PipelineEffectSync::hasAnyOverrides() const {
    for (auto it = m_overrides.cbegin(); it != m_overrides.cend(); ++it) {
        if (!it.value().isEmpty())
            return true;
    }
    return false;
}

bool PipelineEffectSync::resetEffectOverrides(SurfacePipeline* pipeline, const QString& effectId) {
    const bool hadOverride = static_cast<bool>(m_overrides.remove(effectId));
    const quint64 beforeTopology = pipeline ? pipeline->effectTopologyVersion() : 0;
    if (pipeline)
        pipeline->unsuppressThemeEffect(effectId);
    const bool hadSuppression = pipeline && (pipeline->effectTopologyVersion() != beforeTopology);
    return hadOverride || hadSuppression;
}

bool PipelineEffectSync::resetAllOverrides(SurfacePipeline* pipeline) {
    const bool hadOverrides = hasAnyOverrides();
    m_overrides.clear();
    const quint64 beforeTopology = pipeline ? pipeline->effectTopologyVersion() : 0;
    if (pipeline)
        pipeline->clearSuppressedThemeEffects();
    const bool hadSuppression = pipeline && (pipeline->effectTopologyVersion() != beforeTopology);
    return hadOverrides || hadSuppression;
}

bool PipelineEffectSync::prepareDeclaredEffects(const SurfacePipeline* pipeline,
                                                const QVector<ResolvedEffect>& targetEffects,
                                                const EffectRegistry& registry,
                                                QSet<QString>& desiredIds,
                                                EffectSyncPlan& planOut,
                                                QString* errorOut) const {
    planOut.desiredOrder.reserve(targetEffects.size());

    for (const ResolvedEffect& target : targetEffects) {
        if (pipeline->isEffectProtected(target.effectId) || pipeline->isThemeEffectSuppressed(target.effectId))
            continue;
        if (pipeline->effect(target.effectId) && !pipeline->isThemeManagedEffect(target.effectId))
            continue;

        if (!registry.contains(target.effectId)) {
            if (errorOut)
                *errorOut = QStringLiteral("Effect ID '%1' is not registered in EffectRegistry").arg(target.effectId);
            return false;
        }

        QVariantMap mergedProps = target.properties;
        bool effectiveEnabled = target.enabled;
        bool explicitlyDisabledOverride = false;
        const auto overrideIt = m_overrides.constFind(target.effectId);
        if (overrideIt != m_overrides.cend()) {
            if (overrideIt.value().enabled.has_value()) {
                effectiveEnabled = *overrideIt.value().enabled;
                explicitlyDisabledOverride = !effectiveEnabled;
            }
            for (auto pIt = overrideIt.value().properties.cbegin(); pIt != overrideIt.value().properties.cend(); ++pIt)
                mergedProps.insert(pIt.key(), pIt.value());
        }

        QVariantMap normalizedProps;
        if (!registry.validateAndNormalizeProperties(target.effectId, mergedProps, &normalizedProps, errorOut))
            return false;

        desiredIds.insert(target.effectId);
        planOut.desiredOrder.append(target.effectId);

        const SurfacePipeline::ThemeEffectOrigin expectedOrigin =
            PipelineEffectSyncDetail::originFor(registry, target.effectId);
        VisualEffect* existing = pipeline->effect(target.effectId);

        if (!existing) {
            if (!effectiveEnabled && explicitlyDisabledOverride)
                continue;

            std::unique_ptr<VisualEffect> created = PipelineEffectSyncDetail::buildPreparedInstance(
                registry, target.effectId, target.zOrder, effectiveEnabled, normalizedProps, errorOut);
            if (!created)
                return false;
            planOut.mounts.push_back(EffectSyncPlan::MountItem{
                target.effectId,
                std::move(created),
                expectedOrigin,
            });
            continue;
        }

        if (pipeline->themeEffectOrigin(target.effectId) != expectedOrigin) {
            if (!effectiveEnabled && explicitlyDisabledOverride) {
                planOut.removeIds.append(target.effectId);
                continue;
            }

            std::unique_ptr<VisualEffect> replacement = PipelineEffectSyncDetail::buildPreparedInstance(
                registry, target.effectId, target.zOrder, effectiveEnabled, normalizedProps, errorOut);
            if (!replacement)
                return false;
            planOut.mounts.push_back(EffectSyncPlan::MountItem{
                target.effectId,
                std::move(replacement),
                expectedOrigin,
            });
            continue;
        }

        if (!PipelineEffectSyncDetail::verifyWritableProperties(existing, normalizedProps, errorOut))
            return false;

        planOut.updates.append(EffectSyncPlan::UpdateItem{
            target.effectId,
            QPointer<VisualEffect>(existing),
            target.zOrder,
            effectiveEnabled,
            std::move(normalizedProps),
        });
    }

    return true;
}

bool PipelineEffectSync::prepareOmittedExistingEffects(const SurfacePipeline* pipeline,
                                                       const EffectRegistry& registry,
                                                       const QSet<QString>& desiredIds,
                                                       QSet<QString>& handledExistingIds,
                                                       EffectSyncPlan& planOut,
                                                       QString* errorOut) const {
    const QVector<VisualEffect*> currentEffects = pipeline->effects();
    for (VisualEffect* existing : currentEffects) {
        if (!existing)
            continue;
        const QString id = existing->effectId();
        if (pipeline->isEffectProtected(id) || !pipeline->isThemeManagedEffect(id) || desiredIds.contains(id))
            continue;

        handledExistingIds.insert(id);
        const auto overrideIt = m_overrides.constFind(id);
        const bool userExplicitlyEnabled =
            overrideIt != m_overrides.cend() && overrideIt.value().enabled.value_or(false);

        if (userExplicitlyEnabled && !pipeline->isThemeEffectSuppressed(id)) {
            if (const EffectSchema* schema = registry.schemaTable().find(id)) {
                QVariantMap fallbackProps = schema->defaultPropertyValues();
                for (auto pIt = overrideIt.value().properties.cbegin();
                     pIt != overrideIt.value().properties.cend(); ++pIt) {
                    fallbackProps.insert(pIt.key(), pIt.value());
                }

                QVariantMap normalizedFallback;
                if (!registry.validateAndNormalizeProperties(id, fallbackProps, &normalizedFallback, errorOut))
                    return false;

                const SurfacePipeline::ThemeEffectOrigin expectedOrigin =
                    PipelineEffectSyncDetail::originFor(registry, id);
                if (pipeline->themeEffectOrigin(id) != expectedOrigin) {
                    std::unique_ptr<VisualEffect> replacement = PipelineEffectSyncDetail::buildPreparedInstance(
                        registry, id, schema->defaultZOrder, true, normalizedFallback, errorOut);
                    if (!replacement)
                        return false;
                    planOut.mounts.push_back(EffectSyncPlan::MountItem{
                        id,
                        std::move(replacement),
                        expectedOrigin,
                    });
                } else {
                    if (!PipelineEffectSyncDetail::verifyWritableProperties(existing, normalizedFallback, errorOut))
                        return false;
                    planOut.updates.append(EffectSyncPlan::UpdateItem{
                        id,
                        QPointer<VisualEffect>(existing),
                        schema->defaultZOrder,
                        true,
                        std::move(normalizedFallback),
                    });
                }
            }
            continue;
        }

        planOut.removeIds.append(id);
    }

    return true;
}

bool PipelineEffectSync::prepareExplicitOnlyEffects(const SurfacePipeline* pipeline,
                                                    const EffectRegistry& registry,
                                                    const QSet<QString>& desiredIds,
                                                    const QSet<QString>& handledExistingIds,
                                                    EffectSyncPlan& planOut,
                                                    QString* errorOut) const {
    for (auto it = m_overrides.cbegin(); it != m_overrides.cend(); ++it) {
        const QString& id = it.key();
        if (!it.value().enabled.value_or(false))
            continue;
        if (desiredIds.contains(id) || handledExistingIds.contains(id))
            continue;
        if (pipeline->isEffectProtected(id) || pipeline->isThemeEffectSuppressed(id) || pipeline->effect(id))
            continue;

        const EffectSchema* schema = registry.schemaTable().find(id);
        if (!schema)
            continue;

        QVariantMap fallbackProps = schema->defaultPropertyValues();
        for (auto pIt = it.value().properties.cbegin(); pIt != it.value().properties.cend(); ++pIt)
            fallbackProps.insert(pIt.key(), pIt.value());

        QVariantMap normalizedFallback;
        if (!registry.validateAndNormalizeProperties(id, fallbackProps, &normalizedFallback, errorOut))
            return false;

        std::unique_ptr<VisualEffect> created = PipelineEffectSyncDetail::buildPreparedInstance(
            registry, id, schema->defaultZOrder, true, normalizedFallback, errorOut);
        if (!created)
            return false;

        planOut.mounts.push_back(EffectSyncPlan::MountItem{
            id,
            std::move(created),
            PipelineEffectSyncDetail::originFor(registry, id),
        });
    }

    return true;
}

bool PipelineEffectSync::prepareSyncPlan(const SurfacePipeline* pipeline,
                                         const QVector<ResolvedEffect>& targetEffects,
                                         const EffectRegistry& registry,
                                         EffectSyncPlan* planOut,
                                         QString* errorOut) const {
    if (!planOut)
        return false;
    *planOut = EffectSyncPlan{};
    if (!pipeline)
        return true;

    QSet<QString> desiredIds;
    if (!prepareDeclaredEffects(pipeline, targetEffects, registry, desiredIds, *planOut, errorOut))
        return false;

    QSet<QString> handledExistingIds;
    if (!prepareOmittedExistingEffects(pipeline, registry, desiredIds, handledExistingIds, *planOut, errorOut))
        return false;

    return prepareExplicitOnlyEffects(pipeline, registry, desiredIds, handledExistingIds, *planOut, errorOut);
}

AdapterApplyResult PipelineEffectSync::commitInPlaceUpdates(SurfacePipeline* pipeline,
                                                            const QVector<EffectSyncPlan::UpdateItem>& updates,
                                                            const EffectRegistry& registry,
                                                            bool& anyChanged,
                                                            QString* errorOut) const {
    struct RollbackRecord {
        QString effectId;
        QPointer<VisualEffect> target;
        int oldZOrder = 0;
        bool oldEnabled = false;
        QVariantMap oldProperties;
    };

    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    QVector<RollbackRecord> rollbackJournal;
    rollbackJournal.reserve(updates.size());

    auto rollbackUpdates = [&]() {
        for (int i = rollbackJournal.size() - 1; i >= 0; --i) {
            if (!pipelineGuard)
                return;
            const RollbackRecord& rec = rollbackJournal.at(i);
            auto ownershipGuard = [&]() {
                return !pipelineGuard.isNull()
                    && PipelineEffectSyncDetail::isStillThemeManagedInstance(pipelineGuard.data(), rec.effectId, rec.target);
            };
            if (!ownershipGuard())
                continue;
            if (!rec.oldProperties.isEmpty())
                registry.applyValidatedProperties(rec.target.data(), rec.oldProperties, nullptr, nullptr, nullptr, ownershipGuard);
            if (!ownershipGuard())
                continue;
            rec.target->setZOrder(rec.oldZOrder);
            if (!ownershipGuard())
                continue;
            rec.target->setEnabled(rec.oldEnabled);
        }
    };

    for (const EffectSyncPlan::UpdateItem& item : updates) {
        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;

        auto ownershipGuard = [&]() {
            return !pipelineGuard.isNull()
                && PipelineEffectSyncDetail::isStillThemeManagedInstance(pipelineGuard.data(), item.effectId, item.expectedInstance);
        };
        if (!ownershipGuard())
            continue;

        VisualEffect* target = item.expectedInstance.data();
        const int oldZOrder = target->zOrder();
        const bool oldEnabled = target->isEnabled();

        bool propsChanged = false;
        QVariantMap previousProps;
        if (!registry.applyValidatedProperties(target, item.normalizedProperties, errorOut,
                                               &propsChanged, &previousProps, ownershipGuard)) {
            if (!pipelineGuard)
                return AdapterApplyResult::Destroyed;
            rollbackUpdates();
            return pipelineGuard ? AdapterApplyResult::ApplyFailed : AdapterApplyResult::Destroyed;
        }

        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;
        if (!ownershipGuard())
            continue;

        bool zOrderChanged = false;
        if (target->zOrder() != item.zOrder) {
            target->setZOrder(item.zOrder);
            zOrderChanged = true;
        }

        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;
        if (!ownershipGuard())
            continue;

        bool enabledChanged = false;
        if (target->isEnabled() != item.enabled) {
            target->setEnabled(item.enabled);
            enabledChanged = true;
        }

        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;

        if (propsChanged || zOrderChanged || enabledChanged) {
            anyChanged = true;
            rollbackJournal.append(RollbackRecord{
                item.effectId,
                item.expectedInstance,
                oldZOrder,
                oldEnabled,
                std::move(previousProps),
            });
        }
    }

    return pipelineGuard ? AdapterApplyResult::Applied : AdapterApplyResult::Destroyed;
}

AdapterApplyResult PipelineEffectSync::commitTopologyChanges(SurfacePipeline* pipeline,
                                                             EffectSyncPlan& plan,
                                                             bool& anyChanged) const {
    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    for (const QString& id : plan.removeIds) {
        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;
        if (pipeline->isThemeManagedEffect(id) && pipeline->removeThemeManagedEffect(id))
            anyChanged = true;
    }

    for (EffectSyncPlan::MountItem& mount : plan.mounts) {
        if (!pipelineGuard)
            return AdapterApplyResult::Destroyed;
        if (pipeline->effect(mount.effectId) && !pipeline->isThemeManagedEffect(mount.effectId))
            continue;
        if (pipeline->addThemeManagedEffect(std::move(mount.instance), mount.origin))
            anyChanged = true;
    }

    if (!pipelineGuard)
        return AdapterApplyResult::Destroyed;
    if (pipeline->reorderEffects(plan.desiredOrder))
        anyChanged = true;

    return pipelineGuard ? AdapterApplyResult::Applied : AdapterApplyResult::Destroyed;
}

AdapterApplyResult PipelineEffectSync::commitSyncPlan(SurfacePipeline* pipeline,
                                                      EffectSyncPlan& plan,
                                                      const EffectRegistry& registry,
                                                      bool* changedOut,
                                                      QString* errorOut) const {
    if (changedOut)
        *changedOut = false;
    if (!pipeline)
        return AdapterApplyResult::Unchanged;

    QPointer<SurfacePipeline> pipelineGuard(pipeline);
    SurfacePipeline::BatchGuard batch(pipeline);
    bool anyChanged = false;

    // Apply fallible in-place updates first so a runtime setter failure rolls back before removals/mounts.
    const AdapterApplyResult updateResult =
        commitInPlaceUpdates(pipeline, plan.updates, registry, anyChanged, errorOut);
    if (updateResult == AdapterApplyResult::Destroyed || !pipelineGuard)
        return AdapterApplyResult::Destroyed;
    if (updateResult == AdapterApplyResult::ApplyFailed)
        return AdapterApplyResult::ApplyFailed;

    const AdapterApplyResult topoResult = commitTopologyChanges(pipeline, plan, anyChanged);
    if (topoResult == AdapterApplyResult::Destroyed || !pipelineGuard)
        return AdapterApplyResult::Destroyed;

    if (changedOut)
        *changedOut = anyChanged;
    return anyChanged ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
}

} // namespace animatedwidgets
