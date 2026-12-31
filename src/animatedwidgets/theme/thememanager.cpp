#include "animatedwidgets/theme/thememanager.h"

#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/internal/nativestylesheetcontroller.h"
#include "animatedwidgets/theme/internal/widgetpropertybinding.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/themescope.h"

#include <QApplication>
#include <QCoreApplication>
#include <QHash>
#include <QCryptographicHash>
#include <QDir>
#include <QRegularExpression>
#include <QSet>
#include <QThread>
#include <QWidget>

#include <algorithm>
#include <utility>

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

// RAII guard restoring a bool flag only if the ThemeManager is still alive on scope exit.
class ManagerFlagGuard final {
public:
    ManagerFlagGuard(ThemeManager* owner, bool& flagRef)
        : m_owner(owner)
        , m_flag(flagRef)
        , m_previous(flagRef)
    {
        m_flag = true;
    }

    ~ManagerFlagGuard() {
        if (m_owner)
            m_flag = m_previous;
    }

private:
    QPointer<ThemeManager> m_owner;
    bool& m_flag;
    bool m_previous = false;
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

QString ThemeManager::normalizeThemeName(const QString& name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return {};
    // Always allocate an independent buffer so callers using QString::fromRawData cannot mutate stored names.
    return QString(trimmed.constData(), trimmed.size());
}

Theme ThemeManager::detachForQueue(const Theme& theme) {
    if (!theme.isValid())
        return {};
    return Theme::fromSnapshot(theme.snapshot());
}

ThemeCommitReport ThemeManager::makeOffThreadReport(const QString& methodName, const QString& targetName) {
    ThemeCommitReport report;
    report.ok = false;
    report.revision = 0;
    report.themeName = normalizeThemeName(targetName);

    const QString reason = QStringLiteral("ThemeManager::%1() must be called on the GUI thread").arg(methodName);

    StyleValidationError err;
    err.themeId = report.themeName;
    err.field = QStringLiteral("thread");
    err.message = reason;
    report.validationErrors.append(std::move(err));

    ThemeCommitDiagnostic diag;
    diag.field = QStringLiteral("thread");
    diag.reason = reason;
    report.diagnostics.append(std::move(diag));
    return report;
}

ThemeCommitReport ThemeManager::makeValidationFailureReport(quint64 currentRevision, const QString& themeName,
                                                            QVector<StyleValidationError> errors) {
    ThemeCommitReport report;
    report.ok = false;
    report.revision = currentRevision;
    report.themeName = themeName;
    report.diagnostics.reserve(errors.size());
    for (const StyleValidationError& err : errors) {
        ThemeCommitDiagnostic diag;
        diag.selector = err.selector;
        diag.field = err.field;
        diag.reason = err.message;
        report.diagnostics.append(std::move(diag));
    }
    report.validationErrors = std::move(errors);
    return report;
}

ThemeCommitReport ThemeManager::makeQueuedReport(quint64 currentRevision, const QString& themeName) {
    ThemeCommitReport report;
    report.ok = true;
    report.queued = true;
    report.revision = currentRevision;
    report.themeName = themeName;
    report.deferredReentrantCount = 1;
    return report;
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

int ThemeManager::findRegistryIndex(const QString& normalizedName) const {
    if (normalizedName.isEmpty())
        return -1;
    for (int i = 0; i < m_registry.size(); ++i) {
        if (m_registry.at(i).name == normalizedName)
            return i;
    }
    return -1;
}

bool ThemeManager::willContainThemeAfterQueue(const QString& normalizedName) const {
    if (normalizedName.isEmpty())
        return false;

    bool present = (findRegistryIndex(normalizedName) >= 0);
    for (const PendingOperation& op : m_pendingOps) {
        if (op.kind == PendingOperation::Kind::AddTheme) {
            if (op.theme.isValid() && op.theme.name() == normalizedName)
                present = true;
        } else if (op.kind == PendingOperation::Kind::RemoveTheme) {
            if (op.targetName == normalizedName)
                present = false;
        } else if (op.kind == PendingOperation::Kind::ClearThemes) {
            present = false;
        }
    }
    return present;
}

bool ThemeManager::validateSnapshot(const ThemeSnapshotPtr& snapshot,
                                    QVector<StyleValidationError>* errorsOut) const {
    if (!snapshot || !snapshot->isValid()) {
        StyleValidationError err;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Theme snapshot must have a non-empty name");
        if (errorsOut)
            *errorsOut = {std::move(err)};
        return false;
    }

    const EffectSchemaTable& schemas = m_context.effectSchemas();
    QVector<StyleValidationError> errors = StyleResolverV2::validateSnapshot(*snapshot, {}, &schemas);
    const auto catalog = m_context.codecContext();
    for (const auto& rule : snapshot->widgetStyles()) {
        const auto* schema = catalog.widget(rule.target().widgetType);
        StyleValidationError error;
        error.themeId = snapshot->name();
        error.selector = rule.target().toKey();
        if (schema && !schema->className.isEmpty()
            && !WidgetPropertyBinding::validateRule(catalog, *schema, rule, &error.field, &error.message))
            errors.append(error);
        const auto renderer = rule.renderer();
        if (renderer && renderer->isTypeLookup() && catalog.rendererId(*renderer->typeIndex()).isEmpty()) {
            error.field = QStringLiteral("renderer");
            error.message = QStringLiteral("Renderer type is not registered in this context");
            errors.append(error);
        }
    }

    if (!errors.isEmpty()) {
        if (errorsOut)
            *errorsOut = std::move(errors);
        return false;
    }

    if (errorsOut)
        errorsOut->clear();
    return true;
}

bool ThemeManager::validateTheme(const Theme& theme, ThemeSnapshotPtr* snapshotOut,
                                 QVector<StyleValidationError>* errorsOut) const {
    if (!theme.isValid()) {
        StyleValidationError err;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Theme must be valid with a non-empty name");
        if (errorsOut)
            *errorsOut = {std::move(err)};
        return false;
    }

    ThemeSnapshotPtr snap = theme.snapshot();
    if (!validateSnapshot(snap, errorsOut))
        return false;

    if (snapshotOut)
        *snapshotOut = std::move(snap);
    return true;
}

ThemeCommitReport ThemeManager::loadTheme(const QString& path, ThemeLoadError* error) {
    return loadTheme(path, ThemeLoadMode::Lenient, error);
}

ThemeCommitReport ThemeManager::loadTheme(const QString& path, ThemeLoadMode mode, ThemeLoadError* error) {
    if (!isGuiThread()) {
        auto report = makeOffThreadReport(QStringLiteral("loadTheme"), {});
        if (error)
            *error = {path, {}, QStringLiteral("Loading themes requires the GUI thread")};
        return report;
    }
    ThemeLoadError issue;
    QPointer<ThemeManager> guard(this);
    const auto revision = m_revision;
    const Theme loaded = Theme::load(path, m_context.codecContext(), mode, &issue);
    if (!guard) {
        if (error)
            *error = {path, {}, QStringLiteral("Theme manager was destroyed during loading")};
        return makeValidationFailureReport(revision, {}, {});
    }
    if (!loaded.isValid()) {
        if (error)
            *error = issue;
        StyleValidationError invalid;
        invalid.field = issue.path;
        invalid.path = issue.path;
        invalid.value = issue.value;
        invalid.message = issue.message();
        return makeValidationFailureReport(m_revision, {}, {invalid});
    }
    auto report = addTheme(loaded);
    if (error) {
        *error = {};
        if (!report.ok) {
            const auto first = report.validationErrors.value(0);
            *error = {path, first.field, first.message.isEmpty() ? QStringLiteral("Theme registration failed") : first.message};
        }
    }
    if (report.ok && report.themeName.isEmpty())
        report.themeName = loaded.name();
    return report;
}

ThemeBatchReport ThemeManager::loadThemes(const QString& directory, ThemeLoadMode mode) {
    ThemeBatchReport report;
    QDir dir(directory);
    if (!isGuiThread() || directory.isEmpty() || !dir.exists() || !dir.isReadable()) {
        report.ok = false;
        report.errors.append(ThemeLoadError{directory, {}, QStringLiteral("A readable directory and the GUI thread are required")});
        return report;
    }
    QPointer<ThemeManager> guard(this);
    const auto entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDir::Name);
    for (const auto& file : entries) {
        if (!file.isFile() || file.suffix().compare(QStringLiteral("json"), Qt::CaseInsensitive) != 0) {
            report.skipped.append(ThemeBatchReport::SkippedEntry{file.filePath(), QStringLiteral("Not a JSON file")});
            continue;
        }
        ThemeLoadError issue;
        const auto result = loadTheme(file.filePath(), mode, &issue);
        if (result.ok)
            report.succeededNames.append(result.themeName);
        else
            report.errors.append(issue);
        if (!guard) {
            report.errors.append(ThemeLoadError{directory, {}, QStringLiteral("Theme manager was destroyed during loading")});
            break;
        }
    }
    report.ok = report.errors.isEmpty();
    return report;
}

ThemeBatchReport ThemeManager::saveThemes(const QString& directory) const {
    ThemeBatchReport report;
    if (!isGuiThread() || directory.isEmpty() || directory.startsWith(QLatin1Char(':')) || !QDir().mkpath(directory)) {
        report.ok = false;
        report.errors.append(ThemeLoadError{directory, {}, QStringLiteral("A writable directory and the GUI thread are required")});
        return report;
    }
    const QDir dir(directory);
    static const QRegularExpression invalid(QStringLiteral(R"([<>:"/\\|?*\x00-\x1f])"));
    static const QRegularExpression reserved(QStringLiteral("^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])([.]|$)"),
                                             QRegularExpression::CaseInsensitiveOption);
    QSet<QString> occupied;
    QMap<QString, QString> files;
    QStringList names = themeNames();
    names.sort();
    for (const auto& name : names) {
        QString base = name;
        base.replace(invalid, QStringLiteral("_"));
        while (base.endsWith(QLatin1Char('.')) || base.endsWith(QLatin1Char(' ')))
            base.chop(1);
        if (base.isEmpty() || reserved.match(base).hasMatch())
            base.prepend(QLatin1Char('_'));
        QString candidate = base;
        int attempt = 0;
        while (occupied.contains(candidate.toCaseFolded())) {
            const QByteArray key = name.toUtf8() + QByteArray::number(attempt++);
            const QByteArray hash = QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex().left(10);
            candidate = base + QLatin1Char('-') + QString::fromLatin1(hash);
        }
        occupied.insert(candidate.toCaseFolded());
        files.insert(candidate + QStringLiteral(".json"), name);
    }
    const auto catalog = m_context.codecContext();
    QMap<QString, Theme> snapshots;
    for (const auto& name : names)
        snapshots.insert(name, *theme(name));
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QString path = dir.filePath(it.key());
        ThemeLoadError issue;
        if (snapshots.value(it.value()).save(path, catalog, &issue)) {
            report.succeededNames.append(it.value());
            report.exportedFiles.insert(it.value(), path);
        } else {
            report.errors.append(issue);
        }
    }
    report.ok = report.errors.isEmpty();
    return report;
}

