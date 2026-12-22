#pragma once

#include "animatedwidgets/shadow/shadowsurfacelayoutoption.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QMarginsF>
#include <QRectF>

namespace animatedwidgets {

struct ShadowSurfaceAppearanceOptions {
    // When true, the default renderer paints backgroundFill instead of delegating to QStyle::PE_Widget.
    bool useSurfaceFill = false;
    SurfaceFill backgroundFill;
    QColor border;
    bool drawBorder = false;
    QColor arrowColor = Qt::white;
};

struct ShadowSurfacePaintOption : ShadowSurfaceLayoutOption {
    // Widget bounds excluding reserved outer shadow margins.
    QRectF rect;
    // Inner bounds after removing shadow margins, border, and padding. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    ShadowSurfaceAppearanceOptions surface;
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
