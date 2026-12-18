#pragma once

#include <QColor>

namespace animatedwidgets {

struct ButtonSurfaceOptions {
    QColor background;
    QColor border;
    bool drawBackground = false;
    bool drawBorder = false;
};

} // namespace animatedwidgets
