#include "animatedwidgets/theme/thememanager.h"

#include "animatedwidgets/theme/internal/nativestylesheetcontroller.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/themescope.h"

#include <QApplication>
#include <QCoreApplication>
#include <QHash>
#include <QSet>
#include <QThread>
#include <QWidget>

namespace animatedwidgets {

namespace {

// Suspends updates only on top-level windows that were originally enabled, preserving disabled windows.
class WindowUpdateBatch final {
public:
    explicit WindowUpdateBatch(const QVector<QPointer<ThemeBinding>>& bindings) {
        QSet<QWidget*> seenWindows;
        for (const QPointer<ThemeBinding>& binding : bindings) {
            if (!binding)
                continue;
            QWidget* widget = binding->widget();
            if (!widget || !widget->isVisible())
                continue;
            QWidget* topWindow = widget->window();
            if (!topWindow || seenWindows.contains(topWindow))
                continue;
            seenWindows.insert(topWindow);
            if (topWindow->updatesEnabled()) {
                topWindow->setUpdatesEnabled(false);
                m_suspendedWindows.append(topWindow);
            }
        }
    }

    ~WindowUpdateBatch() {
        for (const QPointer<QWidget>& window : m_suspendedWindows) {
            if (window)
                window->setUpdatesEnabled(true);
        }
    }

private:
    QVector<QPointer<QWidget>> m_suspendedWindows;
};

} // namespace

ThemeManager::ThemeManager(ThemeContext& context)
    : m_context(context)
    , m_nativeStyleSheetController(new NativeStyleSheetController)
{
}

ThemeManager::~ThemeManager() = default;

bool ThemeManager::isGuiThread() {
    return !QCoreApplication::instance() || QThread::currentThread() == QCoreApplication::instance()->thread();
}

void ThemeManager::scheduleGlassRefreshes(const QVector<QPointer<ThemeBinding>>& candidates) {
    for (const QPointer<ThemeBinding>& binding : candidates) {
        if (binding && binding->hasActiveGlass())
            binding->scheduleDeferredGlassRefresh();
    }
}

ThemeManager& ThemeManager::instance() {
    return ThemeContext::defaultContext().themeManager();
}

ThemeContext& ThemeManager::context() {
    return m_context;
}

const ThemeContext& ThemeManager::context() const {
    return m_context;
}

ThemePtr ThemeManager::theme() const {
    return m_theme;
}

quint64 ThemeManager::revision() const {
    return m_revision;
}

NativeStyleSheetPolicy ThemeManager::nativeStyleSheetPolicy() const {
    return m_nativeStyleSheetPolicy;
}

void ThemeManager::setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy) {
    if (!isGuiThread() || m_destroying)
        return;

    // Only the host-designated context may take over qApp styleSheet (R4).
    if (!m_context.allowsApplicationStyleSheet())
        return;

    if (m_nativeStyleSheetPolicy == policy && !m_nativeStyleSheetController->isTakingOver())
        return;

    m_nativeStyleSheetPolicy = policy;
    if (m_theme || policy == NativeStyleSheetPolicy::Preserve) {
        QPointer<ThemeManager> selfGuard(this);
        QString conflict;
        bool qssChanged = false;
        const bool ok = applyApplicationStyleSheet(m_theme, &conflict, &qssChanged);
        if (!ok && !conflict.isEmpty())
            emit nativeStyleSheetConflict(conflict);
        if (!selfGuard || m_destroying)
            return;
        if (qssChanged)
            scheduleGlassRefreshes(m_bindings);
    }
}

bool ThemeManager::applyApplicationStyleSheet(const ThemePtr& theme, QString* conflictOut,
                                              bool* styleSheetChangedOut) {
    if (styleSheetChangedOut)
        *styleSheetChangedOut = false;
    if (!m_context.allowsApplicationStyleSheet())
        return true;

    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return true;

    const QString before = app->styleSheet();
    const QString managed = theme ? theme->nativeStyleSheet() : QString();
    const bool ok = m_nativeStyleSheetController->apply(
        m_nativeStyleSheetPolicy, managed, before,
        [app](const QString& qss) { app->setStyleSheet(qss); },
        conflictOut);
    if (!ok)
        m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    if (styleSheetChangedOut)
        *styleSheetChangedOut = (app->styleSheet() != before);
    return ok;
}

