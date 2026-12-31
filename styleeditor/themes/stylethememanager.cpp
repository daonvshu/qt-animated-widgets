#include "stylethememanager.h"

#include "stylethemescope.h"
#include "../panels/stylepreviewpanel.h"
#include "../panels/stylepropertyrow.h"
#include "../utils/stylethemeutils.h"
#include "../widgets/stylecodeview.h"

#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepresets.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <virtualitemviews/virtualtreeview.h>

#include <QDebug>
#include <QApplication>
#include <QEvent>
#include <QMainWindow>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QVariant>

StyleThemeManager::StyleThemeManager(QMainWindow* window, StyleThemeScope* scope)
    : QObject(window)
    , m_window(window)
    , m_scope(scope)
{
    if (m_window) {
        m_windowThemeScope = animatedwidgets::ThemeScope::create(m_window, &m_themeContext);
    }

    const QSettings settings(QStringLiteral("AnimatedWidgets"), QStringLiteral("StyleEditor"));
    const QString saved = settings.value(QStringLiteral("appearance/theme"), QStringLiteral("light")).toString();
    if (!setTheme(saved))
        setTheme(QStringLiteral("light"));
    qApp->installEventFilter(this);
}

StyleThemeManager::~StyleThemeManager() {
    emit themeContextAboutToDestroy();
}

animatedwidgets::ThemeContext& StyleThemeManager::themeContext() {
    return m_themeContext;
}

const animatedwidgets::ThemeContext& StyleThemeManager::themeContext() const {
    return m_themeContext;
}

QString StyleThemeManager::theme() const {
    return m_theme;
}

