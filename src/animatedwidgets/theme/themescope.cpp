#include "animatedwidgets/theme/themescope.h"

#include "animatedwidgets/theme/internal/nativestylesheetcontroller.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QCoreApplication>
#include <QEvent>
#include <QThread>
#include <QWidget>

#include <utility>

namespace animatedwidgets {

bool ThemeScope::isGuiThread() {
    return !QCoreApplication::instance() || QThread::currentThread() == QCoreApplication::instance()->thread();
}

QHash<const QWidget*, ThemeScope*>& ThemeScope::scopeRegistry() {
    static QHash<const QWidget*, ThemeScope*> registry;
    return registry;
}

ThemeScope::ThemeScope(QWidget* root, Mode mode, ThemeContext* explicitContext)
    : QObject(root)
    , m_root(root)
    , m_registeredKey(root)
    , m_mode(mode)
    , m_nativeStyleSheetController(new NativeStyleSheetController)
{
    scopeRegistry().insert(m_registeredKey, this);
    bindExplicitContext(explicitContext);

    if (m_root) {
        m_root->setProperty("_aw_themeScope", QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(this)));
        m_root->installEventFilter(this);
        connect(m_root, &QObject::destroyed, this, [this] {
            m_rootDestroyed = true;
            if (m_registeredKey) {
                scopeRegistry().remove(m_registeredKey);
                m_registeredKey = nullptr;
            }
        });
        syncDescendantInheritStyleSheets();
        ThemeManager::notifySubtreeTopologyChanged(m_root);
    }
}

ThemeScope::~ThemeScope() {
    if (m_registeredKey) {
        scopeRegistry().remove(m_registeredKey);
        m_registeredKey = nullptr;
    }

    if (!m_rootDestroyed && m_root)
        m_root->setProperty("_aw_themeScope", QVariant());

    if (m_explicitManager) {
        m_explicitManager->unregisterScope(this);
        m_explicitManager.clear();
    }

    if (!m_rootDestroyed && m_root && !QCoreApplication::closingDown() && isGuiThread()) {
        if (m_nativeStyleSheetController && m_nativeStyleSheetController->isTakingOver()) {
            QWidget* root = m_root.data();
            m_nativeStyleSheetController->release(
                root->styleSheet(), [root](const QString& qss) { root->setStyleSheet(qss); });
        }
        syncSubtreeNativeStyleSheets(m_root);
        ThemeManager::notifySubtreeTopologyChanged(m_root);
    }
}

ThemeScope* ThemeScope::ensure(QWidget* root, Mode mode, ThemeContext* explicitContext) {
    if (!root || !isGuiThread())
        return nullptr;

    if (ThemeScope* existing = find(root))
        return existing;

    return new ThemeScope(root, mode, explicitContext);
}

ThemeScope* ThemeScope::find(const QWidget* root) {
    if (!root)
        return nullptr;
    if (ThemeScope* local = scopeRegistry().value(root, nullptr))
        return local;
    // Cross-module lookup when AnimatedWidgets is statically linked into both host and dynamic plugins.
    const QVariant prop = root->property("_aw_themeScope");
    if (prop.isValid()) {
        const quintptr raw = prop.value<quintptr>();
        if (raw != 0)
            return reinterpret_cast<ThemeScope*>(raw);
    }
    return nullptr;
}

QWidget* ThemeScope::rootWidget() const {
    return m_root;
}

ThemeContext* ThemeScope::context() const {
    if (m_explicitManager)
        return &m_explicitManager->context();

    if (m_root) {
        for (const QWidget* cursor = m_root->parentWidget(); cursor; cursor = cursor->parentWidget()) {
            if (const ThemeScope* ancestor = find(cursor)) {
                if (ancestor->m_explicitManager)
                    return &ancestor->m_explicitManager->context();
            }
        }
    }

    return &ThemeContext::defaultContext();
}

ThemeContext* ThemeScope::explicitContext() const {
    return m_explicitManager ? &m_explicitManager->context() : nullptr;
}

bool ThemeScope::hasExplicitContext() const {
    return !m_explicitManager.isNull();
}

