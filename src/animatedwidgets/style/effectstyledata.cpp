#include "animatedwidgets/style/effectstyledata.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"

namespace animatedwidgets {

EffectStyleData EffectStyleData::enabled(const QString& effectId) {
    EffectStyleData data;
    data.effectId = StyleSnapshotUtils::detachedString(effectId.trimmed());
    data.policy = EffectPolicy::Enable;
    return data;
}

EffectStyleData EffectStyleData::disabled(const QString& effectId) {
    EffectStyleData data;
    data.effectId = StyleSnapshotUtils::detachedString(effectId.trimmed());
    data.policy = EffectPolicy::Disable;
    return data;
}

bool EffectStyleData::isValid() const {
    return !effectId.trimmed().isEmpty();
}

bool EffectStyleData::isEnabled() const {
    return policy == EffectPolicy::Enable;
}

bool EffectStyleData::isDisabled() const {
    return policy == EffectPolicy::Disable;
}

void EffectStyleData::setProperty(const QString& name, const QVariant& value) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;

    properties.insert(StyleSnapshotUtils::detachedString(trimmed), StyleSnapshotUtils::detachedValue(value));
}

void EffectStyleData::clearProperty(const QString& name) {
    properties.remove(name.trimmed());
}

bool EffectStyleData::hasProperty(const QString& name) const {
    return properties.contains(name.trimmed());
}

QVariant EffectStyleData::property(const QString& name) const {
    return properties.value(name.trimmed());
}

void EffectStyleData::setZOrder(int value) {
    zOrder = value;
}

void EffectStyleData::clearZOrder() {
    zOrder.reset();
}

EffectStyleData EffectStyleData::detachedCopy() const {
    EffectStyleData copy;
    copy.effectId = StyleSnapshotUtils::detachedString(effectId);
    copy.policy = policy;
    copy.deferred = deferred;
    copy.zOrder = zOrder;
    copy.properties = StyleSnapshotUtils::detachedMap(properties);
    return copy;
}

void EffectStyleData::upsertInOrder(QVector<EffectStyleData>& list, const EffectStyleData& effect) {
    const QString id = effect.effectId.trimmed();
    if (id.isEmpty())
        return;

    if (effect.policy == EffectPolicy::Inherit) {
        removeFromList(list, id);
        return;
    }

    EffectStyleData normalized = effect.detachedCopy();
    normalized.effectId = StyleSnapshotUtils::detachedString(id);

    for (EffectStyleData& existing : list) {
        if (existing.effectId == id) {
            existing = std::move(normalized);
            return;
        }
    }
    list.append(std::move(normalized));
}

bool EffectStyleData::removeFromList(QVector<EffectStyleData>& list, const QString& effectId) {
    const QString id = effectId.trimmed();
    if (id.isEmpty())
        return false;

    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).effectId == id) {
            list.removeAt(i);
            return true;
        }
    }
    return false;
}

const EffectStyleData* EffectStyleData::findInList(const QVector<EffectStyleData>& list, const QString& effectId) {
    const QString id = effectId.trimmed();
    if (id.isEmpty())
        return nullptr;

    for (const EffectStyleData& existing : list) {
        if (existing.effectId == id)
            return &existing;
    }
    return nullptr;
}

bool EffectStyleData::operator==(const EffectStyleData& other) const {
    return effectId == other.effectId
        && policy == other.policy
        && deferred == other.deferred
        && zOrder == other.zOrder
        && StyleSnapshotUtils::mapsEqual(properties, other.properties);
}

bool EffectStyleData::operator!=(const EffectStyleData& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
