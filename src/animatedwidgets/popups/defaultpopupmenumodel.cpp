#include "animatedwidgets/popups/defaultpopupmenumodel.h"
#include "animatedwidgets/popups/internal/popupmenuitemdata.h"

#include <algorithm>

namespace animatedwidgets {

struct DefaultPopupMenuModel::Private {
    QList<PopupMenuItem> m_items;
    QList<int> m_rowItems;
    QList<int> m_itemRows;
    QList<int> m_selectedIndexes;
    SelectionMode m_selectionMode = SingleSelection;
};

DefaultPopupMenuModel::DefaultPopupMenuModel(QObject* parent)
    : QAbstractListModel(parent)
    , d(new Private)
{
}

DefaultPopupMenuModel::~DefaultPopupMenuModel() = default;

int DefaultPopupMenuModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(d->m_items.size());
}

QVariant DefaultPopupMenuModel::data(const QModelIndex& index, int role) const {
    if (!ownsIndex(index))
        return QVariant();

    if (role == Qt::CheckStateRole) {
        const int itemIndex = logicalIndex(index);
        return itemIndex < 0 || !d->m_items.at(index.row()).children.isEmpty() ? QVariant()
            : QVariant(d->m_selectedIndexes.contains(itemIndex) ? Qt::Checked : Qt::Unchecked);
    }
    return PopupMenuItemData::data(d->m_items.at(index.row()), role);
}

Qt::ItemFlags DefaultPopupMenuModel::flags(const QModelIndex& index) const {
    if (!ownsIndex(index) || d->m_items.at(index.row()).separator)
        return Qt::NoItemFlags;
    return d->m_items.at(index.row()).enabled ? Qt::ItemIsEnabled | Qt::ItemIsSelectable : Qt::ItemIsSelectable;
}

bool DefaultPopupMenuModel::setData(const QModelIndex& index, const QVariant& value, int role) {
    if (!ownsIndex(index))
        return false;

    if (role != Qt::CheckStateRole) {
        if (!PopupMenuItemData::setData(d->m_items[index.row()], value, role))
            return false;
        const QVector<int> roles = role == Qt::DisplayRole || role == Qt::EditRole
            ? QVector<int>{Qt::DisplayRole, Qt::EditRole} : QVector<int>{role};
        emit dataChanged(index, index, roles);
        return true;
    }

    const int itemIndex = logicalIndex(index);
    bool valid = false;
    const int state = value.toInt(&valid);
    if (itemIndex < 0 || !d->m_items.at(index.row()).children.isEmpty()
        || !valid || (state != Qt::Checked && state != Qt::Unchecked))
        return false;

    QList<int> selected = d->m_selectedIndexes;
    if (state == Qt::Unchecked)
        selected.removeAll(itemIndex);
    else if (d->m_selectionMode == SingleSelection)
        selected = {itemIndex};
    else if (!selected.contains(itemIndex))
        selected.append(itemIndex);
    applySelection(selected);
    return true;
}

QStringList DefaultPopupMenuModel::strings() const {
    QStringList result;
    for (int row : d->m_itemRows)
        result.append(d->m_items.at(row).text);
    return result;
}

void DefaultPopupMenuModel::setStrings(const QStringList& strings) {
    bool unchanged = d->m_items.size() == strings.size();
    if (unchanged) {
        for (int row = 0; row < rowCount(); ++row) {
            const auto& item = d->m_items.at(row);
            if (item.separator || !item.icon.isNull() || !item.shortcut.isEmpty()
                || !item.values.isEmpty() || !item.children.isEmpty() || item.text != strings.at(row)) {
                unchanged = false;
                break;
            }
        }
    }
    if (unchanged)
        return;

    QList<PopupMenuItem> items;
    for (const auto& text : strings) {
        PopupMenuItem item;
        item.text = text;
        items.append(item);
    }
    setItems(items);
}

QList<PopupMenuItem> DefaultPopupMenuModel::items() const {
    return d->m_items;
}

void DefaultPopupMenuModel::setItems(const QList<PopupMenuItem>& items) {
    const bool hadSelection = !d->m_selectedIndexes.isEmpty();
    beginResetModel();
    d->m_items = items;
    d->m_rowItems.clear();
    d->m_itemRows.clear();
    for (int row = 0; row < rowCount(); ++row) {
        d->m_rowItems.append(d->m_items.at(row).separator ? -1 : static_cast<int>(d->m_itemRows.size()));
        if (!d->m_items.at(row).separator)
            d->m_itemRows.append(row);
    }
    d->m_selectedIndexes.clear();
    endResetModel();
    if (hadSelection)
        notifySelection();
}