void ThemeScope::setExplicitContext(ThemeContext* context) {
    if (!isGuiThread() || m_rootDestroyed)
        return;

    ThemeManager* nextManager = context ? &context->themeManager() : nullptr;
    if (m_explicitManager.data() == nextManager)
        return;

    // Collect descendant Inherit scopes under both old and new contexts so children explicitly pinned
    // to the old context still refresh when this scope crosses a context boundary (S4-02).
    ThemeContext* previousContext = this->context();
    QVector<QPointer<ThemeScope>> affectedDescendants = collectDescendantInheritScopes(previousContext);

    bindExplicitContext(context);
    mergeScopeList(affectedDescendants, collectDescendantInheritScopes(this->context()));

    ++m_revision;
    for (const QPointer<ThemeScope>& candidate : affectedDescendants) {
        if (candidate && !candidate->m_rootDestroyed)
            ++candidate->m_revision;
    }

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    syncNativeStyleSheet();
    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return;
    syncScopeListStyleSheets(affectedDescendants);
    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return;

    emit changed();
    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return;

    ThemeManager::notifySubtreeTopologyChanged(m_root);
}

ThemeScope::Mode ThemeScope::mode() const {
    return m_mode;
}

void ThemeScope::setMode(Mode mode) {
    if (!isGuiThread() || m_rootDestroyed || m_mode == mode)
        return;
    QPointer<ThemeScope> selfGuard(this);
    m_mode = mode;
    syncNativeStyleSheet();
    if (!selfGuard || m_rootDestroyed)
        return;
    syncDescendantInheritStyleSheets();
    if (!selfGuard || m_rootDestroyed)
        return;
    bumpRevisionAndNotify();
}

std::optional<Theme> ThemeScope::theme() const {
    if (!m_theme || !m_theme->isValid())
        return std::nullopt;
    return Theme::fromSnapshot(m_theme);
}

ThemeSnapshotPtr ThemeScope::themeSnapshot() const {
    return m_theme;
}

void ThemeScope::setTheme(const Theme& theme) {
    if (!isGuiThread() || m_rootDestroyed)
        return;

    const ThemeSnapshotPtr nextSnapshot = theme.isValid() ? theme.snapshot() : ThemeSnapshotPtr{};
    const bool unchanged =
        (!m_theme && !nextSnapshot)
        || (m_theme && nextSnapshot && (*m_theme == *nextSnapshot));
    if (unchanged)
        return;

    QPointer<ThemeScope> selfGuard(this);
    m_theme = nextSnapshot;
    syncNativeStyleSheet();
    if (!selfGuard || m_rootDestroyed)
        return;
    syncDescendantInheritStyleSheets();
    if (!selfGuard || m_rootDestroyed)
        return;
    bumpRevisionAndNotify();
}

void ThemeScope::clearTheme() {
    setTheme(Theme{});
}

NativeStyleSheetPolicy ThemeScope::nativeStyleSheetPolicy() const {
    return m_nativeStyleSheetPolicy;
}

void ThemeScope::setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy) {
    if (!isGuiThread() || m_rootDestroyed || !m_root)
        return;
    if (m_nativeStyleSheetPolicy == policy && !m_nativeStyleSheetController->isTakingOver())
        return;
    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    const QString before = m_root->styleSheet();
    m_nativeStyleSheetPolicy = policy;
    syncNativeStyleSheet();
    // Conflict slots connected directly to nativeStyleSheetConflict may destroy this scope (S4-08).
    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return;
    if (m_root->styleSheet() != before) {
        const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(m_root);
        for (ThemeBinding* binding : subtreeBindings) {
            if (binding && binding->hasActiveGlass())
                binding->scheduleDeferredGlassRefresh();
        }
    }
}

void ThemeScope::syncNativeStyleSheet() {
    if (!isGuiThread() || m_rootDestroyed || !m_root)
        return;
    if (m_nativeStyleSheetPolicy == NativeStyleSheetPolicy::Preserve
        && !m_nativeStyleSheetController->isTakingOver()) {
        return;
    }

    const ThemeSnapshotPtr active = effectiveThemeSnapshot();
    const QString managed = active ? active->nativeStyleSheet() : QString();
    QWidget* root = m_root.data();
    QString conflict;
    const bool ok = m_nativeStyleSheetController->apply(
        m_nativeStyleSheetPolicy, managed, root->styleSheet(),
        [root](const QString& qss) { root->setStyleSheet(qss); },
        &conflict);
    if (!ok) {
        m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
        if (!conflict.isEmpty())
            emit nativeStyleSheetConflict(conflict);
    }
}

