#include "animatedwidgets/style/internal/aurorafillrenderer.h"

#include <QImage>
#include <QPainter>
#include <QRadialGradient>
#include <QTransform>
#include <QtMath>

namespace animatedwidgets {
namespace {

constexpr int kMaxAuroraExtent = 240;

QSize auroraGridSizeForTarget(const QRectF& rect, qreal dpr) {
    const int targetW = qMax(1, qCeil(rect.width() * dpr));
    const int targetH = qMax(1, qCeil(rect.height() * dpr));
    const int maxDim = qMax(targetW, targetH);
    if (maxDim <= kMaxAuroraExtent)
        return QSize(targetW, targetH);
    const qreal scale = static_cast<qreal>(kMaxAuroraExtent) / maxDim;
    return QSize(qMax(2, qRound(targetW * scale)), qMax(2, qRound(targetH * scale)));
}

} // namespace

QPixmap AuroraFillRenderer::renderToSize(const QColor& baseColor, const QVector<SurfaceFill::AuroraRibbon>& ribbons,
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

QBrush AuroraFillRenderer::createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                                       SurfaceFillPainter::Cache* cache) {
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
        rendered = renderToSize(fill.auroraBaseColor(), fill.auroraRibbons(), gridSize);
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

} // namespace animatedwidgets
