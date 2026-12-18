#include "animatedwidgets/buttons/internal/buttonstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/icontextlayout.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

QMarginsF ButtonStylePainter::contentInsets(const ButtonLayoutOption& option, const ButtonRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QSize ButtonStylePainter::sizeHint(const QWidget& widget, const ButtonLayoutOption& option, const ButtonRenderer& renderer) {
    const auto& content = option.content;
    const QMargins margins = WidgetMarginUtils::contentMargins(widget);
    const int margin = qMax(0, widget.style()->pixelMetric(QStyle::PM_ButtonMargin, nullptr, &widget));
    QSize size;
    if (content.iconOnly) {
        const int side = qMax(content.iconSize.width(), content.iconSize.height()) + 2 * margin;
        size = QSize(side, side);
    } else {
        const int horizontal = qMax(margin, 2 * qMax(0, content.horizontalPadding));
        const int vertical = qMax(margin, 2 * qMax(0, content.verticalPadding));
        size = IconTextLayout::sizeHint(content) + QSize(horizontal, vertical);
    }

    const QMarginsF insets = contentInsets(option, renderer);
    // Round once per axis so fractional insets fit without rounding both edges up independently.
    size += QSize(qCeil(insets.left() + insets.right()), qCeil(insets.top() + insets.bottom()));
    return WidgetMarginUtils::expandByMargins(size, margins);
}

ButtonGeometry ButtonStylePainter::layout(const QPainter& painter, const ButtonPaintOption& option) {
    const auto& surface = option.surface;
    const qreal width = surface.drawBorder ? qMax(0.0, option.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, option.rect, surface.border, width);

    ButtonGeometry geometry;
    geometry.surface = SurfaceGeometry::fromRect(option.rect, option.cornerRadius, option.circle, width, border.rect);
    geometry.borderPen = border.pen;
    geometry.borderPath = geometry.surface.fillClipPath();
    const QRectF bounds = option.contentRect.marginsRemoved(option.contentInsets);
    geometry.content = IconTextLayout::calculate(bounds, option.content);
    return geometry;
}

void ButtonStylePainter::drawContent(const ButtonPaintContext& ctx, const ButtonRenderer& renderer) {
    const auto& content = ctx.geometry.content;
    if (content.clipRect.isEmpty())
        return;

    if (!content.iconRect.isEmpty()) {
        ctx.painter.save();
        const auto restore = qScopeGuard([&] { ctx.painter.restore(); });
        ctx.painter.setClipRect(content.clipRect, Qt::IntersectClip);
        renderer.drawIcon(ctx);
    }
    if (!content.textRect.isEmpty() && !content.displayText.isEmpty()) {
        ctx.painter.save();
        const auto restore = qScopeGuard([&] { ctx.painter.restore(); });
        ctx.painter.setClipRect(content.clipRect, Qt::IntersectClip);
        renderer.drawText(ctx);
    }
}

void ButtonStylePainter::draw(QPainter& painter, const ButtonPaintOption& option, const ButtonRenderer& renderer,
                              const ButtonPaintResources& resources) {
    if (option.rect.isEmpty())
        return;

    const ButtonGeometry geometry = layout(painter, option);
    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto background = [&](QPainter& target) {
        target.save();
        const auto restoreBackground = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawBackground(ButtonPaintContext(target, option, geometry, resources));
    };
    const auto border = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawBorder(ButtonPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.surface, background, border);

    const ButtonPaintContext ctx(painter, option, geometry, resources);
    drawContent(ctx, renderer);
    resources.pipeline.paintAfterContent(painter, geometry.surface);

    // Preserve the incoming clip so badges can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
