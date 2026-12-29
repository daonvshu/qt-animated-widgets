#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/theme/nativestylesheetpolicy.h"

#include <QMetaType>
#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QStringList>
#include <QVector>

#include <deque>
#include <optional>

class QWidget;

namespace animatedwidgets {

class NativeStyleSheetController;
class ThemeBinding;
class ThemeContext;
class ThemeScope;

struct ThemeCommitDiagnostic {
    QPointer<QWidget> widget;
    QString selector;
    QString field;
    QString reason;
};

struct ThemeCommitReport {
    bool ok = true;
    bool queued = false;
    quint64 revision = 0;
    QString themeName;
    int syncedCount = 0;
    int deferredHiddenCount = 0;
    int deferredReentrantCount = 0;
    int failedCount = 0;
    bool partialFailure = false;
    bool shortCircuited = false;
    QVector<StyleValidationError> validationErrors;
    QVector<ThemeCommitDiagnostic> diagnostics;
};

// Context-scoped theme registry and transactional publisher; ThemeManager::instance() accesses defaultContext().
class ThemeManager : public QObject {
    Q_OBJECT

public:
    ~ThemeManager() override;

    static ThemeManager& instance();

    ThemeContext& context();
    const ThemeContext& context() const;

    // Registry operations (names are trimmed, case-sensitive, Unicode-preserving, ordered by first insertion).
    ThemeCommitReport addTheme(const Theme& theme);
    bool removeTheme(const QString& name);
    void clearThemes();
    bool containsTheme(const QString& name) const;
    QStringList themeNames() const;
    std::optional<Theme> theme(const QString& name) const;

    // Active theme query & publication operations.
    std::optional<Theme> currentTheme() const;
    QString currentThemeName() const;
    ThemeSnapshotPtr currentSnapshot() const;
    quint64 revision() const;

    ThemeCommitReport setTheme(const Theme& theme);
    ThemeCommitReport setTheme(const QString& name);
    ThemeCommitReport resetTheme();
    ThemeCommitReport retryFailedBindings();

    NativeStyleSheetPolicy nativeStyleSheetPolicy() const;
    void setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy);

    void registerBinding(ThemeBinding* binding);
    void unregisterBinding(ThemeBinding* binding);
    void registerScope(ThemeScope* scope);
    void unregisterScope(ThemeScope* scope);
    void notifyScopeChanged(ThemeScope* scope);

    static void notifySubtreeTopologyChanged(QWidget* root);
    static void rebindSubtreeContextsOnly(QWidget* root);

signals:
    void themeAdded(const QString& name);
    void themeUpdated(const QString& name);
    void themeRemoved(const QString& name);
    void themeListChanged();
    void themeChanged(const QString& name);
    void commitCompleted(const animatedwidgets::ThemeCommitReport& report);
    void nativeStyleSheetConflict(const QString& reason);

private:
    enum class ActiveSource {
        None,
        IndependentSnapshot,
        RegisteredTheme
    };

    struct RegistryEntry {
        QString name;
        ThemeSnapshotPtr snapshot;
    };

    struct PendingOperation {
        enum class Kind {
            AddTheme,
            SetThemeSnapshot,
            SetThemeByName,
            ResetTheme,
            RemoveTheme,
            ClearThemes,
            RetryFailedBindings
        };

        Kind kind = Kind::ResetTheme;
        QString targetName;
        Theme theme;
    };

    friend class ThemeContext;
    explicit ThemeManager(ThemeContext& context);

    static bool isGuiThread();
    static QString normalizeThemeName(const QString& name);
    static Theme detachForQueue(const Theme& theme);
    static ThemeCommitReport makeOffThreadReport(const QString& methodName, const QString& targetName = {});
    static ThemeCommitReport makeValidationFailureReport(quint64 currentRevision, const QString& themeName,
                                                         QVector<StyleValidationError> errors);
    static ThemeCommitReport makeQueuedReport(quint64 currentRevision, const QString& themeName);
    static void scheduleGlassRefreshes(const QVector<QPointer<ThemeBinding>>& candidates);

    int findRegistryIndex(const QString& normalizedName) const;
    bool willContainThemeAfterQueue(const QString& normalizedName) const;
    bool validateSnapshot(const ThemeSnapshotPtr& snapshot,
                          QVector<StyleValidationError>* errorsOut) const;
    bool validateTheme(const Theme& theme, ThemeSnapshotPtr* snapshotOut,
                       QVector<StyleValidationError>* errorsOut) const;

    ThemeCommitReport runTopLevelOperation(const PendingOperation& op);
    ThemeCommitReport executeOperation(const PendingOperation& op, bool fromQueue);
    ThemeCommitReport executeAddTheme(const Theme& theme, bool fromQueue);
    ThemeCommitReport executeSetThemeSnapshot(const Theme& theme, bool fromQueue);
    ThemeCommitReport executeSetThemeByName(const QString& rawName, bool fromQueue);
    ThemeCommitReport executeResetTheme(bool fromQueue);
    bool executeRemoveTheme(const QString& rawName);
    void executeClearThemes();
    ThemeCommitReport executeRetryFailedBindings(bool fromQueue);
    void drainPendingOperations();

    ThemeCommitReport publishSnapshotChange(const ThemeSnapshotPtr& nextSnapshot,
                                            ActiveSource nextSource,
                                            const QString& nextRegisteredName,
                                            bool emitThemeChangedSignal,
                                            bool emitCommitWhenShortCircuited,
                                            QVector<QPointer<ThemeBinding>>* glassCandidatesOut,
                                            QString* qssConflictOut,
                                            bool* qssOkOut);

    bool applyApplicationStyleSheet(const ThemeSnapshotPtr& snapshot, QString* conflictOut = nullptr,
                                    bool* styleSheetChangedOut = nullptr);
    void releaseApplicationStyleSheet();
    void syncInheritScopeStyleSheets();
    void detachAllOnContextDestroy();
    ThemeCommitReport commitTargets(const QVector<QPointer<ThemeBinding>>& initialTargets,
                                    bool includeNewlyRegistered, bool immediate, bool skipAlreadyFailed,
                                    QVector<QPointer<ThemeBinding>>* glassRefreshCandidatesOut = nullptr);

    ThemeContext& m_context;
    QVector<RegistryEntry> m_registry;
    ThemeSnapshotPtr m_currentSnapshot;
    ActiveSource m_activeSource = ActiveSource::None;
    QString m_activeRegisteredName;
    quint64 m_revision = 0;
    NativeStyleSheetPolicy m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    QScopedPointer<NativeStyleSheetController> m_nativeStyleSheetController;
    QVector<QPointer<ThemeBinding>> m_bindings;
    QVector<QPointer<ThemeScope>> m_scopes;
    std::deque<PendingOperation> m_pendingOps;
    bool m_destroying = false;
    bool m_inTransaction = false;
    bool m_inRetry = false;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::ThemeCommitReport)
