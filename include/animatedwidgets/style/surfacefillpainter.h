#pragma once

#include "animatedwidgets/style/surfacefill.h"

#include <QBrush>
#include <QPainterPath>
#include <QPixmap>
#include <QRectF>
#include <QSize>

class QPainter;

namespace animatedwidgets {

class SurfaceFillPainter final {
public:
    struct Cache {
        QPixmap rendered;
        SurfaceFill::Type cachedType = SurfaceFill::Type::None;
        qint64 sourceKey = 0;
        QString sourcePath;
        QSize pixelSize;
        qreal dpr = 0.0;
        SurfaceFill::ImageFillMode mode = SurfaceFill::ImageFillMode::Cover;
        QMargins ninePatchMargins;
        QVector<SurfaceFill::MeshPoint> meshPoints;
        QColor auroraBaseColor;
        QVector<SurfaceFill::AuroraRibbon> auroraRibbons;

        void clear() {
            rendered = {};
            cachedType = SurfaceFill::Type::None;
            sourceKey = 0;
            sourcePath.clear();
            pixelSize = {};
            dpr = 0.0;
            meshPoints.clear();
            auroraBaseColor = {};
            auroraRibbons.clear();
        }
    };

    static QPainterPath shapePath(const QRectF& rect, qreal cornerRadius, bool circle = false);
    static QColor sampleMeshColor(const QVector<SurfaceFill::MeshPoint>& points, const QPointF& normalizedPos);
    static QBrush createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio = 1.0, Cache* cache = nullptr);
    static void paint(QPainter& painter, const QRectF& rect, const SurfaceFill& fill,
                      qreal cornerRadius = 0.0, bool circle = false, Cache* cache = nullptr);
    static void paint(QPainter& painter, const QPainterPath& path, const QRectF& bounds,
                      const SurfaceFill& fill, Cache* cache = nullptr);

private:
    static QPixmap renderMeshToSize(const QVector<SurfaceFill::MeshPoint>& points, const QSize& gridSize);
    static QPixmap renderAuroraToSize(const QColor& baseColor, const QVector<SurfaceFill::AuroraRibbon>& ribbons,
                                      const QSize& gridSize);
    static QPixmap renderImageToSize(const QPixmap& source, const QSize& pixelSize, qreal dpr,
                                     SurfaceFill::ImageFillMode mode, const QMargins& ninePatchMargins);
    static void drawNinePatch(QPainter& painter, const QRectF& targetRect, const QPixmap& source, const QMargins& margins);
    static QBrush grainBrush(const QRectF& originRect, qreal grainScale, qreal dpr);
};

} // namespace animatedwidgets
