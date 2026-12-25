#include "stylepropertytreemodel.h"

#include "animatedwidgets/styleeditor/utils/stylepropertystateutils.h"

#include <algorithm>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyStateUtils;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

const QLatin1String kEffectsGroupPrefix("Effects/");
const QLatin1String kEffectsGroupTitle("Effects");

bool isEffectGroup(const QString& group, QString& effectId) {
    if (!group.startsWith(kEffectsGroupPrefix))
        return false;
    effectId = group.mid(kEffectsGroupPrefix.size()).trimmed();
    return !effectId.isEmpty();
}

} // namespace

StylePropertyTreeModel::StylePropertyTreeModel(QObject* parent)
    : QStandardItemModel(parent)
{
}

void StylePropertyTreeModel::rebuild(const QList<StyleProperty>& properties,
                                     const std::function<QString(const StyleProperty&)>& previewResolver) {
    m_properties = properties;
    m_propertyPositions.clear();
    m_propertyIndexes.clear();
    m_effects.clear();
    m_effectPositions.clear();
    m_effectsGroupIndex = QPersistentModelIndex();
    m_previewingEffectId.clear();
    clear();

    QHash<QString, QStandardItem*> groups;
    for (int index = 0; index < m_properties.size(); ++index) {
        const StyleProperty& property = m_properties.at(index);
        m_propertyPositions.insert(property.name, index);

        QString effectId;
        if (isEffectGroup(property.group, effectId)) {
            int effectPos = m_effectPositions.value(effectId, -1);
            if (effectPos < 0) {
                EffectDefinition def;
                def.id = effectId;
                def.title = effectId;
                effectPos = m_effects.size();
                m_effects.append(def);
                m_effectPositions.insert(effectId, effectPos);
            }
            EffectDefinition& def = m_effects[effectPos];
            def.propertyNames.append(property.name);
            if (def.enabledProperty.isEmpty() && property.type == StylePropertyType::Boolean)
                def.enabledProperty = property.name;
            else
                def.paramPropertyNames.append(property.name);
            continue;
        }

        const QString groupName = property.group.trimmed().isEmpty() ? QStringLiteral("General") : property.group;
        QStandardItem* group = groups.value(groupName, nullptr);
        if (!group) {
            group = new QStandardItem(groupName);
            group->setFlags(Qt::ItemIsEnabled);
            group->setData(groupName, GroupNameRole);
            group->setData(static_cast<int>(RowKind::Group), RowKindRole);
            invisibleRootItem()->appendRow(group);
            groups.insert(groupName, group);
        }

        const bool enabled = StylePropertyStateUtils::isEnabled(property, m_properties);
        auto* item = new QStandardItem(property.label.isEmpty() ? property.name : property.label);
        item->setFlags(enabled ? Qt::ItemIsEnabled : Qt::NoItemFlags);
        item->setData(property.name, PropertyNameRole);
        item->setData(index, PropertyIndexRole);
        item->setData(enabled, EnabledRole);
        item->setData(static_cast<int>(RowKind::Property), RowKindRole);
        item->setToolTip(property.description);
        if (property.type == StylePropertyType::Icon && previewResolver)
            item->setData(previewResolver(property), IconPreviewPathRole);
        group->appendRow(item);

        m_propertyIndexes.insert(property.name, QPersistentModelIndex(item->index()));
    }

    if (!m_effects.isEmpty()) {
        auto* group = new QStandardItem(QString(kEffectsGroupTitle));
        group->setFlags(Qt::ItemIsEnabled);
        group->setData(QString(kEffectsGroupTitle), GroupNameRole);
        group->setData(static_cast<int>(RowKind::Group), RowKindRole);
        invisibleRootItem()->appendRow(group);
        m_effectsGroupIndex = QPersistentModelIndex(group->index());

        auto* addItem = new QStandardItem(QStringLiteral("Add effect"));
        addItem->setFlags(Qt::ItemIsEnabled);
        addItem->setData(static_cast<int>(RowKind::AddEffect), RowKindRole);
        addItem->setData(true, EnabledRole);
        group->appendRow(addItem);

        syncEffectsGroupRows();
    }
}

bool StylePropertyTreeModel::updatePropertyValue(const QString& name, const QVariant& value, const QString& iconPreviewPath) {
    const int position = m_propertyPositions.value(name, -1);
    if (position < 0 || position >= m_properties.size())
        return false;

    StyleProperty& property = m_properties[position];
    if (property.value == value || !StylePropertyStateUtils::isEnabled(property, m_properties))
        return false;

    property.value = value;
    const QModelIndex index = m_propertyIndexes.value(name);
    if (QStandardItem* item = itemFromIndex(index)) {
        if (property.type == StylePropertyType::Icon)
            item->setData(iconPreviewPath, IconPreviewPathRole);
        emit dataChanged(index, index);
    }
    refreshEnabledStates();
    syncEffectsGroupRows();
    return true;
}

