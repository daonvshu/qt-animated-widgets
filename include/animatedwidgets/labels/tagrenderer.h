#pragma once

#include "animatedwidgets/labels/tagpaintcontext.h"
#include "animatedwidgets/namespacealias.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple tags. Keep per-widget animation state and caches on the widget.
class TagRenderer {
public:
    virtual ~TagRenderer() = default;

    // Reserve space in logical pixels before content and close button padding. Size hints and painting use the same rule.
    virtual QMarginsF contentInsets(const TagLayoutOption& option) const;
    // Custom fills should follow ctx.geometry.borderPath or delegate to ctx.paintDefaultFill().
    virtual void drawBackground(const TagPaintContext& ctx) const;
    // Reuse ctx.geometry.borderPen to preserve the border color and device-pixel stroke width.
    virtual void drawBorder(const TagPaintContext& ctx) const;
    // Each content hook runs only for a visible element, with its own painter state and the shared content clip.
    virtual void drawIcon(const TagPaintContext& ctx) const;
    virtual void drawText(const TagPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the surface.
    virtual void drawOverlay(const TagPaintContext& ctx) const;
};

} // namespace animatedwidgets
