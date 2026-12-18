#pragma once

#include "animatedwidgets/utils/icontextoptions.h"
#include "animatedwidgets/utils/icontextgeometry.h"

#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>

namespace animatedwidgets {

struct IconTextMetrics {
    QSizeF iconSize{0, 0};
    QSizeF textSize{0, 0};
    qreal spacing = 0.0;
    bool hasIcon = false;
    bool hasText = false;
    bool vertical = false;
    bool iconFirst = true;
};

class IconTextLayout final {
public:
    static IconTextMetrics measure(const IconTextOptions& options);
    static QSize sizeHint(const IconTextOptions& options);
    static IconTextGeometry calculate(const QRectF& bounds, const IconTextOptions& options);

private:
    static QRectF availableRect(const QRectF& bounds, const IconTextOptions& options);
    static QRectF alignedRect(const QRectF& available, const QSizeF& contentSize,
                              Qt::LayoutDirection direction, Qt::Alignment alignment);
    static void layoutHorizontal(IconTextGeometry& geometry, const IconTextMetrics& metrics, qreal textWidth);
    static void layoutVertical(IconTextGeometry& geometry, const IconTextMetrics& metrics);
};

} // namespace animatedwidgets
