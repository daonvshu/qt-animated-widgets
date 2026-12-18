#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct ButtonPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillTransition& backgroundFill;
};

class ButtonStylePainter final {
public:
    static QSize sizeHint(const QWidget& widget, const ButtonLayoutOption& option, const ButtonRenderer& renderer);
    static void draw(QPainter& painter, const ButtonPaintOption& option, const ButtonRenderer& renderer,
                     const ButtonPaintResources& resources);

    static QMarginsF contentInsets(const ButtonLayoutOption& option, const ButtonRenderer& renderer);

private:
    static ButtonGeometry layout(const QPainter& painter, const ButtonPaintOption& option);
    static void drawContent(const ButtonPaintContext& ctx, const ButtonRenderer& renderer);
};

} // namespace animatedwidgets
