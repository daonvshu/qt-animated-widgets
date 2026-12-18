#pragma once

#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QBrush>
#include <QMargins>
#include <QPixmap>
#include <QRectF>
#include <QSize>

class QPainter;

namespace animatedwidgets {

class ImageFillRenderer final {
public:
    static QPixmap renderToSize(const QPixmap& source, const QSize& pixelSize, qreal dpr,
                                SurfaceFill::ImageFillMode mode, const QMargins& ninePatchMargins);
    static void drawNinePatch(QPainter& painter, const QRectF& targetRect, const QPixmap& source,
                              const QMargins& margins);
    static QBrush createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                              SurfaceFillPainter::Cache* cache);
};

} // namespace animatedwidgets
