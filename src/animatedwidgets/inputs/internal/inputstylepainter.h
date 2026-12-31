#pragma once

#include "animatedwidgets/inputs/inputrenderer.h"

#include <QLineF>
#include <QMargins>
#include <QRectF>
#include <QSharedPointer>

#include <optional>

namespace animatedwidgets {

class InputSurfaceFillState;
class SurfacePipeline;

enum class CompositeDividerSlot {
    Leading,
    Trailing,
    Top,
    Bottom
};

struct CompositeDividerRects {
    QRectF spacerRect;
    bool spacerVisible = false;
    QRectF slotHostRect;
    QRectF editorHostRect;
    QRectF middleHostRect;
    bool leftToRight = true;
};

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
    static std::optional<QLineF> compositeDividerLine(CompositeDividerSlot slot, const CompositeDividerRects& rects);

    static InputGeometry layout(const QPainter& painter, const InputPaintOption& option);
    static InputGeometry drawBeforeContent(QPainter& painter, const InputPaintOption& option,
                                           const InputRenderer& renderer, const InputPaintResources& resources);
    static void drawAfterContent(QPainter& painter, const InputPaintOption& option, const InputGeometry& geometry,
                                 const InputRenderer& renderer, const InputPaintResources& resources);
    static void draw(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer,
                     const InputPaintResources& resources);
};

} // namespace animatedwidgets