ThemeCommitReport ThemeManager::addTheme(const Theme& theme) {
    if (!isGuiThread())
        return makeOffThreadReport(QStringLiteral("addTheme"), theme.name());
    if (m_destroying) {
        ThemeCommitReport report;
        report.ok = false;
        report.revision = m_revision;
        report.themeName = normalizeThemeName(theme.name());
        return report;
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::AddTheme;
    op.targetName = normalizeThemeName(theme.name());
    op.theme = detachForQueue(theme);

    if (m_inTransaction) {
        const QString queuedName = op.targetName;
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, queuedName);
    }

    return runTopLevelOperation(op);
}

bool ThemeManager::removeTheme(const QString& name) {
    if (!isGuiThread() || m_destroying)
        return false;

    const QString normalized = normalizeThemeName(name);
    if (normalized.isEmpty())
        return false;

    if (m_inTransaction) {
        if (!willContainThemeAfterQueue(normalized))
            return false;
        PendingOperation op;
        op.kind = PendingOperation::Kind::RemoveTheme;
        op.targetName = normalized;
        m_pendingOps.push_back(std::move(op));
        return true;
    }

    if (findRegistryIndex(normalized) < 0)
        return false;

    QPointer<ThemeManager> selfGuard(this);
    m_inTransaction = true;
    const bool removed = executeRemoveTheme(normalized);
    if (selfGuard && !m_destroying)
        drainPendingOperations();
    if (selfGuard)
        m_inTransaction = false;
    return removed;
}

void ThemeManager::clearThemes() {
    if (!isGuiThread() || m_destroying)
        return;

    if (m_inTransaction) {
        PendingOperation op;
        op.kind = PendingOperation::Kind::ClearThemes;
        m_pendingOps.push_back(std::move(op));
        return;
    }

    if (m_registry.isEmpty())
        return;

    QPointer<ThemeManager> selfGuard(this);
    m_inTransaction = true;
    executeClearThemes();
    if (selfGuard && !m_destroying)
        drainPendingOperations();
    if (selfGuard)
        m_inTransaction = false;
}

