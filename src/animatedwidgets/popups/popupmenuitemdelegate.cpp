#include "animatedwidgets/popups/popupmenuitemdelegate.h"
#include "animatedwidgets/popups/internal/popupmenuitemlayout.h"
#include "animatedwidgets/popups/internal/popupmenuresources.h"
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QAbstractItemModel>
#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QPainter>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QTextDocument>
#include <QTextOption>
#include <QTimer>
#include <QWidget>
#include <QtMath>

namespace animatedwidgets {
namespace {

void drawRowSeparator(QPainter& painter, const QRectF& rowRect, int contentPadding, const QColor& color) {
    painter.setPen(QPen(color, 1.0, Qt::SolidLine, Qt::FlatCap));
    const qreal padding = qMax(0, contentPadding);
    const qreal centerY = rowRect.center().y();
    painter.drawLine(QPointF(rowRect.left() + padding, centerY), QPointF(rowRect.right() - padding, centerY));
}

void drawGroupTitle(QPainter& painter, const QRectF& itemRect, const QStyleOptionViewItem& option,
                    int contentPadding, const QColor& textColor) {
    const QFontMetricsF metrics(option.font);
    const qreal padding = qMax(0, contentPadding);
    const QRectF content = itemRect.adjusted(padding, 0.0, -padding, 0.0);
    painter.setPen(textColor);
    painter.drawText(content, Qt::AlignVCenter | Qt::AlignLeft,
                     metrics.elidedText(option.text, option.textElideMode, qMax(qreal(0), content.width())));
}

void drawItemBackground(QPainter& painter, const QRectF& itemRect, const QColor& background, int cornerRadius) {
    if (cornerRadius > 0) {
        painter.save();
        painter.setPen(Qt::NoPen);
        painter.setBrush(background);
        painter.drawRoundedRect(itemRect, cornerRadius, cornerRadius);
        painter.restore();
    } else {
        painter.fillRect(itemRect, background);
    }
}

void drawHighlightedText(QPainter& painter, const QRectF& contentRect, const QString& html,
                         const QFont& font, const QColor& textColor) {
    QTextDocument document;
    document.setDocumentMargin(0);
    document.setDefaultFont(font);

    QTextOption textOption;
    textOption.setWrapMode(QTextOption::NoWrap);
    document.setDefaultTextOption(textOption);
    document.setHtml(html);
    document.setTextWidth(contentRect.width());

    QAbstractTextDocumentLayout::PaintContext context;
    context.palette.setColor(QPalette::Text, textColor);

    painter.save();
    painter.setClipRect(contentRect, Qt::IntersectClip);
    painter.translate(contentRect.left(), contentRect.top() + (contentRect.height() - document.size().height()) / 2.0);
    document.documentLayout()->draw(&painter, context);
    painter.restore();
}

void drawItemText(QPainter& painter, const PopupMenuItemGeometry& geometry, const QString& highlightedHtml,
                  const QFont& font, const QColor& textColor) {
    if (!highlightedHtml.isEmpty() && !geometry.textRect.isEmpty()) {
        drawHighlightedText(painter, geometry.textRect, highlightedHtml, font, textColor);
        return;
    }
    painter.drawText(geometry.textRect, Qt::AlignVCenter | Qt::AlignLeft, geometry.displayText);
}

void drawBottomSeparator(QPainter& painter, const QRectF& itemRect, const QColor& color) {
    const QPen pen(color, 1.0, Qt::SolidLine, Qt::FlatCap);
    const qreal y = itemRect.bottom() - pen.widthF() / 2.0;
    painter.setPen(pen);
    painter.drawLine(QPointF(itemRect.left(), y), QPointF(itemRect.right(), y));
}

} // namespace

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
        drawRowSeparator(*painter, rowRect, contentPadding, separatorColor);
        painter->restore();
        return;
    }

    QStyleOptionViewItem itemOption(option);
    initStyleOption(&itemOption, index);
    const int rowType = index.data(TypeRole).toInt();
    const bool isGroupTitle = rowType == static_cast<int>(PopupMenuRowType::GroupTitle);
    itemOption.font = (isGroupTitle ? groupTitleFont : itemFont).resolve(itemOption.font);
    painter->setFont(itemOption.font);

    const bool hasNextItem = index.row() < index.model()->rowCount(index.parent()) - 1;
    if (isGroupTitle) {
        const QRectF itemRect = PopupMenuItemLayout::contentItemRect(rowRect, itemSpacing, hasNextItem);
        drawGroupTitle(*painter, itemRect, itemOption, contentPadding, groupTitleText);
        painter->restore();
        return;
    }

    const QVariant checkState = itemCheckState(index);
    const bool hasChildren = hasChildItems(index);
    const bool selected = isItemSelected(option, index);
    const bool hovered = !selected
        && (d->m_hoverManaged ? d->m_hoveredIndex == index : option.state.testFlag(QStyle::State_MouseOver));
    const QColor background = selected ? itemSelectedBackground
                                       : (hovered ? itemHoverBackground : itemBackground);

    if (selected && itemSelectedBold) {
        itemOption.font.setBold(true);
        painter->setFont(itemOption.font);
    }

    const bool enabled = index.flags().testFlag(Qt::ItemIsEnabled);
    QColor textColor = itemText;
    if (!enabled)
        textColor = itemDisabledText;
    else if (selected && itemSelectedText.isValid())
        textColor = itemSelectedText;
    else if (hovered && itemHoverText.isValid())
        textColor = itemHoverText;

    PopupMenuItemSpec spec;
    spec.rowRect = rowRect;
    spec.font = itemOption.font;
    spec.text = index.data(Qt::DisplayRole).toString();
    spec.shortcut = index.data(ShortcutRole).toString();
    spec.textElideMode = itemOption.textElideMode;
    spec.contentPadding = contentPadding;
    spec.itemSpacing = itemSpacing;
    spec.hasNextItem = hasNextItem;
    spec.hasChildren = hasChildren;
    spec.submenuIconSize = submenuIconSize;
    spec.submenuIconSpacing = submenuIconSpacing;
    spec.showCheckIndicator = drawCheckedIcon && checkState.isValid() && (!checkedIcon.isNull() || !uncheckedIcon.isNull());
    spec.checkedIconAlignment = checkedIconAlignment;
    spec.checkedIconSize = checkedIconSize;
    spec.checkedIconSpacing = checkedIconSpacing;
    spec.showItemIcon = hasItemIcons(index);
    spec.itemIconSize = itemIconSize;
    spec.itemIconSpacing = itemIconSpacing;

    const PopupMenuItemGeometry geometry = PopupMenuItemLayout::calculate(spec);

    drawItemBackground(*painter, geometry.itemRect, background, itemCornerRadius);

    painter->setPen(textColor);
    const QColor iconColor = iconHint ? textColor : QColor();
    const QIcon::Mode iconMode = enabled ? QIcon::Normal : QIcon::Disabled;

    if (!geometry.submenuIconRect.isEmpty())
        IconPainter::draw(*painter, geometry.submenuIconRect, IconPaintOptions{submenuIcon, iconColor, iconMode});

    if (!geometry.checkIndicatorRect.isEmpty()) {
        const QIcon indicator = checkState.toInt() == Qt::Checked
            ? checkedIcon
            : (checkState.toInt() == Qt::Unchecked ? uncheckedIcon : QIcon());
        IconPainter::draw(*painter, geometry.checkIndicatorRect, IconPaintOptions{indicator, iconColor, iconMode});
    }

    if (!geometry.itemIconRect.isEmpty()) {
        const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        IconPainter::draw(*painter, geometry.itemIconRect, IconPaintOptions{icon, iconColor, iconMode});
    }

    if (!geometry.shortcutRect.isEmpty())
        painter->drawText(geometry.shortcutRect, Qt::AlignVCenter | Qt::AlignRight, spec.shortcut);

    drawItemText(*painter, geometry, index.data(PopupMenuItem::HighlightRole).toString(), itemOption.font, textColor);

    if (drawSeparator && hasNextItem)
        drawBottomSeparator(*painter, geometry.itemRect, separatorColor);

    painter->restore();
}

