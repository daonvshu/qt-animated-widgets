#pragma once

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QHash>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace animatedwidgets {

class GlassSurface;

struct ThemeApplyContext {
    const ResolvedStyleV2& target;
    const StyleDiffV2& diff;
    const StyleApplyOptions& options;
    QString* errorOut = nullptr;

    bool immediate() const { return options.immediate; }
    bool forceFullSync() const { return options.forceFullSync; }
    bool forceRendererRebind() const { return options.forceRendererRebind; }
    bool forceEffectsRebind() const { return options.forceEffectsRebind; }
};

struct ThemeApplyChanges {
    bool geometryChanged = false;
    bool scrollBarLayoutChanged = false;
    bool visualChanged = false;
    bool stateRefreshNeeded = false;
    bool paletteChanged = false;
    bool glassChanged = false;

    bool anyApplied() const {
        return geometryChanged || visualChanged || stateRefreshNeeded || paletteChanged || glassChanged;
    }
};

// Separates direct single-field setter overrides from style-object contributions so replacing or
// clearing a style object restores any preserved direct lock rather than losing it (S5-05).
template <typename T>
struct LayeredOverrideSlot {
    std::optional<T> directValue;
    std::optional<T> styleValue;
    bool directWins = false;

    void setDirect(const T& value) {
        directValue = value;
        directWins = true;
    }

    void setFromStyle(const T& value, bool differsFromDefault) {
        if (differsFromDefault) {
            styleValue = value;
            directWins = false;
        } else {
            styleValue.reset();
            if (directValue.has_value())
                directWins = true;
        }
    }

    void clear() {
        directValue.reset();
        styleValue.reset();
        directWins = false;
    }

    std::optional<T> effective() const {
        if (directWins && directValue.has_value())
            return directValue;
        if (styleValue.has_value())
            return styleValue;
        return directValue;
    }
};

// Reusable helper managing per-effect field overrides, two-phase ThemeManaged/ExplicitOwned reconciliation,
// and ResolvedGlass <-> GlassStyle synchronization for any SurfacePipeline-backed widget.
class PipelineEffectSync {
public:
    struct FieldOverride {
        std::optional<bool> enabled;
        QVariantMap properties;
        QHash<QString, quint64> propertyWriteTokens;

        bool isEmpty() const {
            return !enabled.has_value() && properties.isEmpty();
        }
    };

    struct EffectSyncPlan {
        struct UpdateItem {
            QString effectId;
            QPointer<VisualEffect> expectedInstance;
            int zOrder = 0;
            bool enabled = true;
            QVariantMap normalizedProperties;
        };

        struct MountItem {
            QString effectId;
            std::unique_ptr<VisualEffect> instance;
            SurfacePipeline::ThemeEffectOrigin origin;
        };

        QStringList removeIds;
        QVector<UpdateItem> updates;
        std::vector<MountItem> mounts;
        QStringList desiredOrder;
    };

    static ResolvedGlass glassToResolved(const GlassStyle& style);
    static ResolvedGlass captureGlassDefaults(const SurfacePipeline* pipeline);
    static ResolvedGlass resolveInheritedGlass(const ResolvedGlass& base, const ThemeBinding* binding);
    static qreal clampGlassBlurRadius(double value);
    static qreal clampGlassDownsampleRatio(double value);
    static qreal clampGlassSaturation(double value);
    static qreal clampGlassBrightness(double value);
    static qreal clampGlassHueDegrees(double value);
    static ResolvedGlass sanitizedResolvedGlass(const GlassStyle& style);
    static GlassSurface* ensureGlassInitialized(SurfacePipeline* pipeline, ThemeBinding* binding);
    static void applyGlassEnabledOverride(SurfacePipeline* pipeline, ThemeBinding* binding, bool enabled);
    static void applyGlassFieldOverride(SurfacePipeline* pipeline, ThemeBinding* binding,
                                        bool matchesDefault,
                                        const std::function<void()>& applyToPipeline);
    static bool applyGlass(SurfacePipeline* pipeline, const ResolvedGlass& target, bool forceSync);

    std::optional<bool> enabledOverride(const QString& effectId) const;
    void recordEnabledOverride(const QString& effectId, bool enabled);
    void restoreEnabledOverride(const QString& effectId, std::optional<bool> previous);
    void setEnabledOverride(SurfacePipeline* pipeline, const QString& effectId, bool enabled,
                            const EffectRegistry& registry);
    bool setPropertyOverride(SurfacePipeline* pipeline, const QString& effectId,
                             const QString& propertyName, const QVariant& value,
                             const EffectRegistry& registry);

    bool isEffectEnabled(const SurfacePipeline* pipeline, const QString& effectId) const;
    QVariant propertyValue(const SurfacePipeline* pipeline, const QString& effectId,
                           const QString& propertyName, const QVariant& defaultValue) const;

    bool hasOverrides(const QString& effectId) const;
    bool hasAnyOverrides() const;
    bool resetEffectOverrides(SurfacePipeline* pipeline, const QString& effectId);
    bool resetAllOverrides(SurfacePipeline* pipeline);

    bool prepareSyncPlan(const SurfacePipeline* pipeline,
                         const QVector<ResolvedEffect>& targetEffects,
                         const EffectRegistry& registry,
                         EffectSyncPlan* planOut,
                         QString* errorOut = nullptr) const;
    AdapterApplyResult commitSyncPlan(SurfacePipeline* pipeline,
                                      EffectSyncPlan& plan,
                                      const EffectRegistry& registry,
                                      bool* changedOut = nullptr,
                                      QString* errorOut = nullptr) const;

private:
    bool prepareDeclaredEffects(const SurfacePipeline* pipeline,
                                const QVector<ResolvedEffect>& targetEffects,
                                const EffectRegistry& registry,
                                QSet<QString>& desiredIds,
                                EffectSyncPlan& planOut,
                                QString* errorOut) const;
    bool prepareOmittedExistingEffects(const SurfacePipeline* pipeline,
                                       const EffectRegistry& registry,
                                       const QSet<QString>& desiredIds,
                                       QSet<QString>& handledExistingIds,
                                       EffectSyncPlan& planOut,
                                       QString* errorOut) const;
    bool prepareExplicitOnlyEffects(const SurfacePipeline* pipeline,
                                    const EffectRegistry& registry,
                                    const QSet<QString>& desiredIds,
                                    const QSet<QString>& handledExistingIds,
                                    EffectSyncPlan& planOut,
                                    QString* errorOut) const;

    AdapterApplyResult commitInPlaceUpdates(SurfacePipeline* pipeline,
                                            const QVector<EffectSyncPlan::UpdateItem>& updates,
                                            const EffectRegistry& registry,
                                            bool& anyChanged,
                                            QString* errorOut) const;
    AdapterApplyResult commitTopologyChanges(SurfacePipeline* pipeline,
                                             EffectSyncPlan& plan,
                                             bool& anyChanged) const;

    QHash<QString, FieldOverride> m_overrides;
    quint64 m_propertyWriteSerial = 0;
};

} // namespace animatedwidgets
