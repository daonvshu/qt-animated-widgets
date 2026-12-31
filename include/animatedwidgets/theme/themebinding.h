#pragma once

#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>
#include <optional>

class QWidget;

namespace animatedwidgets {

class ThemeContext;
class ThemeManager;
class WidgetPropertyBinding;
struct ThemeCommitDiagnostic;

enum class AdapterApplyResult {
    Unchanged,
    Applied,
    PrecheckFailed,
    ApplyFailed,
    Destroyed
};

// Static widget-family specification fed to StyleResolverV2 by ThemeBinding.
struct WidgetThemeSpec {
    QStringList typeChain;
    StateSet supportedStates;
    QVector<SemanticPropertyBinding> semanticBindings;
    QMap<QString, QString> propertyFallbacks;
    QStringList derivableProperties = { StylePropertyNames::backgroundColor() };
    QStringList stateProperties = {
        StylePropertyNames::backgroundColor(),
        StylePropertyNames::borderColor(),
        StylePropertyNames::borderWidth(),
        StylePropertyNames::textColor()
    };
    AutoDerivationConfig autoDerivation;
    bool handlesShadowBuiltIn = false;
};

// Pure-data widget defaults captured once at construction and preserved for unthemed restore.
struct ThemeWidgetDefaults {
    WidgetStyleData style;
    ResolvedGlass glass;
    ResolvedShadowV2 shadow;

    bool operator==(const ThemeWidgetDefaults& other) const;
    bool operator!=(const ThemeWidgetDefaults& other) const;
};

struct StyleApplyOptions {
    bool immediate = false;
    bool forceFullSync = false;
    bool forceRendererRebind = false;
    bool forceEffectsRebind = false;
};

// Per-field instance glass overrides supporting single-field edits and Inherit restoration.
struct GlassFieldOverrides {
    GlassStyle values;
    GlassStyle::Fields overriddenFields = GlassStyle::Field::None;

    static GlassStyle::Fields allFields();

    bool isEmpty() const;
    void clear();
    void replaceAll(const GlassStyle& style);
    void mergeFrom(const GlassStyle& style, GlassStyle::Fields fields);
    void clearFields(GlassStyle::Fields fields);
    ResolvedGlass applyTo(ResolvedGlass base) const;

    bool operator==(const GlassFieldOverrides& other) const;
    bool operator!=(const GlassFieldOverrides& other) const;
};

// Per-field instance shadow overrides for hosts with built-in DropShadowEffect.
struct ShadowFieldOverrides {
    std::optional<bool> visible;
    std::optional<QColor> color;
    std::optional<qreal> blurRadius;
    std::optional<QPointF> offset;
    std::optional<Qt::Edges> edges;

    bool isEmpty() const;
    void clear();
    ResolvedShadowV2 applyTo(ResolvedShadowV2 base) const;

    bool operator==(const ShadowFieldOverrides& other) const;
    bool operator!=(const ShadowFieldOverrides& other) const;
};

// Widget-family adapter bridged by ThemeBinding to capture defaults and apply batched StyleDiffV2 updates.
class IThemeStyleAdapter {
public:
    virtual ~IThemeStyleAdapter() = default;

    virtual ThemeWidgetDefaults captureThemeDefaults() const = 0;
    virtual AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target,
                                                  const StyleDiffV2& diff,
                                                  const StyleApplyOptions& options,
                                                  QString* errorOut) = 0;
    virtual quint64 pipelineTopologyVersion() const {
        return 0;
    }
    virtual bool hasActiveGlass() const {
        return false;
    }
    virtual void refreshGlassBackdrop() {
    }
    virtual void syncAuxiliaryState() {
    }
};

// Tracks a single widget's V2 style spec, ancestor ThemeScope chain, instance overrides, and sync state.
class ThemeBinding : public QObject {
    Q_OBJECT

public:
    enum class SyncOutcome {
        Unchanged,
        Applied,
        Failed,
        Destroyed,
        Deferred
    };

    ThemeBinding(QWidget* widget, WidgetThemeSpec spec, IThemeStyleAdapter* adapter,
                 ThemeContext* explicitContext = nullptr);
    ~ThemeBinding() override;

    // Attach a property-only widget, or extend an existing binding without replacing its native adapter.
    static ThemeBinding* attach(QWidget* widget, const QStringList& properties = {}, ThemeContext* context = nullptr,
                                QString* error = nullptr);
    static ThemeBinding* attach(QWidget* widget, const QString& id, const QStringList& properties,
                                ThemeContext* context = nullptr, QString* error = nullptr);
    bool setPropertyOverride(const QString& name, const QVariant& value, QString* error = nullptr);
    void clearPropertyOverride(const QString& name);
    bool hasManagedProperties() const;

    QWidget* widget() const;
    ThemeContext* context() const;
    ThemeContext* explicitContext() const;
    void setExplicitContext(ThemeContext* context);
    QWidget* anchorWidget() const;
    void setAnchorWidget(QWidget* anchor);

    const WidgetThemeSpec& widgetSpec() const;
    void setAutoDerivation(const AutoDerivationConfig& config);
    void setDerivableProperties(const QStringList& properties);
    QString selectorString() const;
    QString role() const;
    void setRole(const QString& role);

    const ThemeWidgetDefaults& defaults() const;
    void setDefaults(const ThemeWidgetDefaults& defaults);
    void setDefaultGlass(const ResolvedGlass& glass);
    const ResolvedStyleV2& lastAppliedStyle() const;
    ResolvedStyleV2 resolveStyleForCurrentOverrides() const;
    // Resolve property provenance against the last applied theme and the current instance overrides.
    StyleResolveTrace inspectStyle(StateSet states = {}) const;
    bool hasAppliedStyle() const;

