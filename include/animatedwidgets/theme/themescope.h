#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/styleresolver.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVector>

#include <functional>

namespace animatedwidgets {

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

    ThemePtr theme() const;
    void setTheme(const ThemePtr& theme);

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

    // Resolves the effective Theme active at this scope node by walking up to the nearest Replace boundary.
    ThemePtr effectiveTheme() const;

    void handleContextDestroyed(ThemeContext* dyingContext);

signals:
    void changed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    explicit ThemeScope(QWidget* root, Mode mode, ThemeContext* explicitContext);

    static bool isGuiThread();
    void bindExplicitContext(ThemeContext* context);
    void bumpRevisionAndNotify();
    void bumpDescendantInheritRevisions();
    static QHash<const QWidget*, ThemeScope*>& scopeRegistry();

    QPointer<QWidget> m_root;
    const QWidget* m_registeredKey = nullptr;
    bool m_rootDestroyed = false;
    QPointer<ThemeManager> m_explicitManager;
    Mode m_mode = Mode::Inherit;
    ThemePtr m_theme;
    ThemePatch m_fixedPatch;
    QHash<QString, ThemePatch> m_themePatches;
    Customizer m_customizer;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
