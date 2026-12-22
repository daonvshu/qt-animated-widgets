#pragma once

#include <QFont>
#include <QSize>
#include <Qt>

namespace animatedwidgets {

enum class ProgressBarTextPlacement {
    Outside,
    Inside,
    InsideFollow
};

struct ProgressBarLayoutOption {
    Qt::Orientation orientation = Qt::Horizontal;
    bool invertedAppearance = false;
    bool indeterminate = false;
    bool textVisible = true;
    bool statusIconVisible = false;
    ProgressBarTextPlacement textPlacement = ProgressBarTextPlacement::Outside;
    int stepCount = 0;
    int stepSpacing = 4;
    int trackThickness = 10;
    int trackCornerRadius = -1;
    int trackBorderWidth = 0;
    int textSpacing = 8;
    int textInsidePadding = 8;
    QSize iconSize = QSize(16, 16);
    // Measured bounding box for outside text (worst-case of maximum and current formatted text).
    QSize outsideTextSize;
    QFont font;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
