#include "animatedwidgets/style/effectspec.h"

#include "animatedwidgets/style/resolvedstyle.h"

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
    if (effectId != other.effectId || operation != other.operation
        || enabled != other.enabled || zOrder != other.zOrder
        || properties.size() != other.properties.size()) {
        return false;
    }
    for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
        const auto otherIt = other.properties.constFind(it.key());
        if (otherIt == other.properties.cend()
            || !ResolvedStyle::variantsEqual(it.value(), otherIt.value())) {
            return false;
        }
    }
    return true;
}

bool EffectSpec::operator!=(const EffectSpec& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
