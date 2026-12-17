#include "animatedwidgets/style/surfacefillpainter.h"

#include <QConicalGradient>
#include <QImage>
#include <QLinearGradient>
#include <QPaintDevice>
#include <QPainter>
#include <QRadialGradient>
#include <QTransform>
#include <QVarLengthArray>
#include <QtMath>

#include <cmath>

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
constexpr int kMaxAuroraExtent = 240;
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

QSize auroraGridSizeForTarget(const QRectF& rect, qreal dpr) {
    const int targetW = qMax(1, qCeil(rect.width() * dpr));
    const int targetH = qMax(1, qCeil(rect.height() * dpr));
    const int maxDim = qMax(targetW, targetH);
    if (maxDim <= kMaxAuroraExtent)
        return QSize(targetW, targetH);
    const qreal scale = static_cast<qreal>(kMaxAuroraExtent) / maxDim;
    return QSize(qMax(2, qRound(targetW * scale)), qMax(2, qRound(targetH * scale)));
}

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

void SurfaceFillPainter::drawNinePatch(QPainter& painter, const QRectF& targetRect, const QPixmap& source, const QMargins& margins) {
    if (source.isNull() || targetRect.isEmpty())
        return;

    const qreal srcDpr = qMax<qreal>(1.0, source.devicePixelRatioF());
    const qreal srcW = source.width() / srcDpr;
    const qreal srcH = source.height() / srcDpr;

    const qreal srcL = qBound(0.0, qreal(margins.left()), srcW * 0.5);
    const qreal srcR = qBound(0.0, qreal(margins.right()), srcW - srcL);
    const qreal srcT = qBound(0.0, qreal(margins.top()), srcH * 0.5);
    const qreal srcB = qBound(0.0, qreal(margins.bottom()), srcH - srcT);

    qreal dstL = srcL;
    qreal dstR = srcR;
    if (dstL + dstR > targetRect.width() && dstL + dstR > 0.0) {
        const qreal scale = targetRect.width() / (dstL + dstR);
        dstL *= scale;
        dstR *= scale;
    }

    qreal dstT = srcT;
    qreal dstB = srcB;
    if (dstT + dstB > targetRect.height() && dstT + dstB > 0.0) {
        const qreal scale = targetRect.height() / (dstT + dstB);
        dstT *= scale;
        dstB *= scale;
    }

    const qreal sx[4] = {0.0, srcL * srcDpr, (srcW - srcR) * srcDpr, qreal(source.width())};
    const qreal sy[4] = {0.0, srcT * srcDpr, (srcH - srcB) * srcDpr, qreal(source.height())};
    const qreal dx[4] = {targetRect.left(), targetRect.left() + dstL, targetRect.right() - dstR, targetRect.right()};
    const qreal dy[4] = {targetRect.top(), targetRect.top() + dstT, targetRect.bottom() - dstB, targetRect.bottom()};

    for (int row = 0; row < 3; ++row) {
        const qreal sh = sy[row + 1] - sy[row];
        const qreal dh = dy[row + 1] - dy[row];
        if (sh <= 0.0 || dh <= 0.0)
            continue;
        for (int col = 0; col < 3; ++col) {
            const qreal sw = sx[col + 1] - sx[col];
            const qreal dw = dx[col + 1] - dx[col];
            if (sw <= 0.0 || dw <= 0.0)
                continue;
            painter.drawPixmap(QRectF(dx[col], dy[row], dw, dh), source, QRectF(sx[col], sy[row], sw, sh));
        }
    }
}

