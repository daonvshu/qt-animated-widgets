#include "stylepluginregistry.h"

#include "../utils/stylewidgettypeutils.h"

#include <QDir>
#include <QLibrary>
#include <QPluginLoader>

using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleEditorPlugin;

StylePluginRegistry::StylePluginRegistry(QObject* parent)
    : QObject(parent)
{
}

void StylePluginRegistry::load(const QString& directory) {
    const QDir pluginDir(directory);
    const auto files = pluginDir.entryList(QDir::Files);
    for (const QString& file : files) {
        if (!QLibrary::isLibrary(file))
            continue;

        auto* loader = new QPluginLoader(pluginDir.absoluteFilePath(file), this);
        if (loader->metaData().value(QStringLiteral("IID")).toString() != QString::fromLatin1(ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID)) {
            delete loader;
            continue;
        }
        auto* plugin = qobject_cast<StyleEditorPlugin*>(loader->instance());
        if (!plugin) {
            delete loader;
            continue;
        }

        m_widgetTypes.append(plugin->widgetTypes());
    }

    StyleWidgetTypeUtils::sort(m_widgetTypes);
}

const QList<StyleEditorWidgetType>& StylePluginRegistry::widgetTypes() const {
    return m_widgetTypes;
}

const StyleEditorWidgetType* StylePluginRegistry::findType(const QString& id) const {
    for (const StyleEditorWidgetType& type : m_widgetTypes) {
        if (type.id == id)
            return &type;
    }
    return nullptr;
}
