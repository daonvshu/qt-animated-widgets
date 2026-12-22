#include "animatedwidgets/sliders/internal/sliderstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/sliders/internal/slidermath.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

namespace {

SliderLayoutOptions toPainterLayoutOptions(const QRectF& bounds, const SliderLayoutOption& option) {
    SliderLayoutOptions opts;
    opts.widgetRect = QRect(qRound(bounds.left()), qRound(bounds.top()),
                            qMax(0, qRound(bounds.width())), qMax(0, qRound(bounds.height())));
    opts.orientation = option.orientation;
    opts.reverse = option.reverse;
    opts.sortedMarks = &option.marks;
    opts.style = &option.style;
    opts.widgetFont = option.font;
    opts.tickAboveExtent = SliderPainter::tickAboveSpace(option.tickPosition, option.style.tick);
    opts.tickBelowExtent = SliderPainter::tickBelowSpace(option.tickPosition, option.style.tick);
    return opts;
}

QSize expandedSize(const QWidget& widget, const QSize& baseSize, const QMarginsF& insets) {
    // Round once per axis so fractional insets fit without rounding both edges up independently.
    const QSize expanded = baseSize + QSize(qCeil(insets.left() + insets.right()),
                                            qCeil(insets.top() + insets.bottom()));
    return WidgetMarginUtils::expandByMargins(expanded, WidgetMarginUtils::contentMargins(widget));
}

QVector<int> handleDrawOrder(int handleCount, int topHandleIndex) {
    QVector<int> order;
    order.reserve(handleCount);
    for (int i = 0; i < handleCount; ++i) {
        if (i != topHandleIndex)
            order.append(i);
    }
    if (topHandleIndex >= 0 && topHandleIndex < handleCount)
        order.append(topHandleIndex);
    return order;
}

} // namespace

SliderStylePainter::RendererPtr SliderStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<SliderRenderer>::create();
    return renderer;
}

