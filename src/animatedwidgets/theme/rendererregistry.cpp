#include "animatedwidgets/theme/rendererregistry.h"

#include <utility>

namespace animatedwidgets {

namespace {

class RendererRegistryDetail final {
public:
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

        const Factory factory = it.value();
        const Ptr created = factory(ref.properties());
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

RendererRegistry::RendererRegistry(ThemeCodecContext* catalog)
    : m_catalog(catalog)
{
}

ThemeCodecContext& RendererRegistry::catalog() {
    return m_catalog ? *m_catalog : m_localCatalog;
}

QString RendererRegistry::rendererId(std::type_index type) const {
    return (m_catalog ? *m_catalog : m_localCatalog).rendererId(type);
}

RendererRef RendererRegistry::resolve(const RendererRef& ref) const {
    if (!ref.isTypeLookup())
        return ref;
    const QString id = rendererId(*ref.typeIndex());
    return id.isEmpty() ? ref : RendererRef::byId(id, ref.properties());
}

bool RendererRegistry::unregisterRenderer(const QString& id) {
    return unregisterButtonRenderer(id)
        || unregisterShadowSurfaceRenderer(id)
        || unregisterInputRenderer(id)
        || unregisterComboBoxRenderer(id)
        || unregisterTagRenderer(id)
        || unregisterSwitchRenderer(id)
        || unregisterProgressBarRenderer(id)
        || unregisterSliderRenderer(id)
        || unregisterScrollBarRenderer(id);
}

bool RendererRegistry::registerButtonRenderer(const QString& rendererId, ButtonRendererFactory factory) {
    return install(m_buttonFactories, QStringLiteral("Button"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterButtonRenderer(const QString& rendererId) {
    return remove(m_buttonFactories, rendererId);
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
        m_buttonFactories, QStringLiteral("Button"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerShadowSurfaceRenderer(const QString& rendererId,
                                                     ShadowSurfaceRendererFactory factory) {
    return install(m_shadowSurfaceFactories, QStringLiteral("ShadowSurface"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterShadowSurfaceRenderer(const QString& rendererId) {
    return remove(m_shadowSurfaceFactories, rendererId);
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
        m_shadowSurfaceFactories, QStringLiteral("ShadowSurface"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerInputRenderer(const QString& rendererId, InputRendererFactory factory) {
    return install(m_inputFactories, QStringLiteral("Input"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterInputRenderer(const QString& rendererId) {
    return remove(m_inputFactories, rendererId);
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
        m_inputFactories, QStringLiteral("Input"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerComboBoxRenderer(const QString& rendererId, ComboBoxRendererFactory factory) {
    return install(m_comboBoxFactories, QStringLiteral("ComboBox"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterComboBoxRenderer(const QString& rendererId) {
    return remove(m_comboBoxFactories, rendererId);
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
        m_comboBoxFactories, QStringLiteral("ComboBox"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerTagRenderer(const QString& rendererId, TagRendererFactory factory) {
    return install(m_tagFactories, QStringLiteral("Tag"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterTagRenderer(const QString& rendererId) {
    return remove(m_tagFactories, rendererId);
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
        m_tagFactories, QStringLiteral("Tag"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerSwitchRenderer(const QString& rendererId, SwitchRendererFactory factory) {
    return install(m_switchFactories, QStringLiteral("Switch"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterSwitchRenderer(const QString& rendererId) {
    return remove(m_switchFactories, rendererId);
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
        m_switchFactories, QStringLiteral("Switch"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerProgressBarRenderer(const QString& rendererId, ProgressBarRendererFactory factory) {
    return install(m_progressBarFactories, QStringLiteral("ProgressBar"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterProgressBarRenderer(const QString& rendererId) {
    return remove(m_progressBarFactories, rendererId);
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
        m_progressBarFactories, QStringLiteral("ProgressBar"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerSliderRenderer(const QString& rendererId, SliderRendererFactory factory) {
    return install(m_sliderFactories, QStringLiteral("Slider"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterSliderRenderer(const QString& rendererId) {
    return remove(m_sliderFactories, rendererId);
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
        m_sliderFactories, QStringLiteral("Slider"), resolve(ref), ok, errorOut);
}

bool RendererRegistry::registerScrollBarRenderer(const QString& rendererId, ScrollBarRendererFactory factory) {
    return install(m_scrollBarFactories, QStringLiteral("ScrollBar"), rendererId, std::move(factory));
}

bool RendererRegistry::unregisterScrollBarRenderer(const QString& rendererId) {
    return remove(m_scrollBarFactories, rendererId);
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
        m_scrollBarFactories, QStringLiteral("ScrollBar"), resolve(ref), ok, errorOut);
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
    for (const auto& id : m_buttonFactories.keys())
        catalog().unregisterRenderer(id);
    m_buttonFactories.clear();
    for (const auto& id : m_shadowSurfaceFactories.keys())
        catalog().unregisterRenderer(id);
    m_shadowSurfaceFactories.clear();
    for (const auto& id : m_inputFactories.keys())
        catalog().unregisterRenderer(id);
    m_inputFactories.clear();
    for (const auto& id : m_comboBoxFactories.keys())
        catalog().unregisterRenderer(id);
    m_comboBoxFactories.clear();
    for (const auto& id : m_tagFactories.keys())
        catalog().unregisterRenderer(id);
    m_tagFactories.clear();
    for (const auto& id : m_switchFactories.keys())
        catalog().unregisterRenderer(id);
    m_switchFactories.clear();
    for (const auto& id : m_progressBarFactories.keys())
        catalog().unregisterRenderer(id);
    m_progressBarFactories.clear();
    for (const auto& id : m_sliderFactories.keys())
        catalog().unregisterRenderer(id);
    m_sliderFactories.clear();
    for (const auto& id : m_scrollBarFactories.keys())
        catalog().unregisterRenderer(id);
    m_scrollBarFactories.clear();
    ++m_revision;
}

} // namespace animatedwidgets