bool StyleThemeManager::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::Show) {
        if (auto* popup = qobject_cast<animatedwidgets::PopupMenu*>(watched)) {
            if (forWidget(popup) == this) {
                // Input controls create context menus internally, outside the dialog callbacks.
                preparePopup(popup);
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

bool StyleThemeManager::setTheme(const QString& theme) {
    if (!m_window || !m_scope)
        return false;
    if (m_theme == theme)
        return true;

    QString error;
    const QString styleSheet = StyleThemeUtils::loadStyleSheet(theme, error);
    if (!error.isEmpty()) {
        qWarning().noquote() << error;
        return false;
    }

    const bool updatesEnabled = m_window->updatesEnabled();
    m_window->setUpdatesEnabled(false);
    m_theme = theme;
    const animatedwidgets::Theme awTheme = theme == QLatin1String("dark")
        ? animatedwidgets::ThemePresets::dark()
        : animatedwidgets::ThemePresets::light();
    m_themeContext.themeManager().setTheme(awTheme);
    prepareSubtree(m_window);
    m_window->setStyleSheet(styleSheet);
    m_scope->ensurePolished();
    m_scope->style()->unpolish(m_scope);
    m_scope->style()->polish(m_scope);
    applySubtreeColors(m_window);
    m_window->setUpdatesEnabled(updatesEnabled);

    QSettings settings(QStringLiteral("AnimatedWidgets"), QStringLiteral("StyleEditor"));
    settings.setValue(QStringLiteral("appearance/theme"), theme);
    emit themeChanged(theme);
    return true;
}

void StyleThemeManager::setProjectTheme(const QJsonObject& theme) {
    if (!m_window || theme == m_projectTheme)
        return;
    m_projectTheme = theme;
    const auto panels = m_window->findChildren<StylePreviewPanel*>();
    for (auto* panel : panels)
        panel->setPreviewTheme(theme.isEmpty() ? QJsonValue(m_theme) : QJsonValue(theme));
}

StyleThemeManager* StyleThemeManager::forWidget(QWidget* widget) {
    for (QWidget* owner = widget; owner; owner = owner->parentWidget()) {
        if (auto* manager = owner->findChild<StyleThemeManager*>(QString(), Qt::FindDirectChildrenOnly))
            return manager;
    }
    return nullptr;
}

void StyleThemeManager::prepareWidget(QWidget* widget) {
    if (auto* manager = forWidget(widget)) {
        manager->prepareSubtree(widget);
        manager->applySubtreeColors(widget);
    }
}

void StyleThemeManager::preparePopup(animatedwidgets::PopupMenu* popup) {
    if (auto* manager = forWidget(popup)) {
        manager->prepareSubtree(popup);
        manager->applyPopupColors(popup);
    }
}

void StyleThemeManager::prepareSubtree(QWidget* widget) {
    if (!widget)
        return;

    if (auto* combo = qobject_cast<animatedwidgets::ComboBox*>(widget)) {
        if (!combo->property("themePopupConnected").toBool()) {
            combo->setProperty("themePopupConnected", true);
            connect(combo, &animatedwidgets::ComboBox::popupAboutToShow, this, &StyleThemeManager::preparePopup);
        }
    }

    const auto children = widget->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget* child : children)
        prepareSubtree(child);
}

void StyleThemeManager::applySubtreeColors(QWidget* widget) {
    if (!widget)
        return;

    applyWidgetColors(widget);
    const auto children = widget->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget* child : children)
        applySubtreeColors(child);
}

void StyleThemeManager::applyWidgetColors(QWidget* widget) {
    widget->ensurePolished();

    if (auto* tree = qobject_cast<viv::VirtualTreeView*>(widget)) {
        const QColor background = tree->objectName() == QStringLiteral("iconTree") ? m_scope->canvas() : m_scope->surface();
        QPalette colors = tree->palette();
        colors.setColor(QPalette::Base, background);
        colors.setColor(QPalette::Window, background);
        colors.setColor(QPalette::Text, m_scope->text());
        colors.setColor(QPalette::WindowText, m_scope->text());
        tree->setPalette(colors);
        tree->viewport()->setPalette(colors);

        tree->setHoverBackgroundColor(m_scope->hover());
        tree->setSelectedBackgroundColor(tree->objectName() == QStringLiteral("iconTree") ? m_scope->iconSelection() : m_scope->selection());
        tree->setBranchIconColor(m_scope->mutedText());
    } else if (auto* panel = qobject_cast<StylePreviewPanel*>(widget)) {
        panel->setThemeBackground(m_scope->canvas());
        panel->setPreviewTheme(m_projectTheme.isEmpty() ? QJsonValue(m_theme) : QJsonValue(m_projectTheme));
    } else if (auto* code = qobject_cast<StyleCodeView*>(widget)) {
        code->setThemeColors(*m_scope);
    } else if (auto* row = qobject_cast<StylePropertyRow*>(widget)) {
        row->setAutomaticColorBackground(m_scope->automatic());
    } else if (auto* popup = qobject_cast<animatedwidgets::PopupMenu*>(widget)) {
        applyPopupColors(popup);
    } else if (auto* popup = dynamic_cast<animatedwidgets::ShadowWidget*>(widget)) {
        applyShadowStyle(popup);
    }

    // Finish theme initialization before showing the widget, then preserve interaction animations.
    const QVariant duration = widget->property("animationDuration");
    if (duration.isValid() && duration.toInt() > 0) {
        widget->setProperty("animationDuration", 0);
        widget->setProperty("animationDuration", duration);
    }
}

void StyleThemeManager::applyShadowStyle(animatedwidgets::ShadowWidget* popup) {
    popup->setShadowColor(m_scope->popupShadow());
    popup->setShadowRadius(m_scope->popupShadowRadius());
}

void StyleThemeManager::applyPopupColors(animatedwidgets::PopupMenu* popup) {
    if (!popup || !m_scope)
        return;

    applyShadowStyle(popup);

    if (auto* style = dynamic_cast<animatedwidgets::DefaultPopupMenuStyle*>(popup->popupStyle())) {
        style->popupBackground = m_scope->surface();
        style->popupBorder = m_scope->border();
        style->shadowColor = m_scope->popupShadow();
        style->shadowRadius = m_scope->popupShadowRadius();
    }
    if (auto* style = dynamic_cast<animatedwidgets::DefaultPopupMenuListStyle*>(popup->listStyle())) {
        style->background = Qt::transparent;
        style->itemHoverBackground = m_scope->hover();
        style->itemSelectedBackground = m_scope->iconSelection();
        style->itemText = m_scope->text();
        style->itemDisabledText = m_scope->disabledText();
        style->separator = m_scope->border();
        style->groupTitleText = m_scope->mutedText();
    }
    popup->refreshStyle();
}
