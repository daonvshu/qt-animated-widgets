#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/switches/switchpaintcontext.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple switches. Keep per-widget animation state and caches on the widget.
class SwitchRenderer {
public:
    virtual ~SwitchRenderer() = default;

    // Reserve space in logical pixels around the switch track and label. Size hints, hit-testing, and painting use the same rule.
    virtual QMarginsF contentInsets(const SwitchLayoutOption& option) const;
    // Custom track fills should follow ctx.geometry.trackPath or delegate to ctx.paintDefaultTrackFill().
    virtual void drawTrack(const SwitchPaintContext& ctx) const;
    // Runs in the border stage before pipeline border effects and glass edge highlights.
    virtual void drawTrackBorder(const SwitchPaintContext& ctx) const;
    // Runs above the track to draw the sliding thumb or custom handle icon.
    virtual void drawHandle(const SwitchPaintContext& ctx) const;
    // Runs only when the switch has non-empty text and a visible text rect.
    virtual void drawText(const SwitchPaintContext& ctx) const;
    // Runs only when the switch currently has keyboard focus.
    virtual void drawFocusFrame(const SwitchPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the track.
    virtual void drawOverlay(const SwitchPaintContext& ctx) const;
};

} // namespace animatedwidgets
