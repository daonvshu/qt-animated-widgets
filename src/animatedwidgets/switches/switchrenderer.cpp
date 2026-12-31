#include "animatedwidgets/switches/switchrenderer.h"

#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/switches/internal/switchstylepainter.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QWidget>

namespace animatedwidgets {

SwitchPaintContext::SwitchPaintContext(QPainter& painter, const SwitchPaintOption& option,
                                       const SwitchGeometry& geometry, const SwitchPaintResources& resources)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , m_resources(resources)
{
}

void SwitchPaintContext::paintDefaultTrackFill() const {
    m_resources.trackFill.paint(painter, geometry.trackPath, geometry.trackRect);
}

void SwitchPaintContext::paintDefaultHandleFill() const {
    if (geometry.handleRect.isEmpty())
        return;

    m_resources.thumbFill.paint(painter, geometry.handleRect, geometry.handleRect.height() / 2.0, true);
}

QMarginsF SwitchRenderer::contentInsets(const SwitchLayoutOption&) const {
    return {};
}

void SwitchRenderer::drawTrack(const SwitchPaintContext& ctx) const {
    ctx.paintDefaultTrackFill();
}

void SwitchRenderer::drawTrackBorder(const SwitchPaintContext&) const {
}

void SwitchRenderer::drawHandle(const SwitchPaintContext& ctx) const {
    if (!ctx.option.handle.iconVisible || ctx.option.handle.icon.isNull()) {
        ctx.paintDefaultHandleFill();
        return;
    }

    const QIcon::Mode mode = ctx.option.enabled ? QIcon::Normal : QIcon::Disabled;
    const QIcon::State state = ctx.option.checked ? QIcon::On : QIcon::Off;
    const QColor tint = ctx.option.handle.iconHint ? ctx.option.handle.tintColor : QColor();
    IconPainter::draw(ctx.painter, ctx.geometry.handleRect, ctx.option.handle.icon, tint,
                      mode, state, ctx.option.handle.iconRotation);
}

void SwitchRenderer::drawText(const SwitchPaintContext& ctx) const {
    if (!ctx.widget || ctx.option.text.isEmpty() || ctx.geometry.textRect.isEmpty())
        return;

    const int alignment = Qt::AlignVCenter | (ctx.option.direction == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    QPalette palette = ctx.widget->palette();
    if (ctx.option.textColor.isValid())
        palette.setColor(QPalette::WindowText, ctx.option.textColor);
    ctx.widget->style()->drawItemText(&ctx.painter, ctx.geometry.textRect.toAlignedRect(),
                                      alignment | Qt::TextShowMnemonic, palette,
                                      ctx.option.enabled, ctx.option.text, QPalette::WindowText);
}

void SwitchRenderer::drawFocusFrame(const SwitchPaintContext& ctx) const {
    if (!ctx.widget || ctx.geometry.trackRect.isEmpty())
        return;

    QStyleOptionFocusRect focusOption;
    focusOption.initFrom(ctx.widget);
    focusOption.rect = QRect(QPoint(), ctx.option.trackSize).adjusted(-2, -2, 2, 2);
    focusOption.backgroundColor = ctx.widget->palette().color(QPalette::Window);

    ctx.painter.translate(ctx.geometry.trackRect.topLeft());
    ctx.widget->style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focusOption, &ctx.painter, ctx.widget);
}

void SwitchRenderer::drawOverlay(const SwitchPaintContext&) const {
}

} // namespace animatedwidgets
