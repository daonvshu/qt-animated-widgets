#pragma once

#include "animatedwidgets/buttons/buttonpaintcontext.h"
#include "animatedwidgets/namespacealias.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple buttons. Keep per-button animation state and caches on the widget.
class ButtonRenderer {
public:
    virtual ~ButtonRenderer() = default;

    // Reserve space in logical pixels before icon/text padding. Size hints and painting use the same rule.
    virtual QMarginsF contentInsets(const ButtonLayoutOption& option) const;
    // Custom fills should follow ctx.geometry.borderPath or delegate to ctx.paintDefaultFill().
    virtual void drawBackground(const ButtonPaintContext& ctx) const;
    // Reuse ctx.geometry.borderPen to preserve the animated color and device-pixel stroke width.
    virtual void drawBorder(const ButtonPaintContext& ctx) const;
    // Each content hook runs only for a visible element, with its own painter state and the shared content clip.
    virtual void drawIcon(const ButtonPaintContext& ctx) const;
    virtual void drawText(const ButtonPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the surface.
    virtual void drawOverlay(const ButtonPaintContext& ctx) const;
};

} // namespace animatedwidgets
