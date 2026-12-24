#pragma once

#include "animatedwidgets/styleeditor/api/styleeditorplugin.h"

#include <QObject>
#include <QStringList>
#include <QVector>

class QPluginLoader;

namespace animatedwidgets {
class ThemeContext;
}

class StylePluginRegistry : public QObject {
public:
    explicit StylePluginRegistry(QObject* parent = nullptr);
    ~StylePluginRegistry() override;

    void setThemeContext(animatedwidgets::ThemeContext* context);
    animatedwidgets::ThemeContext* themeContext() const;

    void load(const QString& directory);
    bool loadFile(const QString& filePath);
    bool unloadPlugin(const QString& pluginId);
    bool unloadAll();

    QStringList loadedPluginIds() const;
    QStringList pendingUnloadPluginIds() const;
    QString lastUnloadError(const QString& pluginId) const;
    const QList<animatedwidgets::styleeditor::StyleEditorWidgetType>& widgetTypes() const;
    const animatedwidgets::styleeditor::StyleEditorWidgetType* findType(const QString& id) const;

private:
    struct LoadedPlugin {
        QString pluginId;
        QPluginLoader* loader = nullptr;
        animatedwidgets::styleeditor::StyleEditorPlugin* plugin = nullptr;
        animatedwidgets::styleeditor::StyleEditorThemePlugin* themePlugin = nullptr;
        QStringList typeIds;
        bool themeContextAttached = false;
        bool detaching = false;
        bool unloadRequestedDuringDetach = false;
        bool pendingUnload = false;
        QString lastUnloadError;
    };

    int indexOfPlugin(const QString& pluginId) const;
    void removeTypesForPlugin(const LoadedPlugin& entry);

    animatedwidgets::ThemeContext* m_themeContext = nullptr;
    QVector<LoadedPlugin> m_plugins;
    QList<animatedwidgets::styleeditor::StyleEditorWidgetType> m_widgetTypes;
};