DefaultPopupMenuModel::SelectionMode DefaultPopupMenuModel::selectionMode() const {
    return d->m_selectionMode;
}

void DefaultPopupMenuModel::setSelectionMode(SelectionMode mode) {
    if (mode == d->m_selectionMode || (mode != SingleSelection && mode != MultiSelection))
        return;

    d->m_selectionMode = mode;
    if (mode == SingleSelection && d->m_selectedIndexes.size() > 1)
        applySelection({d->m_selectedIndexes.first()});
    else
        notifySelection();
}

int DefaultPopupMenuModel::currentIndex() const {
    return d->m_selectedIndexes.isEmpty() ? -1 : d->m_selectedIndexes.first();
}

void DefaultPopupMenuModel::setCurrentIndex(int itemIndex) {
    if (itemIndex == -1)
        applySelection({});
    else if (rowForLogicalIndex(itemIndex) >= 0
             && d->m_items.at(rowForLogicalIndex(itemIndex)).children.isEmpty())
        applySelection({itemIndex});
}

QList<int> DefaultPopupMenuModel::selectedIndexes() const {
    return d->m_selectedIndexes;
}

void DefaultPopupMenuModel::setSelectedIndexes(const QList<int>& indexes) {
    applySelection(indexes);
}

void DefaultPopupMenuModel::setItemEnabled(int itemIndex, bool enabled) {
    const int row = rowForLogicalIndex(itemIndex);
    if (row < 0 || enabled == d->m_items.at(row).enabled)
        return;

    d->m_items[row].enabled = enabled;
    emit dataChanged(index(row), index(row), {});
}

void DefaultPopupMenuModel::triggerItem(const QModelIndex& index) {
    if (!ownsIndex(index) || !flags(index).testFlag(Qt::ItemIsEnabled))
        return;

    const bool checked = d->m_selectedIndexes.contains(logicalIndex(index));
    setData(index, d->m_selectionMode == MultiSelection && checked ? Qt::Unchecked : Qt::Checked,
            Qt::CheckStateRole);
}

int DefaultPopupMenuModel::logicalIndex(const QModelIndex& index) const {
    return ownsIndex(index) ? logicalIndexForRow(index.row()) : -1;
}

QModelIndex DefaultPopupMenuModel::indexForItem(int itemIndex) const {
    const int row = rowForLogicalIndex(itemIndex);
    return row < 0 ? QModelIndex() : index(row);
}

int DefaultPopupMenuModel::logicalIndexForRow(int row) const {
    return row >= 0 && row < d->m_rowItems.size() ? d->m_rowItems.at(row) : -1;
}

int DefaultPopupMenuModel::rowForLogicalIndex(int itemIndex) const {
    return itemIndex >= 0 && itemIndex < d->m_itemRows.size() ? d->m_itemRows.at(itemIndex) : -1;
}

bool DefaultPopupMenuModel::ownsIndex(const QModelIndex& index) const {
    return index.isValid() && index.model() == this && index.column() == 0
        && !index.parent().isValid() && index.row() >= 0 && index.row() < rowCount();
}

void DefaultPopupMenuModel::applySelection(const QList<int>& indexes) {
    QList<int> selected;
    for (int itemIndex : indexes) {
        const int row = rowForLogicalIndex(itemIndex);
        if (row >= 0 && d->m_items.at(row).children.isEmpty() && !selected.contains(itemIndex)) {
            selected.append(itemIndex);
            if (d->m_selectionMode == SingleSelection)
                break;
        }
    }
    std::sort(selected.begin(), selected.end());
    if (selected.size() == d->m_selectedIndexes.size()
        && std::equal(selected.cbegin(), selected.cend(), d->m_selectedIndexes.cbegin()))
        return;

    d->m_selectedIndexes = selected;
    if (rowCount() > 0)
        emit dataChanged(index(0), index(rowCount() - 1), {Qt::CheckStateRole});
    notifySelection();
}

void DefaultPopupMenuModel::notifySelection() {
    if (d->m_selectionMode == SingleSelection)
        emit currentIndexChanged(currentIndex());
    else
        emit selectedIndexesChanged(d->m_selectedIndexes);
}

} // namespace animatedwidgets