QMarginsF SliderStylePainter::contentInsets(const SliderLayoutOption& option, const SliderRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QSize SliderStylePainter::sizeHint(const QWidget& widget, const SliderLayoutOption& option, const SliderRenderer& renderer) {
    const QSize baseSize = SliderPainter::computeSizeHint(toPainterLayoutOptions(QRectF(), option));
    return expandedSize(widget, baseSize, contentInsets(option, renderer));
}

QSize SliderStylePainter::minimumSizeHint(const QWidget& widget, const SliderLayoutOption& option, const SliderRenderer& renderer) {
    const QSize baseSize = SliderPainter::computeMinimumSizeHint(toPainterLayoutOptions(QRectF(), option));
    return expandedSize(widget, baseSize, contentInsets(option, renderer));
}

SliderLayout SliderStylePainter::computeLayout(const QRectF& contentRect, const SliderLayoutOption& option,
                                               const SliderRenderer& renderer) {
    const QRectF bounds = contentRect.marginsRemoved(contentInsets(option, renderer));
    if (bounds.isEmpty())
        return {};
    return SliderPainter::computeLayout(toPainterLayoutOptions(bounds, option));
}

SliderGeometry SliderStylePainter::layout(const SliderPaintOption& option) {
    const QRectF bounds = option.contentRect.marginsRemoved(option.contentInsets);
    if (bounds.isEmpty())
        return {};

    const SliderLayout base = SliderPainter::computeLayout(toPainterLayoutOptions(bounds, option));
    if (base.railRect.isEmpty() && base.grooveRect.isEmpty())
        return {};

    SliderGeometry geometry;
    geometry.contentRect = bounds;
    geometry.grooveRect = base.grooveRect;
    geometry.railRect = base.railRect;
    geometry.marksRect = base.marksRect;
    geometry.startIconRect = base.startIconRect;
    geometry.endIconRect = base.endIconRect;
    geometry.minTextRect = base.minTextRect;
    geometry.maxTextRect = base.maxTextRect;
    geometry.grooveStart = base.grooveStart;
    geometry.grooveEnd = base.grooveEnd;
    geometry.crossCenter = base.crossCenter;
    geometry.handleRadius = base.handleRadius;
    geometry.tickBaseOffset = base.tickBaseOffset;
    geometry.trackAreaExtent = base.trackAreaExtent;

    const qreal railRadius = qMin(qreal(qMax(0, option.style.rail.cornerRadius)),
                                  qMin(geometry.railRect.width(), geometry.railRect.height()) / 2.0);
    geometry.railSurface = SurfaceGeometry::fromRect(geometry.railRect, railRadius, false, 1.0);
    geometry.railPath = geometry.railSurface.fillClipPath();

    const SliderRange range{option.minimum, option.maximum, option.singleStep};
    const SliderAxis axis{option.orientation, option.reverse, geometry.grooveStart, geometry.grooveEnd};

    if (option.included) {
        geometry.trackSegments.reserve(option.trackSegments.size());
        for (const SliderTrackSegmentState& segState : option.trackSegments) {
            const qreal coordA = SliderMath::valueToCoordinate(segState.startValue, range, axis);
            const qreal coordB = SliderMath::valueToCoordinate(segState.endValue, range, axis);
            SliderTrackSegmentGeometry segGeo;
            segGeo.index = segState.index;
            segGeo.rect = SliderPainter::trackRectForRange(base, option.orientation, coordA, coordB, option.style.track.thickness);
            if (segGeo.rect.width() > 0.0 && segGeo.rect.height() > 0.0) {
                segGeo.cornerRadius = qMin(qreal(qMax(0, option.style.track.cornerRadius)),
                                           qMin(segGeo.rect.width(), segGeo.rect.height()) / 2.0);
                segGeo.path = SurfaceFillPainter::shapePath(segGeo.rect, segGeo.cornerRadius, false);
            }
            geometry.trackSegments.push_back(std::move(segGeo));
        }
    }

    geometry.handles.reserve(option.handles.size());
    for (const SliderHandlePaintState& handleState : option.handles) {
        const qreal coord = SliderMath::valueToCoordinate(handleState.value, range, axis);
        SliderHandleGeometry handleGeo;
        handleGeo.index = handleState.index;
        handleGeo.rect = SliderPainter::handleRectAt(base, option.orientation, coord, handleState.size);
        handleGeo.center = handleGeo.rect.center();
        geometry.handles.push_back(handleGeo);
    }

    return geometry;
}

void SliderStylePainter::draw(QPainter& painter, const SliderPaintOption& option,
                              const SliderRenderer& renderer, const SliderPaintResources& resources) {
    const SliderGeometry geometry = layout(option);
    if (geometry.railRect.isEmpty() && geometry.grooveRect.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing, true);

    const SliderPaintContext ctx(painter, option, geometry, resources);
    {
        painter.save();
        const auto restoreDecorations = qScopeGuard([&] { painter.restore(); });
        renderer.drawDecorations(ctx);
    }

    // Bind each context to the painter supplied by the pipeline, which may target a separate device.
    const auto railFill = [&](QPainter& target) {
        target.save();
        const auto restoreRail = qScopeGuard([&] { target.restore(); });
        // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
        renderer.drawRail(SliderPaintContext(target, option, geometry, resources));
    };
    const auto railBorder = [&](QPainter& target) {
        target.save();
        const auto restoreBorder = qScopeGuard([&] { target.restore(); });
        renderer.drawRailBorder(SliderPaintContext(target, option, geometry, resources));
    };
    resources.pipeline.paintBeforeContent(painter, geometry.railSurface, railFill, railBorder);

    if (option.included) {
        for (int i = 0; i < geometry.trackSegments.size(); ++i) {
            painter.save();
            const auto restoreSeg = qScopeGuard([&] { painter.restore(); });
            renderer.drawTrackSegment(SliderPaintContext(painter, option, geometry, resources, i, -1));
        }
    }

    if (option.showDots || !option.marks.isEmpty()) {
        painter.save();
        const auto restoreMarks = qScopeGuard([&] { painter.restore(); });
        renderer.drawMarks(ctx);
    }

    const QVector<int> drawOrder = handleDrawOrder(geometry.handles.size(), option.topHandleIndex);
    for (int handleIdx : drawOrder) {
        painter.save();
        const auto restoreHandle = qScopeGuard([&] { painter.restore(); });
        renderer.drawHandle(SliderPaintContext(painter, option, geometry, resources, -1, handleIdx));
    }

    if (option.tickPosition != QSlider::NoTicks) {
        painter.save();
        const auto restoreTicks = qScopeGuard([&] { painter.restore(); });
        renderer.drawTicks(ctx);
    }

    resources.pipeline.paintAfterContent(painter, geometry.railSurface);

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
