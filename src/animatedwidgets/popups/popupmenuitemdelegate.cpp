#include "animatedwidgets/popups/popupmenuitemdelegate.h"
#include <QPersistentModelIndex>
#include <QPointer>
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/popups/internal/popupmenuresources.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QPainter>
#include <QAbstractItemModel>
#include <QFontMetricsF>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QTextOption>
#include <QTimer>
#include <QWidget>
#include <QtMath>

namespace animatedwidgets {

struct PopupMenuItemDelegate::Private {
    QPersistentModelIndex m_hoveredIndex;
    bool m_hoverManaged = false;
    mutable QPointer<const QAbstractItemModel> m_iconModel;
    mutable QList<QMetaObject::Connection> m_iconConnections;
    mutable QPersistentModelIndex m_iconRoot;
    mutable int m_iconColumn = 0;
    mutable bool m_iconCacheValid = false;
    mutable bool m_hasItemIcons = false;
    mutable bool m_sizeHintUpdatePending = false;
};

PopupMenuItemDelegate::PopupMenuItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
    , d(new Private)
{
    PopupMenuResources::initialize();
    submenuIcon = QIcon(QStringLiteral(":/animatedwidgets/popups/submenu.svg"));
}

PopupMenuItemDelegate::~PopupMenuItemDelegate() {
    for (const auto& connection : d->m_iconConnections)
        disconnect(connection);
}

QModelIndex PopupMenuItemDelegate::hoveredIndex() const {
    return d->m_hoveredIndex;
}

void PopupMenuItemDelegate::setHoveredIndex(const QModelIndex& index) {
    d->m_hoverManaged = true;
    d->m_hoveredIndex = index;
}

bool PopupMenuItemDelegate::hasChildItems(const QModelIndex& index) const {
    return !index.data(PopupMenuItem::ChildrenRole).value<QList<PopupMenuNode>>().isEmpty();
}

QVariant PopupMenuItemDelegate::itemCheckState(const QModelIndex& index) const {
    return index.data(Qt::CheckStateRole);
}

bool PopupMenuItemDelegate::isItemSelected(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    const QVariant checkState = itemCheckState(index);
    return !hasChildItems(index) && (checkState.isValid() ? checkState.toInt() == Qt::Checked
                                                        : option.state.testFlag(QStyle::State_Selected));
}

void PopupMenuItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const QRectF rowRect(option.rect);
    painter->setClipRect(rowRect, Qt::IntersectClip);
    if (index.data(SeparatorRole).toBool()) {
        painter->setPen(QPen(separatorColor, 1.0, Qt::SolidLine, Qt::FlatCap));
        const qreal padding = qMax(0, contentPadding);
        const qreal centerY = rowRect.center().y();
        painter->drawLine(QPointF(rowRect.left() + padding, centerY), QPointF(rowRect.right() - padding, centerY));
        painter->restore();
        return;
    }

    QStyleOptionViewItem itemOption(option);
    initStyleOption(&itemOption, index);
    const int rowType = index.data(TypeRole).toInt();
    const QFont& font = rowType == static_cast<int>(PopupMenuRowType::GroupTitle)
        ? groupTitleFont : itemFont;
    itemOption.font = font.resolve(itemOption.font);
    const QFontMetricsF metrics(itemOption.font);
    painter->setFont(itemOption.font);

    const bool hasNextItem = index.row() < index.model()->rowCount(index.parent()) - 1;
    const qreal spacing = hasNextItem ? qBound(qreal(0), qreal(itemSpacing), qMax(qreal(0), rowRect.height() - 1.0)) : 0.0;
    const QRectF itemRect = rowRect.adjusted(0, 0, 0, -spacing);

    if (index.data(TypeRole).toInt() == static_cast<int>(PopupMenuRowType::GroupTitle)) {
        painter->setPen(groupTitleText);
        const QRectF content = itemRect.adjusted(qMax(0, contentPadding), 0, -qMax(0, contentPadding), 0);
        painter->drawText(content, Qt::AlignVCenter | Qt::AlignLeft,
                          metrics.elidedText(itemOption.text, itemOption.textElideMode, qMax(qreal(0), content.width())));
        painter->restore();
        return;
    }

    const QVariant checkState = itemCheckState(index);
    const bool hasChildren = hasChildItems(index);
    const bool selected = isItemSelected(option, index);
    const bool hovered = !selected
        && (d->m_hoverManaged ? d->m_hoveredIndex == index : option.state.testFlag(QStyle::State_MouseOver));
    QColor background = itemBackground;
    if (selected)
        background = itemSelectedBackground;
    else if (hovered)
        background = itemHoverBackground;
    if (itemCornerRadius > 0) {
        painter->save();
        painter->setPen(Qt::NoPen);
        painter->setBrush(background);
        painter->drawRoundedRect(itemRect, itemCornerRadius, itemCornerRadius);
        painter->restore();
    } else {
        painter->fillRect(itemRect, background);
    }

    if (selected && itemSelectedBold) {
        itemOption.font.setBold(true);
        painter->setFont(itemOption.font);
    }
    const QFontMetricsF optionMetrics(itemOption.font);

