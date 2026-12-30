#include "animatedwidgets/style/widgetstyledata.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/surfacefill.h"

namespace animatedwidgets {

bool StatePropertyBag::isEmpty() const {
    return properties.isEmpty();
}

void StatePropertyBag::setProperty(const QString& name, const QVariant& value) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    properties.insert(StyleSnapshotUtils::detachedString(trimmed), StyleSnapshotUtils::detachedValue(value));
}

void StatePropertyBag::clearProperty(const QString& name) {
    properties.remove(name.trimmed());
}

bool StatePropertyBag::hasProperty(const QString& name) const {
    return properties.contains(name.trimmed());
}

QVariant StatePropertyBag::property(const QString& name) const {
    return properties.value(name.trimmed());
}

StatePropertyBag StatePropertyBag::detachedCopy() const {
    StatePropertyBag copy;
    copy.states = states;
    copy.properties = StyleSnapshotUtils::detachedMap(properties);
    return copy;
}

bool StatePropertyBag::operator==(const StatePropertyBag& other) const {
    return states == other.states && StyleSnapshotUtils::mapsEqual(properties, other.properties);
}

bool StatePropertyBag::operator!=(const StatePropertyBag& other) const {
    return !(*this == other);
}

WidgetStyleData::WidgetStyleData(const StyleTargetKey& target)
    : m_target(StyleTargetKey::make(target.widgetType, target.role))
{
}

const StyleTargetKey& WidgetStyleData::target() const {
    return m_target;
}

void WidgetStyleData::setTarget(const StyleTargetKey& target) {
    m_target = StyleTargetKey::make(target.widgetType, target.role);
}

bool WidgetStyleData::isEmpty() const {
    return m_baseProperties.isEmpty()
        && m_stateProperties.isEmpty()
        && m_effects.isEmpty()
        && !m_renderer.has_value();
}

void WidgetStyleData::setProperty(const QString& name, const QVariant& value) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    m_baseProperties.insert(StyleSnapshotUtils::detachedString(trimmed), StyleSnapshotUtils::detachedValue(value));
}

void WidgetStyleData::clearProperty(const QString& name) {
    m_baseProperties.remove(name.trimmed());
}

bool WidgetStyleData::hasProperty(const QString& name) const {
    return m_baseProperties.contains(name.trimmed());
}

QVariant WidgetStyleData::property(const QString& name) const {
    return m_baseProperties.value(name.trimmed());
}

const QVariantMap& WidgetStyleData::baseProperties() const {
    return m_baseProperties;
}

void WidgetStyleData::setStateProperty(StateSet states, const QString& name, const QVariant& value) {
    if (states.isEmpty()) {
        setProperty(name, value);
        return;
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    StatePropertyBag& bag = m_stateProperties[states];
    bag.states = states;
    bag.setProperty(trimmed, value);
}

void WidgetStyleData::clearStateProperty(StateSet states, const QString& name) {
    if (states.isEmpty()) {
        clearProperty(name);
        return;
    }

    auto it = m_stateProperties.find(states);
    if (it == m_stateProperties.end())
        return;

    it.value().clearProperty(name);
    if (it.value().isEmpty())
        m_stateProperties.erase(it);
}

bool WidgetStyleData::hasStateProperty(StateSet states, const QString& name) const {
    if (states.isEmpty())
        return hasProperty(name);

    const auto it = m_stateProperties.constFind(states);
    if (it == m_stateProperties.constEnd())
        return false;
    return it.value().hasProperty(name);
}

QVariant WidgetStyleData::stateProperty(StateSet states, const QString& name) const {
    if (states.isEmpty())
        return property(name);

    const auto it = m_stateProperties.constFind(states);
    if (it == m_stateProperties.constEnd())
        return {};
    return it.value().property(name);
}

const QMap<StateSet, StatePropertyBag>& WidgetStyleData::stateProperties() const {
    return m_stateProperties;
}

void WidgetStyleData::setEffect(const EffectStyleData& effect) {
    EffectStyleData::upsertInOrder(m_effects, effect);
}

void WidgetStyleData::disableEffect(const QString& effectId) {
    EffectStyleData::upsertInOrder(m_effects, EffectStyleData::disabled(effectId));
}

bool WidgetStyleData::removeEffect(const QString& effectId) {
    return EffectStyleData::removeFromList(m_effects, effectId);
}

bool WidgetStyleData::containsEffect(const QString& effectId) const {
    return EffectStyleData::findInList(m_effects, effectId) != nullptr;
}

const EffectStyleData* WidgetStyleData::findEffect(const QString& effectId) const {
    return EffectStyleData::findInList(m_effects, effectId);
}

const QVector<EffectStyleData>& WidgetStyleData::effects() const {
    return m_effects;
}

void WidgetStyleData::setRenderer(const RendererRef& renderer) {
    // Store even RendererRef::none() explicitly so a specific rule or instance override can
    // shadow an inherited renderer back to the widget default; use clearRenderer() for Inherit.
    m_renderer = renderer.detachedCopy();
}

void WidgetStyleData::clearRenderer() {
    m_renderer.reset();
}

bool WidgetStyleData::hasRenderer() const {
    return m_renderer.has_value();
}

std::optional<RendererRef> WidgetStyleData::renderer() const {
    return m_renderer;
}

WidgetStyleData WidgetStyleData::detachedCopy() const {
    WidgetStyleData copy;
    copy.m_target = StyleTargetKey::make(m_target.widgetType, m_target.role);
    copy.m_baseProperties = StyleSnapshotUtils::detachedMap(m_baseProperties);

    for (auto it = m_stateProperties.constBegin(); it != m_stateProperties.constEnd(); ++it)
        copy.m_stateProperties.insert(it.key(), it.value().detachedCopy());

    copy.m_effects.reserve(m_effects.size());
    for (const EffectStyleData& effect : m_effects)
        copy.m_effects.append(effect.detachedCopy());

    if (m_renderer.has_value())
        copy.m_renderer = m_renderer->detachedCopy();

    return copy;
}

QVariant WidgetStyleData::encodeFillColor(const QColor& color) {
    if (color.isValid())
        return QVariant::fromValue(SurfaceFill::solid(color));
    return QVariant::fromValue(color);
}

bool WidgetStyleData::operator==(const WidgetStyleData& other) const {
    return m_target == other.m_target
        && StyleSnapshotUtils::mapsEqual(m_baseProperties, other.m_baseProperties)
        && m_stateProperties == other.m_stateProperties
        && m_effects == other.m_effects
        && m_renderer == other.m_renderer;
}

bool WidgetStyleData::operator!=(const WidgetStyleData& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