void ThemeManager::releaseApplicationStyleSheet() {
    if (!isGuiThread())
        return;

    m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    if (!m_nativeStyleSheetController || !m_nativeStyleSheetController->isTakingOver())
        return;

    if (QCoreApplication::closingDown())
        return;

    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return;

    const QString before = app->styleSheet();
    QString conflict;
    const bool ok = m_nativeStyleSheetController->release(
        before, [app](const QString& qss) { app->setStyleSheet(qss); }, &conflict);
    if (!ok && !conflict.isEmpty() && !m_destroying)
        emit nativeStyleSheetConflict(conflict);
    if (app->styleSheet() != before && !m_destroying)
        scheduleGlassRefreshes(m_bindings);
}

void ThemeManager::syncInheritScopeStyleSheets() {
    ThemeScope::syncNativeStyleSheetsForContext(&m_context);
}

ThemeCommitReport ThemeManager::setTheme(const ThemePtr& theme) {
    ThemeCommitReport finalReport;
    if (!isGuiThread()) {
        ThemeCommitDiagnostic diag;
        diag.field = QStringLiteral("thread");
        diag.reason = QStringLiteral("ThemeManager::setTheme() must be called on the GUI thread");
        finalReport.failedCount = 1;
        finalReport.partialFailure = true;
        finalReport.diagnostics.append(std::move(diag));
        return finalReport;
    }

    if (m_destroying)
        return finalReport;

    // Last-Write-Wins for reentrant setTheme() calls triggered inside themeChanged listeners.
    if (m_inTransaction) {
        m_pendingTheme = theme;
        m_hasPendingTheme = true;
        finalReport.revision = m_revision;
        finalReport.themeId = theme ? theme->id() : QString();
        return finalReport;
    }

    m_inTransaction = true;
    ThemePtr targetTheme = theme;
    bool firstIteration = true;
    QPointer<ThemeManager> selfGuard(this);

    while (selfGuard) {
        m_hasPendingTheme = false;
        const bool isNewSnapshot = (targetTheme != m_theme);

        if (isNewSnapshot) {
            m_theme = targetTheme;
            ++m_revision;
            for (const QPointer<ThemeBinding>& binding : m_bindings) {
                if (binding)
                    binding->clearFailureState();
            }

            QString qssConflict;
            const bool qssOk = applyApplicationStyleSheet(m_theme, &qssConflict);
            if (!selfGuard || m_destroying)
                return finalReport;
            syncInheritScopeStyleSheets();
            if (!selfGuard || m_destroying)
                return finalReport;

            QVector<QPointer<ThemeBinding>> glassCandidates;
            finalReport = commitTargets(m_bindings, true, false, false, &glassCandidates);
            if (!qssOk && !qssConflict.isEmpty()) {
                ThemeCommitDiagnostic diag;
                diag.field = QStringLiteral("nativeStyleSheet");
                diag.reason = qssConflict;
                finalReport.diagnostics.append(std::move(diag));
            }
            if (!selfGuard)
                return finalReport;
            if (!qssOk && !qssConflict.isEmpty())
                emit nativeStyleSheetConflict(qssConflict);
            if (!selfGuard)
                return finalReport;
            emit themeChanged(m_theme);
            if (!selfGuard)
                return finalReport;
            emit commitCompleted(finalReport);
            if (!selfGuard)
                return finalReport;
            scheduleGlassRefreshes(glassCandidates);
        } else {
            // Re-submitting the identical snapshot only syncs currently visible, non-failed dirty bindings.
            QVector<QPointer<ThemeBinding>> syncableVisible;
            int deferredHidden = 0;
            for (const QPointer<ThemeBinding>& binding : m_bindings) {
                if (!binding || !binding->widget())
                    continue;
                if (!binding->isDirty())
                    continue;
                if (!binding->widget()->isVisible()) {
                    ++deferredHidden;
                    continue;
                }
                if (binding->isFailedForCurrentTarget())
                    continue;
                syncableVisible.append(binding);
            }

            if (syncableVisible.isEmpty()) {
                if (firstIteration) {
                    finalReport = ThemeCommitReport{};
                    finalReport.revision = m_revision;
                    finalReport.themeId = m_theme ? m_theme->id() : QString();
                    finalReport.deferredHiddenCount = deferredHidden;
                    finalReport.shortCircuited = true;
                }
            } else {
                QVector<QPointer<ThemeBinding>> glassCandidates;
                finalReport = commitTargets(syncableVisible, false, false, true, &glassCandidates);
                finalReport.deferredHiddenCount += deferredHidden;
                if (!selfGuard)
                    return finalReport;
                emit commitCompleted(finalReport);
                if (!selfGuard)
                    return finalReport;
                scheduleGlassRefreshes(glassCandidates);
            }
        }

        if (!selfGuard)
            return finalReport;
        firstIteration = false;
        if (!m_hasPendingTheme)
            break;
        targetTheme = std::move(m_pendingTheme);
    }

    if (selfGuard)
        m_inTransaction = false;
    return finalReport;
}

