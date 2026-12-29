#include "animatedwidgets/theme/themebinding.h"

#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <QCoreApplication>
#include <QEvent>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <cstring>
#include <utility>

namespace animatedwidgets {

namespace {

class SafeFlagGuard final {
public:
    SafeFlagGuard(ThemeBinding* binding, bool& flagRef)
        : m_binding(binding)
        , m_flag(flagRef)
        , m_previous(flagRef)
    {
        flagRef = true;
    }

    ~SafeFlagGuard() {
        if (m_binding)
            m_flag = m_previous;
    }

private:
    QPointer<ThemeBinding> m_binding;
    bool& m_flag;
    bool m_previous = false;
};

class ScopeHashUtils final {
public:
    static quint64 mix(quint64 seed, quint64 value) {
        seed ^= value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
        return seed;
    }
};

} // namespace

ThemeBinding::ThemeBinding(QWidget* widget, StyleSelector selector, IThemeStyleAdapter* adapter,
                           ThemeContext* explicitContext)
    : QObject(widget)
    , m_widget(widget)
    , m_adapter(adapter)
    , m_explicitManager(explicitContext ? &explicitContext->themeManager() : nullptr)
    , m_selector(std::move(selector))
{
    if (m_adapter) {
        m_defaults = m_adapter->captureThemeDefaults();
        m_lastAppliedStyle = m_defaults;
    }

    setProperty("_aw_themeBinding", QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(this)));

    if (m_widget)
        m_widget->installEventFilter(this);

    refreshContextBinding();

    const ScopeSnapshot snapshot = captureScopeSnapshot();
    if (snapshot.effectiveTheme || snapshot.hasActiveScopePatches) {
        m_localDirty = true;
        if (m_widget && m_widget->isVisible())
            syncNow(true);
    } else {
        m_appliedGlobalRevision = m_boundManager ? m_boundManager->revision() : 0;
        m_appliedScopeHash = snapshot.scopeHash;
        m_appliedContext = snapshot.context;
        m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
        m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
        m_appliedPipelineTopologyVersion = m_adapter ? m_adapter->pipelineTopologyVersion() : 0;
        m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
        m_localDirty = false;
    }
}

ThemeBinding::~ThemeBinding() {
    setProperty("_aw_themeBinding", QVariant());
    if (m_anchorWidget)
        m_anchorWidget->removeEventFilter(this);
    anchoredBindings().remove(this);
    if (m_anchorDestroyedConnection)
        disconnect(m_anchorDestroyedConnection);
    if (m_boundManager)
        m_boundManager->unregisterBinding(this);
}

QSet<ThemeBinding*>& ThemeBinding::anchoredBindings() {
    static QSet<ThemeBinding*> registry;
    return registry;
}

QVector<ThemeBinding*> ThemeBinding::collectSubtreeBindings(QWidget* root) {
    QVector<ThemeBinding*> result;
    if (!root)
        return result;

    QSet<ThemeBinding*> seen;
    const QList<QObject*> objects = root->findChildren<QObject*>();
    result.reserve(objects.size() + anchoredBindings().size());
    for (QObject* obj : objects) {
        if (!obj)
            continue;
        ThemeBinding* binding = qobject_cast<ThemeBinding*>(obj);
        if (!binding && std::strcmp(obj->metaObject()->className(), "animatedwidgets::ThemeBinding") == 0) {
            const QVariant prop = obj->property("_aw_themeBinding");
            if (prop.isValid())
                binding = reinterpret_cast<ThemeBinding*>(prop.value<quintptr>());
        }
        if (binding && !seen.contains(binding)) {
            seen.insert(binding);
            result.append(binding);
        }
    }
    for (ThemeBinding* binding : anchoredBindings()) {
        if (binding && !seen.contains(binding) && binding->isInSubtree(root)) {
            seen.insert(binding);
            result.append(binding);
        }
    }
    return result;
}

QWidget* ThemeBinding::widget() const {
    return m_widget;
}

ThemeContext* ThemeBinding::context() const {
    if (m_boundManager)
        return &m_boundManager->context();
    return captureScopeSnapshot().context;
}

ThemeContext* ThemeBinding::explicitContext() const {
    return m_explicitManager ? &m_explicitManager->context() : nullptr;
}

