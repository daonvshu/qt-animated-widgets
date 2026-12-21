#pragma once

#include "animatedwidgets/inputs/inputrenderer.h"

#include <QMargins>
#include <QSharedPointer>

namespace animatedwidgets {

class InputSurfaceFillState;
class SurfacePipeline;

struct InputPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    InputSurfaceFillState& backgroundFill;
};

class InputStylePainter final {
public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    static RendererPtr defaultRenderer();
    static InputState resolveState(bool enabled, bool hasError, bool focused, bool hovered);
    static QMarginsF contentInsets(const InputLayoutOption& option, const InputRenderer& renderer);
    static QMargins roundedInsets(const QMarginsF& insets);

    static InputGeometry layout(const QPainter& painter, const InputPaintOption& option);
    static InputGeometry drawBeforeContent(QPainter& painter, const InputPaintOption& option,
                                           const InputRenderer& renderer, const InputPaintResources& resources);
    static void drawAfterContent(QPainter& painter, const InputPaintOption& option, const InputGeometry& geometry,
                                 const InputRenderer& renderer, const InputPaintResources& resources);
    static void draw(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer,
                     const InputPaintResources& resources);
};

} // namespace animatedwidgets
