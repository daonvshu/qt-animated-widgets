#include "animatedwidgets/style/internal/meshfillrenderer.h"

#include <QImage>
#include <QTransform>
#include <QVarLengthArray>
#include <QtMath>

namespace animatedwidgets {
namespace {

struct PreparedMeshPoint {
    float x = 0.0f;
    float y = 0.0f;
    float pr = 0.0f;
    float pg = 0.0f;
    float pb = 0.0f;
    float a = 0.0f;
};

constexpr float kMeshDistanceEpsilon = 1e-4f;
constexpr int kMaxMeshGridExtent = 160;

QVarLengthArray<PreparedMeshPoint, 16> prepareMeshPoints(const QVector<SurfaceFill::MeshPoint>& points) {
    QVarLengthArray<PreparedMeshPoint, 16> prepared;
    prepared.reserve(points.size());
    for (const auto& point : points) {
        const float a = point.color.isValid() ? static_cast<float>(point.color.alphaF()) : 0.0f;
        const float r = point.color.isValid() ? static_cast<float>(point.color.redF()) : 0.0f;
        const float g = point.color.isValid() ? static_cast<float>(point.color.greenF()) : 0.0f;
        const float b = point.color.isValid() ? static_cast<float>(point.color.blueF()) : 0.0f;
        prepared.append({static_cast<float>(qBound(0.0, point.position.x(), 1.0)),
                         static_cast<float>(qBound(0.0, point.position.y(), 1.0)),
                         r * a, g * a, b * a, a});
    }
    return prepared;
}

QSize meshGridSizeForTarget(const QRectF& rect, qreal dpr) {
    const int targetW = qMax(1, qCeil(rect.width() * dpr));
    const int targetH = qMax(1, qCeil(rect.height() * dpr));
    const int maxDim = qMax(targetW, targetH);
    if (maxDim <= kMaxMeshGridExtent)
        return QSize(targetW, targetH);
    const qreal scale = static_cast<qreal>(kMaxMeshGridExtent) / maxDim;
    return QSize(qMax(2, qRound(targetW * scale)), qMax(2, qRound(targetH * scale)));
}

} // namespace

QColor MeshFillRenderer::sampleColor(const QVector<SurfaceFill::MeshPoint>& points, const QPointF& normalizedPos) {
    if (points.isEmpty())
        return Qt::transparent;
    if (points.size() == 1)
        return points.first().color.isValid() ? points.first().color : QColor(Qt::transparent);

    const auto prepared = prepareMeshPoints(points);
    const float u = static_cast<float>(qBound(0.0, normalizedPos.x(), 1.0));
    const float v = static_cast<float>(qBound(0.0, normalizedPos.y(), 1.0));

    float sumW = 0.0f;
    float sumPr = 0.0f;
    float sumPg = 0.0f;
    float sumPb = 0.0f;
    float sumA = 0.0f;
    for (const auto& pt : prepared) {
        const float dx = u - pt.x;
        const float dy = v - pt.y;
        const float w = 1.0f / (dx * dx + dy * dy + kMeshDistanceEpsilon);
        sumW += w;
        sumPr += pt.pr * w;
        sumPg += pt.pg * w;
        sumPb += pt.pb * w;
        sumA += pt.a * w;
    }

    if (sumW <= 0.0f)
        return Qt::transparent;

    const float invW = 1.0f / sumW;
    const float a = qBound(0.0f, sumA * invW, 1.0f);
    if (a <= 1e-5f)
        return QColor(0, 0, 0, 0);

    const float invA = invW / a;
    const int r8 = qBound(0, qRound(sumPr * invA * 255.0f), 255);
    const int g8 = qBound(0, qRound(sumPg * invA * 255.0f), 255);
    const int b8 = qBound(0, qRound(sumPb * invA * 255.0f), 255);
    const int a8 = qBound(0, qRound(a * 255.0f), 255);
    return QColor(r8, g8, b8, a8);
}

QPixmap MeshFillRenderer::renderToSize(const QVector<SurfaceFill::MeshPoint>& points, const QSize& gridSize) {
    if (points.isEmpty() || gridSize.isEmpty())
        return {};

    const int width = gridSize.width();
    const int height = gridSize.height();
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    const auto prepared = prepareMeshPoints(points);
    const int count = prepared.size();
    const PreparedMeshPoint* pts = prepared.constData();

    const float invW = width > 1 ? 1.0f / static_cast<float>(width - 1) : 0.0f;
    const float invH = height > 1 ? 1.0f / static_cast<float>(height - 1) : 0.0f;

    for (int y = 0; y < height; ++y) {
        const float v = height > 1 ? static_cast<float>(y) * invH : 0.5f;
        auto* scanLine = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const float u = width > 1 ? static_cast<float>(x) * invW : 0.5f;
            float sumW = 0.0f;
            float sumPr = 0.0f;
            float sumPg = 0.0f;
            float sumPb = 0.0f;
            float sumA = 0.0f;
            for (int i = 0; i < count; ++i) {
                const PreparedMeshPoint& pt = pts[i];
                const float dx = u - pt.x;
                const float dy = v - pt.y;
                const float w = 1.0f / (dx * dx + dy * dy + kMeshDistanceEpsilon);
                sumW += w;
                sumPr += pt.pr * w;
                sumPg += pt.pg * w;
                sumPb += pt.pb * w;
                sumA += pt.a * w;
            }
            const float norm = 255.0f / sumW;
            const int a8 = qBound(0, qRound(sumA * norm), 255);
            const int r8 = qBound(0, qRound(sumPr * norm), a8);
            const int g8 = qBound(0, qRound(sumPg * norm), a8);
            const int b8 = qBound(0, qRound(sumPb * norm), a8);
            scanLine[x] = qRgba(r8, g8, b8, a8);
        }
    }

    return QPixmap::fromImage(image);
}

QBrush MeshFillRenderer::createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                                     SurfaceFillPainter::Cache* cache) {
    const auto& points = fill.meshPoints();
    if (points.isEmpty())
        return Qt::NoBrush;
    if (points.size() == 1)
        return QBrush(points.first().color);

    const qreal dpr = qMax<qreal>(1.0, devicePixelRatio);
    const QSize gridSize = meshGridSizeForTarget(rect, dpr);
    QPixmap rendered;
    if (cache
        && cache->cachedType == SurfaceFill::Type::MeshGradient
        && !cache->rendered.isNull()
        && cache->pixelSize == gridSize
        && cache->meshPoints == points) {
        rendered = cache->rendered;
    } else {
        rendered = renderToSize(points, gridSize);
        if (cache) {
            cache->rendered = rendered;
            cache->cachedType = SurfaceFill::Type::MeshGradient;
            cache->sourceKey = 0;
            cache->sourcePath.clear();
            cache->pixelSize = gridSize;
            cache->dpr = 1.0;
            cache->meshPoints = points;
        }
    }

    if (rendered.isNull())
        return Qt::NoBrush;

    QBrush brush(rendered);
    QTransform transform;
    transform.translate(rect.left(), rect.top());
    transform.scale(rect.width() / qMax(1, rendered.width()), rect.height() / qMax(1, rendered.height()));
    brush.setTransform(transform);
    return brush;
}

} // namespace animatedwidgets