ThemeCommitReport ThemeManager::retryFailedBindings() {
    ThemeCommitReport report;
    if (!isGuiThread()) {
        ThemeCommitDiagnostic diag;
        diag.field = QStringLiteral("thread");
        diag.reason = QStringLiteral("ThemeManager::retryFailedBindings() must be called on the GUI thread");
        report.failedCount = 1;
        report.partialFailure = true;
        report.diagnostics.append(std::move(diag));
        return report;
    }

    if (m_destroying)
        return report;

    // Reject recursive retryFailedBindings() triggered inside commitCompleted() while keeping
    // failure flags intact so callers can retry explicitly once the underlying fault is fixed (LR-08).
    if (m_inRetry) {
        report.revision = m_revision;
        report.themeId = m_theme ? m_theme->id() : QString();
        report.shortCircuited = true;
        for (const QPointer<ThemeBinding>& binding : m_bindings) {
            if (binding && binding->widget() && binding->isFailedForCurrentTarget()) {
                ++report.failedCount;
                report.partialFailure = true;
            }
        }
        return report;
    }

    QVector<QPointer<ThemeBinding>> failedTargets;
    for (const QPointer<ThemeBinding>& binding : m_bindings) {
        if (!binding || !binding->widget())
            continue;
        if (binding->isFailedForCurrentTarget()) {
            binding->clearFailureState();
            failedTargets.append(binding);
        }
    }

    if (failedTargets.isEmpty()) {
        report.revision = m_revision;
        report.themeId = m_theme ? m_theme->id() : QString();
        report.shortCircuited = true;
        return report;
    }

    QPointer<ThemeManager> selfGuard(this);
    m_inRetry = true;
    QVector<QPointer<ThemeBinding>> glassCandidates;
    report = commitTargets(failedTargets, false, true, false, &glassCandidates);
    if (selfGuard && !m_destroying) {
        emit commitCompleted(report);
        if (selfGuard && !m_destroying)
            scheduleGlassRefreshes(glassCandidates);
    }
    if (selfGuard)
        m_inRetry = false;
    return report;
}

void ThemeManager::registerBinding(ThemeBinding* binding) {
    if (!binding || m_destroying)
        return;
    for (const QPointer<ThemeBinding>& existing : m_bindings) {
        if (existing == binding)
            return;
    }
    m_bindings.append(binding);
}

void ThemeManager::unregisterBinding(ThemeBinding* binding) {
    for (int i = m_bindings.size() - 1; i >= 0; --i) {
        if (!m_bindings.at(i) || m_bindings.at(i) == binding)
            m_bindings.removeAt(i);
    }
}

void ThemeManager::registerScope(ThemeScope* scope) {
    if (!scope || m_destroying)
        return;
    for (const QPointer<ThemeScope>& existing : m_scopes) {
        if (existing == scope)
            return;
    }
    m_scopes.append(scope);
}

void ThemeManager::unregisterScope(ThemeScope* scope) {
    for (int i = m_scopes.size() - 1; i >= 0; --i) {
        if (!m_scopes.at(i) || m_scopes.at(i) == scope)
            m_scopes.removeAt(i);
    }
}

void ThemeManager::notifyScopeChanged(ThemeScope* scope) {
    if (!isGuiThread() || m_destroying || !scope || !scope->rootWidget())
        return;

    QVector<QPointer<ThemeBinding>> affected;
    for (const QPointer<ThemeBinding>& binding : m_bindings) {
        if (!binding)
            continue;
        if (binding->isInSubtree(scope->rootWidget()) && binding->isDirty()) {
            binding->clearFailureState();
            affected.append(binding);
        }
    }

    if (!affected.isEmpty()) {
        QPointer<ThemeManager> selfGuard(this);
        QVector<QPointer<ThemeBinding>> glassCandidates;
        const ThemeCommitReport report = commitTargets(affected, false, false, false, &glassCandidates);
        if (selfGuard) {
            emit commitCompleted(report);
            if (selfGuard)
                scheduleGlassRefreshes(glassCandidates);
        }
    }
}

