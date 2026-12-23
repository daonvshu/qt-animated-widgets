#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"

#include <QWidget>

#include <functional>

namespace animatedwidgets {
class ThemeContext;
}

namespace animatedwidgets::styleeditor {

struct StyleEditorWidgetType {
    QString id;
    QString name;
    QString typeName;
    QString category;
    std::function<QWidget*(QWidget*)> create;
    std::function<QList<StyleProperty>(QWidget*)> properties;
    QSize suggestedSize;

    double categoryOrder = 1000.0;
    double order = 1000.0;
};

class StyleEditorPlugin {
public:
    virtual ~StyleEditorPlugin() = default;

    virtual QString pluginId() const = 0;
    virtual QString pluginName() const = 0;
    virtual QList<StyleEditorWidgetType> widgetTypes() const = 0;
};

// Optional versioned extension interface for plugins that register theme assets on a shared ThemeContext.
// Kept separate from StyleEditorPlugin/6.0 so legacy 6.0 binaries remain binary-compatible and degrade safely.
class StyleEditorThemePlugin {
public:
    virtual ~StyleEditorThemePlugin() = default;

    virtual void attachThemeContext(animatedwidgets::ThemeContext* context) = 0;
    // Must unregister factories/callbacks and drop ThemePtr snapshots before unloading.
    virtual void detachThemeContext() = 0;
    // Return false while plugin-created widgets, renderers, or effects are still alive to defer unload.
    virtual bool canUnload() const = 0;
};

} // namespace animatedwidgets::styleeditor

#define ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID "org.animatedwidgets.StyleEditorPlugin/6.0"
#define ANIMATEDWIDGETS_STYLE_EDITOR_THEME_PLUGIN_IID "org.animatedwidgets.StyleEditorThemePlugin/1.0"
Q_DECLARE_INTERFACE(animatedwidgets::styleeditor::StyleEditorPlugin, ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID)
Q_DECLARE_INTERFACE(animatedwidgets::styleeditor::StyleEditorThemePlugin, ANIMATEDWIDGETS_STYLE_EDITOR_THEME_PLUGIN_IID)