void ThemeBinding::setExplicitContext(ThemeContext* context) {
    ThemeManager* nextManager = context ? &context->themeManager() : nullptr;
    if (m_explicitManager.data() == nextManager)
        return;

    m_explicitManager = nextManager;
    markLocalDirty();
    refreshContextBinding();
    if (m_widget && m_widget->isVisible()) {
        if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
            scheduleDeferredGlassRefresh();
    }
}

QWidget* ThemeBinding::anchorWidget() const {
    return m_anchorWidget;
}

void ThemeBinding::setAnchorWidget(QWidget* anchor) {
    if (m_anchorWidget.data() == anchor)
        return;

    if (m_anchorWidget)
        m_anchorWidget->removeEventFilter(this);
    if (m_anchorDestroyedConnection)
        disconnect(m_anchorDestroyedConnection);

    m_anchorWidget = anchor;
    if (m_anchorWidget) {
        anchoredBindings().insert(this);
        m_anchorWidget->installEventFilter(this);
        m_anchorDestroyedConnection = connect(m_anchorWidget, &QObject::destroyed, this, [this] {
            m_anchorWidget.clear();
            anchoredBindings().remove(this);
            markLocalDirty();
            refreshContextBinding();
            if (m_widget && m_widget->isVisible()) {
                if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                    scheduleDeferredGlassRefresh();
            }
        });
    } else {
        anchoredBindings().remove(this);
    }

    markLocalDirty();
    refreshContextBinding();
}

const StyleSelector& ThemeBinding::selector() const {
    return m_selector;
}

QString ThemeBinding::role() const {
    return m_selector.role;
}

void ThemeBinding::setRole(const QString& role) {
    if (m_selector.role == role)
        return;
    m_selector.role = role;
    markLocalDirty();
    if (m_widget && m_widget->isVisible()) {
        if (syncNow(false) == SyncOutcome::Applied && hasActiveGlass())
            scheduleDeferredGlassRefresh();
    }
}

const ResolvedStyle& ThemeBinding::defaults() const {
    return m_defaults;
}

void ThemeBinding::setDefaults(const ResolvedStyle& defaults) {
    if (m_defaults == defaults)
        return;
    m_defaults = defaults;
    if (!m_hasAppliedStyle)
        m_lastAppliedStyle = defaults;
    markLocalDirty();
}

void ThemeBinding::setDefaultGlass(const ResolvedGlass& glass) {
    if (m_defaults.glass == glass)
        return;
    m_defaults.glass = glass;
    if (!m_hasAppliedStyle)
        m_lastAppliedStyle.glass = glass;
    markLocalDirty();
}

const ResolvedStyle& ThemeBinding::lastAppliedStyle() const {
    return m_lastAppliedStyle;
}

bool ThemeBinding::hasAppliedStyle() const {
    return m_hasAppliedStyle;
}

const StyleRulePatch& ThemeBinding::explicitOverrides() const {
    return m_explicitOverrides;
}

ThemeBinding::SyncOutcome ThemeBinding::editExplicitOverrides(
    const std::function<void(StyleRulePatch&)>& editor,
    bool syncImmediately) {
    if (!editor)
        return SyncOutcome::Unchanged;

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    editor(m_explicitOverrides);
    if (!selfGuard || !widgetGuard)
        return SyncOutcome::Destroyed;

    m_explicitModifiedSinceSync = true;
    markLocalDirty();
    if (!syncImmediately)
        return SyncOutcome::Deferred;

    const ScopeSnapshot snapshot = captureScopeSnapshot();
    if (snapshot.effectiveTheme || snapshot.hasActiveScopePatches || m_hasAppliedStyle) {
        const SyncOutcome outcome = syncNow(true);
        if (outcome == SyncOutcome::Applied && selfGuard && widgetGuard && hasActiveGlass())
            scheduleDeferredGlassRefresh();
        return outcome;
    }
    return SyncOutcome::Unchanged;
}

void ThemeBinding::resetExplicitOverrides() {
    if (m_explicitOverrides.isEmpty())
        return;
    editExplicitOverrides([](StyleRulePatch& patch) { patch = StyleRulePatch{}; }, true);
}

bool ThemeBinding::isApplying() const {
    return m_applying;
}

