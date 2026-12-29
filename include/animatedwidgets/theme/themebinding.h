#pragma once

#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/stylerule.h"
#include "animatedwidgets/style/styleresolver.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

class QWidget;

namespace animatedwidgets {

class ThemeContext;
class ThemeManager;
struct ThemeCommitDiagnostic;

enum class AdapterApplyResult {
    Unchanged,
    Applied,
    PrecheckFailed,
    ApplyFailed,
    Destroyed
};

// Widget-family adapter bridged by ThemeBinding to capture defaults and apply batched StyleDiffs.
class IThemeStyleAdapter {
public:
    virtual ~IThemeStyleAdapter() = default;

    virtual ResolvedStyle captureThemeDefaults() const = 0;
    virtual AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                                  bool immediate, bool forceFullSync,
                                                  bool forceRendererRebind, bool forceEffectsRebind,
                                                  QString* errorOut) = 0;
    virtual bool supportsShadowPatch() const {
        return false;
    }
    virtual quint64 pipelineTopologyVersion() const {
        return 0;
    }
    virtual bool hasActiveGlass() const {
        return false;
    }
    virtual void refreshGlassBackdrop() {
    }
};

// Tracks a single widget's selector, ancestor ThemeScope chain, explicit overrides, and sync state.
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

    ThemeBinding(QWidget* widget, StyleSelector selector, IThemeStyleAdapter* adapter,
                 ThemeContext* explicitContext = nullptr);
    ~ThemeBinding() override;

    QWidget* widget() const;
    ThemeContext* context() const;
    ThemeContext* explicitContext() const;
    void setExplicitContext(ThemeContext* context);
    QWidget* anchorWidget() const;
    void setAnchorWidget(QWidget* anchor);

    const StyleSelector& selector() const;
    QString role() const;
    void setRole(const QString& role);

    const ResolvedStyle& defaults() const;
    void setDefaults(const ResolvedStyle& defaults);
    void setDefaultGlass(const ResolvedGlass& glass);
    const ResolvedStyle& lastAppliedStyle() const;
    bool hasAppliedStyle() const;

    const StyleRulePatch& explicitOverrides() const;
    SyncOutcome editExplicitOverrides(const std::function<void(StyleRulePatch&)>& editor,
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

    // Synchronously brings this widget up to date (used before sizeHint/show/popup positioning).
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
        QVector<ScopeLayer> layers;
        ThemeSnapshotPtr effectiveTheme;
        bool hasActiveScopePatches = false;
        bool dependsOnGlobalTheme = true;
        quint64 scopeHash = 0;
        quint64 rendererRegistryRevision = 0;
        quint64 effectRegistryRevision = 0;
    };

    static QSet<ThemeBinding*>& anchoredBindings();
    ScopeSnapshot captureScopeSnapshot() const;
    void rebindManager(ThemeContext* newContext);

    QPointer<QWidget> m_widget;
    QPointer<QWidget> m_anchorWidget;
    QMetaObject::Connection m_anchorDestroyedConnection;
    IThemeStyleAdapter* m_adapter = nullptr;
    QPointer<ThemeManager> m_explicitManager;
    QPointer<ThemeManager> m_boundManager;
    StyleSelector m_selector;
    ResolvedStyle m_defaults;
    ResolvedStyle m_lastAppliedStyle;
    StyleRulePatch m_explicitOverrides;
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
    bool m_forceFullSyncNextPass = false;
    bool m_failedForCurrentTarget = false;
    bool m_inSync = false;
    bool m_resyncRequested = false;
    bool m_applying = false;
};

} // namespace animatedwidgets
