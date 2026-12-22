#include "animatedwidgets/sliders/sliderrenderer.h"

#include "animatedwidgets/sliders/internal/sliderpainter.h"
#include "animatedwidgets/sliders/internal/sliderstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"

namespace animatedwidgets {

namespace {

SliderLayout toPainterLayout(const SliderGeometry& geometry) {
    SliderLayout layout;
    layout.startIconRect = geometry.startIconRect;
    layout.endIconRect = geometry.endIconRect;
    layout.minTextRect = geometry.minTextRect;
    layout.maxTextRect = geometry.maxTextRect;
    layout.grooveRect = geometry.grooveRect;
    layout.railRect = geometry.railRect;
    layout.marksRect = geometry.marksRect;
    layout.grooveStart = geometry.grooveStart;
    layout.grooveEnd = geometry.grooveEnd;
    layout.crossCenter = geometry.crossCenter;
    layout.handleRadius = geometry.handleRadius;
    layout.tickBaseOffset = geometry.tickBaseOffset;
    layout.trackAreaExtent = geometry.trackAreaExtent;
    return layout;
}

SliderDrawContext toDrawContext(const SliderLayout& layout, const SliderPaintOption& option) {
    SliderDrawContext ctx;
    ctx.layout = &layout;
    ctx.style = &option.style;
    ctx.widgetFont = option.font;
    ctx.widgetRect = QRect(qRound(option.contentRect.left() + option.contentInsets.left()),
                           qRound(option.contentRect.top() + option.contentInsets.top()),
                           qMax(0, qRound(option.contentRect.width() - option.contentInsets.left() - option.contentInsets.right())),
                           qMax(0, qRound(option.contentRect.height() - option.contentInsets.top() - option.contentInsets.bottom())));
    ctx.range = {option.minimum, option.maximum, option.singleStep};
    ctx.axis = {option.orientation, option.reverse, layout.grooveStart, layout.grooveEnd};
    ctx.enabled = option.enabled;
    return ctx;
}

} // namespace

SliderPaintContext::SliderPaintContext(QPainter& painter, const SliderPaintOption& option,
                                       const SliderGeometry& geometry,
                                       const SliderPaintResources& resources,
                                       int segmentIndex, int handleIndex)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , segmentIndex(segmentIndex)
    , handleIndex(handleIndex)
    , m_resources(resources)
{
}

const SliderTrackSegmentGeometry* SliderPaintContext::currentTrackSegment() const {
    if (segmentIndex < 0 || segmentIndex >= geometry.trackSegments.size())
        return nullptr;
    return &geometry.trackSegments.at(segmentIndex);
}

const SliderTrackSegmentState* SliderPaintContext::currentTrackSegmentState() const {
    if (segmentIndex < 0 || segmentIndex >= option.trackSegments.size())
        return nullptr;
    return &option.trackSegments.at(segmentIndex);
}

const SliderHandleGeometry* SliderPaintContext::currentHandle() const {
    if (handleIndex < 0 || handleIndex >= geometry.handles.size())
        return nullptr;
    return &geometry.handles.at(handleIndex);
}

const SliderHandlePaintState* SliderPaintContext::currentHandleState() const {
    if (handleIndex < 0 || handleIndex >= option.handles.size())
        return nullptr;
    return &option.handles.at(handleIndex);
}

void SliderPaintContext::paintDefaultRailFill() const {
    if (geometry.railPath.isEmpty() || !m_resources.railFill.isActive())
        return;
    m_resources.railFill.paint(painter, geometry.railPath, geometry.railSurface.outerRect());
}

void SliderPaintContext::paintDefaultTrackSegment() const {
    const SliderTrackSegmentGeometry* seg = currentTrackSegment();
    const SliderTrackSegmentState* state = currentTrackSegmentState();
    if (!seg || !state || seg->rect.width() <= 0.0 || seg->rect.height() <= 0.0)
        return;
    if (state->hasOverrideFill) {
        SliderPainter::drawTrack(painter, seg->rect, state->overrideFill, option.style.track.cornerRadius);
        return;
    }
    SliderPainter::drawTrack(painter, seg->rect, m_resources.trackFill, option.style.track.cornerRadius);
}

void SliderPaintContext::paintDefaultHandle() const {
    const SliderHandleGeometry* handle = currentHandle();
    const SliderHandlePaintState* state = currentHandleState();
    if (!handle || !state || handle->rect.isEmpty())
        return;

    SurfaceFillTransition* fillTransition = (handleIndex >= 0 && handleIndex < m_resources.handleFills.size())
        ? m_resources.handleFills.at(handleIndex)
        : nullptr;

    SliderHandlePaintOptions handleOptions;
    handleOptions.rect = handle->rect;
    handleOptions.style = &option.style.handle;
    handleOptions.fillTransition = fillTransition;
    handleOptions.borderColor = state->borderColor;
    handleOptions.iconColor = state->iconColor;
    handleOptions.focused = state->focused;
    handleOptions.enabled = state->enabled;
    SliderPainter::drawHandle(painter, handleOptions);
}

void SliderPaintContext::paintDefaultMarks() const {
    if (!option.showDots && option.marks.isEmpty())
        return;
    const SliderLayout layout = toPainterLayout(geometry);
    const SliderDrawContext drawCtx = toDrawContext(layout, option);
    SliderMarkPaintOptions markOptions;
    markOptions.showDots = option.showDots;
    markOptions.sortedMarks = &option.marks;
    markOptions.activeRanges = &option.activeRanges;
    SliderPainter::drawDotsAndMarks(painter, drawCtx, markOptions);
}

void SliderPaintContext::paintDefaultTicks() const {
    if (option.tickPosition == QSlider::NoTicks)
        return;
    const SliderLayout layout = toPainterLayout(geometry);
    const SliderDrawContext drawCtx = toDrawContext(layout, option);
    SliderTickPaintOptions tickOptions;
    tickOptions.interval = option.tickInterval > 0 ? option.tickInterval : qMax(1, option.pageStep);
    tickOptions.position = option.tickPosition;
    SliderPainter::drawTicks(painter, drawCtx, tickOptions);
}

void SliderPaintContext::paintDefaultDecorations() const {
    const SliderLayout layout = toPainterLayout(geometry);
    const SliderDrawContext drawCtx = toDrawContext(layout, option);
    SliderDecorationPaintOptions decoOptions;
    decoOptions.startActive = option.startDecorationActive;
    decoOptions.endActive = option.endDecorationActive;
    SliderPainter::drawDecorations(painter, drawCtx, decoOptions);
}

QMarginsF SliderRenderer::contentInsets(const SliderLayoutOption&) const {
    return {};
}

void SliderRenderer::drawDecorations(const SliderPaintContext& ctx) const {
    ctx.paintDefaultDecorations();
}

void SliderRenderer::drawRail(const SliderPaintContext& ctx) const {
    ctx.paintDefaultRailFill();
}

void SliderRenderer::drawRailBorder(const SliderPaintContext&) const {
}

void SliderRenderer::drawTrackSegment(const SliderPaintContext& ctx) const {
    ctx.paintDefaultTrackSegment();
}

void SliderRenderer::drawMarks(const SliderPaintContext& ctx) const {
    ctx.paintDefaultMarks();
}

void SliderRenderer::drawHandle(const SliderPaintContext& ctx) const {
    ctx.paintDefaultHandle();
}

void SliderRenderer::drawTicks(const SliderPaintContext& ctx) const {
    ctx.paintDefaultTicks();
}

void SliderRenderer::drawOverlay(const SliderPaintContext&) const {
}

} // namespace animatedwidgets
