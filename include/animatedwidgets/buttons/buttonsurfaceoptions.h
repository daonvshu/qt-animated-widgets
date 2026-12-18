#pragma once

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct ButtonSurfaceOptions {
    QColor background;
    QColor border;
    qreal borderWidth = 0.0;
    int cornerRadius = 0;
    bool drawBackground = false;
    bool drawBorder = false;
    bool circle = false;
    SurfaceFillTransition* backgroundFill = nullptr;
    const SurfacePipeline* surfacePipeline = nullptr;
};

} // namespace animatedwidgets
