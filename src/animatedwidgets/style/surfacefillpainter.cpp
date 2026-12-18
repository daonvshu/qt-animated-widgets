#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/style/internal/aurorafillrenderer.h"
#include "animatedwidgets/style/internal/imagefillrenderer.h"
#include "animatedwidgets/style/internal/meshfillrenderer.h"

#include <QConicalGradient>
#include <QImage>
#include <QLinearGradient>
#include <QPaintDevice>
#include <QPainter>
#include <QRadialGradient>
#include <QTransform>
#include <QtMath>

#include <cmath>

namespace animatedwidgets {
namespace {

constexpr int kGrainTileSize = 128;

const QImage& sharedGrainTileImage() {
    static const QImage tile = []() {
        QImage image(kGrainTileSize, kGrainTileSize, QImage::Format_ARGB32_Premultiplied);
        quint32 state = 0x9e3779b9u;
        const auto nextUnit = [&state]() -> float {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return static_cast<float>(state & 0x00ffffffu) / static_cast<float>(0x01000000u);
        };
        for (int y = 0; y < kGrainTileSize; ++y) {
            auto* scanLine = reinterpret_cast<QRgb*>(image.scanLine(y));
            for (int x = 0; x < kGrainTileSize; ++x) {
                // Symmetric triangular distribution around 0 keeps average brightness neutral.
                const float signedNoise = nextUnit() - nextUnit();
                const int alpha = qBound(0, qRound(std::abs(signedNoise) * 235.0f), 255);
                if (signedNoise >= 0.0f)
                    scanLine[x] = qRgba(alpha, alpha, alpha, alpha);
                else
                    scanLine[x] = qRgba(0, 0, 0, alpha);
            }
        }
        return image;
    }();
    return tile;
}

QBrush createLinearBrush(const SurfaceFill& fill, const QRectF& rect) {
    const qreal rad = qDegreesToRadians(fill.angle());
    const qreal dx = qSin(rad);
    const qreal dy = -qCos(rad);
    const qreal halfLen = (qAbs(rect.width() * dx) + qAbs(rect.height() * dy)) * 0.5;
    const QPointF center = rect.center();
    QPointF start = center - QPointF(dx * halfLen, dy * halfLen);
    QPointF end = center + QPointF(dx * halfLen, dy * halfLen);

    QGradientStops stops = fill.stops();
    const QGradient::Spread spread = fill.spread();
    if (spread != QGradient::PadSpread && stops.size() >= 2) {
        const qreal firstPos = stops.first().first;
        const qreal lastPos = stops.last().first;
        const qreal span = lastPos - firstPos;
        if (span > 1e-4 && (firstPos > 1e-4 || lastPos < 1.0 - 1e-4)) {
            const QPointF delta = end - start;
            end = start + delta * lastPos;
            start = start + delta * firstPos;
            for (auto& stop : stops)
                stop.first = qBound(0.0, (stop.first - firstPos) / span, 1.0);
        }
    }

    QLinearGradient gradient(start, end);
    gradient.setStops(stops);
    gradient.setSpread(spread);
    return QBrush(gradient);
}

QBrush createRadialBrush(const SurfaceFill& fill, const QRectF& rect) {
    const QPointF center(rect.left() + rect.width() * fill.center().x(),
                         rect.top() + rect.height() * fill.center().y());
    const qreal radius = qMax(1.0, qMax(rect.width(), rect.height()) * fill.radius());
    QRadialGradient gradient(center, radius);
    gradient.setStops(fill.stops());
    gradient.setSpread(fill.spread());
    return QBrush(gradient);
}

QBrush createConicalBrush(const SurfaceFill& fill, const QRectF& rect) {
    const QPointF center(rect.left() + rect.width() * fill.center().x(),
                         rect.top() + rect.height() * fill.center().y());
    QConicalGradient gradient(center, fill.angle());
    gradient.setStops(fill.stops());
    return QBrush(gradient);
}

} // namespace

QPainterPath SurfaceFillPainter::shapePath(const QRectF& rect, qreal cornerRadius, bool circle) {
    QPainterPath path;
    if (rect.isEmpty())
        return path;
    if (circle) {
        const qreal side = qMin(rect.width(), rect.height());
        path.addEllipse(QRectF(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0, side, side));
    } else {
        const qreal radius = qBound(0.0, cornerRadius, qMin(rect.width(), rect.height()) / 2.0);
        path.addRoundedRect(rect, radius, radius);
    }
    return path;
}

QColor SurfaceFillPainter::sampleMeshColor(const QVector<SurfaceFill::MeshPoint>& points, const QPointF& normalizedPos) {
    return MeshFillRenderer::sampleColor(points, normalizedPos);
}

QBrush SurfaceFillPainter::grainBrush(const QRectF& originRect, qreal grainScale, qreal dpr) {
    QBrush brush(sharedGrainTileImage());
    const qreal step = qBound(0.5, grainScale, 4.0) / qMax<qreal>(1.0, dpr);
    QTransform transform;
    transform.translate(originRect.left(), originRect.top());
    transform.scale(step, step);
    brush.setTransform(transform);
    return brush;
}

QBrush SurfaceFillPainter::createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio, Cache* cache) {
    if (fill.isEmpty() || rect.isEmpty())
        return Qt::NoBrush;

    switch (fill.type()) {
    case SurfaceFill::Type::None:
        return Qt::NoBrush;
    case SurfaceFill::Type::Solid:
        return QBrush(fill.solidColor());
    case SurfaceFill::Type::LinearGradient:
        return createLinearBrush(fill, rect);
    case SurfaceFill::Type::MeshGradient:
        return MeshFillRenderer::createBrush(fill, rect, devicePixelRatio, cache);
    case SurfaceFill::Type::RadialGradient:
        return createRadialBrush(fill, rect);
    case SurfaceFill::Type::ConicalGradient:
        return createConicalBrush(fill, rect);
    case SurfaceFill::Type::AuroraGradient:
        return AuroraFillRenderer::createBrush(fill, rect, devicePixelRatio, cache);
    case SurfaceFill::Type::Image:
        return ImageFillRenderer::createBrush(fill, rect, devicePixelRatio, cache);
    }
    return Qt::NoBrush;
}

