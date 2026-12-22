#include "animatedwidgets/theme/themescope.h"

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
{
    scopeRegistry().insert(m_registeredKey, this);
    bindExplicitContext(explicitContext);

    if (m_root) {
        m_root->installEventFilter(this);
        connect(m_root, &QObject::destroyed, this, [this] {
            m_rootDestroyed = true;
            if (m_registeredKey) {
                scopeRegistry().remove(m_registeredKey);
                m_registeredKey = nullptr;
            }
        });
        ThemeManager::notifySubtreeTopologyChanged(m_root);
    }
}

ThemeScope::~ThemeScope() {
    if (m_registeredKey) {
        scopeRegistry().remove(m_registeredKey);
        m_registeredKey = nullptr;
    }

    if (m_explicitManager) {
        m_explicitManager->unregisterScope(this);
        m_explicitManager.clear();
    }

    if (!m_rootDestroyed && m_root && !QCoreApplication::closingDown() && isGuiThread())
        ThemeManager::notifySubtreeTopologyChanged(m_root);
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
    return scopeRegistry().value(root, nullptr);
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

    bindExplicitContext(context);
    ++m_revision;
    bumpDescendantInheritRevisions();

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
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
    m_mode = mode;
    bumpRevisionAndNotify();
}

ThemePtr ThemeScope::theme() const {
    return m_theme;
}

void ThemeScope::setTheme(const ThemePtr& theme) {
    if (!isGuiThread() || m_rootDestroyed || m_theme == theme)
        return;
    m_theme = theme;
    bumpRevisionAndNotify();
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

    const ThemePtr activeTheme = effectiveTheme();
    const ThemeTokens* activeTokens = activeTheme ? &activeTheme->tokens() : nullptr;
    const QString activeThemeId = activeTheme ? activeTheme->id() : QString();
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

    const ThemePtr activeTheme = effectiveTheme();
    const bool isActiveTarget = activeTheme && activeTheme->id() == themeId;
    const ThemeTokens* tokens = isActiveTarget ? &activeTheme->tokens() : nullptr;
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

ThemePtr ThemeScope::effectiveTheme() const {
    ThemeContext* targetCtx = context();
    for (const QWidget* cursor = m_root; cursor; cursor = cursor->parentWidget()) {
        if (const ThemeScope* scope = find(cursor)) {
            if (scope->context() != targetCtx)
                break;
            if (scope->mode() == Mode::Replace)
                return scope->theme();
        }
    }
    return targetCtx ? targetCtx->themeManager().theme() : ThemePtr{};
}

void ThemeScope::handleContextDestroyed(ThemeContext* dyingContext) {
    if (m_explicitManager && &m_explicitManager->context() == dyingContext)
        m_explicitManager.clear();

    ++m_revision;
    bumpDescendantInheritRevisions();

    if (!m_rootDestroyed && m_root && !QCoreApplication::closingDown() && isGuiThread())
        ThemeManager::rebindSubtreeContextsOnly(m_root);
}

bool ThemeScope::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_root && event && event->type() == QEvent::ParentChange) {
        QPointer<ThemeScope> selfGuard(this);
        QPointer<QWidget> rootGuard(m_root);
        if (!m_rootDestroyed && m_root && isGuiThread())
            ThemeManager::notifySubtreeTopologyChanged(m_root);
        if (!rootGuard || !selfGuard)
            return true;
    }
    return QObject::eventFilter(watched, event);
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
    if (!m_root)
        return;

    ThemeContext* myContext = context();
    const auto& registry = scopeRegistry();
    for (auto it = registry.cbegin(); it != registry.cend(); ++it) {
        ThemeScope* candidate = it.value();
        if (!candidate || candidate == this || !candidate->m_root || candidate->m_rootDestroyed)
            continue;
        if (candidate->m_mode == Mode::Replace)
            continue;
        if (candidate->context() != myContext)
            continue;

        bool blocked = false;
        bool isDescendant = false;
        for (const QWidget* cursor = candidate->m_root->parentWidget(); cursor; cursor = cursor->parentWidget()) {
            if (cursor == m_root) {
                isDescendant = true;
                break;
            }
            if (const ThemeScope* mid = find(cursor)) {
                if (mid->m_mode == Mode::Replace || mid->context() != myContext) {
                    blocked = true;
                    break;
                }
            }
        }
        if (isDescendant && !blocked)
            ++candidate->m_revision;
    }
}

} // namespace animatedwidgets