QSize PopupMenuItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    if (index.data(SeparatorRole).toBool())
        return QSize(2 * qMax(0, contentPadding) + 1, 8);

    QStyleOptionViewItem itemOption(option);
    initStyleOption(&itemOption, index);
    const int rowType = index.data(TypeRole).toInt();
    const bool isGroupTitle = rowType == static_cast<int>(PopupMenuRowType::GroupTitle);
    itemOption.font = (isGroupTitle ? groupTitleFont : itemFont).resolve(itemOption.font);
    if (itemSelectedBold && rowType == static_cast<int>(PopupMenuRowType::Option))
        itemOption.font.setBold(true);

    const QFontMetricsF metrics(itemOption.font);
    const QVariant explicitSize = index.data(Qt::SizeHintRole);
    const QSize baseTextSize = explicitSize.isValid()
        ? explicitSize.toSize()
        : QSize(qCeil(metrics.horizontalAdvance(itemOption.text)), qCeil(metrics.height()));

    PopupMenuItemSpec spec;
    spec.font = itemOption.font;
    spec.shortcut = index.data(ShortcutRole).toString();
    spec.contentPadding = contentPadding;
    spec.itemSpacing = itemSpacing;
    spec.hasNextItem = index.row() < index.model()->rowCount(index.parent()) - 1;
    spec.hasChildren = hasChildItems(index);
    spec.submenuIconSize = submenuIconSize;
    spec.submenuIconSpacing = submenuIconSpacing;
    spec.showCheckIndicator = drawCheckedIcon && index.data(Qt::CheckStateRole).isValid()
        && (!checkedIcon.isNull() || !uncheckedIcon.isNull());
    spec.checkedIconSize = checkedIconSize;
    spec.checkedIconSpacing = checkedIconSpacing;
    spec.showItemIcon = rowType == static_cast<int>(PopupMenuRowType::Option) && hasItemIcons(index);
    spec.itemIconSize = itemIconSize;
    spec.itemIconSpacing = itemIconSpacing;

    return PopupMenuItemLayout::calculateSizeHint(spec, baseTextSize, isGroupTitle ? groupTitleHeight : itemHeight);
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