void ThemeScope::syncNativeStyleSheetsForContext(ThemeContext* context) {
    if (!context || !isGuiThread())
        return;

    const QList<ThemeScope*> snapshot = scopeRegistry().values();
    QVector<QPointer<ThemeScope>> targets;
    targets.reserve(snapshot.size());
    for (ThemeScope* scope : snapshot) {
        if (scope && !scope->m_rootDestroyed && scope->mode() == Mode::Inherit
            && scope->context() == context
            && !scope->hasReplaceAncestorInSameContext()
            && scope->nativeStyleSheetPolicy() != NativeStyleSheetPolicy::Preserve) {
            targets.append(scope);
        }
    }
    for (const QPointer<ThemeScope>& scope : targets) {
        if (scope)
            scope->syncNativeStyleSheet();
    }
}

void ThemeScope::syncSubtreeNativeStyleSheets(QWidget* root) {
    if (!root || !isGuiThread())
        return;

    const QList<ThemeScope*> snapshot = scopeRegistry().values();
    QVector<QPointer<ThemeScope>> targets;
    targets.reserve(snapshot.size());
    for (ThemeScope* scope : snapshot) {
        if (!scope || scope->m_rootDestroyed || !scope->m_root)
            continue;
        if (scope->mode() == Mode::Replace)
            continue;

        bool blocked = false;
        bool inSubtree = false;
        for (const QWidget* cursor = scope->m_root; cursor; cursor = cursor->parentWidget()) {
            if (cursor == root) {
                inSubtree = true;
                break;
            }
            if (cursor != scope->m_root) {
                if (const ThemeScope* mid = find(cursor)) {
                    // Only a Replace boundary isolates descendants from ancestor context/theme changes (S4-02).
                    if (mid->mode() == Mode::Replace) {
                        blocked = true;
                        break;
                    }
                }
            }
        }
        if (inSubtree && !blocked)
            targets.append(scope);
    }

    for (const QPointer<ThemeScope>& scope : targets) {
        if (scope && !scope->m_rootDestroyed) {
            ++scope->m_revision;
            if (scope->nativeStyleSheetPolicy() != NativeStyleSheetPolicy::Preserve)
                scope->syncNativeStyleSheet();
        }
    }
}

bool ThemeScope::updatePatch(const std::function<void(ThemePatch&)>& editor,
                             QVector<StyleValidationError>* errors) {
    if (!isGuiThread()) {
        if (errors) {
            StyleValidationError err;
            err.field = QStringLiteral("thread");
            err.message = QStringLiteral("ThemeScope::updatePatch() must be called on the GUI thread");
            *errors = {std::move(err)};
        }
        return false;
    }

    if (m_rootDestroyed || !m_root)
        return false;
    if (!editor)
        return true;

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);

    ThemePatch candidate = m_fixedPatch.detachedCopy();
    editor(candidate);

    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return false;

    const ThemeSnapshotPtr activeTheme = effectiveThemeSnapshot();
    const ThemeTokens* activeTokens = activeTheme ? LegacyThemeBridge::tokens(*activeTheme) : nullptr;
    const QString activeThemeId = activeTheme ? activeTheme->name() : QString();
    ThemeContext* activeCtx = context();
    const EffectSchemaTable* schemas = activeCtx ? &activeCtx->effectSchemas() : nullptr;

    const QVector<StyleValidationError> validationErrors =
        StyleResolver::validatePatch(candidate, activeTokens, schemas, activeThemeId, false);
    if (!validationErrors.isEmpty()) {
        if (errors)
            *errors = validationErrors;
        return false;
    }

    if (errors)
        errors->clear();

    m_fixedPatch = candidate.detachedCopy();
    bumpRevisionAndNotify();
    return true;
}

