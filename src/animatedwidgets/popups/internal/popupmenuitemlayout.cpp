#include "animatedwidgets/popups/internal/popupmenuitemlayout.h"

#include <QFontMetricsF>
#include <QtMath>

namespace animatedwidgets {

QRectF PopupMenuItemLayout::contentItemRect(const QRectF& rowRect, int itemSpacing, bool hasNextItem) {
    const qreal spacing = hasNextItem
        ? qBound(qreal(0), qreal(itemSpacing), qMax(qreal(0), rowRect.height() - 1.0))
        : 0.0;
    return rowRect.adjusted(0.0, 0.0, 0.0, -spacing);
}

PopupMenuItemGeometry PopupMenuItemLayout::calculate(const PopupMenuItemSpec& spec) {
    PopupMenuItemGeometry geometry;
    geometry.itemRect = contentItemRect(spec.rowRect, spec.itemSpacing, spec.hasNextItem);

    const qreal padding = qMax(0, spec.contentPadding);
    QRectF contentRect = geometry.itemRect.adjusted(padding, 0.0, -padding, 0.0);

    if (spec.hasChildren) {
        const qreal iconX = contentRect.right() - spec.submenuIconSize.width();
        const qreal iconY = contentRect.center().y() - spec.submenuIconSize.height() / 2.0;
        geometry.submenuIconRect = QRectF(iconX, iconY, spec.submenuIconSize.width(), spec.submenuIconSize.height());
        contentRect.setRight(iconX - spec.submenuIconSpacing);
    } else if (spec.showCheckIndicator) {
        const bool rightAligned = spec.checkedIconAlignment.testFlag(Qt::AlignRight);
        const qreal iconX = rightAligned ? contentRect.right() - spec.checkedIconSize.width() : contentRect.left();
        const qreal iconY = contentRect.center().y() - spec.checkedIconSize.height() / 2.0;
        geometry.checkIndicatorRect = QRectF(iconX, iconY, spec.checkedIconSize.width(), spec.checkedIconSize.height());
        if (rightAligned)
            contentRect.setRight(iconX - spec.checkedIconSpacing);
        else
            contentRect.setLeft(iconX + spec.checkedIconSize.width() + spec.checkedIconSpacing);
    }

    if (spec.showItemIcon) {
        const QSize iconSize = spec.itemIconSize.expandedTo(QSize(1, 1));
        const qreal iconX = contentRect.left();
        const qreal iconY = contentRect.center().y() - iconSize.height() / 2.0;
        geometry.itemIconRect = QRectF(iconX, iconY, iconSize.width(), iconSize.height());
        contentRect.setLeft(iconX + iconSize.width() + spec.itemIconSpacing);
    }

    const QFontMetricsF metrics(spec.font);
    if (!spec.shortcut.isEmpty()) {
        const qreal shortcutWidth = metrics.horizontalAdvance(spec.shortcut);
        geometry.shortcutRect = QRectF(contentRect.right() - shortcutWidth, contentRect.top(),
                                       shortcutWidth, contentRect.height());
        contentRect.setRight(geometry.shortcutRect.left() - qMax(8, spec.checkedIconSpacing));
    }

    geometry.textRect = contentRect;
    geometry.displayText = metrics.elidedText(spec.text, spec.textElideMode, qMax(qreal(0), contentRect.width()));
    return geometry;
}

QSize PopupMenuItemLayout::calculateSizeHint(const PopupMenuItemSpec& spec, const QSize& baseTextSize, int minimumHeight) {
    QSize size = baseTextSize;
    const QFontMetricsF metrics(spec.font);

    if (!spec.shortcut.isEmpty())
        size.rwidth() += qCeil(metrics.horizontalAdvance(spec.shortcut)) + qMax(8, spec.checkedIconSpacing);

    if (spec.hasChildren) {
        size.rwidth() += spec.submenuIconSize.width() + spec.submenuIconSpacing;
        size.setHeight(qMax(size.height(), spec.submenuIconSize.height()));
    } else if (spec.showCheckIndicator) {
        size.rwidth() += spec.checkedIconSize.width() + spec.checkedIconSpacing;
        size.setHeight(qMax(size.height(), spec.checkedIconSize.height()));
    }

    if (spec.showItemIcon) {
        const QSize iconSize = spec.itemIconSize.expandedTo(QSize(1, 1));
        size.rwidth() += iconSize.width() + spec.itemIconSpacing;
        size.setHeight(qMax(size.height(), iconSize.height()));
    }

    size.rwidth() += 2 * qMax(0, spec.contentPadding);
    size.setHeight(qMax(minimumHeight, size.height()));
    if (spec.hasNextItem)
        size.rheight() += qMax(0, spec.itemSpacing);
    return size;
}

} // namespace animatedwidgets
