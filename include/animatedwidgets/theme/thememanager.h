#pragma once

#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/theme/nativestylesheetpolicy.h"

#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QVector>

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
    quint64 revision = 0;
    QString themeId;
    int syncedCount = 0;
    int deferredHiddenCount = 0;
    int failedCount = 0;
    bool partialFailure = false;
    bool shortCircuited = false;
    QVector<ThemeCommitDiagnostic> diagnostics;
};

// Transactional theme publisher owned by a ThemeContext; ThemeManager::instance() accesses defaultContext().
class ThemeManager : public QObject {
    Q_OBJECT

public:
    ~ThemeManager() override;

    static ThemeManager& instance();

    ThemeContext& context();
    const ThemeContext& context() const;

    ThemePtr theme() const;
    quint64 revision() const;

    NativeStyleSheetPolicy nativeStyleSheetPolicy() const;
    void setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy);

    ThemeCommitReport setTheme(const ThemePtr& theme);
    ThemeCommitReport retryFailedBindings();

    void registerBinding(ThemeBinding* binding);
    void unregisterBinding(ThemeBinding* binding);
    void registerScope(ThemeScope* scope);
    void unregisterScope(ThemeScope* scope);
    void notifyScopeChanged(ThemeScope* scope);

    static void notifySubtreeTopologyChanged(QWidget* root);
    static void rebindSubtreeContextsOnly(QWidget* root);

signals:
    void themeChanged(const animatedwidgets::ThemePtr& theme);
    void commitCompleted(const animatedwidgets::ThemeCommitReport& report);
    void nativeStyleSheetConflict(const QString& reason);

private:
    friend class ThemeContext;
    explicit ThemeManager(ThemeContext& context);

    static bool isGuiThread();
    static void scheduleGlassRefreshes(const QVector<QPointer<ThemeBinding>>& candidates);
    bool applyApplicationStyleSheet(const ThemePtr& theme, QString* conflictOut = nullptr,
                                    bool* styleSheetChangedOut = nullptr);
    void releaseApplicationStyleSheet();
    void syncInheritScopeStyleSheets();
    void detachAllOnContextDestroy();
    ThemeCommitReport commitTargets(const QVector<QPointer<ThemeBinding>>& initialTargets,
                                    bool includeNewlyRegistered, bool immediate, bool skipAlreadyFailed,
                                    QVector<QPointer<ThemeBinding>>* glassRefreshCandidatesOut = nullptr);

    ThemeContext& m_context;
    ThemePtr m_theme;
    quint64 m_revision = 0;
    NativeStyleSheetPolicy m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    QScopedPointer<NativeStyleSheetController> m_nativeStyleSheetController;
    QVector<QPointer<ThemeBinding>> m_bindings;
    QVector<QPointer<ThemeScope>> m_scopes;
    bool m_destroying = false;
    bool m_inTransaction = false;
    bool m_inRetry = false;
    bool m_hasPendingTheme = false;
    ThemePtr m_pendingTheme;
};

} // namespace animatedwidgets
