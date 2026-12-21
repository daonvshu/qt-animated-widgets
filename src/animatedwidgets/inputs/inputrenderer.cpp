#include "animatedwidgets/inputs/inputrenderer.h"

#include "animatedwidgets/inputs/internal/inputstylepainter.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

namespace animatedwidgets {

InputPaintContext::InputPaintContext(QPainter& painter, const InputPaintOption& option,
                                     const InputGeometry& geometry, const InputPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void InputPaintContext::paintDefaultFill() const {
    m_resources.backgroundFill.paint(painter, geometry.borderPath, geometry.surface.effectiveFillRect());
}

QMarginsF InputRenderer::contentInsets(const InputLayoutOption&) const {
    return {};
}

void InputRenderer::drawBackground(const InputPaintContext& ctx) const {
    ctx.paintDefaultFill();
}

void InputRenderer::drawBorder(const InputPaintContext& ctx) const {
    if (ctx.geometry.borderPen.style() != Qt::NoPen)
        ctx.painter.strokePath(ctx.geometry.borderPath, ctx.geometry.borderPen);
}

void InputRenderer::drawDividers(const InputPaintContext& ctx) const {
    if (ctx.option.dividers.isEmpty() || ctx.geometry.dividerPen.style() == Qt::NoPen)
        return;

    ctx.painter.setBrush(Qt::NoBrush);
    ctx.painter.setPen(ctx.geometry.dividerPen);
    ctx.painter.drawLines(ctx.option.dividers);
}

void InputRenderer::drawOverlay(const InputPaintContext&) const {
}

} // namespace animatedwidgets
