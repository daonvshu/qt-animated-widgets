#pragma once

#include "animatedwidgets/sliders/sliderstyle.h"

#include <QFont>
#include <QSlider>
#include <QVector>
#include <Qt>

namespace animatedwidgets {

enum class SliderKind {
    Single,
    Range
};

struct SliderLayoutOption {
    SliderKind kind = SliderKind::Single;
    Qt::Orientation orientation = Qt::Horizontal;
    bool reverse = false;
    QSlider::TickPosition tickPosition = QSlider::NoTicks;
    int tickInterval = 0;
    QVector<SliderMark> marks;
    SliderStyle style;
    QFont font;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
