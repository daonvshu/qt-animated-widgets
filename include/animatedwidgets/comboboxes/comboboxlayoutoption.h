#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QFont>
#include <QSize>

namespace animatedwidgets {

struct ComboBoxLayoutOption {
    int borderWidth = 1;
    bool borderVisible = true;
    int cornerRadius = 6;
    int contentPadding = 10;
    bool editable = false;
    bool arrowVisible = true;
    QSize arrowIconSize = QSize(14, 14);
    int arrowRightMargin = 10;
    QSize iconSize = QSize(16, 16);
    QFont font;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
