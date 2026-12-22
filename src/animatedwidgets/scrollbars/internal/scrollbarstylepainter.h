#pragma once

#include "animatedwidgets/scrollbars/scrollbarrenderer.h"

#include <QPainter>
#include <QSharedPointer>

class QScrollBar;
class QStyleOptionSlider;

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct ScrollBarPaintResources {
    const QScrollBar& widget;
    const QStyleOptionSlider& styleOption;
    const SurfacePipeline* pipeline = nullptr;
    SurfaceFillTransition& handleFill;
};

class ScrollBarStylePainter final {
public:
    using RendererPtr = QSharedPointer<const ScrollBarRenderer>;

    static RendererPtr defaultRenderer();
    static ScrollBarGeometry layout(const ScrollBarPaintOption& option);
    static void draw(QPainter& painter, const ScrollBarPaintOption& option,
                     const ScrollBarRenderer& renderer, const ScrollBarPaintResources& resources);
};

} // namespace animatedwidgets
