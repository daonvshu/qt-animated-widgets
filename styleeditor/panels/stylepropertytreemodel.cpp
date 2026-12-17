#include "stylepropertytreemodel.h"

#include "animatedwidgets/styleeditor/utils/stylepropertystateutils.h"

#include <algorithm>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyStateUtils;
using animatedwidgets::styleeditor::StylePropertyType;

StylePropertyTreeModel::StylePropertyTreeModel(QObject* parent)
    : QStandardItemModel(parent)
{
}

void StylePropertyTreeModel::rebuild(const QList<StyleProperty>& properties,
                                     const std::function<QString(const StyleProperty&)>& previewResolver) {
    m_properties = properties;
    m_propertyPositions.clear();
    m_propertyIndexes.clear();
    clear();

    QHash<QString, QStandardItem*> groups;
    for (int index = 0; index < m_properties.size(); ++index) {
        const StyleProperty& property = m_properties.at(index);
        const QString groupName = property.group.trimmed().isEmpty() ? QStringLiteral("General") : property.group;
        QStandardItem* group = groups.value(groupName, nullptr);
        if (!group) {
            group = new QStandardItem(groupName);
            group->setFlags(Qt::ItemIsEnabled);
            group->setData(groupName, GroupNameRole);
            invisibleRootItem()->appendRow(group);
            groups.insert(groupName, group);
        }

        const bool enabled = StylePropertyStateUtils::isEnabled(property, m_properties);
        auto* item = new QStandardItem(property.label.isEmpty() ? property.name : property.label);
        item->setFlags(enabled ? Qt::ItemIsEnabled : Qt::NoItemFlags);
        item->setData(property.name, PropertyNameRole);
        item->setData(index, PropertyIndexRole);
        item->setData(enabled, EnabledRole);
        item->setToolTip(property.description);
        if (property.type == StylePropertyType::Icon && previewResolver)
            item->setData(previewResolver(property), IconPreviewPathRole);
        group->appendRow(item);

        m_propertyPositions.insert(property.name, index);
        m_propertyIndexes.insert(property.name, QPersistentModelIndex(item->index()));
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
    return true;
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

    if (changed)
        refreshEnabledStates();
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

const QList<StyleProperty>& StylePropertyTreeModel::properties() const {
    return m_properties;
}

const StyleProperty* StylePropertyTreeModel::propertyForIndex(const QModelIndex& index) const {
    if (!index.isValid() || !index.parent().isValid())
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
