#pragma once

#include "animatedwidgets/utils/icontextgeometry.h"
#include "animatedwidgets/utils/icontextoptions.h"

class QPainter;

namespace animatedwidgets {

class IconTextPainter final {
public:
    // Layered renderers supply precomputed geometry and manage the clip and painter state per element.
    static void drawIcon(QPainter& painter, const QRectF& rect, const IconTextOptions& options);
    static void drawText(QPainter& painter, const IconTextGeometry& geometry, const IconTextOptions& options);
    // Standalone callers can delegate layout, clipping and both elements in one pass.
    static void draw(QPainter& painter, const QRectF& bounds, const IconTextOptions& options);
};

} // namespace animatedwidgets
