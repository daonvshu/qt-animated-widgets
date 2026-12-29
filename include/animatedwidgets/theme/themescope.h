#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/styleresolver.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/theme/nativestylesheetpolicy.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QVector>

#include <functional>
#include <optional>

namespace animatedwidgets {

class NativeStyleSheetController;
class ThemeContext;
class ThemeManager;

// Subtree-scoped theme overlay or replacement attached to a QWidget container.
class ThemeScope : public QObject {
    Q_OBJECT

public:
    using Mode = ScopeMode;
    using Customizer = std::function<void(const Theme&, ThemePatch&)>;

    ~ThemeScope() override;

    static ThemeScope* ensure(QWidget* root, Mode mode = Mode::Inherit, ThemeContext* explicitContext = nullptr);
    static ThemeScope* find(const QWidget* root);

    QWidget* rootWidget() const;
    ThemeContext* context() const;
    ThemeContext* explicitContext() const;
    bool hasExplicitContext() const;
    void setExplicitContext(ThemeContext* context);

    Mode mode() const;
    void setMode(Mode mode);

    std::optional<Theme> theme() const;
    ThemeSnapshotPtr themeSnapshot() const;
    void setTheme(const Theme& theme);
    void clearTheme();

    NativeStyleSheetPolicy nativeStyleSheetPolicy() const;
    void setNativeStyleSheetPolicy(NativeStyleSheetPolicy policy);
    void syncNativeStyleSheet();
    static void syncNativeStyleSheetsForContext(ThemeContext* context);
    static void syncSubtreeNativeStyleSheets(QWidget* root);

    // Transactional patch updates validate against the active ThemeContext on the GUI thread before committing.
    bool updatePatch(const std::function<void(ThemePatch&)>& editor,
                     QVector<StyleValidationError>* errors = nullptr);
    bool updatePatchFor(const QString& themeId, const std::function<void(ThemePatch&)>& editor,
                        QVector<StyleValidationError>* errors = nullptr);
    void clearPatch();
    void clearPatchFor(const QString& themeId);

    void setCustomizer(Customizer customizer);

    const ThemePatch& fixedPatch() const;
    const QHash<QString, ThemePatch>& themePatches() const;

    quint64 revision() const;
    quintptr scopeIdentity() const;
    ScopeLayer toLayer() const;

    // Resolves the effective Theme snapshot active at this scope node by walking up to the nearest Replace boundary.
    ThemeSnapshotPtr effectiveThemeSnapshot() const;
    std::optional<Theme> effectiveTheme() const;

    void handleContextDestroyed(ThemeContext* dyingContext);

signals:
    void changed();
    void nativeStyleSheetConflict(const QString& reason);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit ThemeScope(QWidget* root, Mode mode, ThemeContext* explicitContext);

    static bool isGuiThread();
    bool hasReplaceAncestorInSameContext() const;
    QVector<QPointer<ThemeScope>> collectDescendantInheritScopes(ThemeContext* matchContext) const;
    static void mergeScopeList(QVector<QPointer<ThemeScope>>& target,
                               const QVector<QPointer<ThemeScope>>& addition);
    void syncDescendantInheritStyleSheets();
    static void syncScopeListStyleSheets(const QVector<QPointer<ThemeScope>>& scopes);
    void bindExplicitContext(ThemeContext* context);
    void bumpRevisionAndNotify();
    void bumpDescendantInheritRevisions();
    static QHash<const QWidget*, ThemeScope*>& scopeRegistry();

    QPointer<QWidget> m_root;
    const QWidget* m_registeredKey = nullptr;
    bool m_rootDestroyed = false;
    QPointer<ThemeManager> m_explicitManager;
    Mode m_mode = Mode::Inherit;
    ThemeSnapshotPtr m_theme;
    NativeStyleSheetPolicy m_nativeStyleSheetPolicy = NativeStyleSheetPolicy::Preserve;
    QScopedPointer<NativeStyleSheetController> m_nativeStyleSheetController;
    ThemePatch m_fixedPatch;
    QHash<QString, ThemePatch> m_themePatches;
    Customizer m_customizer;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
