#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/sliders/sliderpaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QVector>

class QWidget;

namespace animatedwidgets {

struct SliderPaintResources;

struct SliderTrackSegmentGeometry {
    int index = 0;
    QRectF rect;
    qreal cornerRadius = 0.0;
    QPainterPath path;
};

struct SliderHandleGeometry {
    int index = 0;
    QRectF rect;
    QPointF center;
};

struct SliderGeometry {
    SurfaceGeometry railSurface;
    // Rail pill path used for filling and optional border stroking.
    QPainterPath railPath;
    QRectF contentRect;
    QRectF grooveRect;
    QRectF railRect;
    QRectF marksRect;
    QRectF startIconRect;
    QRectF endIconRect;
    QRectF minTextRect;
    QRectF maxTextRect;
    qreal grooveStart = 0.0;
    qreal grooveEnd = 0.0;
    qreal crossCenter = 0.0;
    qreal handleRadius = 8.0;
    qreal tickBaseOffset = 8.0;
    qreal trackAreaExtent = 20.0;
    QVector<SliderTrackSegmentGeometry> trackSegments;
    QVector<SliderHandleGeometry> handles;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class SliderPaintContext final {
public:
    QPainter& painter;
    const SliderPaintOption& option;
    const SliderGeometry& geometry;
    const QWidget* const widget;
    // Active track segment index during drawTrackSegment() (-1 outside segment callbacks).
    const int segmentIndex = -1;
    // Active handle index during drawHandle() (-1 outside handle callbacks).
    const int handleIndex = -1;

    // Convenience helpers returning the active track segment or handle geometry and state.
    const SliderTrackSegmentGeometry* currentTrackSegment() const;
    const SliderTrackSegmentState* currentTrackSegmentState() const;
    const SliderHandleGeometry* currentHandle() const;
    const SliderHandlePaintState* currentHandleState() const;

    // Reuse the slider's current rail fill transition without dispatching glass or effects again.
    void paintDefaultRailFill() const;
    // Reuse the slider's current active track fill transition or segment override fill.
    void paintDefaultTrackSegment() const;
    // Reuse the slider's default handle body, focus ring, border, and icon painting.
    void paintDefaultHandle() const;
    // Reuse the slider's default dots and mark labels painting.
    void paintDefaultMarks() const;
    // Reuse the slider's default tick marks painting.
    void paintDefaultTicks() const;
    // Reuse the slider's default start/end icons and minimum/maximum text decorations.
    void paintDefaultDecorations() const;

private:
    friend class SliderStylePainter;
    SliderPaintContext(QPainter& painter, const SliderPaintOption& option,
                       const SliderGeometry& geometry, const SliderPaintResources& resources,
                       int segmentIndex = -1, int handleIndex = -1);
    Q_DISABLE_COPY(SliderPaintContext)

    const SliderPaintResources& m_resources;
};

} // namespace animatedwidgets
