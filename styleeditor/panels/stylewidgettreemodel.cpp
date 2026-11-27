#include "stylewidgettreemodel.h"

#include "../utils/stylewidgettypeutils.h"

using animatedwidgets::styleeditor::StyleEditorWidgetType;

StyleWidgetTreeModel::StyleWidgetTreeModel(QObject* parent)
    : QStandardItemModel(parent)
{
}

QString StyleWidgetTreeModel::categoryName(const StyleEditorWidgetType& type) {
    return StyleWidgetTypeUtils::categoryName(type);
}

void StyleWidgetTreeModel::rebuild(const QList<StyleEditorWidgetType>& types, const QList<StyleDocumentItem>& items, const QString& filter) {
    clear();
    m_types.clear();
    m_categories.clear();
    m_filter = filter.trimmed();

    for (const StyleEditorWidgetType& type : types) {
        const QString category = categoryName(type);
        m_types.insert(type.id, {type.name, category});
        if (!m_categories.contains(category))
            m_categories.append(category);
    }
    for (const QString& category : m_categories) {
        if (keepEmptyCategory(category))
            insertCategory(category);
    }
    for (const StyleDocumentItem& style : items)
        appendStyle(style);
}

QModelIndex StyleWidgetTreeModel::appendStyle(const StyleDocumentItem& style) {
    const TypeInfo type = m_types.value(style.widgetTypeId, {style.widgetTypeId, QStringLiteral("Unavailable widgets")});
    if (!m_filter.isEmpty() && !type.category.contains(m_filter, Qt::CaseInsensitive)
        && !style.displayName.contains(m_filter, Qt::CaseInsensitive) && !type.name.contains(m_filter, Qt::CaseInsensitive)
        && !style.widgetTypeId.contains(m_filter, Qt::CaseInsensitive))
        return {};

    auto* group = categoryItem(type.category);
    if (!group)
        group = insertCategory(type.category);

    auto* child = new QStandardItem(style.displayName);
    child->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    child->setData(type.category, CategoryRole);
    child->setData(style.id, ItemIdRole);
    child->setData(style.widgetTypeId, TypeIdRole);
    child->setData(type.name, DetailRole);
    child->setData(!m_types.isEmpty(), ActionEnabledRole);
    child->setToolTip(style.displayName + QStringLiteral("\n") + type.name);
    group->appendRow(child);
    updateCategoryCount(group);
    return child->index();
}

bool StyleWidgetTreeModel::removeStyle(const QString& id) {
    const QModelIndex child = indexForItem(id);
    if (!child.isValid())
        return false;

    auto* group = itemFromIndex(child.parent());
    group->removeRow(child.row());
    if (group->rowCount() == 0 && !keepEmptyCategory(group->data(CategoryRole).toString()))
        removeRow(group->row());
    else
        updateCategoryCount(group);
    return true;
}

QStandardItem* StyleWidgetTreeModel::categoryItem(const QString& category) const {
    for (int row = 0; row < rowCount(); ++row) {
        auto* group = item(row);
        if (group->data(CategoryRole).toString() == category)
            return group;
    }
    return nullptr;
}

QStandardItem* StyleWidgetTreeModel::insertCategory(const QString& category) {
    const auto order = m_categories.indexOf(category);
    int row = rowCount();
    if (order >= 0) {
        for (row = 0; row < rowCount(); ++row) {
            const auto existingOrder = m_categories.indexOf(item(row)->data(CategoryRole).toString());
            if (existingOrder < 0 || existingOrder > order)
                break;
        }
    }

    auto* group = new QStandardItem(category);
    group->setFlags(Qt::ItemIsEnabled);
    group->setData(category, CategoryRole);
    group->setData(order >= 0, ActionEnabledRole);
    updateCategoryCount(group);
    insertRow(row, group);
    return group;
}

bool StyleWidgetTreeModel::keepEmptyCategory(const QString& category) const {
    return m_categories.contains(category) && category.contains(m_filter, Qt::CaseInsensitive);
}

void StyleWidgetTreeModel::updateCategoryCount(QStandardItem* group) {
    group->setData(QStringLiteral("%1 styles").arg(group->rowCount()), DetailRole);
}

QModelIndex StyleWidgetTreeModel::indexForItem(const QString& id) const {
    if (id.isEmpty())
        return QModelIndex();

    for (int group = 0; group < rowCount(); ++group) {
        const QModelIndex parent = index(group, 0);
        for (int row = 0; row < rowCount(parent); ++row) {
            const QModelIndex child = index(row, 0, parent);
            if (child.data(ItemIdRole).toString() == id)
                return child;
        }
    }
    return QModelIndex();
}
