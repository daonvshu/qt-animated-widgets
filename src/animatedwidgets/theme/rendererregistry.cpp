#include "animatedwidgets/theme/rendererregistry.h"

#include <utility>

namespace animatedwidgets {

bool RendererRegistry::registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory) {
    if (rendererId.trimmed().isEmpty() || !factory)
        return false;
    m_buttonFactories.insert(rendererId, std::move(factory));
    ++m_revision;
    return true;
}

bool RendererRegistry::unregisterButtonRenderer(const QString& rendererId) {
    const bool removed = static_cast<bool>(m_buttonFactories.remove(rendererId));
    if (removed)
        ++m_revision;
    return removed;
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

    const auto it = m_buttonFactories.constFind(spec.rendererId);
    if (it == m_buttonFactories.cend()) {
        if (ok)
            *ok = false;
        if (errorOut)
            *errorOut = QStringLiteral("Button renderer '%1' is not registered").arg(spec.rendererId);
        return {};
    }

    const ButtonRendererPtr created = it.value()(spec.properties);
    if (!created) {
        if (ok)
            *ok = false;
        if (errorOut)
            *errorOut = QStringLiteral("Button renderer factory '%1' returned null").arg(spec.rendererId);
        return {};
    }

    if (ok)
        *ok = true;
    return created;
}

quint64 RendererRegistry::revision() const {
    return m_revision;
}

void RendererRegistry::clear() {
    if (m_buttonFactories.isEmpty())
        return;
    m_buttonFactories.clear();
    ++m_revision;
}

} // namespace animatedwidgets
