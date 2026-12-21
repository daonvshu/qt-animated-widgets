#include "animatedwidgets/effects/dropshadoweffect.h"

#include <QImage>
#include <QPaintDevice>
#include <QPainter>
#include <QtMath>

#include <utility>

// Qt internal function (qtbase/src/widgets/effects/qpixmapfilter.cpp).
extern void qt_blurImage(QPainter* painter, QImage& image, qreal radius, bool quality, bool alphaOnly, int transposed);

namespace animatedwidgets {

namespace {

bool fuzzyEqual(qreal lhs, qreal rhs) {
    return qFuzzyCompare(lhs + 1.0, rhs + 1.0);
}

bool fuzzyEqual(const QPointF& lhs, const QPointF& rhs) {
    return fuzzyEqual(lhs.x(), rhs.x()) && fuzzyEqual(lhs.y(), rhs.y());
}

bool fuzzyEqual(const QSizeF& lhs, const QSizeF& rhs) {
    return fuzzyEqual(lhs.width(), rhs.width()) && fuzzyEqual(lhs.height(), rhs.height());
}

struct ShadowRenderParams {
    const QPainterPath& localShape;
    QSizeF contentSize;
    qreal padLeft = 0.0;
    qreal padTop = 0.0;
    qreal padRight = 0.0;
    qreal padBottom = 0.0;
    qreal blurRadius = 0.0;
    QColor color;
    QPointF offset;
    qreal dpr = 1.0;
};

QImage renderBlurredShadow(const ShadowRenderParams& params) {
    const QSizeF logicalSize = params.contentSize + QSizeF(params.padLeft + params.padRight, params.padTop + params.padBottom);
    const QSize pixelSize(qMax(1, qCeil(logicalSize.width() * params.dpr)),
                          qMax(1, qCeil(logicalSize.height() * params.dpr)));
    QImage mask(pixelSize, QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);

    QPainterPath maskPath = params.localShape;
    maskPath.translate(QPointF(params.padLeft, params.padTop) + params.offset);
    {
        QPainter maskPainter(&mask);
        maskPainter.setRenderHint(QPainter::Antialiasing);
        maskPainter.scale(params.dpr, params.dpr);
        maskPainter.setPen(Qt::NoPen);
        maskPainter.setBrush(Qt::white);
        maskPainter.drawPath(maskPath);
    }

    QImage shadow(pixelSize, QImage::Format_ARGB32_Premultiplied);
    shadow.fill(Qt::transparent);
    {
        QPainter blurPainter(&shadow);
        qt_blurImage(&blurPainter, mask, params.blurRadius * params.dpr, false, true, 0);
    }
    {
        QPainter tintPainter(&shadow);
        tintPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tintPainter.fillRect(shadow.rect(), params.color);
    }
    shadow.setDevicePixelRatio(params.dpr);
    return shadow;
}

} // namespace

struct DropShadowEffect::Private {
    QColor m_color = DropShadowEffect::defaultColor();
    qreal m_blurRadius = DropShadowEffect::defaultBlurRadius();
    QPointF m_offset = DropShadowEffect::defaultOffset();
    Qt::Edges m_edges = DropShadowEffect::defaultEdges();
    ShapePathProvider m_shapePathProvider;

    mutable QImage m_cachedImage;
    mutable QPainterPath m_cachedShape;
    mutable QSizeF m_cachedContentSize;
    mutable QColor m_cachedColor;
    mutable qreal m_cachedBlurRadius = -1.0;
    mutable QPointF m_cachedOffset;
    mutable qreal m_cachedDpr = 0.0;
    mutable qreal m_cachedPadLeft = 0.0;
    mutable qreal m_cachedPadTop = 0.0;

