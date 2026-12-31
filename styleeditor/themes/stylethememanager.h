#pragma once

#include "animatedwidgets/theme/themecontext.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>

class QMainWindow;
class QWidget;
class StyleThemeScope;

namespace animatedwidgets {
class PopupMenu;
class ShadowWidget;
class ThemeScope;
}

class StyleThemeManager : public QObject {
    Q_OBJECT

public:
    explicit StyleThemeManager(QMainWindow* window, StyleThemeScope* scope);
    ~StyleThemeManager() override;

    QString theme() const;
    bool setTheme(const QString& theme);
    void setProjectTheme(const QJsonObject& theme);

    animatedwidgets::ThemeContext& themeContext();
    const animatedwidgets::ThemeContext& themeContext() const;

    static void prepareWidget(QWidget* widget);
    static void preparePopup(animatedwidgets::PopupMenu* popup);

signals:
    void themeChanged(const QString& theme);
    void themeContextAboutToDestroy();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    static StyleThemeManager* forWidget(QWidget* widget);

    void prepareSubtree(QWidget* widget);
    void applySubtreeColors(QWidget* widget);
    void applyWidgetColors(QWidget* widget);
    void applyShadowStyle(animatedwidgets::ShadowWidget* popup);
    void applyPopupColors(animatedwidgets::PopupMenu* popup);

    QPointer<QMainWindow> m_window;
    QPointer<StyleThemeScope> m_scope;
    animatedwidgets::ThemeContext m_themeContext;
    QPointer<animatedwidgets::ThemeScope> m_windowThemeScope;
    QString m_theme;
    QJsonObject m_projectTheme;
};
