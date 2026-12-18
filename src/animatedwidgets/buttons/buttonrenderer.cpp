#include "animatedwidgets/buttons/buttonrenderer.h"

#include "animatedwidgets/buttons/internal/buttonstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/icontextpainter.h"

namespace animatedwidgets {

ButtonPaintContext::ButtonPaintContext(QPainter& painter, const ButtonPaintOption& option,
                                       const ButtonGeometry& geometry, const ButtonPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void ButtonPaintContext::paintDefaultFill() const {
    if (m_resources.backgroundFill.isActive()) {
        m_resources.backgroundFill.paint(painter, geometry.borderPath, geometry.surface.effectiveFillRect());
        return;
    }

    const auto& surface = option.surface;
    if (surface.drawBackground && surface.background.isValid() && surface.background.alpha() > 0)
        painter.fillPath(geometry.borderPath, surface.background);
}

QMarginsF ButtonRenderer::contentInsets(const ButtonLayoutOption&) const {
    return {};
}

void ButtonRenderer::drawBackground(const ButtonPaintContext& ctx) const {
    ctx.paintDefaultFill();
}

void ButtonRenderer::drawBorder(const ButtonPaintContext& ctx) const {
    if (ctx.geometry.borderPen.style() != Qt::NoPen)
        ctx.painter.strokePath(ctx.geometry.borderPath, ctx.geometry.borderPen);
}

void ButtonRenderer::drawIcon(const ButtonPaintContext& ctx) const {
    IconTextPainter::drawIcon(ctx.painter, ctx.geometry.content.iconRect, ctx.option.content);
}

void ButtonRenderer::drawText(const ButtonPaintContext& ctx) const {
    IconTextPainter::drawText(ctx.painter, ctx.geometry.content, ctx.option.content);
}

void ButtonRenderer::drawOverlay(const ButtonPaintContext&) const {
}

} // namespace animatedwidgets
