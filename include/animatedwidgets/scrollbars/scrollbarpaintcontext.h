#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/scrollbars/scrollbarpaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QRectF>

class QWidget;

namespace animatedwidgets {

struct ScrollBarPaintResources;

struct ScrollBarGeometry {
    SurfaceGeometry handleSurface;
    // Handle pill path used for filling and optional border stroking.
    QPainterPath handlePath;
    QRectF trackRect;
    QRectF sliderRect;
    QRectF handleRect;
    qreal cornerRadius = 0.0;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class ScrollBarPaintContext final {
public:
    QPainter& painter;
    const ScrollBarPaintOption& option;
    const ScrollBarGeometry& geometry;
    const QWidget* const widget;

    // Draw the native QStyle scrollbar groove and track without the slider handle.
    void paintDefaultTrack() const;
    // Reuse the scrollbar's current handle fill transition without dispatching effects again.
    void paintDefaultHandleFill() const;

private:
    friend class ScrollBarStylePainter;
    ScrollBarPaintContext(QPainter& painter, const ScrollBarPaintOption& option,
                          const ScrollBarGeometry& geometry, const ScrollBarPaintResources& resources);
    Q_DISABLE_COPY(ScrollBarPaintContext)

    const ScrollBarPaintResources& m_resources;
};

} // namespace animatedwidgets
