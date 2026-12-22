#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/switches/switchpaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QRectF>

class QWidget;

namespace animatedwidgets {

struct SwitchPaintResources;

struct SwitchGeometry {
    SurfaceGeometry trackSurface;
    // The track pill path used for filling and optional border stroking.
    QPainterPath trackPath;
    QRectF trackRect;
    QRectF handleRect;
    QRectF textRect;
    QRectF contentRect;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class SwitchPaintContext final {
public:
    QPainter& painter;
    const SwitchPaintOption& option;
    const SwitchGeometry& geometry;
    const QWidget* const widget;

    // Reuse the switch's current track fill transition without dispatching glass or effects again.
    void paintDefaultTrackFill() const;
    // Reuse the switch's current thumb fill transition when rendering a default handle.
    void paintDefaultHandleFill() const;

private:
    friend class SwitchStylePainter;
    SwitchPaintContext(QPainter& painter, const SwitchPaintOption& option,
                       const SwitchGeometry& geometry, const SwitchPaintResources& resources);
    Q_DISABLE_COPY(SwitchPaintContext)

    const SwitchPaintResources& m_resources;
};

} // namespace animatedwidgets