QColor SurfaceFillPainter::sampleMeshColor(const QVector<SurfaceFill::MeshPoint>& points, const QPointF& normalizedPos) {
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

QPixmap SurfaceFillPainter::renderMeshToSize(const QVector<SurfaceFill::MeshPoint>& points, const QSize& gridSize) {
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

QPixmap SurfaceFillPainter::renderAuroraToSize(const QColor& baseColor, const QVector<SurfaceFill::AuroraRibbon>& ribbons,
                                               const QSize& gridSize) {
    if (gridSize.isEmpty())
        return {};

    QImage image(gridSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(baseColor.isValid() ? baseColor : QColor(QStringLiteral("#1b2238")));

    const qreal w = gridSize.width();
    const qreal h = gridSize.height();
    const qreal maxDim = qMax(w, h);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    for (const auto& ribbon : ribbons) {
        if (!ribbon.color.isValid() || ribbon.color.alpha() == 0)
            continue;
        painter.save();
        painter.translate(ribbon.center.x() * w, ribbon.center.y() * h);
        painter.rotate(ribbon.angle);
        const qreal rx = qMax(1.0, ribbon.radiusX * maxDim);
        const qreal ry = qMax(1.0, ribbon.radiusY * maxDim);
        painter.scale(rx, ry);

        QRadialGradient glow(0.0, 0.0, 1.0);
        const auto stopColor = [&](qreal factor) {
            QColor c = ribbon.color;
            c.setAlpha(qBound(0, qRound(c.alpha() * factor), 255));
            return c;
        };
        glow.setColorAt(0.0, stopColor(1.0));
        glow.setColorAt(0.28, stopColor(0.76));
        glow.setColorAt(0.56, stopColor(0.36));
        glow.setColorAt(0.80, stopColor(0.10));
        glow.setColorAt(1.0, stopColor(0.0));

        painter.setBrush(glow);
        painter.drawEllipse(QRectF(-1.0, -1.0, 2.0, 2.0));
        painter.restore();
    }

    return QPixmap::fromImage(image);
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

QPixmap SurfaceFillPainter::renderImageToSize(const QPixmap& source, const QSize& pixelSize, qreal dpr,
                                              SurfaceFill::ImageFillMode mode, const QMargins& ninePatchMargins) {
    if (source.isNull() || pixelSize.isEmpty())
        return {};

    QPixmap result(pixelSize);
    result.fill(Qt::transparent);
    result.setDevicePixelRatio(dpr);

    const QRectF logicalRect(0.0, 0.0, pixelSize.width() / dpr, pixelSize.height() / dpr);
    const QSizeF sourcePixels(source.size());

    QPainter painter(&result);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    switch (mode) {
    case SurfaceFill::ImageFillMode::Stretch:
        painter.drawPixmap(logicalRect, source, QRectF(QPointF(0.0, 0.0), sourcePixels));
        break;
    case SurfaceFill::ImageFillMode::Cover: {
        const qreal scale = qMax(logicalRect.width() / sourcePixels.width(), logicalRect.height() / sourcePixels.height());
        const QSizeF drawSize(sourcePixels.width() * scale, sourcePixels.height() * scale);
        const QRectF target((logicalRect.width() - drawSize.width()) / 2.0,
                            (logicalRect.height() - drawSize.height()) / 2.0,
                            drawSize.width(), drawSize.height());
        painter.drawPixmap(target, source, QRectF(QPointF(0.0, 0.0), sourcePixels));
        break;
    }
    case SurfaceFill::ImageFillMode::Contain: {
        const qreal scale = qMin(logicalRect.width() / sourcePixels.width(), logicalRect.height() / sourcePixels.height());
        const QSizeF drawSize(sourcePixels.width() * scale, sourcePixels.height() * scale);
        const QRectF target((logicalRect.width() - drawSize.width()) / 2.0,
                            (logicalRect.height() - drawSize.height()) / 2.0,
                            drawSize.width(), drawSize.height());
        painter.drawPixmap(target, source, QRectF(QPointF(0.0, 0.0), sourcePixels));
        break;
    }
    case SurfaceFill::ImageFillMode::NinePatch:
        drawNinePatch(painter, logicalRect, source, ninePatchMargins);
        break;
    }
    return result;
}

QBrush SurfaceFillPainter::createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio, Cache* cache) {
    if (fill.isEmpty() || rect.isEmpty())
        return Qt::NoBrush;

    switch (fill.type()) {
    case SurfaceFill::Type::None:
        return Qt::NoBrush;
    case SurfaceFill::Type::Solid:
        return QBrush(fill.solidColor());
    case SurfaceFill::Type::LinearGradient: {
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
    case SurfaceFill::Type::MeshGradient: {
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
            rendered = renderMeshToSize(points, gridSize);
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
    case SurfaceFill::Type::RadialGradient: {
        const QPointF center(rect.left() + rect.width() * fill.center().x(),
                             rect.top() + rect.height() * fill.center().y());
        const qreal radius = qMax(1.0, qMax(rect.width(), rect.height()) * fill.radius());
        QRadialGradient gradient(center, radius);
        gradient.setStops(fill.stops());
        gradient.setSpread(fill.spread());
        return QBrush(gradient);
    }
    case SurfaceFill::Type::ConicalGradient: {
        const QPointF center(rect.left() + rect.width() * fill.center().x(),
                             rect.top() + rect.height() * fill.center().y());
        QConicalGradient gradient(center, fill.angle());
        gradient.setStops(fill.stops());
        return QBrush(gradient);
    }
    case SurfaceFill::Type::AuroraGradient: {
        const qreal dpr = qMax<qreal>(1.0, devicePixelRatio);
        const QSize gridSize = auroraGridSizeForTarget(rect, dpr);
        QPixmap rendered;
        if (cache
            && cache->cachedType == SurfaceFill::Type::AuroraGradient
            && !cache->rendered.isNull()
            && cache->pixelSize == gridSize
            && cache->auroraBaseColor == fill.auroraBaseColor()
            && cache->auroraRibbons == fill.auroraRibbons()) {
            rendered = cache->rendered;
        } else {
            rendered = renderAuroraToSize(fill.auroraBaseColor(), fill.auroraRibbons(), gridSize);
            if (cache) {
                cache->rendered = rendered;
                cache->cachedType = SurfaceFill::Type::AuroraGradient;
                cache->sourceKey = 0;
                cache->sourcePath.clear();
                cache->pixelSize = gridSize;
                cache->dpr = 1.0;
                cache->meshPoints.clear();
                cache->auroraBaseColor = fill.auroraBaseColor();
                cache->auroraRibbons = fill.auroraRibbons();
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
    case SurfaceFill::Type::Image: {
        const QPixmap source = fill.resolvedPixmap();
        if (source.isNull())
            return Qt::NoBrush;

        const qreal dpr = qMax<qreal>(1.0, devicePixelRatio);
        const QSize pixelSize(qMax(1, qCeil(rect.width() * dpr)), qMax(1, qCeil(rect.height() * dpr)));
        QPixmap scaled;
        if (cache
            && cache->cachedType == SurfaceFill::Type::Image
            && !cache->rendered.isNull()
            && cache->sourceKey == source.cacheKey()
            && cache->sourcePath == fill.imageSource()
            && cache->pixelSize == pixelSize
            && qFuzzyCompare(cache->dpr, dpr)
            && cache->mode == fill.imageFillMode()
            && cache->ninePatchMargins == fill.ninePatchMargins()) {
            scaled = cache->rendered;
        } else {
            scaled = renderImageToSize(source, pixelSize, dpr, fill.imageFillMode(), fill.ninePatchMargins());
            if (cache) {
                cache->rendered = scaled;
                cache->cachedType = SurfaceFill::Type::Image;
                cache->sourceKey = source.cacheKey();
                cache->sourcePath = fill.imageSource();
                cache->pixelSize = pixelSize;
                cache->dpr = dpr;
                cache->mode = fill.imageFillMode();
                cache->ninePatchMargins = fill.ninePatchMargins();
                cache->meshPoints.clear();
            }
        }
        if (scaled.isNull())
            return Qt::NoBrush;

        QBrush brush(scaled);
        brush.setTransform(QTransform::fromTranslate(rect.left(), rect.top()));
        return brush;
    }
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