    void clearCache() const {
        m_cachedImage = QImage();
        m_cachedShape = QPainterPath();
    }
};

DropShadowEffect::DropShadowEffect(QObject* parent)
    : VisualEffect(parent)
    , d(new Private)
{
    setZOrder(-100);
}

DropShadowEffect::~DropShadowEffect() = default;

QString DropShadowEffect::staticEffectId() {
    return QStringLiteral("animatedwidgets.dropshadow");
}

QColor DropShadowEffect::defaultColor() {
    return QColor(QStringLiteral("#a9acb6"));
}

qreal DropShadowEffect::defaultBlurRadius() {
    return 12.0;
}

QPointF DropShadowEffect::defaultOffset() {
    return QPointF();
}

Qt::Edges DropShadowEffect::defaultEdges() {
    return Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge;
}

QString DropShadowEffect::effectId() const {
    return staticEffectId();
}

VisualEffect::RenderPasses DropShadowEffect::renderPasses() const {
    return RenderPass::BehindSurface;
}

bool DropShadowEffect::isActive() const {
    return isEnabled() && d->m_blurRadius > 0.0 && d->m_color.isValid() && d->m_color.alpha() > 0 && d->m_edges != Qt::Edges();
}

QColor DropShadowEffect::color() const {
    return d->m_color;
}

void DropShadowEffect::setColor(const QColor& color) {
    if (d->m_color == color)
        return;

    d->m_color = color;
    d->clearCache();
    notifyPropertyChanged();
}

qreal DropShadowEffect::blurRadius() const {
    return d->m_blurRadius;
}

void DropShadowEffect::setBlurRadius(qreal radius) {
    const qreal clamped = qMax<qreal>(0.0, radius);
    if (fuzzyEqual(d->m_blurRadius, clamped))
        return;

    d->m_blurRadius = clamped;
    d->clearCache();
    notifyPropertyChanged();
}

QPointF DropShadowEffect::offset() const {
    return d->m_offset;
}

void DropShadowEffect::setOffset(const QPointF& offset) {
    if (fuzzyEqual(d->m_offset, offset))
        return;

    d->m_offset = offset;
    d->clearCache();
    notifyPropertyChanged();
}

Qt::Edges DropShadowEffect::edges() const {
    return d->m_edges;
}

void DropShadowEffect::setEdges(Qt::Edges edges) {
    if (d->m_edges == edges)
        return;

    d->m_edges = edges;
    notifyPropertyChanged();
}

QMargins DropShadowEffect::requiredMargins() const {
    if (!isEnabled() || d->m_blurRadius <= 0.0 || d->m_edges == Qt::Edges())
        return QMargins();

    const int left = d->m_edges.testFlag(Qt::LeftEdge) ? qCeil(d->m_blurRadius + qMax<qreal>(0.0, -d->m_offset.x())) : 0;
    const int top = d->m_edges.testFlag(Qt::TopEdge) ? qCeil(d->m_blurRadius + qMax<qreal>(0.0, -d->m_offset.y())) : 0;
    const int right = d->m_edges.testFlag(Qt::RightEdge) ? qCeil(d->m_blurRadius + qMax<qreal>(0.0, d->m_offset.x())) : 0;
    const int bottom = d->m_edges.testFlag(Qt::BottomEdge) ? qCeil(d->m_blurRadius + qMax<qreal>(0.0, d->m_offset.y())) : 0;
    return QMargins(left, top, right, bottom);
}

void DropShadowEffect::setShapePathProvider(ShapePathProvider provider) {
    d->m_shapePathProvider = std::move(provider);
    d->clearCache();
    requestRepaint();
}

void DropShadowEffect::invalidateCache() {
    d->clearCache();
    requestRepaint();
}

void DropShadowEffect::paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const {
    if (pass != RenderPass::BehindSurface || !isActive() || geometry.isEmpty())
        return;

    const QRectF bounds = geometry.outerRect();
    if (bounds.isEmpty())
        return;

    QPainterPath localShape = d->m_shapePathProvider ? d->m_shapePathProvider(geometry) : geometry.outerClipPath();
    if (localShape.isEmpty())
        return;
    // Express the silhouette relative to bounds.topLeft() so moving the surface does not invalidate the cache.
    localShape.translate(-bounds.topLeft());

    const qreal dpr = (painter.device() && painter.device()->devicePixelRatioF() > 0.0)
        ? painter.device()->devicePixelRatioF()
        : 1.0;

    if (d->m_cachedImage.isNull() || !fuzzyEqual(d->m_cachedDpr, dpr)
        || d->m_cachedColor != d->m_color || !fuzzyEqual(d->m_cachedBlurRadius, d->m_blurRadius)
        || !fuzzyEqual(d->m_cachedOffset, d->m_offset) || !fuzzyEqual(d->m_cachedContentSize, bounds.size())
        || d->m_cachedShape != localShape) {
        const QRectF contentLocal(QPointF(0.0, 0.0), bounds.size());
        const QRectF shapeLocal = contentLocal.united(localShape.boundingRect());
        const qreal padLeft = d->m_blurRadius + qMax<qreal>(0.0, -d->m_offset.x()) + qMax<qreal>(0.0, -shapeLocal.left());
        const qreal padTop = d->m_blurRadius + qMax<qreal>(0.0, -d->m_offset.y()) + qMax<qreal>(0.0, -shapeLocal.top());
        const qreal padRight = d->m_blurRadius + qMax<qreal>(0.0, d->m_offset.x()) + qMax<qreal>(0.0, shapeLocal.right() - contentLocal.width());
        const qreal padBottom = d->m_blurRadius + qMax<qreal>(0.0, d->m_offset.y()) + qMax<qreal>(0.0, shapeLocal.bottom() - contentLocal.height());

        const ShadowRenderParams params{
            localShape, bounds.size(), padLeft, padTop, padRight, padBottom,
            d->m_blurRadius, d->m_color, d->m_offset, dpr
        };
        d->m_cachedImage = renderBlurredShadow(params);
        d->m_cachedShape = localShape;
        d->m_cachedContentSize = bounds.size();
        d->m_cachedColor = d->m_color;
        d->m_cachedBlurRadius = d->m_blurRadius;
        d->m_cachedOffset = d->m_offset;
        d->m_cachedDpr = dpr;
        d->m_cachedPadLeft = padLeft;
        d->m_cachedPadTop = padTop;
    }

    if (d->m_cachedImage.isNull())
        return;

    if (d->m_edges != defaultEdges()) {
        const QRectF clipRect = bounds.adjusted(
            d->m_edges.testFlag(Qt::LeftEdge) ? -d->m_cachedPadLeft : 0.0,
            d->m_edges.testFlag(Qt::TopEdge) ? -d->m_cachedPadTop : 0.0,
            d->m_edges.testFlag(Qt::RightEdge) ? d->m_cachedImage.width() / dpr - bounds.width() - d->m_cachedPadLeft : 0.0,
            d->m_edges.testFlag(Qt::BottomEdge) ? d->m_cachedImage.height() / dpr - bounds.height() - d->m_cachedPadTop : 0.0);
        painter.setClipRect(clipRect, Qt::IntersectClip);
    }

    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(QPointF(bounds.left() - d->m_cachedPadLeft, bounds.top() - d->m_cachedPadTop), d->m_cachedImage);
}

void DropShadowEffect::onEnabledChanged(bool enabled) {
    if (!enabled)
        d->clearCache();
}

} // namespace animatedwidgets
