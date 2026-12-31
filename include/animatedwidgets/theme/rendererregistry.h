#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/comboboxes/comboboxrenderer.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/labels/tagrenderer.h"
#include "animatedwidgets/progressbars/progressbarrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
#include "animatedwidgets/sliders/sliderrenderer.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/themecodeccontext.h"
#include "animatedwidgets/switches/switchrenderer.h"

#include <QHash>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>
#include <type_traits>

namespace animatedwidgets {

// Per-family strongly-typed registry mapping serializable RendererRef IDs to shared Renderer instances.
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

    using TagRendererPtr = QSharedPointer<const TagRenderer>;
    using TagRendererFactory = std::function<TagRendererPtr(const QVariantMap& properties)>;

    using SwitchRendererPtr = QSharedPointer<const SwitchRenderer>;
    using SwitchRendererFactory = std::function<SwitchRendererPtr(const QVariantMap& properties)>;

    using ProgressBarRendererPtr = QSharedPointer<const ProgressBarRenderer>;
    using ProgressBarRendererFactory = std::function<ProgressBarRendererPtr(const QVariantMap& properties)>;

    using SliderRendererPtr = QSharedPointer<const SliderRenderer>;
    using SliderRendererFactory = std::function<SliderRendererPtr(const QVariantMap& properties)>;

    using ScrollBarRendererPtr = QSharedPointer<const ScrollBarRenderer>;
    using ScrollBarRendererFactory = std::function<ScrollBarRendererPtr(const QVariantMap& properties)>;

    explicit RendererRegistry(ThemeCodecContext* catalog = nullptr);

    template <typename T>
    bool registerRenderer(const QString& id, QString* error = nullptr) {
        const auto factory = [](const QVariantMap& properties) {
            if constexpr (std::is_constructible_v<T, const QVariantMap&>)
                return QSharedPointer<T>::create(properties);
            else
                return QSharedPointer<T>::create();
        };
        if constexpr (std::is_base_of_v<ButtonRenderer, T>)
            return install(m_buttonFactories, QStringLiteral("Button"), id, ButtonRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<ShadowSurfaceRenderer, T>)
            return install(m_shadowSurfaceFactories, QStringLiteral("ShadowSurface"), id, ShadowSurfaceRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<InputRenderer, T>)
            return install(m_inputFactories, QStringLiteral("Input"), id, InputRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<ComboBoxRenderer, T>)
            return install(m_comboBoxFactories, QStringLiteral("ComboBox"), id, ComboBoxRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<TagRenderer, T>)
            return install(m_tagFactories, QStringLiteral("Tag"), id, TagRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<SwitchRenderer, T>)
            return install(m_switchFactories, QStringLiteral("Switch"), id, SwitchRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<ProgressBarRenderer, T>)
            return install(m_progressBarFactories, QStringLiteral("ProgressBar"), id, ProgressBarRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<SliderRenderer, T>)
            return install(m_sliderFactories, QStringLiteral("Slider"), id, SliderRendererFactory(factory), std::type_index(typeid(T)), error);
        else if constexpr (std::is_base_of_v<ScrollBarRenderer, T>)
            return install(m_scrollBarFactories, QStringLiteral("ScrollBar"), id, ScrollBarRendererFactory(factory), std::type_index(typeid(T)), error);
        else {
            if (error)
                *error = QStringLiteral("Unsupported renderer interface");
            return false;
        }
    }

    bool unregisterRenderer(const QString& id);
    QString rendererId(std::type_index type) const;

