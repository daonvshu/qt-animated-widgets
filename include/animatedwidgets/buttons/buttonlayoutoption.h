#pragma once

#include "animatedwidgets/utils/icontextoptions.h"

namespace animatedwidgets {

struct ButtonLayoutOption {
    // During measurement, color, tint, enabled state and rotation still have their default values.
    IconTextOptions content;
    qreal borderWidth = 0.0;
    int cornerRadius = 0;
    bool circle = false;
};

} // namespace animatedwidgets
