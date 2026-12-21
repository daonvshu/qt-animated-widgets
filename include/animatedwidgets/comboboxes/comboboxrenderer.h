#pragma once

#include "animatedwidgets/comboboxes/comboboxpaintcontext.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple combo boxes. Keep per-widget animation state and caches on the widget.
class ComboBoxRenderer {
public:
    virtual ~ComboBoxRenderer() = default;

    // Reserve space in logical pixels before item and arrow padding. Size hints, hit-testing, and painting use the same rule.
    virtual QMarginsF contentInsets(const ComboBoxLayoutOption& option) const;

    // Custom fills should follow ctx.geometry.borderPath or delegate to ctx.paintDefaultFill().
    virtual void drawBackground(const ComboBoxPaintContext& ctx) const;
    // Reuse ctx.geometry.borderPen to preserve the animated color and device-pixel stroke width.
    virtual void drawBorder(const ComboBoxPaintContext& ctx) const;
    // Each non-editable content hook runs only for a visible element, with its own painter state and the shared content clip.
    virtual void drawIcon(const ComboBoxPaintContext& ctx) const;
    virtual void drawText(const ComboBoxPaintContext& ctx) const;
    // Runs when arrowVisible is enabled and the arrow area is non-empty.
    virtual void drawArrow(const ComboBoxPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the surface.
    virtual void drawOverlay(const ComboBoxPaintContext& ctx) const;
};

} // namespace animatedwidgets