bool StylePropertyTreeModel::updatePropertyValues(const QList<QPair<QString, QVariant>>& changes,
                                                  const std::function<QString(const StyleProperty&)>& previewResolver,
                                                  bool force) {
    bool changed = false;
    for (const auto& entry : changes) {
        const int position = m_propertyPositions.value(entry.first, -1);
        if (position < 0 || position >= m_properties.size())
            continue;

        StyleProperty& property = m_properties[position];
        if (property.value == entry.second)
            continue;
        if (!force && !StylePropertyStateUtils::isEnabled(property, m_properties))
            continue;

        property.value = entry.second;
        const QModelIndex index = m_propertyIndexes.value(entry.first);
        if (QStandardItem* item = itemFromIndex(index)) {
            if (property.type == StylePropertyType::Icon && previewResolver)
                item->setData(previewResolver(property), IconPreviewPathRole);
            emit dataChanged(index, index);
        }
        changed = true;
    }

    if (changed) {
        refreshEnabledStates();
        syncEffectsGroupRows();
    }
    return changed;
}

bool StylePropertyTreeModel::updateValues(const QList<StyleProperty>& properties,
                                          const std::function<QString(const StyleProperty&)>& previewResolver) {
    bool changed = false;
    for (int position = 0; position < m_properties.size(); ++position) {
        StyleProperty& property = m_properties[position];
        const auto incoming = std::find_if(properties.cbegin(), properties.cend(), [&property](const StyleProperty& candidate) {
            return candidate.name == property.name;
        });
        if (incoming == properties.cend() || property.value == incoming->value)
            continue;

        property.value = incoming->value;
        const QModelIndex index = m_propertyIndexes.value(property.name);
        if (QStandardItem* item = itemFromIndex(index)) {
            if (property.type == StylePropertyType::Icon && previewResolver)
                item->setData(previewResolver(property), IconPreviewPathRole);
            emit dataChanged(index, index);
        }
        changed = true;
    }

    if (changed) {
        refreshEnabledStates();
        syncEffectsGroupRows();
    }
    return changed;
}

void StylePropertyTreeModel::updateIconPreviews(const std::function<QString(const StyleProperty&)>& previewResolver) {
    if (!previewResolver)
        return;

    for (const StyleProperty& property : m_properties) {
        if (property.type != StylePropertyType::Icon && property.type != StylePropertyType::SurfaceFill)
            continue;
        const QModelIndex index = m_propertyIndexes.value(property.name);
        if (QStandardItem* item = itemFromIndex(index)) {
            const QString previewPath = previewResolver(property);
            if (item->data(IconPreviewPathRole).toString() != previewPath) {
                item->setData(previewPath, IconPreviewPathRole);
                emit dataChanged(index, index);
            }
        }
    }
}

void StylePropertyTreeModel::refreshEnabledStates() {
    for (const StyleProperty& property : m_properties) {
        const QModelIndex index = m_propertyIndexes.value(property.name);
        QStandardItem* item = itemFromIndex(index);
        if (!item)
            continue;

        const bool enabled = StylePropertyStateUtils::isEnabled(property, m_properties);
        const Qt::ItemFlags flags = enabled ? Qt::ItemIsEnabled : Qt::NoItemFlags;
        if (item->flags() == flags && item->data(EnabledRole).toBool() == enabled)
            continue;

        item->setFlags(flags);
        item->setData(enabled, EnabledRole);
        emit dataChanged(index, index);
    }
}

void StylePropertyTreeModel::setPreviewingEffectId(const QString& effectId) {
    if (m_previewingEffectId == effectId)
        return;
    m_previewingEffectId = effectId;
    syncEffectsGroupRows();
}

QString StylePropertyTreeModel::previewingEffectId() const {
    return m_previewingEffectId;
}

const QList<StyleProperty>& StylePropertyTreeModel::properties() const {
    return m_properties;
}

const StyleProperty* StylePropertyTreeModel::propertyForIndex(const QModelIndex& index) const {
    if (!index.isValid() || !index.parent().isValid() || rowKind(index) != RowKind::Property)
        return nullptr;
    const QVariant value = index.data(PropertyIndexRole);
    if (!value.isValid())
        return nullptr;
    const int position = value.toInt();
    return position >= 0 && position < m_properties.size() ? &m_properties.at(position) : nullptr;
}

