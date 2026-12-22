#include "animatedwidgets/style/effectspec.h"

namespace animatedwidgets {

EffectSpec EffectSpec::add(const QString& effectId) {
    EffectSpec spec;
    spec.effectId = effectId;
    spec.operation = EffectOperation::Add;
    spec.enabled = true;
    return spec;
}

EffectSpec EffectSpec::patch(const QString& effectId) {
    EffectSpec spec;
    spec.effectId = effectId;
    spec.operation = EffectOperation::Patch;
    return spec;
}

EffectSpec EffectSpec::disable(const QString& effectId) {
    EffectSpec spec;
    spec.effectId = effectId;
    spec.operation = EffectOperation::Disable;
    spec.enabled = false;
    return spec;
}

EffectSpec EffectSpec::remove(const QString& effectId) {
    EffectSpec spec;
    spec.effectId = effectId;
    spec.operation = EffectOperation::Remove;
    return spec;
}

EffectSpec& EffectSpec::setEnabled(bool value) {
    enabled = value;
    return *this;
}

EffectSpec& EffectSpec::setZOrder(int order) {
    zOrder = order;
    return *this;
}

EffectSpec& EffectSpec::setProperty(const QString& name, const QVariant& value) {
    properties.insert(name, value);
    return *this;
}

EffectSpec& EffectSpec::setTokenProperty(const QString& name, const TokenRef& ref) {
    properties.insert(name, QVariant::fromValue(ref));
    return *this;
}

bool EffectSpec::operator==(const EffectSpec& other) const {
    return effectId == other.effectId && operation == other.operation
        && enabled == other.enabled && zOrder == other.zOrder && properties == other.properties;
}

bool EffectSpec::operator!=(const EffectSpec& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