bool ThemeBinding::isDirty() const {
    if (!m_widget)
        return false;
    if (m_localDirty)
        return true;

    const ScopeSnapshot snapshot = captureScopeSnapshot();
    if (!snapshot.context)
        return false;
    if (!m_boundManager || &m_boundManager->context() != snapshot.context)
        return true;
    if (snapshot.context != m_appliedContext)
        return true;
    if (snapshot.rendererRegistryRevision != m_appliedRendererRegistryRevision)
        return true;
    if (snapshot.effectRegistryRevision != m_appliedEffectRegistryRevision)
        return true;
    if (m_adapter && m_adapter->pipelineTopologyVersion() != m_appliedPipelineTopologyVersion)
        return true;
    if (snapshot.scopeHash != m_appliedScopeHash)
        return true;
    if (snapshot.dependsOnGlobalTheme != m_appliedDependsOnGlobal)
        return true;

    // Bindings behind a Replace scope do not depend on global theme revisions (S2-08).
    if (snapshot.dependsOnGlobalTheme
        && snapshot.context->themeManager().revision() != m_appliedGlobalRevision) {
        return true;
    }

    return false;
}

bool ThemeBinding::isFailedForCurrentTarget() const {
    return m_failedForCurrentTarget;
}

bool ThemeBinding::isInSubtree(const QWidget* ancestor) const {
    if (!ancestor || !m_widget)
        return false;
    for (const QWidget* cursor = m_widget; cursor; cursor = cursor->parentWidget()) {
        if (cursor == ancestor)
            return true;
    }
    for (const QWidget* cursor = m_anchorWidget; cursor; cursor = cursor->parentWidget()) {
        if (cursor == ancestor)
            return true;
    }
    return false;
}

bool ThemeBinding::hasActiveGlass() const {
    return m_adapter && m_adapter->hasActiveGlass();
}

void ThemeBinding::scheduleDeferredGlassRefresh() {
    if (!m_widget || !m_adapter || !m_widget->isVisible() || !m_adapter->hasActiveGlass())
        return;

    const QPointer<QWidget> widgetGuard(m_widget);
    const ThemeContext* expectedContext = m_appliedContext;
    const quint64 expectedGlobalRev = m_appliedGlobalRevision;
    const quint64 expectedScopeHash = m_appliedScopeHash;
    const quint64 expectedGeneration = ++m_glassRefreshGeneration;

    QTimer::singleShot(0, this, [=] {
        if (!widgetGuard || !m_adapter)
            return;
        if (m_glassRefreshGeneration != expectedGeneration)
            return;
        if (!widgetGuard->isVisible() || !m_adapter->hasActiveGlass())
            return;

        const ScopeSnapshot live = captureScopeSnapshot();
        if (live.context != expectedContext || live.scopeHash != expectedScopeHash)
            return;
        if (live.dependsOnGlobalTheme && live.context
            && live.context->themeManager().revision() != expectedGlobalRev) {
            return;
        }
        m_adapter->refreshGlassBackdrop();
    });
}

void ThemeBinding::markLocalDirty() {
    m_localDirty = true;
    m_failedForCurrentTarget = false;
    ++m_mutationCounter;
    if (m_inSync)
        m_resyncRequested = true;
}

void ThemeBinding::markEffectsDirty() {
    m_effectsDirty = true;
    markLocalDirty();
}

void ThemeBinding::clearFailureState() {
    m_failedForCurrentTarget = false;
}

void ThemeBinding::refreshContextBinding() {
    const ScopeSnapshot snapshot = captureScopeSnapshot();
    rebindManager(snapshot.context);
}

void ThemeBinding::handleContextDestroyed(ThemeContext* dyingContext) {
    if (m_explicitManager && &m_explicitManager->context() == dyingContext)
        m_explicitManager.clear();
    if (m_boundManager && &m_boundManager->context() == dyingContext)
        m_boundManager.clear();

    markLocalDirty();
    if (!QCoreApplication::closingDown() && m_widget)
        refreshContextBinding();
}

ThemeBinding::SyncOutcome ThemeBinding::ensureCurrentOutcome(bool immediate) {
    if (!m_widget || !m_adapter)
        return SyncOutcome::Destroyed;

    // Reentrant size queries inside Renderer factories use the last committed geometry without recursing (S2-03).
    if (m_inSync)
        return SyncOutcome::Deferred;

    refreshContextBinding();
    m_failedForCurrentTarget = false;
    if (!isDirty())
        return SyncOutcome::Unchanged;

    return syncNow(immediate);
}

