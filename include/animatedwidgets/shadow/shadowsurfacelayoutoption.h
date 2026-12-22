#pragma once

#include <Qt>

namespace animatedwidgets {

enum class ShadowSurfaceKind {
    Plain,
    Card,
    Popup
};

struct ShadowSurfaceLayoutOption {
    ShadowSurfaceKind kind = ShadowSurfaceKind::Plain;
    int borderWidth = 0;
    bool borderVisible = false;
    int cornerRadius = 8;
    int contentPadding = 0;
    bool arrowVisible = false;
    Qt::Edge arrowEdge = Qt::TopEdge;
    Qt::Alignment arrowAlignment = Qt::AlignHCenter;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
