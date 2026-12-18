#include "animatedwidgets/utils/icontextpainter.h"

#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/icontextlayout.h"

#include <QPainter>
#include <QScopeGuard>

namespace animatedwidgets {

void IconTextPainter::drawIcon(QPainter& painter, const QRectF& rect, const IconTextOptions& options) {
    if (rect.isEmpty())
        return;

    IconPaintOptions iconOptions;
    iconOptions.icon = options.icon;
    iconOptions.color = options.iconHint ? options.color : QColor();
    iconOptions.mode = options.enabled ? QIcon::Normal : QIcon::Disabled;
    iconOptions.state = QIcon::Off;
    iconOptions.rotation = options.iconRotation;
    IconPainter::draw(painter, rect, iconOptions);
}

void IconTextPainter::drawText(QPainter& painter, const IconTextGeometry& geometry, const IconTextOptions& options) {
    if (geometry.textRect.isEmpty() || geometry.displayText.isEmpty())
        return;

    painter.setPen(options.color);
    painter.setFont(options.font);
    painter.drawText(geometry.textRect, Qt::AlignCenter, geometry.displayText);
}

void IconTextPainter::draw(QPainter& painter, const QRectF& bounds, const IconTextOptions& options) {
    const IconTextGeometry geometry = IconTextLayout::calculate(bounds, options);
    if (geometry.clipRect.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setClipRect(geometry.clipRect, Qt::IntersectClip);

    drawIcon(painter, geometry.iconRect, options);
    drawText(painter, geometry, options);
}

} // namespace animatedwidgets
