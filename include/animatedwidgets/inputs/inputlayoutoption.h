#pragma once

#include <Qt>

namespace animatedwidgets {

enum class InputKind {
    SingleLine,
    SpinBox,
    Multiline,
    Composite
};

struct InputLayoutOption {
    InputKind kind = InputKind::SingleLine;
    qreal borderWidth = 1.0;
    bool borderVisible = true;
    int cornerRadius = 6;
    int contentPadding = 10;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
