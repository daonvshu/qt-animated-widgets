#include "animatedwidgets/scrollbars/scrollbarrenderer.h"

#include "animatedwidgets/scrollbars/internal/scrollbarstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"

#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionSlider>

namespace animatedwidgets {

ScrollBarPaintContext::ScrollBarPaintContext(QPainter& painter, const ScrollBarPaintOption& option,
                                             const ScrollBarGeometry& geometry,
                                             const ScrollBarPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void ScrollBarPaintContext::paintDefaultTrack() const {
    const QStyle* style = m_resources.widget.style();
    if (!style)
        return;

    QStyleOptionSlider trackOption = m_resources.styleOption;
    trackOption.subControls &= ~QStyle::SC_ScrollBarSlider;
    style->drawComplexControl(QStyle::CC_ScrollBar, &trackOption, &painter, &m_resources.widget);
}

void ScrollBarPaintContext::paintDefaultHandleFill() const {
    if (geometry.handlePath.isEmpty() || !m_resources.handleFill.isActive())
        return;
    m_resources.handleFill.paint(painter, geometry.handlePath, geometry.handleSurface.outerRect());
}

void ScrollBarRenderer::drawTrack(const ScrollBarPaintContext& ctx) const {
    ctx.paintDefaultTrack();
}

void ScrollBarRenderer::drawHandle(const ScrollBarPaintContext& ctx) const {
    ctx.paintDefaultHandleFill();
}

void ScrollBarRenderer::drawHandleBorder(const ScrollBarPaintContext&) const {
}

void ScrollBarRenderer::drawOverlay(const ScrollBarPaintContext&) const {
}

} // namespace animatedwidgets
