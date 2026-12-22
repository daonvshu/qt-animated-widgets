#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/scrollbars/scrollbarpaintcontext.h"

namespace animatedwidgets {

// A renderer can serve multiple scrollbars. Keep per-widget animation state and caches on the widget.
class ScrollBarRenderer {
public:
    virtual ~ScrollBarRenderer() = default;

    // Runs before the handle pipeline to draw the groove/track background.
    virtual void drawTrack(const ScrollBarPaintContext& ctx) const;
    // Custom handle fills should follow ctx.geometry.handlePath or delegate to ctx.paintDefaultHandleFill().
    virtual void drawHandle(const ScrollBarPaintContext& ctx) const;
    // Runs in the border stage before pipeline border effects and glass edge highlights.
    virtual void drawHandleBorder(const ScrollBarPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the handle.
    virtual void drawOverlay(const ScrollBarPaintContext& ctx) const;
};

} // namespace animatedwidgets