void SurfaceFillPainter::paint(QPainter& painter, const QRectF& rect, const SurfaceFill& fill,
                               qreal cornerRadius, bool circle, Cache* cache) {
    if (fill.isEmpty() || fill.opacity() <= 0.0 || rect.isEmpty())
        return;

    const qreal dpr = painter.device() ? qMax<qreal>(1.0, painter.device()->devicePixelRatioF()) : 1.0;
    const QBrush brush = createBrush(fill, rect, dpr, cache);
    if (brush.style() == Qt::NoBrush)
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    if (fill.opacity() < 1.0 - 1e-4)
        painter.setOpacity(painter.opacity() * fill.opacity());
    painter.setPen(Qt::NoPen);
    painter.setBrush(brush);

    if (circle) {
        const qreal side = qMin(rect.width(), rect.height());
        const QRectF ellipse(rect.center().x() - side / 2.0, rect.center().y() - side / 2.0, side, side);
        painter.drawEllipse(ellipse);
        if (fill.isImage() && fill.imageOverlay().isValid() && fill.imageOverlay().alpha() > 0) {
            painter.setBrush(fill.imageOverlay());
            painter.drawEllipse(ellipse);
        }
        if (fill.grainStrength() > 1e-4) {
            painter.setOpacity(painter.opacity() * qBound(0.0, fill.grainStrength() * 0.65, 1.0));
            painter.setBrush(grainBrush(ellipse, fill.grainScale(), dpr));
            painter.drawEllipse(ellipse);
        }
    } else {
        const qreal radius = qBound(0.0, cornerRadius, qMin(rect.width(), rect.height()) / 2.0);
        painter.drawRoundedRect(rect, radius, radius);
        if (fill.isImage() && fill.imageOverlay().isValid() && fill.imageOverlay().alpha() > 0) {
            painter.setBrush(fill.imageOverlay());
            painter.drawRoundedRect(rect, radius, radius);
        }
        if (fill.grainStrength() > 1e-4) {
            painter.setOpacity(painter.opacity() * qBound(0.0, fill.grainStrength() * 0.65, 1.0));
            painter.setBrush(grainBrush(rect, fill.grainScale(), dpr));
            painter.drawRoundedRect(rect, radius, radius);
        }
    }
    painter.restore();
}

void SurfaceFillPainter::paint(QPainter& painter, const QPainterPath& path, const QRectF& bounds,
                               const SurfaceFill& fill, Cache* cache) {
    if (fill.isEmpty() || fill.opacity() <= 0.0 || path.isEmpty() || bounds.isEmpty())
        return;

    const qreal dpr = painter.device() ? qMax<qreal>(1.0, painter.device()->devicePixelRatioF()) : 1.0;
    const QBrush brush = createBrush(fill, bounds, dpr, cache);
    if (brush.style() == Qt::NoBrush)
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    if (fill.opacity() < 1.0 - 1e-4)
        painter.setOpacity(painter.opacity() * fill.opacity());
    painter.fillPath(path, brush);
    if (fill.isImage() && fill.imageOverlay().isValid() && fill.imageOverlay().alpha() > 0)
        painter.fillPath(path, fill.imageOverlay());
    if (fill.grainStrength() > 1e-4) {
        painter.setOpacity(painter.opacity() * qBound(0.0, fill.grainStrength() * 0.65, 1.0));
        painter.fillPath(path, grainBrush(bounds, fill.grainScale(), dpr));
    }
    painter.restore();
}

} // namespace animatedwidgets
