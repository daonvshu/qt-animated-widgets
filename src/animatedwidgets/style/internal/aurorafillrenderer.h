#pragma once

#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QBrush>
#include <QColor>
#include <QPixmap>
#include <QRectF>
#include <QSize>

namespace animatedwidgets {

class AuroraFillRenderer final {
public:
    static QPixmap renderToSize(const QColor& baseColor, const QVector<SurfaceFill::AuroraRibbon>& ribbons,
                                const QSize& gridSize);
    static QBrush createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                              SurfaceFillPainter::Cache* cache);
};

} // namespace animatedwidgets
