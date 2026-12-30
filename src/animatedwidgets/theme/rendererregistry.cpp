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
                              const RendererRef& ref, bool* ok, QString* errorOut) {
        if (ref.isNone()) {
            if (ok)
                *ok = true;
            return {};
        }

        if (ref.isRuntimeHandle()) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("Runtime renderer handles must be resolved from widget override state");
            return {};
        }

        if (ref.isTypeLookup()) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("%1 renderer type lookup requires type registration").arg(familyLabel);
            return {};
        }

        const QString rendererId = ref.rendererId();
        const auto it = map.constFind(rendererId);
        if (it == map.cend()) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("%1 renderer '%2' is not registered").arg(familyLabel, rendererId);
            return {};
        }

        const Ptr created = it.value()(ref.properties());
        if (!created) {
            if (ok)
                *ok = false;
            if (errorOut)
                *errorOut = QStringLiteral("%1 renderer factory '%2' returned null").arg(familyLabel, rendererId);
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

RendererRegistry::ButtonRendererPtr RendererRegistry::createButtonRenderer(const RendererRef& ref,
                                                                           bool* ok,
                                                                           QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ButtonRendererPtr>(
        m_buttonFactories, QStringLiteral("Button"), ref, ok, errorOut);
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
    const RendererRef& ref, bool* ok, QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ShadowSurfaceRendererPtr>(
        m_shadowSurfaceFactories, QStringLiteral("ShadowSurface"), ref, ok, errorOut);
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

RendererRegistry::InputRendererPtr RendererRegistry::createInputRenderer(const RendererRef& ref,
                                                                         bool* ok,
                                                                         QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<InputRendererPtr>(
        m_inputFactories, QStringLiteral("Input"), ref, ok, errorOut);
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

RendererRegistry::ComboBoxRendererPtr RendererRegistry::createComboBoxRenderer(const RendererRef& ref,
                                                                               bool* ok,
                                                                               QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ComboBoxRendererPtr>(
        m_comboBoxFactories, QStringLiteral("ComboBox"), ref, ok, errorOut);
}

bool RendererRegistry::registerTagRenderer(const QString& rendererId, TagRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<TagRendererPtr>(
        m_tagFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterTagRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_tagFactories, m_revision, rendererId);
}

bool RendererRegistry::hasTagRenderer(const QString& rendererId) const {
    return m_tagFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredTagRendererIds() const {
    return m_tagFactories.keys();
}

RendererRegistry::TagRendererPtr RendererRegistry::createTagRenderer(const RendererRef& ref,
                                                                     bool* ok,
                                                                     QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<TagRendererPtr>(
        m_tagFactories, QStringLiteral("Tag"), ref, ok, errorOut);
}

bool RendererRegistry::registerSwitchRenderer(const QString& rendererId, SwitchRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<SwitchRendererPtr>(
        m_switchFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterSwitchRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_switchFactories, m_revision, rendererId);
}

bool RendererRegistry::hasSwitchRenderer(const QString& rendererId) const {
    return m_switchFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredSwitchRendererIds() const {
    return m_switchFactories.keys();
}

RendererRegistry::SwitchRendererPtr RendererRegistry::createSwitchRenderer(const RendererRef& ref,
                                                                           bool* ok,
                                                                           QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<SwitchRendererPtr>(
        m_switchFactories, QStringLiteral("Switch"), ref, ok, errorOut);
}

bool RendererRegistry::registerProgressBarRenderer(const QString& rendererId, ProgressBarRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<ProgressBarRendererPtr>(
        m_progressBarFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterProgressBarRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_progressBarFactories, m_revision, rendererId);
}

bool RendererRegistry::hasProgressBarRenderer(const QString& rendererId) const {
    return m_progressBarFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredProgressBarRendererIds() const {
    return m_progressBarFactories.keys();
}

RendererRegistry::ProgressBarRendererPtr RendererRegistry::createProgressBarRenderer(const RendererRef& ref,
                                                                                     bool* ok,
                                                                                     QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ProgressBarRendererPtr>(
        m_progressBarFactories, QStringLiteral("ProgressBar"), ref, ok, errorOut);
}

bool RendererRegistry::registerSliderRenderer(const QString& rendererId, SliderRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<SliderRendererPtr>(
        m_sliderFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterSliderRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_sliderFactories, m_revision, rendererId);
}

bool RendererRegistry::hasSliderRenderer(const QString& rendererId) const {
    return m_sliderFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredSliderRendererIds() const {
    return m_sliderFactories.keys();
}

RendererRegistry::SliderRendererPtr RendererRegistry::createSliderRenderer(const RendererRef& ref,
                                                                           bool* ok,
                                                                           QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<SliderRendererPtr>(
        m_sliderFactories, QStringLiteral("Slider"), ref, ok, errorOut);
}

bool RendererRegistry::registerScrollBarRenderer(const QString& rendererId, ScrollBarRendererFactory factory) {
    return RendererRegistryDetail::registerFactory<ScrollBarRendererPtr>(
        m_scrollBarFactories, m_revision, rendererId, std::move(factory));
}

bool RendererRegistry::unregisterScrollBarRenderer(const QString& rendererId) {
    return RendererRegistryDetail::unregisterFactory(m_scrollBarFactories, m_revision, rendererId);
}

bool RendererRegistry::hasScrollBarRenderer(const QString& rendererId) const {
    return m_scrollBarFactories.contains(rendererId);
}

QStringList RendererRegistry::registeredScrollBarRendererIds() const {
    return m_scrollBarFactories.keys();
}

RendererRegistry::ScrollBarRendererPtr RendererRegistry::createScrollBarRenderer(const RendererRef& ref,
                                                                                 bool* ok,
                                                                                 QString* errorOut) const {
    return RendererRegistryDetail::createRenderer<ScrollBarRendererPtr>(
        m_scrollBarFactories, QStringLiteral("ScrollBar"), ref, ok, errorOut);
}

quint64 RendererRegistry::revision() const {
    return m_revision;
}

void RendererRegistry::clear() {
    if (m_buttonFactories.isEmpty() && m_shadowSurfaceFactories.isEmpty()
        && m_inputFactories.isEmpty() && m_comboBoxFactories.isEmpty()
        && m_tagFactories.isEmpty() && m_switchFactories.isEmpty()
        && m_progressBarFactories.isEmpty() && m_sliderFactories.isEmpty()
        && m_scrollBarFactories.isEmpty()) {
        return;
    }
    m_buttonFactories.clear();
    m_shadowSurfaceFactories.clear();
    m_inputFactories.clear();
    m_comboBoxFactories.clear();
    m_tagFactories.clear();
    m_switchFactories.clear();
    m_progressBarFactories.clear();
    m_sliderFactories.clear();
    m_scrollBarFactories.clear();
    ++m_revision;
}

} // namespace animatedwidgets
