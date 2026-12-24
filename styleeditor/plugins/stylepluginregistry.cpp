#include "stylepluginregistry.h"

#include "../utils/stylewidgettypeutils.h"

#include <QDir>
#include <QLibrary>
#include <QPluginLoader>
#include <QPointer>

using animatedwidgets::styleeditor::StyleEditorPlugin;
using animatedwidgets::styleeditor::StyleEditorThemePlugin;
using animatedwidgets::styleeditor::StyleEditorWidgetType;

StylePluginRegistry::StylePluginRegistry(QObject* parent)
    : QObject(parent)
{
}

StylePluginRegistry::~StylePluginRegistry() {
    unloadAll();
}

void StylePluginRegistry::setThemeContext(animatedwidgets::ThemeContext* context) {
    if (m_themeContext == context)
        return;

    QPointer<StylePluginRegistry> selfGuard(this);
    const QStringList detachIds = loadedPluginIds();
    for (const QString& id : detachIds) {
        if (!selfGuard)
            return;
        const int idx = indexOfPlugin(id);
        if (idx < 0)
            continue;

        LoadedPlugin& entry = m_plugins[idx];
        const bool stillLoaded = entry.loader && entry.loader->isLoaded();
        if (stillLoaded && entry.themePlugin && entry.themeContextAttached && !entry.detaching) {
            entry.detaching = true;
            entry.themeContextAttached = false;
            StyleEditorThemePlugin* themePlugin = entry.themePlugin;
            themePlugin->detachThemeContext();
            if (!selfGuard)
                return;

            const int afterIdx = indexOfPlugin(id);
            if (afterIdx >= 0) {
                m_plugins[afterIdx].detaching = false;
                const bool deferredUnload = m_plugins[afterIdx].unloadRequestedDuringDetach;
                m_plugins[afterIdx].unloadRequestedDuringDetach = false;
                if (deferredUnload) {
                    unloadPlugin(id);
                    if (!selfGuard)
                        return;
                }
            }
        } else {
            entry.themeContextAttached = false;
        }
    }

    m_themeContext = context;

    if (m_themeContext) {
        const QStringList attachIds = loadedPluginIds();
        for (const QString& id : attachIds) {
            if (!selfGuard || !m_themeContext)
                return;
            const int idx = indexOfPlugin(id);
            if (idx < 0)
                continue;

            LoadedPlugin& entry = m_plugins[idx];
            const bool stillLoaded = entry.loader && entry.loader->isLoaded();
            if (stillLoaded && entry.themePlugin && !entry.pendingUnload
                && !entry.detaching && !entry.themeContextAttached) {
                entry.themeContextAttached = true;
                StyleEditorThemePlugin* themePlugin = entry.themePlugin;
                themePlugin->attachThemeContext(m_themeContext);
                if (!selfGuard)
                    return;
            }
        }
    }
}

animatedwidgets::ThemeContext* StylePluginRegistry::themeContext() const {
    return m_themeContext;
}

void StylePluginRegistry::load(const QString& directory) {
    const QDir pluginDir(directory);
    const auto files = pluginDir.entryList(QDir::Files);
    for (const QString& file : files) {
        if (!QLibrary::isLibrary(file))
            continue;
        loadFile(pluginDir.absoluteFilePath(file));
    }

    StyleWidgetTypeUtils::sort(m_widgetTypes);
}

bool StylePluginRegistry::loadFile(const QString& filePath) {
    auto* loader = new QPluginLoader(filePath, this);
    if (loader->metaData().value(QStringLiteral("IID")).toString()
        != QString::fromLatin1(ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID)) {
        delete loader;
        return false;
    }

    QObject* instance = loader->instance();
    auto* plugin = qobject_cast<StyleEditorPlugin*>(instance);
    if (!plugin) {
        delete loader;
        return false;
    }

    const QString id = plugin->pluginId();
    for (const LoadedPlugin& existing : m_plugins) {
        if (existing.pluginId == id) {
            delete loader;
            return false;
        }
    }

    // Only plugins explicitly implementing the versioned StyleEditorThemePlugin/1.0 interface
    // receive ThemeContext lifecycle calls; legacy 6.0 plugins degrade safely without touching it.
    auto* themePlugin = qobject_cast<StyleEditorThemePlugin*>(instance);
    bool attached = false;
    if (themePlugin && m_themeContext) {
        themePlugin->attachThemeContext(m_themeContext);
        attached = true;
    }

    LoadedPlugin entry;
    entry.pluginId = id;
    entry.loader = loader;
    entry.plugin = plugin;
    entry.themePlugin = themePlugin;
    entry.themeContextAttached = attached;

    const QList<StyleEditorWidgetType> types = plugin->widgetTypes();
    for (const StyleEditorWidgetType& type : types)
        entry.typeIds.append(type.id);

    m_plugins.append(entry);
    m_widgetTypes.append(types);
    StyleWidgetTypeUtils::sort(m_widgetTypes);
    return true;
}

