#include "animatedwidgets/utils/icontextlayout.h"

#include <QFontMetricsF>
#include <QStyle>
#include <QtMath>

namespace animatedwidgets {

IconTextMetrics IconTextLayout::measure(const ButtonContentOptions& options) {
    IconTextMetrics result;
    result.hasIcon = options.iconVisible && !options.icon.isNull();
    result.hasText = !options.iconOnly && !options.text.isEmpty();
    result.vertical = options.placement == ButtonContentOptions::Placement::AboveText
        || options.placement == ButtonContentOptions::Placement::BelowText;
    result.iconFirst = options.placement == ButtonContentOptions::Placement::BeforeText
        || options.placement == ButtonContentOptions::Placement::AboveText;

    if (result.hasIcon)
        result.iconSize = QSizeF(options.iconSize);

    if (result.hasText) {
        const QFontMetricsF metrics(options.font);
        result.textSize = QSizeF(metrics.horizontalAdvance(options.text), metrics.height());
    }

    result.spacing = (result.hasIcon && result.hasText) ? qreal(options.spacing) : 0.0;
    return result;
}

QSize IconTextLayout::sizeHint(const ButtonContentOptions& options) {
    const IconTextMetrics metrics = measure(options);
    const int iconWidth = metrics.hasIcon ? options.iconSize.width() : 0;
    const int iconHeight = metrics.hasIcon ? options.iconSize.height() : 0;
    const int textWidth = metrics.hasText ? qCeil(metrics.textSize.width()) : 0;
    const int textHeight = metrics.hasText ? qCeil(metrics.textSize.height()) : 0;
    const int gap = metrics.hasIcon && metrics.hasText ? options.spacing : 0;

    if (metrics.vertical)
        return QSize(qMax(textWidth, iconWidth), textHeight + iconHeight + gap);
    return QSize(textWidth + iconWidth + gap, qMax(textHeight, iconHeight));
}

QRectF IconTextLayout::availableRect(const QRectF& bounds, const ButtonContentOptions& options) {
    const qreal horizontalPadding = qMax(0, options.horizontalPadding);
    const qreal verticalPadding = qMax(0, options.verticalPadding);
    return bounds.adjusted(horizontalPadding, verticalPadding, -horizontalPadding, -verticalPadding);
}

QRectF IconTextLayout::alignedRect(const QRectF& available, const QSizeF& contentSize,
                                   Qt::LayoutDirection direction, Qt::Alignment alignment) {
    const Qt::Alignment visual = QStyle::visualAlignment(direction, alignment);

    qreal contentX = available.left() + (available.width() - contentSize.width()) / 2.0;
    if (visual.testFlag(Qt::AlignLeft))
        contentX = available.left();
    else if (visual.testFlag(Qt::AlignRight))
        contentX = available.right() - contentSize.width();

    qreal contentY = available.top() + (available.height() - contentSize.height()) / 2.0;
    if (visual.testFlag(Qt::AlignTop))
        contentY = available.top();
    else if (visual.testFlag(Qt::AlignBottom))
        contentY = available.bottom() - contentSize.height();

    return QRectF(contentX, contentY, contentSize.width(), contentSize.height());
}

void IconTextLayout::layoutHorizontal(IconTextGeometry& geometry, const IconTextMetrics& metrics, qreal textWidth) {
    const QRectF& content = geometry.contentRect;
    if (metrics.hasIcon) {
        const qreal iconX = content.left() + (metrics.iconFirst ? 0.0 : textWidth + metrics.spacing);
        const qreal iconY = content.top() + (content.height() - metrics.iconSize.height()) / 2.0;
        geometry.iconRect = QRectF(iconX, iconY, metrics.iconSize.width(), metrics.iconSize.height());
    }
    if (metrics.hasText) {
        const qreal textX = content.left() + (metrics.iconFirst ? metrics.iconSize.width() + metrics.spacing : 0.0);
        geometry.textRect = QRectF(textX, content.top(), textWidth, content.height());
    }
}

void IconTextLayout::layoutVertical(IconTextGeometry& geometry, const IconTextMetrics& metrics) {
    const QRectF& content = geometry.contentRect;
    if (metrics.hasIcon) {
        const qreal iconX = content.left() + (content.width() - metrics.iconSize.width()) / 2.0;
        const qreal iconY = content.top() + (metrics.iconFirst ? 0.0 : metrics.textSize.height() + metrics.spacing);
        geometry.iconRect = QRectF(iconX, iconY, metrics.iconSize.width(), metrics.iconSize.height());
    }
    if (metrics.hasText) {
        const qreal textY = content.top() + (metrics.iconFirst ? metrics.iconSize.height() + metrics.spacing : 0.0);
        geometry.textRect = QRectF(content.left(), textY, content.width(), metrics.textSize.height());
    }
}

IconTextGeometry IconTextLayout::calculate(const QRectF& bounds, const ButtonContentOptions& options) {
    IconTextGeometry geometry;
    geometry.clipRect = availableRect(bounds, options);
    if (geometry.clipRect.isEmpty())
        return geometry;

    const IconTextMetrics metrics = measure(options);
    const qreal iconWidth = metrics.iconSize.width();
    const qreal iconHeight = metrics.iconSize.height();
    const qreal textHeight = metrics.textSize.height();

    const qreal textSpace = metrics.vertical
        ? geometry.clipRect.width()
        : qMax(qreal(0), geometry.clipRect.width() - iconWidth - metrics.spacing);

    qreal textWidth = 0.0;
    if (metrics.hasText) {
        const QFontMetricsF fontMetrics(options.font);
        geometry.displayText = fontMetrics.elidedText(options.text, Qt::ElideRight, textSpace);
        textWidth = qMin(fontMetrics.horizontalAdvance(geometry.displayText), textSpace);
    }

    const QSizeF contentSize = metrics.vertical
        ? QSizeF(qMax(textWidth, iconWidth), textHeight + iconHeight + metrics.spacing)
        : QSizeF(textWidth + iconWidth + metrics.spacing, qMax(textHeight, iconHeight));

    geometry.contentRect = alignedRect(geometry.clipRect, contentSize, options.direction, options.alignment);
    if (metrics.vertical)
        layoutVertical(geometry, metrics);
    else
        layoutHorizontal(geometry, metrics, textWidth);

    return geometry;
}

} // namespace animatedwidgets
