#include "animatedwidgets/switches/internal/switchstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/utils/checkablelayout.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

namespace {

CheckableLayoutOptions toCheckableOptions(const SwitchLayoutOption& option) {
    CheckableLayoutOptions checkable;
    checkable.indicatorSize = option.trackSize;
    checkable.spacing = option.textSpacing;
    checkable.font = option.font;
    checkable.text = option.text;
    checkable.direction = option.direction;
    checkable.alignment = option.alignment;
    return checkable;
}

} // namespace

SwitchStylePainter::RendererPtr SwitchStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<SwitchRenderer>::create();
    return renderer;
}

QMarginsF SwitchStylePainter::contentInsets(const SwitchLayoutOption& option, const SwitchRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QSize SwitchStylePainter::sizeHint(const QWidget& widget, const SwitchLayoutOption& option, const SwitchRenderer& renderer) {
    const QSize baseSize = CheckableLayout::sizeHint(toCheckableOptions(option)) + QSize(4, 4);
    const QMarginsF insets = contentInsets(option, renderer);
    // Round once per axis so fractional insets fit without rounding both edges up independently.
    const QSize expanded = baseSize + QSize(qCeil(insets.left() + insets.right()), qCeil(insets.top() + insets.bottom()));
    return WidgetMarginUtils::expandByMargins(expanded, WidgetMarginUtils::contentMargins(widget));
}

SwitchGeometry SwitchStylePainter::layout(const SwitchPaintOption& option) {
    const QRectF bounds = option.contentRect.marginsRemoved(option.contentInsets);
    if (bounds.isEmpty())
        return {};

    const qreal insetX = qMin(2.0, qMax(0.0, (bounds.width() - option.trackSize.width()) / 2.0));
    const qreal insetY = qMin(2.0, qMax(0.0, (bounds.height() - option.trackSize.height()) / 2.0));
    const QRectF inner = bounds.adjusted(insetX, insetY, -insetX, -insetY);
    const CheckableGeometry checkable = CheckableLayout::calculate(inner, toCheckableOptions(option));
    if (checkable.contentRect.isEmpty())
        return {};

    SwitchGeometry geometry;
    geometry.contentRect = checkable.contentRect;
    geometry.trackRect = checkable.indicatorRect;
    geometry.textRect = checkable.textRect;

    const qreal trackRadius = geometry.trackRect.height() / 2.0;
    geometry.trackSurface = SurfaceGeometry::fromRect(geometry.trackRect, trackRadius, false, 1.0);
    geometry.trackPath = geometry.trackSurface.fillClipPath();

    const qreal margin = qMin(qreal(option.thumbMargin), (geometry.trackRect.height() - 2.0) / 2.0);
    const qreal radius = qMin(qreal(option.handleRadius), (geometry.trackRect.height() - 2.0 * margin) / 2.0);
    const qreal diameter = 2.0 * radius;
    const qreal travel = qMax<qreal>(0.0, geometry.trackRect.width() - 2.0 * (margin + radius));
    const qreal progress = qBound<qreal>(0.0, option.position, 1.0);
    const qreal offset = (option.direction == Qt::RightToLeft ? 1.0 - progress : progress) * travel;
    geometry.handleRect = QRectF(geometry.trackRect.left() + margin + offset,
                                 geometry.trackRect.center().y() - radius, diameter, diameter);
    return geometry;
}

void SwitchStylePainter::draw(QPainter& painter, const SwitchPaintOption& option, const SwitchRenderer& renderer,
                              const SwitchPaintResources& resources) {
    const SwitchGeometry geometry = layout(option);
    if (geometry.contentRect.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing);

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto trackFill = [&](QPainter& target) {
        target.save();
        const auto restoreTrack = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawTrack(SwitchPaintContext(target, option, geometry, resources));
    };
    const auto trackBorder = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawTrackBorder(SwitchPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.trackSurface, trackFill, trackBorder);

    const SwitchPaintContext ctx(painter, option, geometry, resources);
    {
        painter.save();
        const auto restoreHandle = qScopeGuard([&] { painter.restore(); });
        renderer.drawHandle(ctx);
    }

    if (!option.text.isEmpty() && !geometry.textRect.isEmpty()) {
        painter.save();
        const auto restoreText = qScopeGuard([&] { painter.restore(); });
        renderer.drawText(ctx);
    }

    if (option.focused) {
        painter.save();
        const auto restoreFocus = qScopeGuard([&] { painter.restore(); });
        renderer.drawFocusFrame(ctx);
    }

    resources.pipeline.paintAfterContent(painter, geometry.trackSurface);

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
