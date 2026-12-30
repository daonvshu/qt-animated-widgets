#pragma once

#include "animatedwidgets/buttons/buttonlayoutoption.h"
#include "animatedwidgets/buttons/buttonstate.h"
#include "animatedwidgets/buttons/buttonsurfaceoptions.h"
#include "animatedwidgets/style/styleprimitives.h"

#include <QMarginsF>
#include <QRectF>

namespace animatedwidgets {

struct ButtonPaintOption : ButtonLayoutOption {
    QRectF rect;
    // Widget and style margins are already removed. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    StateSet states;
    ButtonState state = ButtonState::Normal;
    ButtonSurfaceOptions surface;
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