ThemeBinding::SyncOutcome ThemeBinding::ensureCurrentOutcome(QWidget* widget, QWidget* anchor, bool immediate) {
    if (!widget)
        return SyncOutcome::Unchanged;
    ThemeBinding* binding = widget->findChild<ThemeBinding*>(QString(), Qt::FindDirectChildrenOnly);
    if (!binding)
        return SyncOutcome::Unchanged;
    if (anchor)
        binding->setAnchorWidget(anchor);
    return binding->ensureCurrentOutcome(immediate);
}

bool ThemeBinding::ensureCurrent(bool immediate) {
    const SyncOutcome outcome = ensureCurrentOutcome(immediate);
    return outcome != SyncOutcome::Failed && outcome != SyncOutcome::Destroyed;
}

bool ThemeBinding::ensureCurrent(QWidget* widget, QWidget* anchor, bool immediate) {
    const SyncOutcome outcome = ensureCurrentOutcome(widget, anchor, immediate);
    return outcome != SyncOutcome::Failed && outcome != SyncOutcome::Destroyed;
}

ThemeBinding::SyncOutcome ThemeBinding::syncNow(bool immediate, ThemeCommitDiagnostic* diagnosticOut) {
    if (!m_widget || !m_adapter)
        return SyncOutcome::Destroyed;

    if (m_inSync) {
        m_resyncRequested = true;
        return SyncOutcome::Deferred;
    }

    QPointer<ThemeBinding> selfGuard(this);
    QPointer<QWidget> widgetGuard(m_widget);
    SafeFlagGuard syncGuard(this, m_inSync);

    bool anyApplied = false;
    constexpr int kMaxResyncPasses = 4;

    for (int pass = 0; pass < kMaxResyncPasses; ++pass) {
        m_resyncRequested = false;

        const quint64 preMutation = m_mutationCounter;
        const ScopeSnapshot snapshot = captureScopeSnapshot();
        rebindManager(snapshot.context);

        const quint64 currentGlobalRev =
            snapshot.context ? snapshot.context->themeManager().revision() : 0;
        const quint64 currentPipelineTopology = m_adapter->pipelineTopologyVersion();

        // Unthemed mode: preserve constructor defaults and direct setter values untouched until a theme or scope activates.
        if (!snapshot.effectiveTheme && !snapshot.hasActiveScopePatches && !m_hasAppliedStyle) {
            m_appliedGlobalRevision = currentGlobalRev;
            m_appliedScopeHash = snapshot.scopeHash;
            m_appliedContext = snapshot.context;
            m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
            m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
            m_appliedPipelineTopologyVersion = currentPipelineTopology;
            m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
            m_localDirty = false;
            m_failedForCurrentTarget = false;
            return anyApplied ? SyncOutcome::Applied : SyncOutcome::Unchanged;
        }

        StyleResolveInput input;
        input.target = m_selector;
        input.defaults = m_defaults;
        input.globalTheme = snapshot.context ? snapshot.context->themeManager().currentSnapshot() : ThemeSnapshotPtr{};
        input.scopes = snapshot.layers;
        input.explicitOverrides = m_explicitOverrides;
        input.effectSchemas = snapshot.context ? &snapshot.context->effectSchemas() : nullptr;
        input.supportsShadowPatch = m_adapter->supportsShadowPatch();

        const StyleResolveResult resolved = StyleResolver::resolve(input);
        if (!selfGuard || !widgetGuard)
            return SyncOutcome::Destroyed;

        // If customizer or a callback mutated role, patch, context, or topology during resolve(), discard stale result.
        const ScopeSnapshot postResolveSnapshot = captureScopeSnapshot();
        if (m_resyncRequested || m_mutationCounter != preMutation
            || postResolveSnapshot.context != snapshot.context
            || postResolveSnapshot.scopeHash != snapshot.scopeHash) {
            continue;
        }

        if (!resolved.ok) {
            m_failedForCurrentTarget = true;
            if (diagnosticOut) {
                diagnosticOut->widget = m_widget;
                if (!resolved.errors.isEmpty()) {
                    const StyleValidationError& err = resolved.errors.first();
                    diagnosticOut->selector = err.selector;
                    diagnosticOut->field = err.field;
                    diagnosticOut->reason = err.message;
                } else {
                    diagnosticOut->selector = m_selector.toString();
                    diagnosticOut->reason = QStringLiteral("Style resolution failed");
                }
            }
            return SyncOutcome::Failed;
        }

        const StyleDiff diff = StyleDiff::compute(m_lastAppliedStyle, resolved.style);
        const bool forceFullSync = !m_hasAppliedStyle || m_explicitModifiedSinceSync || m_forceFullSyncNextPass;
        const bool forceRendererRebind =
            m_forceFullSyncNextPass
            || (snapshot.context != m_appliedContext)
            || (snapshot.rendererRegistryRevision != m_appliedRendererRegistryRevision);
        const bool forceEffectsRebind =
            m_forceFullSyncNextPass
            || m_effectsDirty
            || (snapshot.context != m_appliedContext)
            || (snapshot.effectRegistryRevision != m_appliedEffectRegistryRevision)
            || (currentPipelineTopology != m_appliedPipelineTopologyVersion);

        bool appliedThisPass = false;
        if (!diff.isEmpty() || forceFullSync || forceRendererRebind || forceEffectsRebind) {
            QString applyError;
            AdapterApplyResult applyResult = AdapterApplyResult::Unchanged;
            {
                SafeFlagGuard applyGuard(this, m_applying);
                applyResult = m_adapter->applyResolvedStyle(
                    resolved.style, diff, immediate, forceFullSync,
                    forceRendererRebind, forceEffectsRebind, &applyError);
            }

            if (!selfGuard || !widgetGuard || applyResult == AdapterApplyResult::Destroyed)
                return SyncOutcome::Destroyed;

            if (applyResult == AdapterApplyResult::PrecheckFailed
                || applyResult == AdapterApplyResult::ApplyFailed) {
                m_failedForCurrentTarget = true;
                if (diagnosticOut) {
                    diagnosticOut->widget = m_widget;
                    diagnosticOut->selector = m_selector.toString();
                    diagnosticOut->field = QStringLiteral("adapter");
                    diagnosticOut->reason = applyError.isEmpty()
                        ? QStringLiteral("Style adapter rejected resolved style")
                        : applyError;
                }
                return SyncOutcome::Failed;
            }

            if (applyResult == AdapterApplyResult::Applied) {
                anyApplied = true;
                appliedThisPass = true;
            }
        }

        // If a callback invalidated state during apply(), update the baseline to what was just written
        // and require a full sync on the next pass so returning to the original role/style cannot be skipped (LR-06).
        const ScopeSnapshot postApplySnapshot = captureScopeSnapshot();
        if (m_resyncRequested || m_mutationCounter != preMutation
            || postApplySnapshot.context != snapshot.context
            || postApplySnapshot.scopeHash != snapshot.scopeHash) {
            if (appliedThisPass) {
                m_lastAppliedStyle = resolved.style;
                m_hasAppliedStyle = true;
                m_forceFullSyncNextPass = true;
            }
            continue;
        }

        m_lastAppliedStyle = resolved.style;
        m_hasAppliedStyle = true;
        m_appliedGlobalRevision = currentGlobalRev;
        m_appliedScopeHash = snapshot.scopeHash;
        m_appliedContext = snapshot.context;
        m_appliedRendererRegistryRevision = snapshot.rendererRegistryRevision;
        m_appliedEffectRegistryRevision = snapshot.effectRegistryRevision;
        // Record only the topology version actually reconciled; callback mutations stay dirty for next sync.
        m_appliedPipelineTopologyVersion = currentPipelineTopology;
        m_appliedDependsOnGlobal = snapshot.dependsOnGlobalTheme;
        ++m_glassRefreshGeneration;
        m_localDirty = false;
        m_effectsDirty = false;
        m_explicitModifiedSinceSync = false;
        m_forceFullSyncNextPass = false;
        m_failedForCurrentTarget = false;
        return anyApplied ? SyncOutcome::Applied : SyncOutcome::Unchanged;
    }

    // Reached pass cap while still invalidated; keep dirty for subsequent sync rather than misreporting success.
    m_localDirty = true;
    return SyncOutcome::Deferred;
}

