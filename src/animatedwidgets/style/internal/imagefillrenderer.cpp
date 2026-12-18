#include "animatedwidgets/style/internal/imagefillrenderer.h"

#include <QPainter>
#include <QTransform>
#include <QtMath>

namespace animatedwidgets {

void ImageFillRenderer::drawNinePatch(QPainter& painter, const QRectF& targetRect, const QPixmap& source,
                                      const QMargins& margins) {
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

QPixmap ImageFillRenderer::renderToSize(const QPixmap& source, const QSize& pixelSize, qreal dpr,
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

QBrush ImageFillRenderer::createBrush(const SurfaceFill& fill, const QRectF& rect, qreal devicePixelRatio,
                                      SurfaceFillPainter::Cache* cache) {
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
        scaled = renderToSize(source, pixelSize, dpr, fill.imageFillMode(), fill.ninePatchMargins());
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

} // namespace animatedwidgets
