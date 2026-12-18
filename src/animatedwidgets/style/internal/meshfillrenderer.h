#pragma once

#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QBrush>
#include <QColor>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QSize>

namespace animatedwidgets {

class MeshFillRenderer final {
public:
    static QColor sampleColor(const QVector<SurfaceFill::MeshPoint>& points, const QPointF& normalizedPos);
    static QPixmap renderToSize(const QVector<SurfaceFill::MeshPoint>& points, const QSize& gridSize);
    static QBrush createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                              SurfaceFillPainter::Cache* cache);
};

} // namespace animatedwidgets