bool ThemeScope::updatePatchFor(const QString& themeId, const std::function<void(ThemePatch&)>& editor,
                                QVector<StyleValidationError>* errors) {
    if (!isGuiThread()) {
        if (errors) {
            StyleValidationError err;
            err.themeId = themeId;
            err.field = QStringLiteral("thread");
            err.message = QStringLiteral("ThemeScope::updatePatchFor() must be called on the GUI thread");
            *errors = {std::move(err)};
        }
        return false;
    }

    if (m_rootDestroyed || !m_root || themeId.trimmed().isEmpty() || !editor)
        return false;

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);

    ThemePatch candidate = m_themePatches.value(themeId).detachedCopy();
    editor(candidate);

    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return false;

    const ThemeSnapshotPtr activeTheme = effectiveThemeSnapshot();
    const bool isActiveTarget = activeTheme && activeTheme->name() == themeId;
    const ThemeTokens* tokens = isActiveTarget ? LegacyThemeBridge::tokens(*activeTheme) : nullptr;
    ThemeContext* activeCtx = context();
    const EffectSchemaTable* schemas = activeCtx ? &activeCtx->effectSchemas() : nullptr;

    const QVector<StyleValidationError> validationErrors =
        StyleResolver::validatePatch(candidate, tokens, schemas, themeId, false);
    if (!validationErrors.isEmpty()) {
        if (errors)
            *errors = validationErrors;
        return false;
    }

    if (errors)
        errors->clear();

    if (candidate.isEmpty())
        m_themePatches.remove(themeId);
    else
        m_themePatches.insert(themeId, candidate.detachedCopy());

    bumpRevisionAndNotify();
    return true;
}

void ThemeScope::clearPatch() {
    if (!isGuiThread() || m_rootDestroyed || m_fixedPatch.isEmpty())
        return;
    m_fixedPatch.clear();
    bumpRevisionAndNotify();
}

void ThemeScope::clearPatchFor(const QString& themeId) {
    if (!isGuiThread() || m_rootDestroyed)
        return;
    if (m_themePatches.remove(themeId))
        bumpRevisionAndNotify();
}

void ThemeScope::setCustomizer(Customizer customizer) {
    if (!isGuiThread() || m_rootDestroyed)
        return;
    m_customizer = std::move(customizer);
    bumpRevisionAndNotify();
}

const ThemePatch& ThemeScope::fixedPatch() const {
    return m_fixedPatch;
}

const QHash<QString, ThemePatch>& ThemeScope::themePatches() const {
    return m_themePatches;
}

quint64 ThemeScope::revision() const {
    return m_revision;
}

quintptr ThemeScope::scopeIdentity() const {
    return reinterpret_cast<quintptr>(this);
}

ScopeLayer ThemeScope::toLayer() const {
    ScopeLayer layer;
    layer.mode = m_mode;
    layer.theme = m_theme;
    layer.fixedPatch = m_fixedPatch;
    layer.themePatches = m_themePatches;
    layer.customizer = m_customizer;
    return layer;
}

ThemeSnapshotPtr ThemeScope::effectiveThemeSnapshot() const {
    ThemeContext* targetCtx = context();
    for (const QWidget* cursor = m_root; cursor; cursor = cursor->parentWidget()) {
        if (const ThemeScope* scope = find(cursor)) {
            if (scope->context() != targetCtx)
                break;
            if (scope->mode() == Mode::Replace)
                return scope->themeSnapshot();
        }
    }
    return targetCtx ? targetCtx->themeManager().currentSnapshot() : ThemeSnapshotPtr{};
}

std::optional<Theme> ThemeScope::effectiveTheme() const {
    const ThemeSnapshotPtr snap = effectiveThemeSnapshot();
    if (!snap || !snap->isValid())
        return std::nullopt;
    return Theme::fromSnapshot(snap);
}

void ThemeScope::handleContextDestroyed(ThemeContext* dyingContext) {
    QVector<QPointer<ThemeScope>> affectedDescendants = collectDescendantInheritScopes(dyingContext);
    if (m_explicitManager && &m_explicitManager->context() == dyingContext)
        m_explicitManager.clear();

    mergeScopeList(affectedDescendants, collectDescendantInheritScopes(context()));
    ++m_revision;
    for (const QPointer<ThemeScope>& candidate : affectedDescendants) {
        if (candidate && !candidate->m_rootDestroyed)
            ++candidate->m_revision;
    }

    if (!m_rootDestroyed && m_root && !QCoreApplication::closingDown() && isGuiThread()) {
        QPointer<ThemeScope> selfGuard(this);
        QPointer<QWidget> rootGuard(m_root);
        syncNativeStyleSheet();
        if (!selfGuard || !rootGuard || m_rootDestroyed)
            return;
        syncScopeListStyleSheets(affectedDescendants);
        if (!selfGuard || !rootGuard || m_rootDestroyed)
            return;
        ThemeManager::rebindSubtreeContextsOnly(m_root);
    }
}

