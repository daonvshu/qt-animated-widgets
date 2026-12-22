#pragma once

#include <Qt>

namespace animatedwidgets {

struct ScrollBarLayoutOption {
    Qt::Orientation orientation = Qt::Vertical;
    int extent = 12;
    int handleThickness = 6;
    int minimumHandleLength = 24;
    int cornerRadius = 3;
    int endInset = 2;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