bool ThemeBinding::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_anchorWidget && event && event->type() == QEvent::ParentChange) {
        QPointer<QObject> watchedGuard(watched);
        QPointer<ThemeBinding> selfGuard(this);
        markLocalDirty();
        refreshContextBinding();
        if (m_widget && m_widget->isVisible()) {
            if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                scheduleDeferredGlassRefresh();
        }
        if (!watchedGuard || !selfGuard)
            return true;
    }
    if (watched == m_widget && event) {
        QPointer<QObject> watchedGuard(watched);
        QPointer<ThemeBinding> selfGuard(this);
        if (event->type() == QEvent::ParentChange) {
            markLocalDirty();
            refreshContextBinding();
            if (m_widget && m_widget->isVisible()) {
                if (syncNow(true) == SyncOutcome::Applied && hasActiveGlass())
                    scheduleDeferredGlassRefresh();
            }
            if (!watchedGuard || !selfGuard)
                return true;
        } else if (event->type() == QEvent::Show) {
            ensureCurrent(true);
            if (!watchedGuard || !selfGuard)
                return true;
            if (hasActiveGlass())
                scheduleDeferredGlassRefresh();
        }
    }
    return QObject::eventFilter(watched, event);
}

ThemeBinding::ScopeSnapshot ThemeBinding::captureScopeSnapshot() const {
    ScopeSnapshot snapshot;
    QVector<const ThemeScope*> leafToRoot;
    if (m_widget) {
        if (const ThemeScope* selfScope = ThemeScope::find(m_widget))
            leafToRoot.append(selfScope);
    }

    // Popups with a live anchor inherit scopes from the anchor chain; destroyed anchors fall back to parentWidget().
    const QWidget* startCursor = m_anchorWidget
        ? m_anchorWidget.data()
        : (m_widget ? m_widget->parentWidget() : nullptr);
    for (const QWidget* cursor = startCursor; cursor; cursor = cursor->parentWidget()) {
        if (const ThemeScope* scope = ThemeScope::find(cursor)) {
            if (!leafToRoot.contains(scope))
                leafToRoot.append(scope);
        }
    }

    ThemeContext* resolvedContext =
        m_explicitManager ? &m_explicitManager->context() : nullptr;
    if (!resolvedContext) {
        for (const ThemeScope* scope : leafToRoot) {
            if (ThemeContext* scopeCtx = scope->context()) {
                resolvedContext = scopeCtx;
                break;
            }
        }
    }
    if (!resolvedContext)
        resolvedContext = &ThemeContext::defaultContext();

    // Truncate ancestor scope chain at cross-context boundaries so foreign contexts never leak in (S2-04).
    QVector<const ThemeScope*> chain;
    chain.reserve(leafToRoot.size());
    for (const ThemeScope* scope : leafToRoot) {
        if (scope->context() != resolvedContext)
            break;
        chain.append(scope);
    }
    std::reverse(chain.begin(), chain.end());

    snapshot.context = resolvedContext;
    snapshot.rendererRegistryRevision = resolvedContext->rendererRegistry().revision();
    snapshot.effectRegistryRevision = resolvedContext->effectRegistry().revision();
    snapshot.layers.reserve(chain.size());

    int activeStart = 0;
    snapshot.dependsOnGlobalTheme = true;
    snapshot.effectiveTheme = resolvedContext->themeManager().currentSnapshot();
    for (int i = chain.size() - 1; i >= 0; --i) {
        if (chain.at(i)->mode() == ScopeMode::Replace) {
            activeStart = i;
            snapshot.dependsOnGlobalTheme = false;
            snapshot.effectiveTheme = chain.at(i)->themeSnapshot();
            break;
        }
    }

    // Hash only effective dependencies from activeStart downward so changes above Replace stay isolated (S2-08).
    quint64 hash = 0x517cc1b727220a95ULL;
    hash = ScopeHashUtils::mix(hash, reinterpret_cast<quintptr>(resolvedContext));
    hash = ScopeHashUtils::mix(hash, snapshot.dependsOnGlobalTheme ? 1ULL : 0ULL);
    for (int i = activeStart; i < chain.size(); ++i) {
        const ThemeScope* scope = chain.at(i);
        snapshot.layers.append(scope->toLayer());
        hash = ScopeHashUtils::mix(hash, scope->scopeIdentity());
        hash = ScopeHashUtils::mix(hash, scope->revision());

        if (!scope->fixedPatch().isEmpty() || !scope->themePatches().isEmpty()
            || scope->mode() == ScopeMode::Replace) {
            snapshot.hasActiveScopePatches = true;
        }
    }
    snapshot.scopeHash = hash;
    return snapshot;
}

void ThemeBinding::rebindManager(ThemeContext* newContext) {
    ThemeManager* nextManager = newContext ? &newContext->themeManager() : nullptr;
    if (m_boundManager.data() == nextManager)
        return;

    if (m_boundManager)
        m_boundManager->unregisterBinding(this);
    m_boundManager = nextManager;
    if (m_boundManager)
        m_boundManager->registerBinding(this);
}

} // namespace animatedwidgets
