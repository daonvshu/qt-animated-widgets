#include "animatedwidgets/scrollbars/internal/scrollbarstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"

#include <QScopeGuard>

namespace animatedwidgets {

ScrollBarStylePainter::RendererPtr ScrollBarStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<ScrollBarRenderer>::create();
    return renderer;
}

ScrollBarGeometry ScrollBarStylePainter::layout(const ScrollBarPaintOption& option) {
    ScrollBarGeometry geometry;
    geometry.trackRect = option.trackRect;
    geometry.sliderRect = option.sliderRect;

    if (option.sliderRect.isEmpty())
        return geometry;

    const int extent = qMax(1, option.extent);
    const int thickness = qBound(1, option.handleThickness, extent);
    QRectF handleRect = option.sliderRect;
    if (option.orientation == Qt::Vertical)
        handleRect.setWidth(qMin<qreal>(thickness, handleRect.width()));
    else
        handleRect.setHeight(qMin<qreal>(thickness, handleRect.height()));
    handleRect.moveCenter(option.sliderRect.center());

    geometry.handleRect = handleRect;
    geometry.cornerRadius = qBound<qreal>(0.0, qreal(option.cornerRadius),
                                          qMin(handleRect.width(), handleRect.height()) / 2.0);
    geometry.handleSurface = SurfaceGeometry::fromRect(handleRect, geometry.cornerRadius, false, 1.0);
    geometry.handlePath = geometry.handleSurface.fillClipPath();
    return geometry;
}

void ScrollBarStylePainter::draw(QPainter& painter, const ScrollBarPaintOption& option,
                                 const ScrollBarRenderer& renderer, const ScrollBarPaintResources& resources) {
    const ScrollBarGeometry geometry = layout(option);

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });

    const ScrollBarPaintContext baseCtx(painter, option, geometry, resources);
    {
        painter.save();
        const auto restoreTrack = qScopeGuard([&] { painter.restore(); });
        renderer.drawTrack(baseCtx);
    }

    if (!geometry.handleRect.isEmpty() && option.handleOpacity > 0.0) {
        painter.save();
        const auto restoreHandle = qScopeGuard([&] { painter.restore(); });
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setOpacity(painter.opacity() * option.handleOpacity);

        // Bind each context to the painter supplied by the pipeline, which may target a separate device.
        const auto handleFill = [&](QPainter& target) {
            target.save();
            const auto restoreFill = qScopeGuard([&] { target.restore(); });
            // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
            renderer.drawHandle(ScrollBarPaintContext(target, option, geometry, resources));
        };
        const auto handleBorder = [&](QPainter& target) {
            target.save();
            const auto restoreBorder = qScopeGuard([&] { target.restore(); });
            renderer.drawHandleBorder(ScrollBarPaintContext(target, option, geometry, resources));
        };

        if (resources.pipeline) {
            resources.pipeline->paintBeforeContent(painter, geometry.handleSurface, handleFill, handleBorder);
            resources.pipeline->paintAfterContent(painter, geometry.handleSurface);
        } else {
            handleFill(painter);
            handleBorder(painter);
        }
    }

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        painter.setRenderHint(QPainter::Antialiasing, true);
        renderer.drawOverlay(baseCtx);
    }
}

} // namespace animatedwidgets
