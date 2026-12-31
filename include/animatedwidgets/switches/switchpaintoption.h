#pragma once

#include "animatedwidgets/switches/switchlayoutoption.h"

#include <QColor>
#include <QIcon>
#include <QMarginsF>
#include <QRectF>

namespace animatedwidgets {

struct SwitchHandleOptions {
    QIcon icon;
    bool iconVisible = true;
    bool iconHint = false;
    qreal iconRotation = 0.0;
    QColor tintColor;
};

struct SwitchPaintOption : SwitchLayoutOption {
    QRectF rect;
    // Widget and style margins are already removed. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    bool enabled = true;
    bool checked = false;
    bool focused = false;
    QColor textColor;
    // Animated handle position in [0.0, 1.0].
    qreal position = 0.0;
    SwitchHandleOptions handle;
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
