#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/comboboxes/comboboxrenderer.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/labels/tagrenderer.h"
#include "animatedwidgets/progressbars/progressbarrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
#include "animatedwidgets/sliders/sliderrenderer.h"
#include "animatedwidgets/style/rendererspec.h"
#include "animatedwidgets/switches/switchrenderer.h"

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

    bool registerTagRenderer(const QString& rendererId, TagRendererFactory factory);
    bool unregisterTagRenderer(const QString& rendererId);
    bool hasTagRenderer(const QString& rendererId) const;
    QStringList registeredTagRendererIds() const;
    TagRendererPtr createTagRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                     QString* errorOut = nullptr) const;

    bool registerSwitchRenderer(const QString& rendererId, SwitchRendererFactory factory);
    bool unregisterSwitchRenderer(const QString& rendererId);
    bool hasSwitchRenderer(const QString& rendererId) const;
    QStringList registeredSwitchRendererIds() const;
    SwitchRendererPtr createSwitchRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerProgressBarRenderer(const QString& rendererId, ProgressBarRendererFactory factory);
    bool unregisterProgressBarRenderer(const QString& rendererId);
    bool hasProgressBarRenderer(const QString& rendererId) const;
    QStringList registeredProgressBarRendererIds() const;
    ProgressBarRendererPtr createProgressBarRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                                     QString* errorOut = nullptr) const;

    bool registerSliderRenderer(const QString& rendererId, SliderRendererFactory factory);
    bool unregisterSliderRenderer(const QString& rendererId);
    bool hasSliderRenderer(const QString& rendererId) const;
    QStringList registeredSliderRendererIds() const;
    SliderRendererPtr createSliderRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                           QString* errorOut = nullptr) const;

    bool registerScrollBarRenderer(const QString& rendererId, ScrollBarRendererFactory factory);
    bool unregisterScrollBarRenderer(const QString& rendererId);
    bool hasScrollBarRenderer(const QString& rendererId) const;
    QStringList registeredScrollBarRendererIds() const;
    ScrollBarRendererPtr createScrollBarRenderer(const RendererSpec& spec, bool* ok = nullptr,
                                                 QString* errorOut = nullptr) const;

    quint64 revision() const;
    void clear();

private:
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