bool StylePluginRegistry::unloadPlugin(const QString& pluginId) {
    const int idx = indexOfPlugin(pluginId);
    if (idx < 0)
        return false;

    // 1. Stop creating new objects from this plugin immediately.
    removeTypesForPlugin(m_plugins[idx]);

    // Defer reentrant unload requests until detachThemeContext() unwinds so the plugin DLL stays
    // mapped while its own frames are still on the call stack.
    if (m_plugins[idx].detaching) {
        m_plugins[idx].unloadRequestedDuringDetach = true;
        return false;
    }

    QPointer<StylePluginRegistry> selfGuard(this);
    {
        LoadedPlugin& entry = m_plugins[idx];
        QPluginLoader* loader = entry.loader;
        const bool stillLoaded = loader && loader->isLoaded();

        // 2. Detach from shared ThemeContext exactly once while the module is still loaded.
        if (stillLoaded && entry.themePlugin && entry.themeContextAttached) {
            entry.detaching = true;
            entry.themeContextAttached = false;
            StyleEditorThemePlugin* themePlugin = entry.themePlugin;
            themePlugin->detachThemeContext();
            if (!selfGuard)
                return false;
        } else if (!stillLoaded) {
            entry.themeContextAttached = false;
        }
    }

    const int currentIdx = indexOfPlugin(pluginId);
    if (currentIdx < 0)
        return false;

    LoadedPlugin& entry = m_plugins[currentIdx];
    entry.detaching = false;
    entry.unloadRequestedDuringDetach = false;

    QPluginLoader* loader = entry.loader;
    const bool stillLoaded = loader && loader->isLoaded();

    // 3. Defer actual module unload while live plugin-owned references still exist.
    if (stillLoaded && entry.themePlugin && !entry.themePlugin->canUnload()) {
        entry.pendingUnload = true;
        entry.lastUnloadError = QStringLiteral("Plugin '%1' still has active references").arg(pluginId);
        return false;
    }

    // 4. Verify QPluginLoader actually unloaded the module (another loader may still hold it).
    if (stillLoaded && !loader->unload()) {
        entry.pendingUnload = true;
        const QString nativeErr = loader->errorString().trimmed();
        entry.lastUnloadError = nativeErr.isEmpty()
            ? QStringLiteral("Plugin '%1' is still held by another loader").arg(pluginId)
            : nativeErr;
        return false;
    }

    entry.plugin = nullptr;
    entry.themePlugin = nullptr;
    entry.themeContextAttached = false;
    m_plugins.removeAt(currentIdx);
    delete loader;
    return true;
}

bool StylePluginRegistry::unloadAll() {
    bool allUnloaded = true;
    QStringList ids;
    ids.reserve(m_plugins.size());
    for (const LoadedPlugin& entry : m_plugins)
        ids.append(entry.pluginId);

    for (const QString& id : ids) {
        if (!unloadPlugin(id))
            allUnloaded = false;
    }
    return allUnloaded;
}

QStringList StylePluginRegistry::loadedPluginIds() const {
    QStringList ids;
    ids.reserve(m_plugins.size());
    for (const LoadedPlugin& entry : m_plugins)
        ids.append(entry.pluginId);
    return ids;
}

QStringList StylePluginRegistry::pendingUnloadPluginIds() const {
    QStringList ids;
    for (const LoadedPlugin& entry : m_plugins) {
        if (entry.pendingUnload)
            ids.append(entry.pluginId);
    }
    return ids;
}

QString StylePluginRegistry::lastUnloadError(const QString& pluginId) const {
    for (const LoadedPlugin& entry : m_plugins) {
        if (entry.pluginId == pluginId)
            return entry.lastUnloadError;
    }
    return {};
}

int StylePluginRegistry::indexOfPlugin(const QString& pluginId) const {
    for (int i = 0; i < m_plugins.size(); ++i) {
        if (m_plugins.at(i).pluginId == pluginId)
            return i;
    }
    return -1;
}

void StylePluginRegistry::removeTypesForPlugin(const LoadedPlugin& entry) {
    if (entry.typeIds.isEmpty())
        return;
    for (int i = m_widgetTypes.size() - 1; i >= 0; --i) {
        if (entry.typeIds.contains(m_widgetTypes.at(i).id))
            m_widgetTypes.removeAt(i);
    }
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
