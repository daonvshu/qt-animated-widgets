#include "animatedwidgets/theme/rendererregistry.h"

#include <utility>

namespace animatedwidgets {

namespace {

class RendererRegistryDetail final {
public:
    template <typename Ptr, typename Factory>
    static bool registerFactory(QHash<QString, Factory>& map, quint64& revision,
                                const QString& rendererId, Factory factory) {
        if (rendererId.trimmed().isEmpty() || !factory)
            return false;
        map.insert(rendererId, std::move(factory));
        ++revision;
        return true;
    }

    template <typename Factory>
    static bool unregisterFactory(QHash<QString, Factory>& map, quint64& revision,
                                  const QString& rendererId) {
        const bool removed = static_cast<bool>(map.remove(rendererId));
        if (removed)
            ++revision;
        return removed;
    }

    template <typename Ptr, typename Factory>
    static Ptr createRenderer(const QHash<QString, Factory>& map, const QString& familyLabel,
                              const RendererSpec& spec, bool* ok, QString* errorOut) {
        if (spec.isDefault()) {
            if (ok)
                *ok = true;
            return {};
        }

        if (spec.runtimeIdentity != 0) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("Runtime renderer handles must be resolved from widget override state");
            return {};
        }

        const auto it = map.constFind(spec.rendererId);
        if (it == map.cend()) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("%1 renderer '%2' is not registered").arg(familyLabel, spec.rendererId);
            return {};
        }

        const Ptr created = it.value()(spec.properties);
        if (!created) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("%1 renderer factory '%2' returned null").arg(familyLabel, spec.rendererId);
            return {};
        }

        if (ok)
            *ok = true;
        return created;
    }
};

} // namespace

bool RendererRegistry::registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<ButtonRendererPtr>(
        m_buttonFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterButtonRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_buttonFactories, m_revision, rendererId);
}

bool RendererRegistry::hasButtonRenderer(const QString& rendererId) const {
    return m_buttonFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredButtonRendererIds() const {
    return m_buttonFactories.keys();
}

RendererRegistry::ButtonRendererPtr RendererRegistry::createButtonRenderer(const RendererSpec& spec,
                                                                           bool* ok,
                                                                           QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ButtonRendererPtr>(
        m_buttonFactories, QStringLiteral("Button"), spec, ok, errorOut);
}

bool RendererRegistry::registerShadowSurfaceRenderer(const QString& rendererId,
                                                     ShadowSurfaceRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<ShadowSurfaceRendererPtr>(
        m_shadowSurfaceFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterShadowSurfaceRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_shadowSurfaceFactories, m_revision, rendererId);
}

bool RendererRegistry::hasShadowSurfaceRenderer(const QString& rendererId) const {
    return m_shadowSurfaceFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredShadowSurfaceRendererIds() const {
    return m_shadowSurfaceFactories.keys();
}

RendererRegistry::ShadowSurfaceRendererPtr RendererRegistry::createShadowSurfaceRenderer(
    const RendererSpec& spec, bool* ok, QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ShadowSurfaceRendererPtr>(
        m_shadowSurfaceFactories, QStringLiteral("ShadowSurface"), spec, ok, errorOut);
}

bool RendererRegistry::registerInputRenderer(const QString& rendererId, InputRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<InputRendererPtr>(
        m_inputFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterInputRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_inputFactories, m_revision, rendererId);
}

bool RendererRegistry::hasInputRenderer(const QString& rendererId) const {
    return m_inputFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredInputRendererIds() const {
    return m_inputFactories.keys();
}

RendererRegistry::InputRendererPtr RendererRegistry::createInputRenderer(const RendererSpec& spec,
                                                                         bool* ok,
                                                                         QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<InputRendererPtr>(
        m_inputFactories, QStringLiteral("Input"), spec, ok, errorOut);
}

bool RendererRegistry::registerComboBoxRenderer(const QString& rendererId, ComboBoxRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<ComboBoxRendererPtr>(
        m_comboBoxFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterComboBoxRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_comboBoxFactories, m_revision, rendererId);
}

bool RendererRegistry::hasComboBoxRenderer(const QString& rendererId) const {
    return m_comboBoxFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredComboBoxRendererIds() const {
    return m_comboBoxFactories.keys();
}

RendererRegistry::ComboBoxRendererPtr RendererRegistry::createComboBoxRenderer(const RendererSpec& spec,
                                                                               bool* ok,
                                                                               QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ComboBoxRendererPtr>(
        m_comboBoxFactories, QStringLiteral("ComboBox"), spec, ok, errorOut);
}

quint64 RendererRegistry::revision() const {
    return m_revision;
}

void RendererRegistry::clear() {
    if (m_buttonFactories.isEmpty() && m_shadowSurfaceFactories.isEmpty()
        && m_inputFactories.isEmpty() && m_comboBoxFactories.isEmpty()) {
        return;
    }
    m_buttonFactories.clear();
    m_shadowSurfaceFactories.clear();
    m_inputFactories.clear();
    m_comboBoxFactories.clear();
    ++m_revision;
}

} // namespace animatedwidgets
