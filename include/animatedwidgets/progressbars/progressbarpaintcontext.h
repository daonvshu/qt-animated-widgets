#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/progressbars/progressbarpaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <QVector>

class QWidget;

namespace animatedwidgets {

struct ProgressBarPaintResources;

struct ProgressBarSegmentGeometry {
    SurfaceGeometry trackSurface;
    // Track path used for filling and border stroking (covers the whole track in continuous mode).
    QPainterPath trackPath;
    QRectF trackRect;
    QPen borderPen = Qt::NoPen;
    QRectF innerRect;
    qreal innerRadius = 0.0;
    QPainterPath innerPath;
    double bufferRatio = 0.0;
    QRectF bufferRect;
    QPainterPath bufferPath;
    double fillRatio = 0.0;
    QRectF fillRect;
    QPainterPath fillPath;
    QRectF indeterminateRect;
    QPainterPath indeterminatePath;
};

struct ProgressBarGeometry {
    // Full track surface (matches segments.first().trackSurface in continuous mode).
    SurfaceGeometry trackSurface;
    QRectF contentRect;
    QRectF trackRect;
    QRectF fillRect;
    QRectF infoRect;
    QRectF iconRect;
    QVector<ProgressBarSegmentGeometry> segments;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class ProgressBarPaintContext final {
public:
    QPainter& painter;
    const ProgressBarPaintOption& option;
    const ProgressBarGeometry& geometry;
    const QWidget* const widget;
    // Active segment index during per-segment callbacks (0 in continuous mode, -1 in whole-bar callbacks).
    const int segmentIndex = -1;

    // Convenience helper returning the active segment, or nullptr when segmentIndex is out of range.
    const ProgressBarSegmentGeometry* currentSegment() const;

    // Reuse the progress bar's current track fill transition without dispatching glass or effects again.
    void paintDefaultTrackFill() const;
    // Reuse the progress bar's current buffer fill transition for the active segment.
    void paintDefaultBufferFill() const;
    // Reuse the progress bar's current progress fill transition for the active segment.
    void paintDefaultProgressFill() const;
    // Reuse the progress bar's current progress fill transition for the indeterminate bar.
    void paintDefaultIndeterminateFill() const;
    // Reuse the progress bar's current progress fill transition to fill a circular status badge.
    void paintDefaultStatusBadge(const QRectF& circleRect) const;

private:
    friend class ProgressBarStylePainter;
    ProgressBarPaintContext(QPainter& painter, const ProgressBarPaintOption& option,
                            const ProgressBarGeometry& geometry, const ProgressBarPaintResources& resources,
                            int segmentIndex = -1);
    Q_DISABLE_COPY(ProgressBarPaintContext)

    const ProgressBarPaintResources& m_resources;
};

} // namespace animatedwidgets
