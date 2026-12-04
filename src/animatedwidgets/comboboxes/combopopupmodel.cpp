#include "animatedwidgets/comboboxes/combopopupmodel.h"
#include "animatedwidgets/popups/popupmenurowtype.h"

#include "animatedwidgets/popups/popupmenuitemdelegate.h"
#include <QPersistentModelIndex>

namespace animatedwidgets {

struct ComboPopupModel::Private {
    QPersistentModelIndex m_currentIndex;
};

ComboPopupModel::ComboPopupModel(QObject* parent)
    : QIdentityProxyModel(parent)
    , d(new Private)
{
}

ComboPopupModel::~ComboPopupModel() = default;

QVariant ComboPopupModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.model() != this)
        return QVariant();

    if (role == PopupMenuItemDelegate::SeparatorRole)
        return QIdentityProxyModel::data(index, Qt::AccessibleDescriptionRole).toString() == QStringLiteral("separator");
    if (role == PopupMenuItemDelegate::ShortcutRole || role == PopupMenuItem::HighlightRole)
        return QVariant();
    if (role == PopupMenuItemDelegate::TypeRole) {
        const QString description = QIdentityProxyModel::data(index, Qt::AccessibleDescriptionRole).toString();
        if (description == QStringLiteral("groupTitle"))
            return static_cast<int>(PopupMenuRowType::GroupTitle);
        return description == QStringLiteral("separator") ? static_cast<int>(PopupMenuRowType::Separator) : static_cast<int>(PopupMenuRowType::Option);
    }
    if (role == Qt::CheckStateRole) {
        if (data(index, PopupMenuItem::TypeRole).toInt() != static_cast<int>(PopupMenuRowType::Option))
            return QVariant();
        return mapToSource(index) == d->m_currentIndex ? Qt::Checked : Qt::Unchecked;
    }
    return QIdentityProxyModel::data(index, role);
}

Qt::ItemFlags ComboPopupModel::flags(const QModelIndex& index) const {
    if (!index.isValid() || index.model() != this
        || data(index, PopupMenuItem::TypeRole).toInt() != static_cast<int>(PopupMenuRowType::Option))
        return Qt::NoItemFlags;
    Qt::ItemFlags itemFlags = QIdentityProxyModel::flags(index);
    itemFlags.setFlag(Qt::ItemIsUserCheckable, false);
    return itemFlags;
}

bool ComboPopupModel::setData(const QModelIndex& index, const QVariant& value, int role) {
    if (!index.isValid() || index.model() != this || role == Qt::CheckStateRole
        || role == PopupMenuItemDelegate::SeparatorRole || role == PopupMenuItemDelegate::ShortcutRole
        || role == PopupMenuItemDelegate::TypeRole || role == PopupMenuItem::HighlightRole)
        return false;
    return QIdentityProxyModel::setData(index, value, role);
}

void ComboPopupModel::setSourceModel(QAbstractItemModel* sourceModel) {
    if (sourceModel == this->sourceModel())
        return;

    d->m_currentIndex = QModelIndex();
    QIdentityProxyModel::setSourceModel(sourceModel);
}

void ComboPopupModel::setCurrentIndex(const QModelIndex& sourceIndex) {
    if (sourceIndex.isValid() && sourceIndex.model() != sourceModel())
        return;
    if (d->m_currentIndex == sourceIndex)
        return;

    const QModelIndex previous = mapFromSource(d->m_currentIndex);
    d->m_currentIndex = sourceIndex;
    const QModelIndex current = mapFromSource(d->m_currentIndex);
    if (previous.isValid())
        emit dataChanged(previous, previous, {Qt::CheckStateRole});
    if (current.isValid())
        emit dataChanged(current, current, {Qt::CheckStateRole});
}

} // namespace animatedwidgets
