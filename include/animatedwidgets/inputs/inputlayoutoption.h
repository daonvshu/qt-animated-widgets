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
    int borderWidth = 1;
    bool borderVisible = true;
    int cornerRadius = 6;
    int contentPadding = 10;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
