#include "animatedwidgets/shadow/shadowsurfacerenderer.h"

#include "animatedwidgets/shadow/internal/shadowsurfacestylepainter.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QStyle>
#include <QStyleOption>
#include <QWidget>

namespace animatedwidgets {

ShadowSurfacePaintContext::ShadowSurfacePaintContext(QPainter& painter, const ShadowSurfacePaintOption& option,
                                                     const ShadowSurfaceGeometry& geometry,
                                                     const ShadowSurfacePaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void ShadowSurfacePaintContext::paintDefaultFill() const {
    if (option.surface.useSurfaceFill) {
        const SurfaceFill& fill = option.surface.backgroundFill;
        if (fill.isEmpty() || (fill.type() == SurfaceFill::Type::Solid && fill.solidColor().alpha() == 0))
            return;

        SurfaceFillPainter::paint(painter, geometry.borderPath, geometry.surface.effectiveFillRect(),
                                  fill, m_resources.fillCache);
        return;
    }

    QStyleOption styleOption;
    styleOption.initFrom(&m_resources.widget);
    styleOption.rect = option.rect.toAlignedRect();
    m_resources.widget.style()->drawPrimitive(QStyle::PE_Widget, &styleOption, &painter, &m_resources.widget);
}

QMarginsF ShadowSurfaceRenderer::contentInsets(const ShadowSurfaceLayoutOption&) const {
    return {};
}

void ShadowSurfaceRenderer::drawArrow(const ShadowSurfacePaintContext& ctx) const {
    if (ctx.geometry.arrowPath.isEmpty())
        return;

    ctx.painter.fillPath(ctx.geometry.arrowPath, ctx.option.surface.arrowColor);
}

void ShadowSurfaceRenderer::drawBackground(const ShadowSurfacePaintContext& ctx) const {
    ctx.paintDefaultFill();
}

void ShadowSurfaceRenderer::drawBorder(const ShadowSurfacePaintContext& ctx) const {
    if (ctx.geometry.borderPen.style() != Qt::NoPen)
        ctx.painter.strokePath(ctx.geometry.borderPath, ctx.geometry.borderPen);
}

void ShadowSurfaceRenderer::drawOverlay(const ShadowSurfacePaintContext&) const {
}

} // namespace animatedwidgets
