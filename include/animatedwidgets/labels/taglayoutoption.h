#pragma once

#include "animatedwidgets/utils/icontextoptions.h"

namespace animatedwidgets {

struct TagLayoutOption {
    // During measurement, color, tint, enabled state and rotation still have their default values.
    IconTextOptions content;
    int borderWidth = 1;
    int cornerRadius = 6;
    int contentPadding = 8;
    bool closeButtonVisible = true;
    int closeButtonSize = 18;
};

} // namespace animatedwidgets