    const WidgetStyleData& explicitOverrides() const;
    SyncOutcome editExplicitOverrides(const std::function<void(WidgetStyleData&)>& editor,
                                      bool syncImmediately = false);

    // Properties managed by a composite/parent widget for an internal child widget.
    // Applied above theme/scope rules for the child without polluting its own explicitOverrides().
    const WidgetStyleData& hostManagedProperties() const;
    SyncOutcome setHostManagedProperties(const WidgetStyleData& properties, bool syncImmediately = true);
    SyncOutcome editHostManagedProperties(const std::function<void(WidgetStyleData&)>& editor,
                                          bool syncImmediately = true);
    SyncOutcome clearHostManagedProperties(bool syncImmediately = true);

    const GlassFieldOverrides& explicitGlassOverrides() const;
    SyncOutcome editExplicitGlassOverrides(const std::function<void(GlassFieldOverrides&)>& editor,
                                           bool syncImmediately = false);

    const ShadowFieldOverrides& explicitShadowOverrides() const;
    SyncOutcome editExplicitShadowOverrides(const std::function<void(ShadowFieldOverrides&)>& editor,
                                            bool syncImmediately = false);

    void resetExplicitOverrides();

    bool isApplying() const;
    bool isDirty() const;
    bool isFailedForCurrentTarget() const;
    bool isInSubtree(const QWidget* ancestor) const;
    bool hasActiveGlass() const;

    void markLocalDirty();
    void markEffectsDirty();
    void clearFailureState();
    void refreshContextBinding();
    void handleContextDestroyed(ThemeContext* dyingContext);
    void scheduleDeferredGlassRefresh();
    void syncAuxiliaryState();

    // Synchronously brings this widget up to date (used before sizeHint/show/popup positioning).
    static ThemeBinding* find(QWidget* widget);
    SyncOutcome ensureCurrentOutcome(bool immediate = true);
    static SyncOutcome ensureCurrentOutcome(QWidget* widget, QWidget* anchor = nullptr, bool immediate = true);
    bool ensureCurrent(bool immediate = true);
    static bool ensureCurrent(QWidget* widget, QWidget* anchor = nullptr, bool immediate = true);
    static QVector<ThemeBinding*> collectSubtreeBindings(QWidget* root);
    SyncOutcome syncNow(bool immediate, ThemeCommitDiagnostic* diagnosticOut = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct ScopeSnapshot {
        ThemeContext* context = nullptr;
        QVector<ScopeLayerV2> layers;
        ThemeSnapshotPtr effectiveTheme;
        bool hasActiveScopePatches = false;
        bool dependsOnGlobalTheme = true;
        quint64 scopeHash = 0;
        quint64 rendererRegistryRevision = 0;
        quint64 effectRegistryRevision = 0;
    };

    bool refreshPropertyBinding(ThemeContext* context, QString* error);
    void refreshPropertyStates();
    static QSet<ThemeBinding*>& anchoredBindings();
    ScopeSnapshot captureScopeSnapshot() const;
    StyleResolveInputV2 resolveInput(const ThemeSnapshotPtr& globalTheme, const QVector<ScopeLayerV2>& scopes,
                                     ThemeContext* context) const;
    bool hasAnyExplicitOverrides() const;
    bool hasAnyEffectiveOverrides() const;
    WidgetStyleData effectiveInstanceOverrides() const;
    bool hasAppliedResolvedSnapshot() const;
    void rebindManager(ThemeContext* newContext);

    QPointer<QWidget> m_widget;
    QPointer<QWidget> m_anchorWidget;
    QMetaObject::Connection m_anchorDestroyedConnection;
    IThemeStyleAdapter* m_adapter = nullptr;
    QPointer<ThemeManager> m_explicitManager;
    QPointer<ThemeManager> m_boundManager;
    WidgetThemeSpec m_spec;
    QStringList m_nativeTypes;
    QStringList m_explicitProperties;
    QString m_explicitStyleId;
    QSharedPointer<WidgetPropertyBinding> m_propertyBinding;
    const QMetaObject* m_observedMeta = nullptr;
    const ThemeContext* m_propertyContext = nullptr;
    quint64 m_catalogRevision = 0;
    bool m_initializingProperties = false;
    bool m_stateSignalsConnected = false;
    bool m_propertyStatePending = false;
    QString m_role;
    ThemeWidgetDefaults m_defaults;
    ResolvedStyleV2 m_lastAppliedStyle;
    ThemeSnapshotPtr m_appliedGlobalSnapshot;
    QVector<ScopeLayerV2> m_appliedScopeLayers;
    WidgetStyleData m_explicitOverrides;
    WidgetStyleData m_hostManagedProperties;
    GlassFieldOverrides m_explicitGlassOverrides;
    ShadowFieldOverrides m_explicitShadowOverrides;
    bool m_hasAppliedStyle = false;
    quint64 m_appliedGlobalRevision = 0;
    quint64 m_appliedScopeHash = 0;
    quint64 m_appliedRendererRegistryRevision = 0;
    quint64 m_appliedEffectRegistryRevision = 0;
    quint64 m_appliedPipelineTopologyVersion = 0;
    quint64 m_glassRefreshGeneration = 0;
    ThemeContext* m_appliedContext = nullptr;
    bool m_appliedDependsOnGlobal = true;
    quint64 m_mutationCounter = 0;
    bool m_localDirty = true;
    bool m_effectsDirty = false;
    bool m_explicitModifiedSinceSync = false;
    bool m_explicitRestoreRequested = false;
    bool m_forceFullSyncNextPass = false;
    bool m_failedForCurrentTarget = false;
    bool m_inSync = false;
    bool m_resyncRequested = false;
    bool m_applying = false;
};

} // namespace animatedwidgets
