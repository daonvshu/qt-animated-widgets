#include "animatedwidgets/utils/checkablelayout.h"

#include <QFontMetricsF>
#include <QStyle>
#include <QtMath>

namespace animatedwidgets {

QSize CheckableLayout::sizeHint(const CheckableLayoutOptions& options) {
    if (options.text.isEmpty())
        return options.indicatorSize;

    const QFontMetricsF metrics(options.font);
    const int textWidth = qCeil(metrics.horizontalAdvance(options.text));
    const int width = options.indicatorSize.width() + qMax(0, options.spacing) + textWidth;
    return QSize(width, qMax(options.indicatorSize.height(), qCeil(metrics.height())));
}

CheckableGeometry CheckableLayout::calculate(const QRectF& bounds, const CheckableLayoutOptions& options) {
    if (bounds.isEmpty())
        return {};

    const QSize content = sizeHint(options);
    const qreal usedWidth = qMin(bounds.width(), qreal(content.width()));
    const qreal usedHeight = qMin(bounds.height(), qreal(content.height()));
    if (usedWidth <= 0.0 || usedHeight <= 0.0)
        return {};

    const Qt::Alignment visual = QStyle::visualAlignment(options.direction, options.alignment);
    qreal x = bounds.left();
    if (visual.testFlag(Qt::AlignRight))
        x = bounds.right() - usedWidth;
    else if (visual.testFlag(Qt::AlignHCenter))
        x = bounds.left() + (bounds.width() - usedWidth) / 2.0;

    qreal y = bounds.top() + (bounds.height() - usedHeight) / 2.0;
    if (visual.testFlag(Qt::AlignTop))
        y = bounds.top();
    else if (visual.testFlag(Qt::AlignBottom))
        y = bounds.bottom() - usedHeight;

    const QRectF contentRect(x, y, usedWidth, usedHeight);
    const bool rtl = options.direction == Qt::RightToLeft;
    const QSize indicator = options.indicatorSize;
    const qreal indicatorX = rtl ? contentRect.right() - indicator.width() : contentRect.left();
    const qreal indicatorY = contentRect.center().y() - indicator.height() / 2.0;
    const QRectF indicatorRect(QPointF(indicatorX, indicatorY), QSizeF(indicator));

    QRectF textRect;
    if (!options.text.isEmpty()) {
        const int offset = indicator.width() + qMax(0, options.spacing);
        const qreal textX = rtl ? contentRect.left() : contentRect.left() + offset;
        textRect = QRectF(textX, contentRect.top(), qMax(0.0, usedWidth - offset), usedHeight);
    }
    return {contentRect, indicatorRect, textRect};
}

} // namespace animatedwidgets