    bool registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory);
    bool unregisterButtonRenderer(const QString& rendererId);
    bool hasButtonRenderer(const QString& rendererId) const;
    QStringList registeredButtonRendererIds() const;
    ButtonRendererPtr createButtonRenderer(const RendererRef& ref, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerShadowSurfaceRenderer(const QString& rendererId, ShadowSurfaceRendererFactory factory);
    bool unregisterShadowSurfaceRenderer(const QString& rendererId);
    bool hasShadowSurfaceRenderer(const QString& rendererId) const;
    QStringList registeredShadowSurfaceRendererIds() const;
    ShadowSurfaceRendererPtr createShadowSurfaceRenderer(const RendererRef& ref, bool* ok = nullptr,
                                                         QString* errorOut = nullptr) const;

    bool registerInputRenderer(const QString& rendererId, InputRendererFactory factory);
    bool unregisterInputRenderer(const QString& rendererId);
    bool hasInputRenderer(const QString& rendererId) const;
    QStringList registeredInputRendererIds() const;
    InputRendererPtr createInputRenderer(const RendererRef& ref, bool* ok = nullptr,
                                         QString* errorOut = nullptr) const;

    bool registerComboBoxRenderer(const QString& rendererId, ComboBoxRendererFactory factory);
    bool unregisterComboBoxRenderer(const QString& rendererId);
    bool hasComboBoxRenderer(const QString& rendererId) const;
    QStringList registeredComboBoxRendererIds() const;
    ComboBoxRendererPtr createComboBoxRenderer(const RendererRef& ref, bool* ok = nullptr,
                                               QString* errorOut = nullptr) const;

    bool registerTagRenderer(const QString& rendererId, TagRendererFactory factory);
    bool unregisterTagRenderer(const QString& rendererId);
    bool hasTagRenderer(const QString& rendererId) const;
    QStringList registeredTagRendererIds() const;
    TagRendererPtr createTagRenderer(const RendererRef& ref, bool* ok = nullptr,
                                     QString* errorOut = nullptr) const;

    bool registerSwitchRenderer(const QString& rendererId, SwitchRendererFactory factory);
    bool unregisterSwitchRenderer(const QString& rendererId);
    bool hasSwitchRenderer(const QString& rendererId) const;
    QStringList registeredSwitchRendererIds() const;
    SwitchRendererPtr createSwitchRenderer(const RendererRef& ref, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerProgressBarRenderer(const QString& rendererId, ProgressBarRendererFactory factory);
    bool unregisterProgressBarRenderer(const QString& rendererId);
    bool hasProgressBarRenderer(const QString& rendererId) const;
    QStringList registeredProgressBarRendererIds() const;
    ProgressBarRendererPtr createProgressBarRenderer(const RendererRef& ref, bool* ok = nullptr,
                                                     QString* errorOut = nullptr) const;

    bool registerSliderRenderer(const QString& rendererId, SliderRendererFactory factory);
    bool unregisterSliderRenderer(const QString& rendererId);
    bool hasSliderRenderer(const QString& rendererId) const;
    QStringList registeredSliderRendererIds() const;
    SliderRendererPtr createSliderRenderer(const RendererRef& ref, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerScrollBarRenderer(const QString& rendererId, ScrollBarRendererFactory factory);
    bool unregisterScrollBarRenderer(const QString& rendererId);
    bool hasScrollBarRenderer(const QString& rendererId) const;
    QStringList registeredScrollBarRendererIds() const;
    ScrollBarRendererPtr createScrollBarRenderer(const RendererRef& ref, bool* ok = nullptr,
                                                 QString* errorOut = nullptr) const;

    quint64 revision() const;
    void clear();

private:
    ThemeCodecContext& catalog();
    RendererRef resolve(const RendererRef& ref) const;

    template <typename Factory>
    bool install(QHash<QString, Factory>& factories, const QString& family, const QString& id, Factory factory,
                 std::optional<std::type_index> type = std::nullopt, QString* error = nullptr) {
        if (!factory || !catalog().registerRenderer(id, family, type, error))
            return false;
        factories.insert(id, std::move(factory));
        ++m_revision;
        return true;
    }

    template <typename Factory>
    bool remove(QHash<QString, Factory>& factories, const QString& id) {
        if (!factories.remove(id))
            return false;
        catalog().unregisterRenderer(id);
        ++m_revision;
        return true;
    }

    ThemeCodecContext m_localCatalog;
    ThemeCodecContext* m_catalog = nullptr;
    QHash<QString, ButtonRendererFactory> m_buttonFactories;
    QHash<QString, ShadowSurfaceRendererFactory> m_shadowSurfaceFactories;
    QHash<QString, InputRendererFactory> m_inputFactories;
    QHash<QString, ComboBoxRendererFactory> m_comboBoxFactories;
    QHash<QString, TagRendererFactory> m_tagFactories;
    QHash<QString, SwitchRendererFactory> m_switchFactories;
    QHash<QString, ProgressBarRendererFactory> m_progressBarFactories;
    QHash<QString, SliderRendererFactory> m_sliderFactories;
    QHash<QString, ScrollBarRendererFactory> m_scrollBarFactories;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