bool ThemeManager::containsTheme(const QString& name) const {
    return findRegistryIndex(normalizeThemeName(name)) >= 0;
}

QStringList ThemeManager::themeNames() const {
    QStringList names;
    names.reserve(m_registry.size());
    for (const RegistryEntry& entry : m_registry)
        names.append(entry.name);
    return names;
}

std::optional<Theme> ThemeManager::theme(const QString& name) const {
    const int idx = findRegistryIndex(normalizeThemeName(name));
    if (idx < 0)
        return std::nullopt;
    return Theme::fromSnapshot(m_registry.at(idx).snapshot);
}

std::optional<Theme> ThemeManager::currentTheme() const {
    if (!m_currentSnapshot || !m_currentSnapshot->isValid())
        return std::nullopt;
    return Theme::fromSnapshot(m_currentSnapshot);
}

QString ThemeManager::currentThemeName() const {
    return m_currentSnapshot ? m_currentSnapshot->name() : QString();
}

ThemeSnapshotPtr ThemeManager::currentSnapshot() const {
    return m_currentSnapshot;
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
    if (m_currentSnapshot || policy == NativeStyleSheetPolicy::Preserve) {
        QPointer<ThemeManager> selfGuard(this);
        QString conflict;
        bool qssChanged = false;
        const bool ok = applyApplicationStyleSheet(m_currentSnapshot, &conflict, &qssChanged);
        if (!ok && !conflict.isEmpty())
            emit nativeStyleSheetConflict(conflict);
        if (!selfGuard || m_destroying)
            return;
        if (qssChanged)
            scheduleGlassRefreshes(m_bindings);
    }
}

