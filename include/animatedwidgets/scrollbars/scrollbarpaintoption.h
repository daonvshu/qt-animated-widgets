#pragma once

#include "animatedwidgets/scrollbars/scrollbarlayoutoption.h"

#include <QRectF>

namespace animatedwidgets {

struct ScrollBarPaintOption : ScrollBarLayoutOption {
    QRectF rect;
    bool enabled = true;
    bool hovered = false;
    bool handleHovered = false;
    bool pressed = false;
    bool scrollable = false;
    bool invertedAppearance = false;
    int minimum = 0;
    int maximum = 0;
    int value = 0;
    int sliderPosition = 0;
    int singleStep = 1;
    int pageStep = 10;
    qreal handleOpacity = 1.0;
    // Sub-control rectangles resolved from QStyle::CC_ScrollBar.
    QRectF trackRect;
    QRectF sliderRect;
};

} // namespace animatedwidgets
