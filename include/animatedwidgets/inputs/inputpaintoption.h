#pragma once

#include "animatedwidgets/inputs/inputlayoutoption.h"
#include "animatedwidgets/inputs/inputstate.h"
#include "animatedwidgets/style/styleprimitives.h"

#include <QColor>
#include <QLineF>
#include <QMarginsF>
#include <QRectF>
#include <QVector>

namespace animatedwidgets {

struct InputSurfaceOptions {
    QColor border;
    QColor divider;
    bool drawBorder = true;
};

struct InputPaintOption : InputLayoutOption {
    QRectF rect;
    // Widget and style margins are already removed. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    InputState state = InputState::Normal;
    StateSet states;
    InputSurfaceOptions surface;
    QMarginsF contentInsets;
    // Populated for composite inputs when internal slot dividers are visible.
    QVector<QLineF> dividers;
};

} // namespace animatedwidgets
