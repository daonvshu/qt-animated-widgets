#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/style/rendererspec.h"

#include <QHash>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>

namespace animatedwidgets {

// Per-family strongly-typed registry mapping serializable RendererSpec IDs to shared Renderer instances.
class RendererRegistry {
public:
    using ButtonRendererPtr = QSharedPointer<const ButtonRenderer>;
    using ButtonRendererFactory = std::function<ButtonRendererPtr(const QVariantMap& properties)>;

    bool registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory);
    bool unregisterButtonRenderer(const QString& rendererId);
    bool hasButtonRenderer(const QString& rendererId) const;
    QStringList registeredButtonRendererIds() const;

    ButtonRendererPtr createButtonRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;
    quint64 revision() const;
    void clear();

private:
    QHash<QString, ButtonRendererFactory> m_buttonFactories;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
