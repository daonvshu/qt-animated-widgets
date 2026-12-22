#include "animatedwidgets/labels/tagrenderer.h"

#include "animatedwidgets/labels/internal/tagstylepainter.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/icontextpainter.h"

namespace animatedwidgets {

TagPaintContext::TagPaintContext(QPainter& painter, const TagPaintOption& option,
                                 const TagGeometry& geometry, const TagPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void TagPaintContext::paintDefaultFill() const {
    const SurfaceFill& fill = option.surface.backgroundFill;
    if (fill.isEmpty() || (fill.type() == SurfaceFill::Type::Solid && fill.solidColor().alpha() == 0))
        return;

    SurfaceFillPainter::paint(painter, geometry.borderPath, geometry.surface.effectiveFillRect(),
                              fill, m_resources.fillCache);
}

QMarginsF TagRenderer::contentInsets(const TagLayoutOption&) const {
    return {};
}

void TagRenderer::drawBackground(const TagPaintContext& ctx) const {
    ctx.paintDefaultFill();
}

void TagRenderer::drawBorder(const TagPaintContext& ctx) const {
    if (ctx.geometry.borderPen.style() != Qt::NoPen)
        ctx.painter.strokePath(ctx.geometry.borderPath, ctx.geometry.borderPen);
}

void TagRenderer::drawIcon(const TagPaintContext& ctx) const {
    IconTextPainter::drawIcon(ctx.painter, ctx.geometry.content.iconRect, ctx.option.content);
}

void TagRenderer::drawText(const TagPaintContext& ctx) const {
    IconTextPainter::drawText(ctx.painter, ctx.geometry.content, ctx.option.content);
}

void TagRenderer::drawOverlay(const TagPaintContext&) const {
}

} // namespace animatedwidgets