const StyleProperty* StylePropertyTreeModel::propertyByName(const QString& name) const {
    const int position = m_propertyPositions.value(name, -1);
    return position >= 0 && position < m_properties.size() ? &m_properties.at(position) : nullptr;
}

QModelIndex StylePropertyTreeModel::indexForProperty(const QString& name) const {
    return m_propertyIndexes.value(name);
}

bool StylePropertyTreeModel::isPropertyEnabled(const QString& name) const {
    const StyleProperty* property = propertyByName(name);
    return property && StylePropertyStateUtils::isEnabled(*property, m_properties);
}

StylePropertyTreeModel::RowKind StylePropertyTreeModel::rowKind(const QModelIndex& index) const {
    if (!index.isValid() || !index.parent().isValid())
        return RowKind::Group;
    return static_cast<RowKind>(index.data(RowKindRole).toInt());
}

const QList<StylePropertyTreeModel::EffectDefinition>& StylePropertyTreeModel::effects() const {
    return m_effects;
}

const StylePropertyTreeModel::EffectDefinition* StylePropertyTreeModel::effectById(const QString& effectId) const {
    const int pos = m_effectPositions.value(effectId, -1);
    return pos >= 0 && pos < m_effects.size() ? &m_effects.at(pos) : nullptr;
}

QList<StylePropertyTreeModel::EffectDefinition> StylePropertyTreeModel::availableEffects() const {
    QList<EffectDefinition> result;
    for (const EffectDefinition& def : m_effects) {
        if (!isEffectActive(def.id) || def.id == m_previewingEffectId)
            result.append(def);
    }
    return result;
}

bool StylePropertyTreeModel::isEffectActive(const QString& effectId) const {
    const EffectDefinition* def = effectById(effectId);
    if (!def || def->enabledProperty.isEmpty())
        return false;
    const StyleProperty* enabledProp = propertyByName(def->enabledProperty);
    return enabledProp && enabledProp->value.toBool();
}

QList<StyleProperty> StylePropertyTreeModel::effectParameters(const QString& effectId) const {
    QList<StyleProperty> result;
    const EffectDefinition* def = effectById(effectId);
    if (!def)
        return result;
    result.reserve(def->paramPropertyNames.size());
    for (const QString& name : def->paramPropertyNames) {
        if (const StyleProperty* prop = propertyByName(name))
            result.append(*prop);
    }
    return result;
}

void StylePropertyTreeModel::syncEffectsGroupRows() {
    if (!m_effectsGroupIndex.isValid())
        return;
    QStandardItem* group = itemFromIndex(m_effectsGroupIndex);
    if (!group || group->rowCount() == 0)
        return;

    QStringList desiredIds;
    for (const EffectDefinition& def : m_effects) {
        if (isEffectActive(def.id) && def.id != m_previewingEffectId)
            desiredIds.append(def.id);
    }

    // Remove effect rows that are no longer active (keep the trailing AddEffect row intact).
    for (int row = group->rowCount() - 2; row >= 0; --row) {
        QStandardItem* child = group->child(row);
        if (!child || static_cast<RowKind>(child->data(RowKindRole).toInt()) != RowKind::EffectItem)
            continue;
        if (!desiredIds.contains(child->data(EffectIdRole).toString()))
            group->removeRow(row);
    }

    // Insert newly active effect rows in canonical definition order right before AddEffect.
    for (int targetRow = 0; targetRow < desiredIds.size(); ++targetRow) {
        const QString& effectId = desiredIds.at(targetRow);
        QStandardItem* existing = targetRow < group->rowCount() - 1 ? group->child(targetRow) : nullptr;
        if (existing && static_cast<RowKind>(existing->data(RowKindRole).toInt()) == RowKind::EffectItem
            && existing->data(EffectIdRole).toString() == effectId) {
            continue;
        }
        const EffectDefinition* def = effectById(effectId);
        auto* item = new QStandardItem(def ? def->title : effectId);
        item->setFlags(Qt::ItemIsEnabled);
        item->setData(static_cast<int>(RowKind::EffectItem), RowKindRole);
        item->setData(effectId, EffectIdRole);
        group->insertRow(targetRow, item);
    }

    QStandardItem* addItem = group->child(group->rowCount() - 1);
    if (addItem && static_cast<RowKind>(addItem->data(RowKindRole).toInt()) == RowKind::AddEffect) {
        const bool canAdd = desiredIds.size() < m_effects.size();
        if (addItem->data(EnabledRole).toBool() != canAdd) {
            addItem->setData(canAdd, EnabledRole);
            const QModelIndex addIdx = addItem->index();
            emit dataChanged(addIdx, addIdx);
        }
    }
}
