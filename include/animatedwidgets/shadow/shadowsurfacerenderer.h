#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/shadow/shadowsurfacepaintcontext.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple shadow surfaces. Keep per-widget animation state and caches on the widget.
class ShadowSurfaceRenderer {
public:
    virtual ~ShadowSurfaceRenderer() = default;

    // Reserve extra space in logical pixels inside the surface content area. Layout margins and painting use the same rule.
    virtual QMarginsF contentInsets(const ShadowSurfaceLayoutOption& option) const;
    // Runs when arrowVisible is enabled and geometry.arrowPath is non-empty.
    virtual void drawArrow(const ShadowSurfacePaintContext& ctx) const;
    // Custom fills should follow ctx.geometry.borderPath or delegate to ctx.paintDefaultFill().
    virtual void drawBackground(const ShadowSurfacePaintContext& ctx) const;
    // Reuse ctx.geometry.borderPen to preserve the border color and device-pixel stroke width.
    virtual void drawBorder(const ShadowSurfacePaintContext& ctx) const;
    // Runs above foreground effects before child widgets paint. Apply outerClipPath() explicitly for decorations confined to the surface.
    virtual void drawOverlay(const ShadowSurfacePaintContext& ctx) const;
};

} // namespace animatedwidgets
