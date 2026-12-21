#pragma once

#include "animatedwidgets/inputs/inputpaintcontext.h"
#include "animatedwidgets/namespacealias.h"

#include <QMarginsF>

namespace animatedwidgets {

// A renderer can serve multiple inputs. Keep per-widget animation state and caches on the widget.
class InputRenderer {
public:
    virtual ~InputRenderer() = default;

    // Reserve space in logical pixels around editor and slot content. Size hints and painting use the same rule.
    virtual QMarginsF contentInsets(const InputLayoutOption& option) const;
    // Custom fills should follow ctx.geometry.borderPath or delegate to ctx.paintDefaultFill().
    virtual void drawBackground(const InputPaintContext& ctx) const;
    // Reuse ctx.geometry.borderPen to preserve the animated color and device-pixel stroke width.
    virtual void drawBorder(const InputPaintContext& ctx) const;
    // Runs for composite inputs when one or more internal slot dividers are visible.
    virtual void drawDividers(const InputPaintContext& ctx) const;
    // Runs above foreground effects. Apply outerClipPath() explicitly for decorations confined to the surface.
    virtual void drawOverlay(const InputPaintContext& ctx) const;
};

} // namespace animatedwidgets
