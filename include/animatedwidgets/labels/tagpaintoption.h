#pragma once

#include "animatedwidgets/labels/taglayoutoption.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QMarginsF>
#include <QRectF>

namespace animatedwidgets {

struct TagSurfaceOptions {
    SurfaceFill backgroundFill;
    QColor border;
    bool drawBorder = true;
};

struct TagPaintOption : TagLayoutOption {
    QRectF rect;
    // Widget and style margins are already removed. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    bool enabled = true;
    TagSurfaceOptions surface;
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
