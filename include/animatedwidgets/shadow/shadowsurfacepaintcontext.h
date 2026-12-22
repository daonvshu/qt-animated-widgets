#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/shadow/shadowsurfacepaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>

class QWidget;

namespace animatedwidgets {

struct ShadowSurfacePaintResources;

struct ShadowSurfaceGeometry {
    SurfaceGeometry surface;
    QPen borderPen;
    // The fill boundary also serves as the device-aligned centerline of the border stroke.
    QPainterPath borderPath;
    QPainterPath arrowPath;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class ShadowSurfacePaintContext final {
public:
    QPainter& painter;
    const ShadowSurfacePaintOption& option;
    const ShadowSurfaceGeometry& geometry;
    const QWidget* const widget;

    // Reuse the surface's default fill (SurfaceFill or QStyle::PE_Widget) without dispatching glass or effects again.
    void paintDefaultFill() const;

private:
    friend class ShadowSurfaceStylePainter;
    ShadowSurfacePaintContext(QPainter& painter, const ShadowSurfacePaintOption& option,
                              const ShadowSurfaceGeometry& geometry, const ShadowSurfacePaintResources& resources);
    Q_DISABLE_COPY(ShadowSurfacePaintContext)

    const ShadowSurfacePaintResources& m_resources;
};

} // namespace animatedwidgets
