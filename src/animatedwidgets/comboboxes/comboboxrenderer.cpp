#include "animatedwidgets/comboboxes/comboboxrenderer.h"

#include "animatedwidgets/comboboxes/internal/comboboxstylepainter.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

namespace animatedwidgets {

ComboBoxPaintContext::ComboBoxPaintContext(QPainter& painter, const ComboBoxPaintOption& option,
                                           const ComboBoxGeometry& geometry, const ComboBoxPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void ComboBoxPaintContext::paintDefaultFill() const {
    m_resources.backgroundFill.paint(painter, geometry.borderPath, geometry.surface.effectiveFillRect());
}

QMarginsF ComboBoxRenderer::contentInsets(const ComboBoxLayoutOption&) const {
    return {};
}

void ComboBoxRenderer::drawBackground(const ComboBoxPaintContext& ctx) const {
    ctx.paintDefaultFill();
}

void ComboBoxRenderer::drawBorder(const ComboBoxPaintContext& ctx) const {
    if (ctx.geometry.borderPen.style() != Qt::NoPen)
        ctx.painter.strokePath(ctx.geometry.borderPath, ctx.geometry.borderPen);
}

void ComboBoxRenderer::drawIcon(const ComboBoxPaintContext& ctx) const {
    if (ctx.option.content.icon.isNull() || ctx.geometry.iconRect.isEmpty())
        return;

    const QColor tint = ctx.option.content.itemIconHint ? ctx.option.content.textColor : QColor();
    const QIcon::Mode mode = ctx.option.content.enabled ? QIcon::Normal : QIcon::Disabled;
    IconPainter::draw(ctx.painter, ctx.geometry.iconRect, ctx.option.content.icon, tint, mode);
}

void ComboBoxRenderer::drawText(const ComboBoxPaintContext& ctx) const {
    if (ctx.geometry.displayText.isEmpty() || ctx.geometry.textRect.isEmpty())
        return;

    const bool rightToLeft = ctx.option.direction == Qt::RightToLeft;
    ctx.painter.setFont(ctx.option.font);
    ctx.painter.setPen(ctx.option.content.textColor);
    ctx.painter.drawText(ctx.geometry.textRect, Qt::AlignVCenter | (rightToLeft ? Qt::AlignRight : Qt::AlignLeft),
                         ctx.geometry.displayText);
}

void ComboBoxRenderer::drawArrow(const ComboBoxPaintContext& ctx) const {
    if (ctx.option.content.arrowIcon.isNull() || ctx.geometry.arrowRect.isEmpty())
        return;

    const QColor tint = ctx.option.content.arrowIconHint ? ctx.option.content.textColor : QColor();
    const QIcon::Mode mode = ctx.option.content.enabled ? QIcon::Normal : QIcon::Disabled;
    IconPainter::draw(ctx.painter, ctx.geometry.arrowRect, ctx.option.content.arrowIcon, tint, mode);
}

void ComboBoxRenderer::drawOverlay(const ComboBoxPaintContext&) const {
}

} // namespace animatedwidgets
