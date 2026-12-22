#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/sliders/sliderpaintcontext.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple sliders. Keep per-widget animation state and caches on the widget.
class SliderRenderer {
public:
    virtual ~SliderRenderer() = default;

    // Reserve space in logical pixels around the slider layout. Size hints, hit-testing, and painting use the same rule.
    virtual QMarginsF contentInsets(const SliderLayoutOption& option) const;
    // Runs before the rail to draw start/end icons and minimum/maximum labels.
    virtual void drawDecorations(const SliderPaintContext& ctx) const;
    // Custom rail fills should follow ctx.geometry.railPath or delegate to ctx.paintDefaultRailFill().
    virtual void drawRail(const SliderPaintContext& ctx) const;
    // Runs in the border stage before pipeline border effects and glass edge highlights.
    virtual void drawRailBorder(const SliderPaintContext& ctx) const;
    // Runs once per active track segment above the rail.
    virtual void drawTrackSegment(const SliderPaintContext& ctx) const;
    // Runs when step dots or marks are present.
    virtual void drawMarks(const SliderPaintContext& ctx) const;
    // Runs once per handle in back-to-front draw order (active/hovered/pressed handle last).
    virtual void drawHandle(const SliderPaintContext& ctx) const;
    // Runs when tickPosition is not QSlider::NoTicks.
    virtual void drawTicks(const SliderPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the rail.
    virtual void drawOverlay(const SliderPaintContext& ctx) const;
};

} // namespace animatedwidgets
