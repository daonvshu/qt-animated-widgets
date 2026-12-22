#include "animatedwidgets/labels/internal/tagstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/icontextlayout.h"
#include "animatedwidgets/utils/paintutils.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

TagStylePainter::RendererPtr TagStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<TagRenderer>::create();
    return renderer;
}

QMarginsF TagStylePainter::contentInsets(const TagLayoutOption& option, const TagRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QMargins TagStylePainter::roundedInsets(const QMarginsF& insets) {
    return QMargins(qCeil(qMax(0.0, insets.left())), qCeil(qMax(0.0, insets.top())),
                    qCeil(qMax(0.0, insets.right())), qCeil(qMax(0.0, insets.bottom())));
}

QSize TagStylePainter::sizeHint(const QWidget& widget, const TagLayoutOption& option, const TagRenderer& renderer) {
    QSize size = IconTextLayout::sizeHint(option.content);
    if (option.closeButtonVisible) {
        size.rwidth() += option.content.spacing + option.closeButtonSize;
        size.setHeight(qMax(size.height(), option.closeButtonSize));
    }
    const QSize baseSize = size + QSize(2 * (option.contentPadding + option.borderWidth), 2 * (3 + option.borderWidth));
    const QMarginsF insets = contentInsets(option, renderer);
    // Round once per axis so fractional insets fit without rounding both edges up independently.
    const QSize expanded = baseSize + QSize(qCeil(insets.left() + insets.right()), qCeil(insets.top() + insets.bottom()));
    return WidgetMarginUtils::expandByMargins(expanded, WidgetMarginUtils::contentMargins(widget));
}

TagGeometry TagStylePainter::layout(const QPainter& painter, const TagPaintOption& option) {
    const qreal strokeWidth = (option.surface.drawBorder && option.borderWidth > 0) ? qreal(option.borderWidth) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, option.rect, option.surface.border, strokeWidth);
    const qreal radius = qBound(0.0, qreal(option.cornerRadius), qMin(border.rect.width(), border.rect.height()) / 2.0);

    TagGeometry geometry;
    geometry.surface = SurfaceGeometry::fromRect(option.rect, radius, false, strokeWidth, border.rect);
    geometry.borderPen = border.pen;
    geometry.borderPath = geometry.surface.fillClipPath();

    const qreal padding = option.contentPadding + option.borderWidth;
    QRectF bounds = option.contentRect.marginsRemoved(option.contentInsets).adjusted(padding, 3.0, -padding, -3.0);
    if (option.closeButtonVisible) {
        const qreal reserved = option.closeButtonSize + option.content.spacing;
        if (option.content.direction == Qt::LeftToRight)
            bounds.adjust(0.0, 0.0, -reserved, 0.0);
        else
            bounds.adjust(reserved, 0.0, 0.0, 0.0);
    }
    geometry.content = IconTextLayout::calculate(bounds, option.content);
    return geometry;
}

void TagStylePainter::draw(QPainter& painter, const TagPaintOption& option, const TagRenderer& renderer,
                           const TagPaintResources& resources) {
    if (option.rect.isEmpty())
        return;

    const TagGeometry geometry = layout(painter, option);
    if (geometry.surface.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto background = [&](QPainter& target) {
        target.save();
        const auto restoreBackground = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawBackground(TagPaintContext(target, option, geometry, resources));
    };
    const auto border = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawBorder(TagPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.surface, background, border);

    const TagPaintContext ctx(painter, option, geometry, resources);
    const auto& content = geometry.content;
    if (!content.clipRect.isEmpty()) {
        if (!content.iconRect.isEmpty()) {
            painter.save();
            const auto restoreIcon = qScopeGuard([&] { painter.restore(); });
            painter.setClipRect(content.clipRect, Qt::IntersectClip);
            renderer.drawIcon(ctx);
        }
        if (!content.textRect.isEmpty() && !content.displayText.isEmpty()) {
            painter.save();
            const auto restoreText = qScopeGuard([&] { painter.restore(); });
            painter.setClipRect(content.clipRect, Qt::IntersectClip);
            renderer.drawText(ctx);
        }
    }

    resources.pipeline.paintAfterContent(painter, geometry.surface);

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