void ThemeManager::notifySubtreeTopologyChanged(QWidget* root) {
    if (!root || !isGuiThread())
        return;

    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(root);
    struct ManagerGroup {
        QPointer<ThemeManager> manager;
        QVector<QPointer<ThemeBinding>> bindings;
    };
    QHash<ThemeManager*, int> groupIndex;
    QVector<ManagerGroup> groups;
    for (ThemeBinding* binding : subtreeBindings) {
        if (!binding)
            continue;
        binding->markLocalDirty();
        binding->refreshContextBinding();
        if (ThemeContext* ctx = binding->context()) {
            ThemeManager* mgr = &ctx->themeManager();
            auto it = groupIndex.constFind(mgr);
            if (it == groupIndex.cend()) {
                groupIndex.insert(mgr, groups.size());
                groups.append(ManagerGroup{QPointer<ThemeManager>(mgr), {binding}});
            } else {
                groups[it.value()].bindings.append(binding);
            }
        }
    }

    for (const ManagerGroup& group : groups) {
        if (group.manager && !group.manager->m_destroying) {
            QVector<QPointer<ThemeBinding>> glassCandidates;
            group.manager->commitTargets(group.bindings, false, true, false, &glassCandidates);
            scheduleGlassRefreshes(glassCandidates);
        }
    }
}

void ThemeManager::rebindSubtreeContextsOnly(QWidget* root) {
    if (!root || !isGuiThread())
        return;

    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(root);
    for (ThemeBinding* binding : subtreeBindings) {
        if (!binding)
            continue;
        binding->markLocalDirty();
        binding->refreshContextBinding();
    }
}

void ThemeManager::detachAllOnContextDestroy() {
    m_destroying = true;
    releaseApplicationStyleSheet();

    const QVector<QPointer<ThemeScope>> scopes = std::move(m_scopes);
    m_scopes.clear();
    const QVector<QPointer<ThemeBinding>> bindings = std::move(m_bindings);
    m_bindings.clear();

    for (const QPointer<ThemeScope>& scope : scopes) {
        if (scope)
            scope->handleContextDestroyed(&m_context);
    }
    for (const QPointer<ThemeBinding>& binding : bindings) {
        if (binding)
            binding->handleContextDestroyed(&m_context);
    }
}

ThemeCommitReport ThemeManager::commitTargets(const QVector<QPointer<ThemeBinding>>& initialTargets,
                                              bool includeNewlyRegistered, bool immediate,
                                              bool skipAlreadyFailed,
                                              QVector<QPointer<ThemeBinding>>* glassRefreshCandidatesOut) {
    ThemeCommitReport report;
    report.revision = m_revision;
    report.themeId = m_theme ? m_theme->id() : QString();

    QPointer<ThemeManager> selfGuard(this);
    QVector<QPointer<ThemeBinding>> queue = initialTargets;
    QSet<ThemeBinding*> processed;

    {
        WindowUpdateBatch updateBatch(queue);

        while (!queue.isEmpty()) {
            const QVector<QPointer<ThemeBinding>> currentPass = std::move(queue);
            queue.clear();

            for (const QPointer<ThemeBinding>& binding : currentPass) {
                if (!binding || processed.contains(binding.data()))
                    continue;
                processed.insert(binding.data());

                QWidget* widget = binding->widget();
                if (!widget)
                    continue;
                if (!binding->isDirty())
                    continue;
                if (!widget->isVisible()) {
                    ++report.deferredHiddenCount;
                    continue;
                }
                if (skipAlreadyFailed && binding->isFailedForCurrentTarget())
                    continue;

                ThemeCommitDiagnostic diag;
                const ThemeBinding::SyncOutcome outcome = binding->syncNow(immediate, &diag);
                if (!selfGuard || m_destroying)
                    return report;
                if (outcome == ThemeBinding::SyncOutcome::Failed) {
                    ++report.failedCount;
                    report.partialFailure = true;
                    report.diagnostics.append(std::move(diag));
                } else if (outcome == ThemeBinding::SyncOutcome::Applied
                           || outcome == ThemeBinding::SyncOutcome::Unchanged) {
                    ++report.syncedCount;
                    if (glassRefreshCandidatesOut && binding && binding->hasActiveGlass())
                        glassRefreshCandidatesOut->append(binding);
                }
            }

            if (includeNewlyRegistered) {
                for (const QPointer<ThemeBinding>& candidate : m_bindings) {
                    if (candidate && !processed.contains(candidate.data()))
                        queue.append(candidate);
                }
            }
        }
    }

    return report;
}

} // namespace animatedwidgets
