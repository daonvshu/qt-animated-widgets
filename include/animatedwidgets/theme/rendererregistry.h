#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/comboboxes/comboboxrenderer.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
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

    using ShadowSurfaceRendererPtr = QSharedPointer<const ShadowSurfaceRenderer>;
    using ShadowSurfaceRendererFactory = std::function<ShadowSurfaceRendererPtr(const QVariantMap& properties)>;

    using InputRendererPtr = QSharedPointer<const InputRenderer>;
    using InputRendererFactory = std::function<InputRendererPtr(const QVariantMap& properties)>;

    using ComboBoxRendererPtr = QSharedPointer<const ComboBoxRenderer>;
    using ComboBoxRendererFactory = std::function<ComboBoxRendererPtr(const QVariantMap& properties)>;

    bool registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory);
    bool unregisterButtonRenderer(const QString& rendererId);
    bool hasButtonRenderer(const QString& rendererId) const;
    QStringList registeredButtonRendererIds() const;
    ButtonRendererPtr createButtonRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerShadowSurfaceRenderer(const QString& rendererId, ShadowSurfaceRendererFactory factory);
    bool unregisterShadowSurfaceRenderer(const QString& rendererId);
    bool hasShadowSurfaceRenderer(const QString& rendererId) const;
    QStringList registeredShadowSurfaceRendererIds() const;
    ShadowSurfaceRendererPtr createShadowSurfaceRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                                         QString* errorOut = nullptr) const;

    bool registerInputRenderer(const QString& rendererId, InputRendererFactory factory);
    bool unregisterInputRenderer(const QString& rendererId);
    bool hasInputRenderer(const QString& rendererId) const;
    QStringList registeredInputRendererIds() const;
    InputRendererPtr createInputRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                         QString* errorOut = nullptr) const;

    bool registerComboBoxRenderer(const QString& rendererId, ComboBoxRendererFactory factory);
    bool unregisterComboBoxRenderer(const QString& rendererId);
    bool hasComboBoxRenderer(const QString& rendererId) const;
    QStringList registeredComboBoxRendererIds() const;
    ComboBoxRendererPtr createComboBoxRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                               QString* errorOut = nullptr) const;

    quint64 revision() const;
    void clear();

private:
    QHash<QString, ButtonRendererFactory> m_buttonFactories;
    QHash<QString, ShadowSurfaceRendererFactory> m_shadowSurfaceFactories;
    QHash<QString, InputRendererFactory> m_inputFactories;
    QHash<QString, ComboBoxRendererFactory> m_comboBoxFactories;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