bool ThemeManager::applyApplicationStyleSheet(const ThemeSnapshotPtr& snapshot, QString* conflictOut,
                                              bool* styleSheetChangedOut) {
    if (styleSheetChangedOut)
        *styleSheetChangedOut = false;
    if (!m_context.allowsApplicationStyleSheet())
        return true;

    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return true;

    const QString before = app->styleSheet();
    const QString managed = snapshot ? snapshot->nativeStyleSheet() : QString();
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

void ThemeManager::syncAuxiliaryStates(const QVector<QPointer<ThemeBinding>>& bindings) {
    QPointer<ThemeManager> selfGuard(this);
    for (const QPointer<ThemeBinding>& binding : bindings) {
        if (!selfGuard || m_destroying)
            return;
        if (!binding || binding->context() != &m_context)
            continue;
        binding->syncAuxiliaryState();
    }
}

void ThemeManager::syncSubtreeAuxiliaryState(QWidget* root) {
    if (!root || m_destroying)
        return;

    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(root);
    QVector<QPointer<ThemeBinding>> guarded;
    guarded.reserve(subtreeBindings.size());
    for (ThemeBinding* binding : subtreeBindings) {
        if (binding && binding->context() == &m_context)
            guarded.append(binding);
    }
    syncAuxiliaryStates(guarded);
}

ThemeCommitReport ThemeManager::setTheme(const Theme& theme) {
    if (!isGuiThread())
        return makeOffThreadReport(QStringLiteral("setTheme"), theme.name());
    if (m_destroying) {
        ThemeCommitReport report;
        report.ok = false;
        report.revision = m_revision;
        report.themeName = normalizeThemeName(theme.name());
        return report;
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::SetThemeSnapshot;
    op.targetName = normalizeThemeName(theme.name());
    op.theme = detachForQueue(theme);

    if (m_inTransaction) {
        const QString queuedName = op.targetName;
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, queuedName);
    }

    return runTopLevelOperation(op);
}

ThemeCommitReport ThemeManager::setTheme(const QString& name) {
    const QString normalized = normalizeThemeName(name);
    if (!isGuiThread())
        return makeOffThreadReport(QStringLiteral("setTheme"), normalized);
    if (m_destroying) {
        ThemeCommitReport report;
        report.ok = false;
        report.revision = m_revision;
        report.themeName = normalized;
        return report;
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::SetThemeByName;
    op.targetName = normalized;

    if (m_inTransaction) {
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, normalized);
    }

    return runTopLevelOperation(op);
}

ThemeCommitReport ThemeManager::resetTheme() {
    if (!isGuiThread())
        return makeOffThreadReport(QStringLiteral("resetTheme"));
    if (m_destroying) {
        ThemeCommitReport report;
        report.ok = false;
        report.revision = m_revision;
        return report;
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::ResetTheme;

    if (m_inTransaction) {
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, QString());
    }

    return runTopLevelOperation(op);
}

ThemeCommitReport ThemeManager::retryFailedBindings() {
    if (!isGuiThread())
        return makeOffThreadReport(QStringLiteral("retryFailedBindings"));
    if (m_destroying) {
        ThemeCommitReport report;
        report.ok = false;
        report.revision = m_revision;
        report.themeName = currentThemeName();
        return report;
    }

    // Reject recursive retryFailedBindings() triggered inside commitCompleted() while keeping
    // failure flags intact so callers can retry explicitly once the underlying fault is fixed (LR-08).
    if (m_inRetry) {
        ThemeCommitReport report;
        report.ok = true;
        report.revision = m_revision;
        report.themeName = currentThemeName();
        report.shortCircuited = true;
        for (const QPointer<ThemeBinding>& binding : m_bindings) {
            if (binding && binding->widget() && binding->isFailedForCurrentTarget()) {
                ++report.failedCount;
                report.partialFailure = true;
            }
        }
        return report;
    }

    if (m_inTransaction) {
        const QString activeName = normalizeThemeName(currentThemeName());
        PendingOperation op;
        op.kind = PendingOperation::Kind::RetryFailedBindings;
        op.targetName = activeName;
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, activeName);
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::RetryFailedBindings;
    op.targetName = normalizeThemeName(currentThemeName());
    return runTopLevelOperation(op);
}

ThemeCommitReport ThemeManager::runTopLevelOperation(const PendingOperation& op) {
    QPointer<ThemeManager> selfGuard(this);
    m_inTransaction = true;
    m_attemptedScopesInTransaction.clear();
    const int queuedBefore = static_cast<int>(m_pendingOps.size());

    const bool notifyCompletion = (op.completion == ScopeCompletionMode::EmitCommitCompleted);
    ThemeCommitReport report = executeOperation(op, notifyCompletion);
    if (!selfGuard || m_destroying)
        return report;

    const int queuedCount = static_cast<int>(m_pendingOps.size()) - queuedBefore;
    if (queuedCount > 0)
        report.deferredReentrantCount = queuedCount;

    drainPendingOperations();
    if (selfGuard) {
        m_attemptedScopesInTransaction.clear();
        m_inTransaction = false;
    }
    return report;
}

ThemeCommitReport ThemeManager::executeOperation(const PendingOperation& op, bool fromQueue) {
    switch (op.kind) {
    case PendingOperation::Kind::AddTheme:
        return executeAddTheme(op.theme, fromQueue);
    case PendingOperation::Kind::SetThemeSnapshot:
        return executeSetThemeSnapshot(op.theme, fromQueue);
    case PendingOperation::Kind::SetThemeByName:
        return executeSetThemeByName(op.targetName, fromQueue);
    case PendingOperation::Kind::ResetTheme:
        return executeResetTheme(fromQueue);
    case PendingOperation::Kind::RemoveTheme:
        executeRemoveTheme(op.targetName);
        return ThemeCommitReport{};
    case PendingOperation::Kind::ClearThemes:
        executeClearThemes();
        return ThemeCommitReport{};
    case PendingOperation::Kind::RetryFailedBindings:
        return executeRetryFailedBindings(fromQueue);
    case PendingOperation::Kind::ApplyScope: {
        ScopeCommitRequest request;
        request.scope = op.scope;
        request.trigger = op.scopeTrigger;
        request.completion = op.completion;
        request.hopCount = op.contextHopCount;
        return executeApplyScope(request);
    }
    }
    return ThemeCommitReport{};
}

ThemeCommitReport ThemeManager::executeAddTheme(const Theme& theme, bool fromQueue) {
    QPointer<ThemeManager> selfGuard(this);

    // Step 1: Validate input before mutating any state.
    ThemeSnapshotPtr snap;
    QVector<StyleValidationError> validationErrors;
    const bool valid = validateTheme(theme, &snap, &validationErrors);
    if (!selfGuard || m_destroying)
        return makeValidationFailureReport(0, {}, std::move(validationErrors));
    if (!valid) {
        ThemeCommitReport report = makeValidationFailureReport(m_revision, theme.name(), std::move(validationErrors));
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    // Step 2: Commit registry entry (preserving first-registration order on replacement).
    const QString name = snap->name();
    const int existingIndex = findRegistryIndex(name);
    const bool wasNew = (existingIndex < 0);
    if (wasNew)
        m_registry.append(RegistryEntry{name, snap});
    else
        m_registry[existingIndex].snapshot = snap;

    const bool affectsCurrent =
        !wasNew && m_activeSource == ActiveSource::RegisteredTheme && m_activeRegisteredName == name;

    ThemeCommitReport report;
    QVector<QPointer<ThemeBinding>> glassCandidates;
    QString qssConflict;
    bool qssOk = true;
    bool snapshotActuallyChanged = false;

    if (affectsCurrent) {
        snapshotActuallyChanged = (!m_currentSnapshot || (*m_currentSnapshot != *snap));
        if (snapshotActuallyChanged) {
            report = publishSnapshotChange(snap, ActiveSource::RegisteredTheme, name, false, false,
                                           &glassCandidates, &qssConflict, &qssOk);
            if (!selfGuard || m_destroying)
                return report;
        } else {
            m_currentSnapshot = snap;
            report.ok = true;
            report.revision = m_revision;
            report.themeName = name;
            report.shortCircuited = true;
        }
    } else {
        report.ok = true;
        report.revision = m_revision;
        report.themeName = name;
    }

    // Step 4: Send this batch's notifications in deterministic order.
    if (wasNew) {
        emit themeAdded(name);
        if (!selfGuard || m_destroying)
            return report;
        emit themeListChanged();
        if (!selfGuard || m_destroying)
            return report;
    } else {
        emit themeUpdated(name);
        if (!selfGuard || m_destroying)
            return report;
    }

    if (affectsCurrent && snapshotActuallyChanged) {
        if (!qssOk && !qssConflict.isEmpty()) {
            emit nativeStyleSheetConflict(qssConflict);
            if (!selfGuard || m_destroying)
                return report;
        }
        emit themeChanged(name);
        if (!selfGuard || m_destroying)
            return report;
    }

    emit commitCompleted(report);
    if (!selfGuard || m_destroying)
        return report;

    if (!glassCandidates.isEmpty())
        scheduleGlassRefreshes(glassCandidates);

    return report;
}

ThemeCommitReport ThemeManager::executeSetThemeSnapshot(const Theme& theme, bool fromQueue) {
    QPointer<ThemeManager> selfGuard(this);

    // Step 1: Validate input; an invalid Theme is rejected and never interpreted as resetTheme() (D-001).
    ThemeSnapshotPtr snap;
    QVector<StyleValidationError> validationErrors;
    if (!theme.isValid()) {
        StyleValidationError err;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Theme must be valid with a non-empty name; use resetTheme() to clear");
        validationErrors.append(std::move(err));
        ThemeCommitReport report = makeValidationFailureReport(m_revision, QString(), std::move(validationErrors));
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    const bool valid = validateTheme(theme, &snap, &validationErrors);
    if (!selfGuard || m_destroying)
        return makeValidationFailureReport(0, {}, std::move(validationErrors));
    if (!valid) {
        ThemeCommitReport report = makeValidationFailureReport(m_revision, theme.name(), std::move(validationErrors));
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    QVector<QPointer<ThemeBinding>> glassCandidates;
    QString qssConflict;
    bool qssOk = true;
    ThemeCommitReport report = publishSnapshotChange(snap, ActiveSource::IndependentSnapshot, QString(), true,
                                                     fromQueue, &glassCandidates, &qssConflict, &qssOk);
    if (!selfGuard || m_destroying)
        return report;

    if (!glassCandidates.isEmpty())
        scheduleGlassRefreshes(glassCandidates);
    return report;
}

ThemeCommitReport ThemeManager::executeSetThemeByName(const QString& rawName, bool fromQueue) {
    QPointer<ThemeManager> selfGuard(this);
    const QString normalized = normalizeThemeName(rawName);

    // Step 1: Validate name and look up live registry entry (re-checked when drained from queue).
    if (normalized.isEmpty()) {
        StyleValidationError err;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Theme name must not be empty");
        ThemeCommitReport report = makeValidationFailureReport(m_revision, QString(), {std::move(err)});
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    const int idx = findRegistryIndex(normalized);
    if (idx < 0) {
        StyleValidationError err;
        err.themeId = normalized;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Unknown registered theme '%1'").arg(normalized);
        ThemeCommitReport report = makeValidationFailureReport(m_revision, normalized, {std::move(err)});
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    const RegistryEntry& entry = m_registry.at(idx);
    const QString registryName = entry.name;
    const ThemeSnapshotPtr snap = entry.snapshot;

    // Re-validate the registered snapshot against the context's live effect schemas (D-043).
    QVector<StyleValidationError> validationErrors;
    const bool valid = validateSnapshot(snap, &validationErrors);
    if (!selfGuard || m_destroying)
        return makeValidationFailureReport(0, {}, std::move(validationErrors));
    if (!valid) {
        ThemeCommitReport report =
            makeValidationFailureReport(m_revision, registryName, std::move(validationErrors));
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    QVector<QPointer<ThemeBinding>> glassCandidates;
    QString qssConflict;
    bool qssOk = true;
    ThemeCommitReport report = publishSnapshotChange(snap, ActiveSource::RegisteredTheme, registryName, true,
                                                     fromQueue, &glassCandidates, &qssConflict, &qssOk);
    if (!selfGuard || m_destroying)
        return report;

    if (!glassCandidates.isEmpty())
        scheduleGlassRefreshes(glassCandidates);
    return report;
}

ThemeCommitReport ThemeManager::executeResetTheme(bool fromQueue) {
    Q_UNUSED(fromQueue);
    QPointer<ThemeManager> selfGuard(this);

    QVector<QPointer<ThemeBinding>> glassCandidates;
    QString qssConflict;
    bool qssOk = true;
    ThemeCommitReport report = publishSnapshotChange(ThemeSnapshotPtr{}, ActiveSource::None, QString(), true,
                                                     fromQueue, &glassCandidates, &qssConflict, &qssOk);
    if (!selfGuard || m_destroying)
        return report;

    if (!glassCandidates.isEmpty())
        scheduleGlassRefreshes(glassCandidates);
    return report;
}

bool ThemeManager::executeRemoveTheme(const QString& rawName) {
    const QString normalized = normalizeThemeName(rawName);
    const int idx = findRegistryIndex(normalized);
    if (idx < 0)
        return false;

    m_registry.removeAt(idx);
    if (m_activeSource == ActiveSource::RegisteredTheme && m_activeRegisteredName == normalized) {
        // Keep the active visual snapshot intact and detach update association.
        m_activeSource = m_currentSnapshot ? ActiveSource::IndependentSnapshot : ActiveSource::None;
        m_activeRegisteredName.clear();
    }

    QPointer<ThemeManager> selfGuard(this);
    emit themeRemoved(normalized);
    if (!selfGuard || m_destroying)
        return true;
    emit themeListChanged();
    return true;
}

void ThemeManager::executeClearThemes() {
    if (m_registry.isEmpty())
        return;

    QStringList removedNames;
    removedNames.reserve(m_registry.size());
    for (const RegistryEntry& entry : m_registry)
        removedNames.append(entry.name);

    m_registry.clear();
    if (m_activeSource == ActiveSource::RegisteredTheme) {
        m_activeSource = m_currentSnapshot ? ActiveSource::IndependentSnapshot : ActiveSource::None;
        m_activeRegisteredName.clear();
    }

    QPointer<ThemeManager> selfGuard(this);
    for (const QString& name : removedNames) {
        emit themeRemoved(name);
        if (!selfGuard || m_destroying)
            return;
    }
    emit themeListChanged();
}

ThemeCommitReport ThemeManager::executeRetryFailedBindings(bool fromQueue) {
    QPointer<ThemeManager> selfGuard(this);
    ManagerFlagGuard retryGuard(this, m_inRetry);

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
        ThemeCommitReport report;
        report.ok = true;
        report.revision = m_revision;
        report.themeName = currentThemeName();
        report.shortCircuited = true;
        if (fromQueue && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    QVector<QPointer<ThemeBinding>> glassCandidates;
    ThemeCommitOptions options;
    options.immediate = true;
    ThemeCommitReport report = commitTargets(failedTargets, options, &glassCandidates);
    if (selfGuard && !m_destroying) {
        emit commitCompleted(report);
        if (selfGuard && !m_destroying)
            scheduleGlassRefreshes(glassCandidates);
    }
    return report;
}

ThemeCommitReport ThemeManager::executeApplyScope(const ScopeCommitRequest& request) {
    constexpr int kMaxScopeContextHops = 4;

    QPointer<ThemeManager> selfGuard(this);
    const QPointer<ThemeScope> scope = request.scope;
    const bool explicitApply = (request.trigger == ScopeCommitTrigger::ExplicitApply);
    const bool notifyCompletion = (request.completion == ScopeCompletionMode::EmitCommitCompleted);

    auto finishWithoutApply = [&](ThemeCommitReport report) {
        if (notifyCompletion && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    };

    ThemeCommitReport report;
    report.ok = true;
    report.revision = m_revision;
    report.themeName = currentThemeName();

    if (!scope || scope->isDetached()) {
        report.shortCircuited = true;
        return finishWithoutApply(std::move(report));
    }

    auto forwardIfContextSwitched = [&](ThemeContext* activeCtx, ThemeCommitReport* outReport) -> bool {
        if (!activeCtx || activeCtx->themeManager().m_destroying) {
            StyleValidationError err;
            err.field = QStringLiteral("context");
            err.message = QStringLiteral("ThemeScope has no active ThemeContext");
            *outReport = finishWithoutApply(
                makeValidationFailureReport(m_revision, currentThemeName(), {std::move(err)}));
            return true;
        }
        if (activeCtx == &m_context)
            return false;

        if (request.hopCount >= kMaxScopeContextHops) {
            StyleValidationError err;
            err.field = QStringLiteral("context");
            err.message = QStringLiteral("ThemeScope context changed repeatedly during apply");
            *outReport = finishWithoutApply(
                makeValidationFailureReport(m_revision, currentThemeName(), {std::move(err)}));
            return true;
        }

        // Transfer completion ownership cleanly to the target context's manager (D-051, D-055).
        ScopeCommitRequest forwarded;
        forwarded.scope = scope;
        forwarded.trigger = request.trigger;
        forwarded.completion = request.completion;
        forwarded.hopCount = request.hopCount + 1;
        *outReport = activeCtx->themeManager().commitScopeInternal(forwarded);
        return true;
    };

    // Re-check the scope's current context before validation so queued apply() requests that
    // switched context A -> B validate against B's schema and sync B's bindings.
    if (forwardIfContextSwitched(scope->context(), &report))
        return report;

    const quint64 targetRevision = scope->revision();
    const quint64 rendererRev = m_context.rendererRegistry().revision();
    const quint64 schemaRev = m_context.effectRegistry().revision();

    QVector<StyleValidationError> validationErrors;
    if (const ThemeSnapshotPtr patchSnap = scope->patchSnapshot(); patchSnap && scope->hasLocalOverrides()) {
        QVector<StyleValidationError> patchErrors;
        if (!validateSnapshot(patchSnap, &patchErrors))
            validationErrors.append(patchErrors);
        if (!selfGuard || m_destroying || !scope || scope->isDetached())
            return finishWithoutApply(makeValidationFailureReport(report.revision, report.themeName, std::move(validationErrors)));
        if (forwardIfContextSwitched(scope->context(), &report))
            return report;
    }
    if (scope->mode() == ScopeMode::Replace) {
        if (const ThemeSnapshotPtr replaceSnap = scope->themeSnapshot(); replaceSnap && replaceSnap->isValid()) {
            QVector<StyleValidationError> replaceErrors;
            if (!validateSnapshot(replaceSnap, &replaceErrors))
                validationErrors.append(replaceErrors);
            if (!selfGuard || m_destroying || !scope || scope->isDetached())
                return finishWithoutApply(makeValidationFailureReport(report.revision, report.themeName, std::move(validationErrors)));
            if (forwardIfContextSwitched(scope->context(), &report))
                return report;
        }
    }
    if (!validationErrors.isEmpty()) {
        ScopeAttemptRecord attempt;
        attempt.scope = scope;
        attempt.scopeRevision = targetRevision;
        attempt.globalRevision = m_revision;
        attempt.rendererRegistryRevision = rendererRev;
        attempt.effectRegistryRevision = schemaRev;
        attempt.explicitApply = explicitApply;
        attempt.validationFailed = true;
        m_attemptedScopesInTransaction.insert(scope.data(), std::move(attempt));

        const QString effectiveName = scope->effectiveThemeSnapshot()
            ? scope->effectiveThemeSnapshot()->name()
            : currentThemeName();
        return finishWithoutApply(makeValidationFailureReport(m_revision, effectiveName, std::move(validationErrors)));
    }

    scope->syncSelfAndDescendantStyleSheets();
    if (!selfGuard || m_destroying)
        return report;
    if (!scope || scope->isDetached()) {
        report.shortCircuited = true;
        return finishWithoutApply(std::move(report));
    }

    // Re-check context after QSS sync in case nativeStyleSheetConflict switched the scope's context.
    if (forwardIfContextSwitched(scope->context(), &report))
        return report;

    QPointer<QWidget> rootGuard(scope->rootWidget());
    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(rootGuard);
    QVector<QPointer<ThemeBinding>> affected;
    QVector<QPointer<ThemeBinding>> cleanBindings;
    affected.reserve(subtreeBindings.size());
    if (explicitApply)
        cleanBindings.reserve(subtreeBindings.size());
    for (ThemeBinding* binding : subtreeBindings) {
        if (!binding)
            continue;
        binding->refreshContextBinding();
        if (binding->context() != &m_context)
            continue;
        if (binding->isDirty() || (explicitApply && binding->isFailedForCurrentTarget())) {
            binding->clearFailureState();
            affected.append(binding);
        } else if (explicitApply) {
            cleanBindings.append(binding);
        }
    }

    const bool hasNewBatch = (scope->revision() != scope->committedRevision());
    const bool needsHiddenUpgrade = (explicitApply && !scope->committedHiddenSynced());
    if (affected.isEmpty() && !hasNewBatch && !needsHiddenUpgrade) {
        if (explicitApply && !cleanBindings.isEmpty()) {
            syncAuxiliaryStates(cleanBindings);
            if (!selfGuard || m_destroying)
                return report;
        }

        if (scope && !scope->isDetached() && scope->context() == &m_context) {
            ScopeAttemptRecord attempt;
            attempt.scope = scope;
            attempt.scopeRevision = targetRevision;
            attempt.globalRevision = m_revision;
            attempt.rendererRegistryRevision = rendererRev;
            attempt.effectRegistryRevision = schemaRev;
            attempt.explicitApply = explicitApply || scope->committedHiddenSynced();
            m_attemptedScopesInTransaction.insert(scope.data(), std::move(attempt));

            if (const ThemeSnapshotPtr effective = scope->effectiveThemeSnapshot();
                effective && effective->isValid()) {
                report.themeName = effective->name();
            }
        }

        report.shortCircuited = true;
        return finishWithoutApply(std::move(report));
    }

    QVector<QPointer<ThemeBinding>> glassCandidates;
    if (!affected.isEmpty()) {
        ThemeCommitOptions options;
        options.immediate = explicitApply;
        options.hiddenPolicy = explicitApply ? HiddenBindingPolicy::SyncHidden : HiddenBindingPolicy::DeferHidden;
        report = commitTargets(affected, options, &glassCandidates);
        if (!selfGuard || m_destroying)
            return report;
    } else {
        report.shortCircuited = true;
    }

    if (explicitApply && !cleanBindings.isEmpty()) {
        syncAuxiliaryStates(cleanBindings);
        if (!selfGuard || m_destroying)
            return report;
    }

    if (const ThemeSnapshotPtr effective = scope ? scope->effectiveThemeSnapshot() : ThemeSnapshotPtr{};
        effective && effective->isValid()) {
        report.themeName = effective->name();
    }

    // Record this transaction's attempt (including still-failed bindings) before firing notifications
    // so direct slots calling scope->apply() cannot loop on persistent binding failures (D-048).
    const bool allHiddenSynced = explicitApply || (report.deferredHiddenCount == 0);
    if (scope && !scope->isDetached() && scope->context() == &m_context) {
        if (scope->revision() == targetRevision)
            scope->markCommitted(targetRevision, allHiddenSynced);

        ScopeAttemptRecord attempt;
        attempt.scope = scope;
        attempt.scopeRevision = targetRevision;
        attempt.globalRevision = m_revision;
        attempt.rendererRegistryRevision = m_context.rendererRegistry().revision();
        attempt.effectRegistryRevision = m_context.effectRegistry().revision();
        attempt.explicitApply = explicitApply || allHiddenSynced;
        attempt.partialFailure = report.partialFailure;
        attempt.failedCount = report.failedCount;
        for (const QPointer<ThemeBinding>& binding : affected) {
            if (binding && binding->isFailedForCurrentTarget())
                attempt.failedBindings.append(binding);
        }
        m_attemptedScopesInTransaction.insert(scope.data(), std::move(attempt));
    }

    const bool shouldEmitScopeChanged = hasNewBatch || report.syncedCount > 0 || report.failedCount > 0;
    if (shouldEmitScopeChanged && scope && !scope->isDetached()) {
        scope->emitChanged();
        if (!selfGuard || m_destroying)
            return report;
    }

    emit commitCompleted(report);
    if (selfGuard && !m_destroying && !glassCandidates.isEmpty())
        scheduleGlassRefreshes(glassCandidates);
    return report;
}

void ThemeManager::drainPendingOperations() {
    QPointer<ThemeManager> selfGuard(this);
    while (selfGuard && !m_destroying && !m_pendingOps.empty()) {
        PendingOperation next = std::move(m_pendingOps.front());
        m_pendingOps.pop_front();
        (void)executeOperation(next, true);
    }
}

ThemeCommitReport ThemeManager::publishSnapshotChange(const ThemeSnapshotPtr& nextSnapshot,
                                                      ActiveSource nextSource,
                                                      const QString& nextRegisteredName,
                                                      bool emitThemeChangedSignal,
                                                      bool emitCommitWhenShortCircuited,
                                                      QVector<QPointer<ThemeBinding>>* glassCandidatesOut,
                                                      QString* qssConflictOut,
                                                      bool* qssOkOut) {
    QPointer<ThemeManager> selfGuard(this);
    if (qssOkOut)
        *qssOkOut = true;
    if (qssConflictOut)
        qssConflictOut->clear();

    const bool snapshotsEqual =
        (!m_currentSnapshot && !nextSnapshot)
        || (m_currentSnapshot && nextSnapshot && (*m_currentSnapshot == *nextSnapshot));

    // Step 2: Commit active snapshot and update association atomically.
    m_activeSource = nextSource;
    m_activeRegisteredName = (nextSource == ActiveSource::RegisteredTheme)
        ? normalizeThemeName(nextRegisteredName)
        : QString();
    m_currentSnapshot = nextSnapshot;

    if (!snapshotsEqual) {
        ++m_revision;
        for (const QPointer<ThemeBinding>& binding : m_bindings) {
            if (binding)
                binding->clearFailureState();
        }

        // Step 3: Sync application QSS, Inherit scopes, and affected widget bindings.
        QString qssConflict;
        const bool qssOk = applyApplicationStyleSheet(m_currentSnapshot, &qssConflict);
        if (qssOkOut)
            *qssOkOut = qssOk;
        if (qssConflictOut)
            *qssConflictOut = qssConflict;
        if (!selfGuard || m_destroying)
            return ThemeCommitReport{};

        syncInheritScopeStyleSheets();
        if (!selfGuard || m_destroying)
            return ThemeCommitReport{};

        ThemeCommitOptions options;
        options.includeNewlyRegistered = true;
        ThemeCommitReport report = commitTargets(m_bindings, options, glassCandidatesOut);
        if (!qssOk && !qssConflict.isEmpty()) {
            ThemeCommitDiagnostic diag;
            diag.field = QStringLiteral("nativeStyleSheet");
            diag.reason = qssConflict;
            report.diagnostics.append(std::move(diag));
        }
        if (!selfGuard || m_destroying)
            return report;

        // Step 4: Emit notifications when requested directly by setTheme/resetTheme.
        if (emitThemeChangedSignal) {
            if (!qssOk && !qssConflict.isEmpty()) {
                emit nativeStyleSheetConflict(qssConflict);
                if (!selfGuard || m_destroying)
                    return report;
            }
            emit themeChanged(currentThemeName());
            if (!selfGuard || m_destroying)
                return report;
            emit commitCompleted(report);
        }
        return report;
    }

    // Identical visual snapshot: converge any visible non-failed dirty bindings without bumping revision.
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

    ThemeCommitReport report;
    report.ok = true;
    report.revision = m_revision;
    report.themeName = currentThemeName();

    if (syncableVisible.isEmpty()) {
        report.deferredHiddenCount = deferredHidden;
        report.shortCircuited = true;
        if (emitCommitWhenShortCircuited && selfGuard && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    ThemeCommitOptions options;
    options.skipAlreadyFailed = true;
    report = commitTargets(syncableVisible, options, glassCandidatesOut);
    report.deferredHiddenCount += deferredHidden;
    if (emitThemeChangedSignal && selfGuard && !m_destroying)
        emit commitCompleted(report);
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

ThemeCommitReport ThemeManager::commitScope(ThemeScope* scope, bool explicitApply) {
    ScopeCommitRequest request;
    request.scope = scope;
    request.trigger = explicitApply ? ScopeCommitTrigger::ExplicitApply : ScopeCommitTrigger::AutoFlush;
    request.completion = ScopeCompletionMode::CallerReadsReturn;
    return commitScopeInternal(request);
}

bool ThemeManager::hasUnattemptedScopeBindings(const ThemeScope& scope,
                                               const ScopeAttemptRecord& attempted,
                                               bool explicitApply) const {
    if (attempted.validationFailed)
        return false;

    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(scope.rootWidget());
    for (ThemeBinding* binding : subtreeBindings) {
        if (!binding || binding->context() != &m_context)
            continue;
        const bool alreadyFailedInTransaction = attempted.failedBindings.contains(binding);
        if (binding->isDirty() && !alreadyFailedInTransaction)
            return true;
        if (explicitApply && binding->isFailedForCurrentTarget() && !alreadyFailedInTransaction)
            return true;
    }
    return false;
}

ThemeCommitReport ThemeManager::commitScopeInternal(const ScopeCommitRequest& request) {
    const bool explicitApply = (request.trigger == ScopeCommitTrigger::ExplicitApply);
    if (!isGuiThread())
        return makeOffThreadReport(explicitApply ? QStringLiteral("ThemeScope::apply") : QStringLiteral("ThemeScope::flush"));

    const QPointer<ThemeScope> scope = request.scope;
    const bool forwardedWithNotification = (request.completion == ScopeCompletionMode::EmitCommitCompleted);
    if (m_destroying || !scope || scope->isDetached()) {
        ThemeCommitReport report;
        report.ok = !m_destroying && forwardedWithNotification;
        report.shortCircuited = forwardedWithNotification;
        report.revision = m_revision;
        report.themeName = currentThemeName();
        if (forwardedWithNotification && !m_destroying)
            emit commitCompleted(report);
        return report;
    }

    const QString targetName = scope->effectiveThemeSnapshot()
        ? normalizeThemeName(scope->effectiveThemeSnapshot()->name())
        : normalizeThemeName(currentThemeName());

    if (m_inTransaction) {
        // Direct callers can fold duplicate queued apply() calls and short-circuit repeated attempts
        // within the same transaction without losing completion notifications (D-048, D-055).
        if (!forwardedWithNotification) {
            auto isThemeMutationOp = [](PendingOperation::Kind kind) {
                return kind == PendingOperation::Kind::AddTheme
                    || kind == PendingOperation::Kind::SetThemeSnapshot
                    || kind == PendingOperation::Kind::SetThemeByName
                    || kind == PendingOperation::Kind::ResetTheme
                    || kind == PendingOperation::Kind::RemoveTheme
                    || kind == PendingOperation::Kind::ClearThemes;
            };

            for (auto it = m_pendingOps.rbegin(); it != m_pendingOps.rend(); ++it) {
                if (isThemeMutationOp(it->kind))
                    break;
                if (it->kind == PendingOperation::Kind::ApplyScope && it->scope == scope) {
                    if (it->scopeRevision == scope->revision()) {
                        const bool alreadyExplicit = (it->scopeTrigger == ScopeCommitTrigger::ExplicitApply);
                        if (alreadyExplicit || !explicitApply) {
                            ThemeCommitReport shortCircuit;
                            shortCircuit.ok = true;
                            shortCircuit.shortCircuited = true;
                            shortCircuit.revision = m_revision;
                            shortCircuit.themeName = targetName;
                            return shortCircuit;
                        }
                        it->scopeTrigger = ScopeCommitTrigger::ExplicitApply;
                        it->completion = ScopeCompletionMode::EmitCommitCompleted;
                        return makeQueuedReport(m_revision, targetName);
                    }
                    break;
                }
            }

            const bool hasPrecedingThemeMutation = std::any_of(
                m_pendingOps.begin(), m_pendingOps.end(),
                [&](const PendingOperation& pending) {
                    return isThemeMutationOp(pending.kind);
                });

            if (!hasPrecedingThemeMutation) {
                const auto attemptedIt = m_attemptedScopesInTransaction.constFind(scope.data());
                if (attemptedIt != m_attemptedScopesInTransaction.cend() && attemptedIt->scope == scope) {
                    const ScopeAttemptRecord& attempted = attemptedIt.value();
                    const bool revisionsMatch =
                        attempted.scopeRevision == scope->revision()
                        && attempted.globalRevision == m_revision
                        && attempted.rendererRegistryRevision == m_context.rendererRegistry().revision()
                        && attempted.effectRegistryRevision == m_context.effectRegistry().revision();
                    const bool triggerCovered =
                        attempted.validationFailed || attempted.explicitApply || !explicitApply;

                    if (revisionsMatch && triggerCovered
                        && !hasUnattemptedScopeBindings(*scope, attempted, explicitApply)) {
                        ThemeCommitReport shortCircuit;
                        shortCircuit.ok = !attempted.validationFailed;
                        shortCircuit.shortCircuited = true;
                        shortCircuit.partialFailure = attempted.partialFailure;
                        shortCircuit.failedCount = attempted.failedCount;
                        shortCircuit.revision = m_revision;
                        shortCircuit.themeName = targetName;
                        if (explicitApply && !attempted.validationFailed)
                            syncSubtreeAuxiliaryState(scope->rootWidget());
                        return shortCircuit;
                    }
                } else if (!scope->hasPendingWorkFor(&m_context, explicitApply)) {
                    ThemeCommitReport shortCircuit;
                    shortCircuit.ok = true;
                    shortCircuit.shortCircuited = true;
                    shortCircuit.revision = m_revision;
                    shortCircuit.themeName = targetName;
                    if (explicitApply)
                        syncSubtreeAuxiliaryState(scope->rootWidget());
                    return shortCircuit;
                }
            }
        }

        PendingOperation op;
        op.kind = PendingOperation::Kind::ApplyScope;
        op.targetName = targetName;
        op.scope = scope;
        op.scopeRevision = scope->revision();
        op.scopeTrigger = request.trigger;
        op.completion = (explicitApply || forwardedWithNotification)
            ? ScopeCompletionMode::EmitCommitCompleted
            : ScopeCompletionMode::CallerReadsReturn;
        op.contextHopCount = request.hopCount;
        m_pendingOps.push_back(std::move(op));
        return makeQueuedReport(m_revision, targetName);
    }

    PendingOperation op;
    op.kind = PendingOperation::Kind::ApplyScope;
    op.targetName = targetName;
    op.scope = scope;
    op.scopeRevision = scope->revision();
    op.scopeTrigger = request.trigger;
    op.completion = request.completion;
    op.contextHopCount = request.hopCount;
    return runTopLevelOperation(op);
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
            ThemeCommitOptions options;
            options.immediate = true;
            group.manager->commitTargets(group.bindings, options, &glassCandidates);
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
    m_pendingOps.clear();
    m_registry.clear();
    m_currentSnapshot.reset();
    m_activeSource = ActiveSource::None;
    m_activeRegisteredName.clear();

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
                                              const ThemeCommitOptions& options,
                                              QVector<QPointer<ThemeBinding>>* glassRefreshCandidatesOut) {
    ThemeCommitReport report;
    report.ok = true;
    report.revision = m_revision;
    report.themeName = currentThemeName();

    QPointer<ThemeManager> selfGuard(this);
    QVector<QPointer<ThemeBinding>> queue = initialTargets;
    QSet<ThemeBinding*> processed;

    {
        WindowUpdateBatch updateBatch(queue);

        while (!queue.isEmpty()) {
            const QVector<QPointer<ThemeBinding>> guardedPass = std::move(queue);
            queue.clear();

            for (const QPointer<ThemeBinding>& binding : guardedPass) {
                if (!binding || processed.contains(binding.data()))
                    continue;
                processed.insert(binding.data());

                QWidget* widget = binding->widget();
                if (!widget)
                    continue;
                if (!binding->isDirty())
                    continue;
                if (options.hiddenPolicy == HiddenBindingPolicy::DeferHidden && !widget->isVisible()) {
                    ++report.deferredHiddenCount;
                    continue;
                }
                if (options.skipAlreadyFailed && binding->isFailedForCurrentTarget())
                    continue;

                ThemeCommitDiagnostic diag;
                const ThemeBinding::SyncOutcome outcome = binding->syncNow(options.immediate, &diag);
                if (!selfGuard || m_destroying)
                    return report;
                if (outcome == ThemeBinding::SyncOutcome::Failed) {
                    ++report.failedCount;
                    report.partialFailure = true;
                    report.diagnostics.append(std::move(diag));
                } else if (outcome == ThemeBinding::SyncOutcome::Deferred) {
                    ++report.deferredReentrantCount;
                } else if (outcome == ThemeBinding::SyncOutcome::Applied
                           || outcome == ThemeBinding::SyncOutcome::Unchanged) {
                    ++report.syncedCount;
                    if (!diag.reason.isEmpty())
                        report.diagnostics.append(diag);
                    if (glassRefreshCandidatesOut && binding && binding->widget()
                        && binding->widget()->isVisible() && binding->hasActiveGlass()) {
                        glassRefreshCandidatesOut->append(binding);
                    }
                }
            }

            if (options.includeNewlyRegistered) {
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