    const bool enabled = index.flags().testFlag(Qt::ItemIsEnabled);
    QColor textColor = itemText;
    if (!enabled)
        textColor = itemDisabledText;
    else if (selected && itemSelectedText.isValid())
        textColor = itemSelectedText;
    else if (hovered && itemHoverText.isValid())
        textColor = itemHoverText;
    painter->setPen(textColor);
    const QColor iconColor = iconHint ? textColor : QColor();
    const QIcon::Mode iconMode = enabled ? QIcon::Normal : QIcon::Disabled;

    const qreal padding = qMax(0, contentPadding);
    QRectF contentRect = itemRect.adjusted(padding, 0, -padding, 0);
    if (hasChildren) {
        const qreal iconX = contentRect.right() - submenuIconSize.width();
        const qreal iconY = contentRect.center().y() - submenuIconSize.height() / 2.0;
        const QRectF iconRect(iconX, iconY, submenuIconSize.width(), submenuIconSize.height());
        IconPainter::draw(*painter, iconRect, submenuIcon, iconColor, iconMode);
        contentRect.setRight(iconX - submenuIconSpacing);
    } else if (drawCheckedIcon && checkState.isValid() && (!checkedIcon.isNull() || !uncheckedIcon.isNull())) {
        const bool rightAligned = checkedIconAlignment.testFlag(Qt::AlignRight);
        const qreal iconX = rightAligned ? contentRect.right() - checkedIconSize.width() : contentRect.left();
        const qreal iconY = contentRect.center().y() - checkedIconSize.height() / 2.0;
        const QRectF iconRect(iconX, iconY, checkedIconSize.width(), checkedIconSize.height());
        const QIcon indicator = checkState.toInt() == Qt::Checked ? checkedIcon
            : checkState.toInt() == Qt::Unchecked ? uncheckedIcon : QIcon();
        IconPainter::draw(*painter, iconRect, indicator, iconColor, iconMode);
        if (rightAligned)
            contentRect.setRight(iconX - checkedIconSpacing);
        else
            contentRect.setLeft(iconX + checkedIconSize.width() + checkedIconSpacing);
    }

    if (hasItemIcons(index)) {
        const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        const QSize iconSize = itemIconSize.expandedTo(QSize(1, 1));
        const qreal iconX = contentRect.left();
        const qreal iconY = contentRect.center().y() - iconSize.height() / 2.0;
        const QRectF iconRect(iconX, iconY, iconSize.width(), iconSize.height());
        IconPainter::draw(*painter, iconRect, icon, iconColor, iconMode);
        contentRect.setLeft(iconX + iconSize.width() + itemIconSpacing);
    }

    const QString shortcut = index.data(ShortcutRole).toString();
    if (!shortcut.isEmpty()) {
        const qreal shortcutWidth = optionMetrics.horizontalAdvance(shortcut);
        const QRectF shortcutRect(contentRect.right() - shortcutWidth, contentRect.top(),
                                 shortcutWidth, contentRect.height());
        painter->drawText(shortcutRect, Qt::AlignVCenter | Qt::AlignRight, shortcut);
        contentRect.setRight(shortcutRect.left() - qMax(8, checkedIconSpacing));
    }

    const QString text = index.data(Qt::DisplayRole).toString();
    const QString highlighted = index.data(PopupMenuItem::HighlightRole).toString();
    if (!highlighted.isEmpty() && !contentRect.isEmpty()) {
        QTextDocument document;
        document.setDocumentMargin(0);
        document.setDefaultFont(itemOption.font);
        QTextOption textOption;
        textOption.setWrapMode(QTextOption::NoWrap);
        document.setDefaultTextOption(textOption);
        document.setHtml(highlighted);
        document.setTextWidth(contentRect.width());

        QAbstractTextDocumentLayout::PaintContext context;
        context.palette.setColor(QPalette::Text, textColor);
        painter->save();
        painter->setClipRect(contentRect, Qt::IntersectClip);
        painter->translate(contentRect.left(), contentRect.top() + (contentRect.height() - document.size().height()) / 2.0);
        document.documentLayout()->draw(painter, context);
        painter->restore();
    } else {
        painter->drawText(contentRect, Qt::AlignVCenter | Qt::AlignLeft,
                          optionMetrics.elidedText(text, itemOption.textElideMode, qMax(qreal(0), contentRect.width())));
    }

    if (drawSeparator && hasNextItem) {
        const QPen pen(separatorColor, 1.0, Qt::SolidLine, Qt::FlatCap);
        const qreal y = itemRect.bottom() - pen.widthF() / 2.0;
        painter->setPen(pen);
        painter->drawLine(QPointF(itemRect.left(), y), QPointF(itemRect.right(), y));
    }

    painter->restore();
}

