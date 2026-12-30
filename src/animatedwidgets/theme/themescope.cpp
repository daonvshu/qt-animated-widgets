#include "animatedwidgets/theme/themescope.h"

#include "animatedwidgets/theme/internal/nativestylesheetcontroller.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QCoreApplication>
#include <QEvent>
#include <QThread>
#include <QTimer>
#include <QWidget>

#include <utility>

namespace animatedwidgets {

ThemeScopeGlobalStateProxy::ThemeScopeGlobalStateProxy(ThemeScope& storage, StateSet states)
    : Base(storage, states)
{
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::hover() const {
    return withState(StyleState::Hover);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::pressed() const {
    return withState(StyleState::Pressed);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::focus() const {
    return withState(StyleState::Focus);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::checked() const {
    return withState(StyleState::Checked);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::selected() const {
    return withState(StyleState::Selected);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::readOnly() const {
    return withState(StyleState::ReadOnly);
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::error() const {
    return withState(StyleState::Error);
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::backgroundColor(),
                                     WidgetStyleData::encodeFillColor(color));
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::backgroundColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setSurfaceColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::surfaceColor(),
                                     WidgetStyleData::encodeFillColor(color));
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setSurfaceColor(const QColor& color) && {
    setSurfaceColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setSurfaceColor(const SurfaceFill& fill) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::surfaceColor(), QVariant::fromValue(fill));
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setSurfaceColor(const SurfaceFill& fill) && {
    setSurfaceColor(fill);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setSurfaceColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::surfaceColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setSurfaceColor(InheritTag) && {
    setSurfaceColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setAccentColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::accentColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setAccentColor(const QColor& color) && {
    setAccentColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setAccentColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::accentColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setAccentColor(InheritTag) && {
    setAccentColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setTextColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::textColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setTextColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::textColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setBorderColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::borderColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setBorderColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::borderColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setSuccessColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::successColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setSuccessColor(const QColor& color) && {
    setSuccessColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setSuccessColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::successColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setSuccessColor(InheritTag) && {
    setSuccessColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setWarningColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::warningColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setWarningColor(const QColor& color) && {
    setWarningColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setWarningColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::warningColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setWarningColor(InheritTag) && {
    setWarningColor(Inherit);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setErrorColor(const QColor& color) & {
    storage().setGlobalStateProperty(states(), StylePropertyNames::errorColor(), color);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setErrorColor(const QColor& color) && {
    setErrorColor(color);
    return rebind();
}

ThemeScopeGlobalStateProxy& ThemeScopeGlobalStateProxy::setErrorColor(InheritTag) & {
    storage().clearGlobalStateProperty(states(), StylePropertyNames::errorColor());
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScopeGlobalStateProxy::setErrorColor(InheritTag) && {
    setErrorColor(Inherit);
    return rebind();
}

bool ThemeScope::isGuiThread() {
    return !QCoreApplication::instance() || QThread::currentThread() == QCoreApplication::instance()->thread();
}

QHash<const QWidget*, ThemeScope*>& ThemeScope::scopeRegistry() {
    static QHash<const QWidget*, ThemeScope*> registry;
    return registry;
}

ThemeScope::ThemeScope(QWidget* root, Mode mode, const Theme& theme)
    : QObject(root)
    , m_root(root)
    , m_mode(mode)
    , m_theme(mode == Mode::Replace && theme.isValid() ? theme.snapshot() : ThemeSnapshotPtr{})
    , m_patch(Theme::create(QStringLiteral("__scope__")))
    , m_nativeStyleSheetController(new NativeStyleSheetController)
{
}

ThemeScope* ThemeScope::createAndInitialize(QWidget* root, Mode mode, const Theme& theme,
                                            ThemeContext* explicitContext) {
    QPointer<QWidget> rootGuard(root);
    QPointer<ThemeScope> created(new ThemeScope(root, mode, theme));
    if (!created || !rootGuard)
        return nullptr;

    created->initializeAfterConstruct(explicitContext);
    if (!created || !rootGuard || created->isDetached() || created->rootWidget() != rootGuard.data())
        return nullptr;
    return created.data();
}

void ThemeScope::initializeAfterConstruct(ThemeContext* explicitContext) {
    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    if (!selfGuard || !rootGuard || isDetached())
        return;

    // If another scope is already registered on root, abort cleanly without touching its registration.
    if (ThemeScope* existing = find(rootGuard.data()); existing && existing != this) {
        detachFromRoot(DetachOrigin::Remove, false);
        if (selfGuard)
            delete selfGuard.data();
        return;
    }

    connect(rootGuard.data(), &QObject::destroyed, this, [this] {
        m_rootDestroyed = true;
        cancelPendingFlush();
        if (m_registeredKey) {
            if (scopeRegistry().value(m_registeredKey, nullptr) == this)
                scopeRegistry().remove(m_registeredKey);
            m_registeredKey = nullptr;
        }
    });
    rootGuard->installEventFilter(this);

    m_registeredKey = rootGuard.data();
    scopeRegistry().insert(m_registeredKey, this);
    bindExplicitContext(explicitContext);

    // Writing _aw_themeScope synchronously delivers QEvent::DynamicPropertyChange to root, which may
    // call ThemeScope::remove(root), recreate a replacement scope, or destroy root (D-050).
    rootGuard->setProperty("_aw_themeScope", QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(this)));
    if (!selfGuard || !rootGuard || isDetached() || m_root.data() != rootGuard.data())
        return;

    syncDescendantInheritStyleSheets();
    if (!selfGuard || !rootGuard || isDetached() || m_root.data() != rootGuard.data())
        return;

    if (m_explicitManager != nullptr || m_mode == Mode::Replace || m_hasPendingChanges || m_revision != 1) {
        ThemeManager::rebindSubtreeContextsOnly(rootGuard.data());
        if (!selfGuard || !rootGuard || isDetached() || m_root.data() != rootGuard.data())
            return;
        scheduleBatchedFlush();
    } else {
        m_committedRevision = m_revision;
        m_committedHiddenSynced = true;
    }
}

ThemeScope::~ThemeScope() {
    detachFromRoot(DetachOrigin::Destructor, !m_removing && !m_rootDestroyed);
}

bool ThemeScope::isDetached() const {
    return m_detached || m_removing || m_rootDestroyed || !m_root;
}

void ThemeScope::detachFromRoot(DetachOrigin origin, bool notifySubtree) {
    if (m_detached)
        return;

    // Establish detached/removing state before any call that can synchronously dispatch events
    // (DynamicPropertyChange, ChildRemoved) so nested remove() is idempotent and ThemeScope::find(root)
    // immediately stops returning this scope (D-050).
    m_detached = true;
    m_removing = true;
    cancelPendingFlush();

    const quintptr selfId = reinterpret_cast<quintptr>(this);
    if (m_registeredKey) {
        if (scopeRegistry().value(m_registeredKey, nullptr) == this)
            scopeRegistry().remove(m_registeredKey);
        m_registeredKey = nullptr;
    }

    QPointer<QWidget> rootGuard = m_root;
    m_root.clear();

    if (m_explicitManager) {
        m_explicitManager->unregisterScope(this);
        m_explicitManager.clear();
    }

    const bool rootAlive = !m_rootDestroyed && !rootGuard.isNull();
    QScopedPointer<NativeStyleSheetController> controller;
    controller.swap(m_nativeStyleSheetController);

    // Guard `this` across every call below that can dispatch events; avoid member reads afterward.
    QPointer<ThemeScope> selfGuard(this);
    auto detachFromRootWidget = [&]() {
        if (rootAlive && rootGuard) {
            if (selfGuard)
                rootGuard->removeEventFilter(selfGuard.data());
            if (rootGuard->property("_aw_themeScope").value<quintptr>() == selfId)
                rootGuard->setProperty("_aw_themeScope", QVariant());
        }
    };

    if (origin == DetachOrigin::Destructor) {
        // Already inside ~ThemeScope(): unparent first so a DynamicPropertyChange handler destroying
        // root cannot recursively double-delete `this`.
        if (rootAlive && parent())
            setParent(nullptr);
        detachFromRootWidget();
    } else {
        // Clear _aw_themeScope before setParent(nullptr) so a ChildRemoved handler cannot observe
        // a stale property even if it explicitly deletes `this`, then unparent before teardown callbacks.
        detachFromRootWidget();
        if (selfGuard && rootGuard && selfGuard->parent())
            selfGuard->setParent(nullptr);
    }

    if (notifySubtree && rootAlive && rootGuard
        && !QCoreApplication::closingDown() && isGuiThread()) {
        if (controller && controller->isTakingOver()) {
            QWidget* rawRoot = rootGuard.data();
            controller->release(
                rawRoot->styleSheet(), [rawRoot](const QString& qss) { rawRoot->setStyleSheet(qss); });
            if (rootGuard) {
                if (ThemeScope* replacement = find(rootGuard))
                    replacement->syncNativeStyleSheet();
            }
        }
        if (rootGuard)
            syncSubtreeNativeStyleSheets(rootGuard);
        if (rootGuard)
            ThemeManager::notifySubtreeTopologyChanged(rootGuard);
    }
}

ThemeScope* ThemeScope::create(QWidget* root, ThemeContext* explicitContext) {
    if (!root || !isGuiThread())
        return nullptr;

    QPointer<QWidget> rootGuard(root);
    if (ThemeScope* existing = find(root)) {
        QPointer<ThemeScope> existingGuard(existing);
        if (explicitContext != nullptr && existing->explicitContext() != explicitContext)
            existing->setExplicitContext(explicitContext);
        return (existingGuard && rootGuard && !existingGuard->isDetached()
                && existingGuard->rootWidget() == rootGuard.data())
            ? existingGuard.data()
            : nullptr;
    }

    return createAndInitialize(root, Mode::Inherit, Theme{}, explicitContext);
}

ThemeScope* ThemeScope::create(QWidget* root, const Theme& theme, ThemeContext* explicitContext) {
    if (!root || !isGuiThread())
        return nullptr;

    QPointer<QWidget> rootGuard(root);
    if (ThemeScope* existing = find(root)) {
        QPointer<ThemeScope> existingGuard(existing);
        if (explicitContext != nullptr && existing->explicitContext() != explicitContext) {
            existing->setExplicitContext(explicitContext);
            if (!existingGuard || !rootGuard || existingGuard->isDetached()
                || existingGuard->rootWidget() != rootGuard.data()) {
                return nullptr;
            }
        }
        existingGuard->applyReplaceTheme(theme);
        return (existingGuard && rootGuard && !existingGuard->isDetached()
                && existingGuard->rootWidget() == rootGuard.data())
            ? existingGuard.data()
            : nullptr;
    }

    return createAndInitialize(root, Mode::Replace, theme, explicitContext);
}

ThemeScope* ThemeScope::find(const QWidget* root) {
    if (!root)
        return nullptr;
    if (ThemeScope* local = scopeRegistry().value(root, nullptr))
        return local->isDetached() ? nullptr : local;
    // Cross-module lookup when AnimatedWidgets is statically linked into both host and dynamic plugins.
    const QVariant prop = root->property("_aw_themeScope");
    if (prop.isValid()) {
        const quintptr raw = prop.value<quintptr>();
        if (raw != 0) {
            auto* propScope = reinterpret_cast<ThemeScope*>(raw);
            if (propScope && !propScope->isDetached())
                return propScope;
        }
    }
    return nullptr;
}

void ThemeScope::remove(QWidget* root) {
    if (!root || !isGuiThread())
        return;

    QPointer<ThemeScope> existingGuard(find(root));
    if (!existingGuard || existingGuard->isDetached())
        return;

    existingGuard->detachFromRoot(DetachOrigin::Remove, true);
    if (existingGuard)
        delete existingGuard.data();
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
    if (!isGuiThread() || isDetached())
        return;

    ThemeManager* nextManager = context ? &context->themeManager() : nullptr;
    if (m_explicitManager.data() == nextManager)
        return;

    ThemeContext* previousContext = this->context();
    QVector<QPointer<ThemeScope>> affectedDescendants = collectDescendantInheritScopes(previousContext);

    bindExplicitContext(context);
    mergeScopeList(affectedDescendants, collectDescendantInheritScopes(this->context()));

    ++m_revision;
    for (const QPointer<ThemeScope>& candidate : affectedDescendants) {
        if (candidate && !candidate->isDetached())
            ++candidate->m_revision;
    }

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    syncNativeStyleSheet();
    if (!selfGuard || !rootGuard || isDetached())
        return;
    syncScopeListStyleSheets(affectedDescendants);
    if (!selfGuard || !rootGuard || isDetached())
        return;

    emit changed();
    if (!selfGuard || !rootGuard || isDetached())
        return;

    ThemeManager::notifySubtreeTopologyChanged(m_root);
}

ThemeScope::Mode ThemeScope::mode() const {
    return m_mode;
}

std::optional<Theme> ThemeScope::theme() const {
    if (!m_theme || !m_theme->isValid())
        return std::nullopt;
    return Theme::fromSnapshot(m_theme);
}

ThemeSnapshotPtr ThemeScope::themeSnapshot() const {
    return m_theme;
}

void ThemeScope::applyReplaceTheme(const Theme& theme) {
    if (!isGuiThread() || isDetached())
        return;

    const ThemeSnapshotPtr nextSnapshot = theme.isValid() ? theme.snapshot() : ThemeSnapshotPtr{};
    const bool modeChanged = (m_mode != Mode::Replace);
    const bool themeChanged =
        (!m_theme && nextSnapshot)
        || (m_theme && !nextSnapshot)
        || (m_theme && nextSnapshot && (*m_theme != *nextSnapshot));

    if (!modeChanged && !themeChanged)
        return;

    QPointer<ThemeScope> selfGuard(this);
    m_mode = Mode::Replace;
    m_theme = nextSnapshot;
    bumpRevisionTree();
    syncSelfAndDescendantStyleSheets();
    if (!selfGuard || isDetached())
        return;
    scheduleBatchedFlush();
}

ThemeScope& ThemeScope::setBackgroundColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBackgroundColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBackgroundColor(const SurfaceFill& fill) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBackgroundColor(fill);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBackgroundColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBackgroundColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setSurfaceColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setSurfaceColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setSurfaceColor(const SurfaceFill& fill) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setSurfaceColor(fill);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setSurfaceColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setSurfaceColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setAccentColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setAccentColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setAccentColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setAccentColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setTextColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setTextColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setTextColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setTextColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBorderColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBorderColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBorderColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBorderColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setSuccessColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setSuccessColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setSuccessColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setSuccessColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setWarningColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setWarningColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setWarningColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setWarningColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setErrorColor(const QColor& color) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setErrorColor(color);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setErrorColor(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setErrorColor(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setCornerRadius(int radius) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setCornerRadius(radius);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setCornerRadius(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setCornerRadius(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBorderWidth(qreal width) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBorderWidth(width);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setBorderWidth(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setBorderWidth(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setAnimationDuration(int milliseconds) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setAnimationDuration(milliseconds);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setAnimationDuration(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setAnimationDuration(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setEasingCurve(QEasingCurve::Type curve) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setEasingCurve(curve);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setEasingCurve(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setEasingCurve(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setHoverIntensity(qreal intensity) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setHoverIntensity(intensity);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setHoverIntensity(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setHoverIntensity(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setPressedIntensity(qreal intensity) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setPressedIntensity(intensity);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setPressedIntensity(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setPressedIntensity(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setCheckedIntensity(qreal intensity) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setCheckedIntensity(intensity);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setCheckedIntensity(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setCheckedIntensity(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setDisabledOpacity(qreal opacity) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setDisabledOpacity(opacity);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setDisabledOpacity(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setDisabledOpacity(Inherit);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setNativeStyleSheet(const QString& styleSheet) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setNativeStyleSheet(styleSheet);
    markPatchMutated(true);
    return *this;
}

ThemeScope& ThemeScope::setNativeStyleSheet(InheritTag) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setNativeStyleSheet(Inherit);
    markPatchMutated(true);
    return *this;
}

ThemeScopeGlobalStateProxy ThemeScope::hover() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Hover));
}

ThemeScopeGlobalStateProxy ThemeScope::pressed() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Pressed));
}

ThemeScopeGlobalStateProxy ThemeScope::focus() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Focus));
}

ThemeScopeGlobalStateProxy ThemeScope::checked() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Checked));
}

ThemeScopeGlobalStateProxy ThemeScope::selected() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Selected));
}

ThemeScopeGlobalStateProxy ThemeScope::disabled() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Disabled));
}

ThemeScopeGlobalStateProxy ThemeScope::readOnly() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::ReadOnly));
}

ThemeScopeGlobalStateProxy ThemeScope::error() {
    return ThemeScopeGlobalStateProxy(*this, StateSet(StyleState::Error));
}

ThemeScope& ThemeScope::setGlobalProperty(const QString& name, const QVariant& value) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setGlobalProperty(name, value);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::clearGlobalProperty(const QString& name) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.clearGlobalProperty(name);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::setGlobalStateProperty(StateSet states, const QString& name, const QVariant& value) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.setGlobalStateProperty(states, name, value);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::clearGlobalStateProperty(StateSet states, const QString& name) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.clearGlobalStateProperty(states, name);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::addWidgetStyle(const WidgetStyleData& style) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.addWidgetStyle(style);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::removeWidgetStyle(const StyleTargetKey& target) {
    if (!isGuiThread() || isDetached())
        return *this;
    if (!m_patch.containsWidgetStyle(target))
        return *this;
    m_patch.removeWidgetStyle(target);
    markPatchMutated();
    return *this;
}

bool ThemeScope::containsWidgetStyle(const StyleTargetKey& target) const {
    return m_patch.containsWidgetStyle(target);
}

ThemeScope& ThemeScope::addEffect(const EffectStyleData& effect) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.addEffect(effect);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::disableEffect(const QString& effectId) {
    if (!isGuiThread() || isDetached())
        return *this;
    m_patch.disableEffect(effectId);
    markPatchMutated();
    return *this;
}

ThemeScope& ThemeScope::removeEffect(const QString& effectId) {
    if (!isGuiThread() || isDetached())
        return *this;
    if (!m_patch.containsEffect(effectId))
        return *this;
    m_patch.removeEffect(effectId);
    markPatchMutated();
    return *this;
}

bool ThemeScope::containsEffect(const QString& effectId) const {
    return m_patch.containsEffect(effectId);
}

ThemeScope& ThemeScope::clear() {
    if (!isGuiThread() || isDetached() || !hasLocalOverrides())
        return *this;
    const bool hadQss = m_patch.hasNativeStyleSheet();
    m_patch.clear();
    markPatchMutated(hadQss);
    return *this;
}

ThemeCommitReport ThemeScope::apply() {
    if (!isGuiThread()) {
        ThemeCommitReport report;
        report.ok = false;
        StyleValidationError err;
        err.field = QStringLiteral("thread");
        err.message = QStringLiteral("ThemeScope::apply() must be called on the GUI thread");
        report.validationErrors.append(std::move(err));
        return report;
    }

    if (isDetached()) {
        ThemeCommitReport report;
        report.ok = false;
        StyleValidationError err;
        err.field = QStringLiteral("scope");
        err.message = QStringLiteral("ThemeScope is no longer attached to a valid widget");
        report.validationErrors.append(std::move(err));
        return report;
    }

    // Invalidate any queued auto-flush for this batch before committing so later timer delivery skips it.
    cancelPendingFlush();

    ThemeContext* activeCtx = context();
    if (!activeCtx) {
        ThemeCommitReport report;
        report.ok = false;
        return report;
    }
    return activeCtx->themeManager().commitScope(this, true);
}

bool ThemeScope::hasPendingChanges() const {
    return m_hasPendingChanges;
}

NativeStyleSheetPolicy ThemeScope::nativeStyleSheetPolicy() const {
    return m_nativeStyleSheetPolicy;
}

void ThemeScope::setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy) {
    if (!isGuiThread() || isDetached())
        return;
    if (m_nativeStyleSheetPolicy == policy && !m_nativeStyleSheetController->isTakingOver())
        return;

    QPointer<ThemeScope> selfGuard(this);
    QPointer<QWidget> rootGuard(m_root);
    const QString before = m_root->styleSheet();
    m_nativeStyleSheetPolicy = policy;
    syncNativeStyleSheet();
    if (!selfGuard || !rootGuard || isDetached())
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
    if (!isGuiThread() || isDetached())
        return;
    if (m_nativeStyleSheetPolicy == NativeStyleSheetPolicy::Preserve
        && !m_nativeStyleSheetController->isTakingOver()) {
        return;
    }

    QString managed;
    if (m_patch.hasNativeStyleSheet()) {
        managed = m_patch.nativeStyleSheet();
    } else {
        const ThemeSnapshotPtr active = effectiveThemeSnapshot();
        managed = active ? active->nativeStyleSheet() : QString();
    }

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
        if (scope && !scope->isDetached() && scope->mode() == Mode::Inherit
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
        if (!scope || scope->isDetached())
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
        if (scope && !scope->isDetached()) {
            ++scope->m_revision;
            if (scope->nativeStyleSheetPolicy() != NativeStyleSheetPolicy::Preserve)
                scope->syncNativeStyleSheet();
        }
    }
}

quint64 ThemeScope::revision() const {
    return m_revision;
}

quintptr ThemeScope::scopeIdentity() const {
    return reinterpret_cast<quintptr>(this);
}

ThemeSnapshotPtr ThemeScope::patchSnapshot() const {
    if (!m_patchSnapshot)
        m_patchSnapshot = m_patch.snapshot();
    return m_patchSnapshot;
}

bool ThemeScope::hasLocalOverrides() const {
    const ThemeSnapshotPtr snap = patchSnapshot();
    if (!snap)
        return false;
    return !snap->globalProperties().isEmpty()
        || !snap->globalStateProperties().isEmpty()
        || !snap->widgetStyles().isEmpty()
        || !snap->themeEffects().isEmpty()
        || snap->hasNativeStyleSheet();
}

ScopeLayerV2 ThemeScope::toLayerV2() const {
    ScopeLayerV2 layer;
    layer.mode = m_mode;
    layer.replaceTheme = m_theme;
    layer.patch = hasLocalOverrides() ? patchSnapshot() : ThemeSnapshotPtr{};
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
    cancelPendingFlush();
    QVector<QPointer<ThemeScope>> affectedDescendants = collectDescendantInheritScopes(dyingContext);
    if (m_explicitManager && &m_explicitManager->context() == dyingContext)
        m_explicitManager.clear();

    mergeScopeList(affectedDescendants, collectDescendantInheritScopes(context()));
    ++m_revision;
    for (const QPointer<ThemeScope>& candidate : affectedDescendants) {
        if (candidate && !candidate->isDetached())
            ++candidate->m_revision;
    }

    if (!isDetached() && !QCoreApplication::closingDown() && isGuiThread()) {
        QPointer<ThemeScope> selfGuard(this);
        QPointer<QWidget> rootGuard(m_root);
        syncNativeStyleSheet();
        if (!selfGuard || !rootGuard || isDetached())
            return;
        syncScopeListStyleSheets(affectedDescendants);
        if (!selfGuard || !rootGuard || isDetached())
            return;
        ThemeManager::rebindSubtreeContextsOnly(m_root);
    }
}

bool ThemeScope::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_root && event && event->type() == QEvent::ParentChange) {
        QPointer<ThemeScope> selfGuard(this);
        QPointer<QWidget> rootGuard(m_root);
        if (!isDetached() && isGuiThread()) {
            syncNativeStyleSheet();
            if (!rootGuard || !selfGuard || isDetached())
                return true;
            syncSubtreeNativeStyleSheets(m_root);
            if (!rootGuard || !selfGuard || isDetached())
                return true;
            ThemeManager::notifySubtreeTopologyChanged(m_root);
        }
        if (!rootGuard || !selfGuard)
            return true;
    }
    return QObject::eventFilter(watched, event);
}

void ThemeScope::markPatchMutated(bool affectsNativeStyleSheet) {
    m_patchSnapshot.reset();
    bumpRevisionTree();
    if (affectsNativeStyleSheet) {
        QPointer<ThemeScope> selfGuard(this);
        syncSelfAndDescendantStyleSheets();
        if (!selfGuard || isDetached())
            return;
    }
    scheduleBatchedFlush();
}

void ThemeScope::cancelPendingFlush() {
    ++m_flushToken;
    m_flushScheduled = false;
    m_hasPendingChanges = false;
}

void ThemeScope::scheduleBatchedFlush() {
    if (isDetached() || QCoreApplication::closingDown())
        return;

    m_hasPendingChanges = true;
    if (m_flushScheduled)
        return;

    m_flushScheduled = true;
    const quint64 token = ++m_flushToken;
    QPointer<ThemeScope> selfGuard(this);
    QTimer::singleShot(0, this, [selfGuard, token] {
        if (!selfGuard || selfGuard->isDetached() || QCoreApplication::closingDown())
            return;
        if (selfGuard->m_flushToken != token)
            return;

        selfGuard->m_flushScheduled = false;
        selfGuard->m_hasPendingChanges = false;
        ++selfGuard->m_flushToken;

        if (ThemeContext* activeCtx = selfGuard->context())
            (void)activeCtx->themeManager().commitScope(selfGuard.data(), false);
    });
}

void ThemeScope::syncSelfAndDescendantStyleSheets() {
    QPointer<ThemeScope> selfGuard(this);
    syncNativeStyleSheet();
    if (!selfGuard || isDetached())
        return;
    syncDescendantInheritStyleSheets();
}

void ThemeScope::emitChanged() {
    if (!isDetached())
        emit changed();
}

quint64 ThemeScope::committedRevision() const {
    return m_committedRevision;
}

bool ThemeScope::committedHiddenSynced() const {
    return m_committedHiddenSynced;
}

void ThemeScope::markCommitted(quint64 committedRev, bool hiddenSynced) {
    m_committedRevision = committedRev;
    m_committedHiddenSynced = hiddenSynced;
}

bool ThemeScope::hasPendingWorkFor(ThemeContext* ctx, bool explicitApply) const {
    if (isDetached() || !ctx)
        return false;
    if (m_revision != m_committedRevision)
        return true;
    if (explicitApply && !m_committedHiddenSynced)
        return true;

    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(m_root);
    for (ThemeBinding* binding : subtreeBindings) {
        if (!binding || binding->context() != ctx)
            continue;
        if (binding->isDirty() || (explicitApply && binding->isFailedForCurrentTarget()))
            return true;
    }
    return false;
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
        if (!candidate || candidate == this || candidate->isDetached())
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
        if (scope && !scope->isDetached()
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

void ThemeScope::bumpRevisionTree() {
    ++m_revision;
    bumpDescendantInheritRevisions();
}

void ThemeScope::bumpDescendantInheritRevisions() {
    const QVector<QPointer<ThemeScope>> descendants = collectDescendantInheritScopes(context());
    for (const QPointer<ThemeScope>& candidate : descendants) {
        if (candidate && !candidate->isDetached())
            ++candidate->m_revision;
    }
}

} // namespace animatedwidgets
