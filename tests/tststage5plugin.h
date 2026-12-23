#pragma once

#include "animatedwidgets/styleeditor/api/styleeditorplugin.h"

#include <QObject>
#include <QPointer>
#include <QSharedPointer>
#include <QVector>

namespace animatedwidgets {
class ButtonRenderer;
class ThemeContext;
}

class Stage5TestThemePlugin
    : public QObject
    , public animatedwidgets::styleeditor::StyleEditorPlugin
    , public animatedwidgets::styleeditor::StyleEditorThemePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID FILE "tststage5plugin.json")
    Q_INTERFACES(animatedwidgets::styleeditor::StyleEditorPlugin
                 animatedwidgets::styleeditor::StyleEditorThemePlugin)

public:
    Stage5TestThemePlugin();
    ~Stage5TestThemePlugin() override;

    QString pluginId() const override;
    QString pluginName() const override;
    QList<animatedwidgets::styleeditor::StyleEditorWidgetType> widgetTypes() const override;

    void attachThemeContext(animatedwidgets::ThemeContext* context) override;
    void detachThemeContext() override;
    bool canUnload() const override;

    Q_INVOKABLE int detachCount() const;
    Q_INVOKABLE quintptr pluginObservedQssOwner() const;
    Q_INVOKABLE void tryOverwriteQAppQssFromPluginDefaultContext();

signals:
    void themeContextDetached();

private:
    animatedwidgets::ThemeContext* m_context = nullptr;
    QVector<QWeakPointer<const animatedwidgets::ButtonRenderer>> m_liveRenderers;
    QVector<QPointer<QWidget>> m_liveWidgets;
    int m_detachCount = 0;
};
