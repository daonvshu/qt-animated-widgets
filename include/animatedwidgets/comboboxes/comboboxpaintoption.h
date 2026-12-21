#pragma once

#include "animatedwidgets/comboboxes/comboboxlayoutoption.h"
#include "animatedwidgets/inputs/inputstate.h"

#include <QColor>
#include <QIcon>
#include <QMarginsF>
#include <QRectF>
#include <QString>

namespace animatedwidgets {

struct ComboBoxSurfaceOptions {
    QColor border;
    bool drawBorder = true;
};

struct ComboBoxContentOptions {
    QIcon icon;
    QString text;
    QColor textColor;
    bool itemIconHint = false;
    QIcon arrowIcon;
    bool arrowIconHint = false;
    bool enabled = true;
};

struct ComboBoxPaintOption : ComboBoxLayoutOption {
    QRectF rect;
    // Widget and style margins are already removed. Overlays can use the space reserved by contentInsets.
    QRectF contentRect;
    InputState state = InputState::Normal;
    bool popupOpen = false;
    ComboBoxSurfaceOptions surface;
    ComboBoxContentOptions content;
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