QSize PopupMenuItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    if (index.data(SeparatorRole).toBool())
        return QSize(2 * qMax(0, contentPadding) + 1, 8);

    QStyleOptionViewItem itemOption(option);
    initStyleOption(&itemOption, index);
    const int rowType = index.data(TypeRole).toInt();
    const QFont& font = rowType == static_cast<int>(PopupMenuRowType::GroupTitle)
        ? groupTitleFont : itemFont;
    itemOption.font = font.resolve(itemOption.font);
    if (itemSelectedBold && rowType == static_cast<int>(PopupMenuRowType::Option))
        itemOption.font.setBold(true);
    const QFontMetricsF metrics(itemOption.font);
    const QVariant explicitSize = index.data(Qt::SizeHintRole);
    QSize size = explicitSize.isValid() ? explicitSize.toSize()
        : QSize(qCeil(metrics.horizontalAdvance(itemOption.text)), qCeil(metrics.height()));
    const QString shortcut = index.data(ShortcutRole).toString();
    if (!shortcut.isEmpty()) {
        size.rwidth() += qCeil(metrics.horizontalAdvance(shortcut)) + qMax(8, checkedIconSpacing);
    }
    const bool hasChildren = hasChildItems(index);
    if (hasChildren) {
        size.rwidth() += submenuIconSize.width() + submenuIconSpacing;
        size.setHeight(qMax(size.height(), submenuIconSize.height()));
    } else if (drawCheckedIcon && index.data(Qt::CheckStateRole).isValid()
        && (!checkedIcon.isNull() || !uncheckedIcon.isNull())) {
        size.rwidth() += checkedIconSize.width() + checkedIconSpacing;
        size.setHeight(qMax(size.height(), checkedIconSize.height()));
    }
    if (index.data(TypeRole).toInt() == static_cast<int>(PopupMenuRowType::Option) && hasItemIcons(index)) {
        const QSize iconSize = itemIconSize.expandedTo(QSize(1, 1));
        size.rwidth() += iconSize.width() + itemIconSpacing;
        size.setHeight(qMax(size.height(), iconSize.height()));
    }
    size.rwidth() += 2 * qMax(0, contentPadding);
    size.setHeight(qMax(index.data(TypeRole).toInt() == static_cast<int>(PopupMenuRowType::GroupTitle) ? groupTitleHeight : itemHeight,
                        size.height()));
    if (index.row() < index.model()->rowCount(index.parent()) - 1)
        size.rheight() += qMax(0, itemSpacing);
    return size;
}

bool PopupMenuItemDelegate::hasItemIcons(const QModelIndex& index) const {
    if (!index.isValid())
        return false;

    if (d->m_iconModel != index.model()) {
        for (const auto& connection : d->m_iconConnections)
            disconnect(connection);
        d->m_iconConnections.clear();
        d->m_iconModel = index.model();
        d->m_iconCacheValid = false;

        auto* self = const_cast<PopupMenuItemDelegate*>(this);
        const auto invalidate = [self] {
            self->d->m_iconCacheValid = false;
            if (self->d->m_sizeHintUpdatePending)
                return;
            self->d->m_sizeHintUpdatePending = true;
            QTimer::singleShot(0, self, [self] {
                self->d->m_sizeHintUpdatePending = false;
                if (!self->d->m_iconModel)
                    return;
                const QModelIndex root = self->d->m_iconRoot;
                if (self->d->m_iconColumn < 0 || self->d->m_iconColumn >= self->d->m_iconModel->columnCount(root))
                    return;
                if (self->d->m_iconModel->rowCount(root) > 0) {
                    const QModelIndex first = self->d->m_iconModel->index(0, self->d->m_iconColumn, root);
                    if (first.isValid())
                        emit self->sizeHintChanged(first);
                }
            });
        };
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::dataChanged, self,
            [invalidate](const QModelIndex&, const QModelIndex&, const QVector<int>& roles) {
                if (roles.isEmpty() || roles.contains(Qt::DecorationRole) || roles.contains(PopupMenuItem::TypeRole)
                    || roles.contains(PopupMenuItem::SeparatorRole) || roles.contains(Qt::AccessibleDescriptionRole))
                    invalidate();
            }));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::rowsInserted, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::rowsRemoved, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::rowsMoved, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::columnsInserted, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::columnsRemoved, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::columnsMoved, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::modelReset, self, invalidate));
        d->m_iconConnections.append(connect(d->m_iconModel.data(), &QAbstractItemModel::layoutChanged, self, invalidate));
    }

    if (d->m_iconCacheValid && d->m_iconRoot == index.parent() && d->m_iconColumn == index.column())
        return d->m_hasItemIcons;

    // Cache per sibling list/column so painting each row does not rescan the whole model.
    d->m_iconRoot = index.parent();
    d->m_iconColumn = index.column();
    d->m_hasItemIcons = false;
    for (int row = 0; row < index.model()->rowCount(d->m_iconRoot); ++row) {
        const QModelIndex sibling = index.model()->index(row, d->m_iconColumn, d->m_iconRoot);
        if (sibling.data(TypeRole).toInt() == static_cast<int>(PopupMenuRowType::Option) && !sibling.data(SeparatorRole).toBool()
            && !qvariant_cast<QIcon>(sibling.data(Qt::DecorationRole)).isNull()) {
            d->m_hasItemIcons = true;
            break;
        }
    }
    d->m_iconCacheValid = true;
    return d->m_hasItemIcons;
}

} // namespace animatedwidgets
