#include "animatedwidgets/shadow/internal/shadowsurfacestylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/paintutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

ShadowSurfaceStylePainter::RendererPtr ShadowSurfaceStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<ShadowSurfaceRenderer>::create();
    return renderer;
}

QMarginsF ShadowSurfaceStylePainter::contentInsets(const ShadowSurfaceLayoutOption& option,
                                                   const ShadowSurfaceRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QMargins ShadowSurfaceStylePainter::roundedInsets(const QMarginsF& insets) {
    return QMargins(qCeil(qMax(0.0, insets.left())), qCeil(qMax(0.0, insets.top())),
                    qCeil(qMax(0.0, insets.right())), qCeil(qMax(0.0, insets.bottom())));
}

ShadowSurfaceGeometry ShadowSurfaceStylePainter::layout(const QPainter& painter, const ShadowSurfacePaintOption& option,
                                                        const ShadowSurfacePaintResources& resources) {
    const qreal strokeWidth = (option.surface.drawBorder && option.borderVisible) ? qMax(0.0, qreal(option.borderWidth)) : 0.0;
    const auto border = PaintUtils::borderStroke(painter, option.rect, option.surface.border, strokeWidth);
    const qreal radius = qBound(0.0, qreal(qMax(0, option.cornerRadius)),
                                qMin(border.rect.width(), border.rect.height()) / 2.0);
    const qreal surfaceBorderWidth = strokeWidth > 0.0 ? strokeWidth : resources.glassEdgeHighlightBorderWidth;

    ShadowSurfaceGeometry geometry;
    geometry.surface = SurfaceGeometry::fromRect(option.rect, radius, false, surfaceBorderWidth, border.rect);
    geometry.borderPen = border.pen;
    geometry.borderPath = geometry.surface.fillClipPath();
    if (option.arrowVisible && resources.arrowPath)
        geometry.arrowPath = *resources.arrowPath;
    return geometry;
}

void ShadowSurfaceStylePainter::draw(QPainter& painter, const ShadowSurfacePaintOption& option,
                                     const ShadowSurfaceRenderer& renderer,
                                     const ShadowSurfacePaintResources& resources) {
    if (option.rect.isEmpty())
        return;

    const ShadowSurfaceGeometry geometry = layout(painter, option, resources);
    if (geometry.surface.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto background = [&](QPainter& target) {
        if (option.arrowVisible && !geometry.arrowPath.isEmpty()) {
            target.save();
            const auto restoreArrow = qScopeGuard([&] { target.restore(); });
            renderer.drawArrow(ShadowSurfacePaintContext(target, option, geometry, resources));
        }
        target.save();
        const auto restoreBackground = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawBackground(ShadowSurfacePaintContext(target, option, geometry, resources));
    };
    const auto border = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawBorder(ShadowSurfacePaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.surface, background, border);

    // Container foreground renders over the container surface before Qt paints child widgets.
    resources.pipeline.paintAfterContent(painter, geometry.surface);

    const ShadowSurfacePaintContext ctx(painter, option, geometry, resources);
    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
