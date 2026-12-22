#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/progressbars/progressbarpaintcontext.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple progress bars. Keep per-widget animation state and caches on the widget.
class ProgressBarRenderer {
public:
    virtual ~ProgressBarRenderer() = default;

    // Reserve space in logical pixels around the progress bar layout. Size hints and painting use the same rule.
    virtual QMarginsF contentInsets(const ProgressBarLayoutOption& option) const;
    // Custom track fills should follow ctx.currentSegment()->trackPath or delegate to ctx.paintDefaultTrackFill().
    virtual void drawTrack(const ProgressBarPaintContext& ctx) const;
    // Runs in the border stage before pipeline border effects and glass edge highlights.
    virtual void drawTrackBorder(const ProgressBarPaintContext& ctx) const;
    // Runs inside the track when secondary/buffer progress is visible for the active segment.
    virtual void drawBuffer(const ProgressBarPaintContext& ctx) const;
    // Runs inside the track when determinate progress is positive for the active segment.
    virtual void drawFill(const ProgressBarPaintContext& ctx) const;
    // Runs above the progress fill when shimmer or stripes motion is active for the active segment.
    virtual void drawMotionOverlay(const ProgressBarPaintContext& ctx) const;
    // Runs inside the track instead of buffer/fill when the progress bar is indeterminate.
    virtual void drawIndeterminate(const ProgressBarPaintContext& ctx) const;
    // Runs when statusIconVisible is enabled for a non-Normal status and iconRect is non-empty.
    virtual void drawStatusIcon(const ProgressBarPaintContext& ctx) const;
    // Runs when text is visible and non-empty in determinate mode.
    virtual void drawText(const ProgressBarPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the track.
    virtual void drawOverlay(const ProgressBarPaintContext& ctx) const;
};

} // namespace animatedwidgets