bool ThemeScope::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_root && event && event->type() == QEvent::ParentChange) {
        QPointer<ThemeScope> selfGuard(this);
        QPointer<QWidget> rootGuard(m_root);
        if (!m_rootDestroyed && m_root && isGuiThread()) {
            // Re-sync this scope and all unblocked Inherit descendants (including those pinned to the old context).
            syncNativeStyleSheet();
            if (!rootGuard || !selfGuard)
                return true;
            syncSubtreeNativeStyleSheets(m_root);
            if (!rootGuard || !selfGuard)
                return true;
            ThemeManager::notifySubtreeTopologyChanged(m_root);
        }
        if (!rootGuard || !selfGuard)
            return true;
    }
    return QObject::eventFilter(watched, event);
}

bool ThemeScope::hasReplaceAncestorInSameContext() const {
    if (!m_root)
        return false;
    ThemeContext* myContext = context();
    for (const QWidget* cursor = m_root->parentWidget(); cursor; cursor = cursor->parentWidget()) {
        if (const ThemeScope* ancestor = find(cursor)) {
            if (ancestor->context() != myContext)
                break;
            if (ancestor->mode() == Mode::Replace)
                return true;
        }
    }
    return false;
}

QVector<QPointer<ThemeScope>> ThemeScope::collectDescendantInheritScopes(ThemeContext* matchContext) const {
    QVector<QPointer<ThemeScope>> result;
    if (!m_root || !matchContext)
        return result;

    const auto& registry = scopeRegistry();
    for (auto it = registry.cbegin(); it != registry.cend(); ++it) {
        ThemeScope* candidate = it.value();
        if (!candidate || candidate == this || !candidate->m_root || candidate->m_rootDestroyed)
            continue;
        if (candidate->m_mode == Mode::Replace)
            continue;
        if (candidate->context() != matchContext)
            continue;

        bool blocked = false;
        bool isDescendant = false;
        for (const QWidget* cursor = candidate->m_root->parentWidget(); cursor; cursor = cursor->parentWidget()) {
            if (cursor == m_root) {
                isDescendant = true;
                break;
            }
            if (const ThemeScope* mid = find(cursor)) {
                if (mid->m_mode == Mode::Replace || mid->context() != matchContext) {
                    blocked = true;
                    break;
                }
            }
        }
        if (isDescendant && !blocked)
            result.append(candidate);
    }
    return result;
}

void ThemeScope::mergeScopeList(QVector<QPointer<ThemeScope>>& target,
                                const QVector<QPointer<ThemeScope>>& addition) {
    for (const QPointer<ThemeScope>& scope : addition) {
        if (scope && !target.contains(scope))
            target.append(scope);
    }
}

void ThemeScope::syncScopeListStyleSheets(const QVector<QPointer<ThemeScope>>& scopes) {
    for (const QPointer<ThemeScope>& scope : scopes) {
        if (scope && !scope->m_rootDestroyed
            && scope->nativeStyleSheetPolicy() != NativeStyleSheetPolicy::Preserve) {
            scope->syncNativeStyleSheet();
        }
    }
}

void ThemeScope::syncDescendantInheritStyleSheets() {
    syncScopeListStyleSheets(collectDescendantInheritScopes(context()));
}

void ThemeScope::bindExplicitContext(ThemeContext* explicitContext) {
    if (m_explicitManager)
        m_explicitManager->unregisterScope(this);

    m_explicitManager = explicitContext ? &explicitContext->themeManager() : nullptr;
    if (m_explicitManager)
        m_explicitManager->registerScope(this);
}

void ThemeScope::bumpRevisionAndNotify() {
    ++m_revision;
    bumpDescendantInheritRevisions();

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    emit changed();
    if (!selfGuard || !rootGuard || m_rootDestroyed)
        return;

    if (ThemeContext* activeCtx = context())
        activeCtx->themeManager().notifyScopeChanged(this);
}

void ThemeScope::bumpDescendantInheritRevisions() {
    const QVector<QPointer<ThemeScope>> descendants = collectDescendantInheritScopes(context());
    for (const QPointer<ThemeScope>& candidate : descendants) {
        if (candidate && !candidate->m_rootDestroyed)
            ++candidate->m_revision;
    }
}

} // namespace animatedwidgets
