#pragma once

#include "animatedwidgets/style/surfacefillpainter.h"

#include <QPainterPath>
#include <QRectF>

namespace animatedwidgets {

struct SurfaceGeometry {
    QRectF rect;
    QRectF fillRect;
    qreal cornerRadius = 0.0;
    bool circle = false;
    qreal borderWidth = 0.0;
    QPainterPath customPath;

    bool isEmpty() const {
        return customPath.isEmpty() && rect.isEmpty() && fillRect.isEmpty();
    }

    QRectF outerRect() const {
        if (!rect.isEmpty())
            return rect;
        if (!fillRect.isEmpty())
            return fillRect;
        return customPath.boundingRect();
    }

    QRectF effectiveFillRect() const {
        if (!fillRect.isEmpty())
            return fillRect;
        return outerRect();
    }

    QPainterPath fillClipPath() const {
        if (!customPath.isEmpty())
            return customPath;
        return SurfaceFillPainter::shapePath(effectiveFillRect(), cornerRadius, circle);
    }

    QPainterPath outerClipPath() const {
        if (!customPath.isEmpty())
            return customPath;
        return SurfaceFillPainter::shapePath(outerRect(), cornerRadius, circle);
    }

    static SurfaceGeometry fromRect(const QRectF& rect, qreal cornerRadius = 0.0,
                                    bool circle = false, qreal borderWidth = 0.0,
                                    const QRectF& fillRect = QRectF()) {
        SurfaceGeometry geometry;
        geometry.rect = rect;
        geometry.fillRect = fillRect;
        geometry.cornerRadius = cornerRadius;
        geometry.circle = circle;
        geometry.borderWidth = borderWidth;
        return geometry;
    }

    static SurfaceGeometry fromPath(const QPainterPath& path, const QRectF& bounds = QRectF(),
                                    qreal borderWidth = 0.0) {
        SurfaceGeometry geometry;
        geometry.rect = bounds.isEmpty() ? path.boundingRect() : bounds;
        geometry.borderWidth = borderWidth;
        geometry.customPath = path;
        return geometry;
    }
};

} // namespace animatedwidgets
