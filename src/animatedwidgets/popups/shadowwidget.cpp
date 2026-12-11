#include "animatedwidgets/popups/shadowwidget.h"

#include "animatedwidgets/glass/glasssurface.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <qmath.h>

#include <memory>

// Qt internal function (qtbase/src/widgets/effects/qpixmapfilter.cpp).
extern void qt_blurImage(QPainter* painter, QImage& image, qreal radius, bool quality, bool alphaOnly, int transposed);

namespace animatedwidgets {

struct ShadowWidget::Private {
    explicit Private(ShadowWidget* owner)
        : m_appliedShadowEdges(owner->shadowEdges)
        , m_glass(std::make_unique<GlassSurface>(owner))
    {
        m_glass->setTargetRectProvider([owner] {
            const QMargins margins = owner->shadowMargins();
            return QRectF(owner->rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom()));
        });
    }

    bool m_showArrow = false;
    bool m_shadowVisible = true;
    QPoint m_shadowOffset;
    bool m_autoExpandShadowSize = true;
    bool m_autoAdjustShadowPosition = true;
    bool m_shadowSizeExpanded = false;
    QMargins m_expandedShadowMargins;
    Qt::Edges m_appliedShadowEdges;
    QSize m_cachedSize;
    qreal m_cachedDpr = 0;
    QColor m_cachedColor;
    int m_cachedRadius = -1;
    int m_cachedCornerRadius = -1;
    QPoint m_cachedOffset;
    Qt::Edges m_cachedEdges;
    Qt::Edge m_cachedArrowEdge = Qt::TopEdge;
    Qt::Alignment m_cachedArrowAlignment;
    bool m_cachedArrowVisible = false;
    std::unique_ptr<GlassSurface> m_glass;
};

ShadowWidget::ShadowWidget(QWidget* parent)
    : QWidget(parent)
    , d(new Private(this))
{
    setContentsMargins(shadowMargins());
}

ShadowWidget::~ShadowWidget() = default;

void ShadowWidget::setShadowColor(const QColor& color) {
    if (shadowColor == color)
        return;

    shadowColor = color;
    shadowImage = QImage();
    update();
}

bool ShadowWidget::isShadowVisible() const {
    return d->m_shadowVisible;
}

void ShadowWidget::setShadowVisible(bool visible) {
    if (d->m_shadowVisible == visible)
        return;

    const QMargins oldMargins = d->m_expandedShadowMargins;
    d->m_shadowVisible = visible;
    shadowImage = QImage();
    const QMargins newMargins = shadowMargins();
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
    update();
}

QPoint ShadowWidget::shadowOffset() const {
    return d->m_shadowOffset;
}

void ShadowWidget::setShadowOffset(const QPoint& offset) {
    if (d->m_shadowOffset == offset)
        return;

    const QMargins oldMargins = d->m_expandedShadowMargins;
    d->m_shadowOffset = offset;
    shadowImage = QImage();
    const QMargins newMargins = shadowMargins();
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
    update();
}

GlassStyle ShadowWidget::glassStyle() const {
    return d->m_glass->glassStyle();
}

void ShadowWidget::setGlassStyle(const GlassStyle& style) {
    d->m_glass->setGlassStyle(style);
}

bool ShadowWidget::isGlassEnabled() const {
    return d->m_glass->isEnabled();
}

void ShadowWidget::setGlassEnabled(bool enabled) {
    GlassStyle style = glassStyle();
    style.enabled = enabled;
    setGlassStyle(style);
}

double ShadowWidget::glassBlurRadius() const {
    return d->m_glass->blurRadius();
}

void ShadowWidget::setGlassBlurRadius(double radius) {
    GlassStyle style = glassStyle();
    style.blurRadius = radius;
    setGlassStyle(style);
}

double ShadowWidget::glassDownsampleRatio() const {
    return d->m_glass->downsampleRatio();
}

void ShadowWidget::setGlassDownsampleRatio(double ratio) {
    GlassStyle style = glassStyle();
    style.downsampleRatio = ratio;
    setGlassStyle(style);
}

QColor ShadowWidget::glassTint() const {
    return d->m_glass->tint();
}

void ShadowWidget::setGlassTint(const QColor& color) {
    GlassStyle style = glassStyle();
    style.tint = color;
    setGlassStyle(style);
}

double ShadowWidget::glassSaturation() const {
    return d->m_glass->saturation();
}

void ShadowWidget::setGlassSaturation(double saturation) {
    GlassStyle style = glassStyle();
    style.saturation = saturation;
    setGlassStyle(style);
}

double ShadowWidget::glassBrightness() const {
    return d->m_glass->brightness();
}

void ShadowWidget::setGlassBrightness(double brightness) {
    GlassStyle style = glassStyle();
    style.brightness = brightness;
    setGlassStyle(style);
}

double ShadowWidget::glassHue() const {
    return d->m_glass->hueDegrees();
}

void ShadowWidget::setGlassHue(double degrees) {
    GlassStyle style = glassStyle();
    style.hueDegrees = degrees;
    setGlassStyle(style);
}

bool ShadowWidget::glassEdgeHighlight() const {
    return d->m_glass->edgeHighlight();
}

void ShadowWidget::setGlassEdgeHighlight(bool enabled) {
    GlassStyle style = glassStyle();
    style.edgeHighlight = enabled;
    setGlassStyle(style);
}

QColor ShadowWidget::glassEdgeHighlightColor() const {
    return d->m_glass->edgeHighlightColor();
}

void ShadowWidget::setGlassEdgeHighlightColor(const QColor& color) {
    GlassStyle style = glassStyle();
    style.edgeHighlightColor = color;
    setGlassStyle(style);
}

bool ShadowWidget::isGlassRealtime() const {
    return d->m_glass->isRealtime();
}

void ShadowWidget::setGlassRealtime(bool realtime) {
    GlassStyle style = glassStyle();
    style.realtime = realtime;
    setGlassStyle(style);
}

GlassSurface* ShadowWidget::glassSurface() const {
    return d->m_glass.get();
}

QWidget* ShadowWidget::glassBackdropOwner() const {
    return d->m_glass->backdropOwner();
}

void ShadowWidget::setGlassBackdropOwner(QWidget* owner) {
    d->m_glass->setBackdropOwner(owner);
}

void ShadowWidget::refreshGlassBackdrop() {
    d->m_glass->refreshBackdrop();
}

void ShadowWidget::showArrow(bool show) {
    d->m_showArrow = show;
    shadowImage = QImage();
    update();
}

void ShadowWidget::resizeContent(int width, int height) {
    resize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedSize(int width, int height) {
    setFixedSize(outerSizeForContent(QSize(width, height)));
}

void ShadowWidget::setContentFixedWidth(int width) {
    setFixedWidth(outerSizeForContent(QSize(width, 0)).width());
}

void ShadowWidget::setContentFixedHeight(int height) {
    setFixedHeight(outerSizeForContent(QSize(0, height)).height());
}

void ShadowWidget::setShadowRadius(int radius) {
    const QMargins oldMargins = d->m_expandedShadowMargins;
    shadowRadius = qMax(0, radius);
    shadowImage = QImage();
    const QMargins newMargins = shadowMargins();
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
    update();
}

void ShadowWidget::setShadowEdges(Qt::Edges edges) {
    if (shadowEdges == edges && d->m_appliedShadowEdges == edges)
        return;

    const QMargins oldMargins = d->m_expandedShadowMargins;
    shadowEdges = edges;
    d->m_appliedShadowEdges = edges;
    const QMargins newMargins = shadowMargins();
    updateShadowLayoutMargins();
    if (d->m_shadowSizeExpanded) {
        d->m_expandedShadowMargins = newMargins;
        adjustSizeForShadowMargins(oldMargins, newMargins);
    }
    shadowImage = QImage();
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->refreshBackdrop();
    update();
}

void ShadowWidget::setAutoExpandShadowSize(bool enabled) {
    d->m_autoExpandShadowSize = enabled;
}

void ShadowWidget::setAutoAdjustShadowPosition(bool enabled) {
    d->m_autoAdjustShadowPosition = enabled;
}

void ShadowWidget::updateShadowLayoutMargins() {
    setContentsMargins(effectiveContentsMargins());
    if (!d->m_autoExpandShadowSize)
        updateGeometry();
}

QMargins ShadowWidget::effectiveContentsMargins() const {
    return shadowMargins();
}

qreal ShadowWidget::glassEdgeHighlightBorderWidth() const {
    return 1.0;
}

bool ShadowWidget::event(QEvent* event) {
    if (d && event->type() == QEvent::Show) {
        if (shadowEdges != d->m_appliedShadowEdges)
            setShadowEdges(shadowEdges);
        ensureShadowSizeExpanded();
    }
    return QWidget::event(event);
}

void ShadowWidget::paintEvent(QPaintEvent*) {
    const QMargins margins = shadowMargins();
    const QRect content = rect().adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    const qreal dpr = devicePixelRatioF();
    if (d->m_shadowVisible && shadowRadius > 0) {
        if (shadowImage.isNull() || d->m_cachedSize != size() || !qFuzzyCompare(d->m_cachedDpr, dpr)
            || d->m_cachedColor != shadowColor || d->m_cachedRadius != shadowRadius
            || d->m_cachedCornerRadius != shadowCornerRadius || d->m_cachedOffset != d->m_shadowOffset
            || d->m_cachedEdges != shadowEdges
            || d->m_cachedArrowEdge != arrowEdgeAlign || d->m_cachedArrowAlignment != arrowPosAlign
            || d->m_cachedArrowVisible != d->m_showArrow) {
            shadowImage = createShadow(shadowRadius, shadowColor, content.size(), shadowCornerRadius, d->m_shadowOffset);
            d->m_cachedSize = size();
            d->m_cachedDpr = dpr;
            d->m_cachedColor = shadowColor;
            d->m_cachedRadius = shadowRadius;
            d->m_cachedCornerRadius = shadowCornerRadius;
            d->m_cachedOffset = d->m_shadowOffset;
            d->m_cachedEdges = shadowEdges;
            d->m_cachedArrowEdge = arrowEdgeAlign;
            d->m_cachedArrowAlignment = arrowPosAlign;
            d->m_cachedArrowVisible = d->m_showArrow;
        }
    } else if (!shadowImage.isNull()) {
        shadowImage = QImage();
    }

    QPainter painter(this);
    if (d->m_shadowVisible && shadowRadius > 0 && !shadowImage.isNull())
        drawShadow(painter, content);
    drawArrow(painter);
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->paintBackdrop(painter, QRectF(content), shadowCornerRadius);
    drawContentBackground(painter, content);
    if (d->m_glass && d->m_glass->isEnabled())
        d->m_glass->paintEdgeHighlight(painter, QRectF(content), shadowCornerRadius, glassEdgeHighlightBorderWidth());
}

void ShadowWidget::drawShadow(QPainter& painter, const QRect&) {
    const QMargins margins = shadowMargins();
    const qreal padLeft = shadowRadius + qMax(0, -d->m_shadowOffset.x());
    const qreal padTop = shadowRadius + qMax(0, -d->m_shadowOffset.y());
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(QPointF(margins.left() - padLeft, margins.top() - padTop), shadowImage);
    painter.restore();
}

void ShadowWidget::drawArrow(QPainter& painter) {
    if (!d->m_showArrow)
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillPath(createArrowPath(), arrowFilledColor);
    painter.restore();
}

void ShadowWidget::drawContentBackground(QPainter& painter, const QRect& contentRect) {
    QStyleOption option;
    option.initFrom(this);
    option.rect = contentRect;
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);
}

QImage ShadowWidget::createShadow(qreal blurRadius, const QColor& color, const QSizeF& contentSize,
                                  qreal cornerRadius, const QPointF& offset) const {
    if (contentSize.isEmpty() || blurRadius <= 0 || color.alpha() == 0)
        return QImage();

    const qreal dpr = devicePixelRatioF();
    const qreal padLeft = blurRadius + qMax<qreal>(0.0, -offset.x());
    const qreal padRight = blurRadius + qMax<qreal>(0.0, offset.x());
    const qreal padTop = blurRadius + qMax<qreal>(0.0, -offset.y());
    const qreal padBottom = blurRadius + qMax<qreal>(0.0, offset.y());
    const QSizeF logicalSize = contentSize + QSizeF(padLeft + padRight, padTop + padBottom);
    const QSize pixelSize(qMax(1, qCeil(logicalSize.width() * dpr)),
                          qMax(1, qCeil(logicalSize.height() * dpr)));
    QImage mask(pixelSize, QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);

    QPainterPath path;
    path.addRoundedRect(QRectF(QPointF(padLeft, padTop) + offset, contentSize), cornerRadius, cornerRadius);
    QPainterPath arrow = createArrowPath();
    const QMargins margins = shadowMargins();
    arrow.translate(padLeft - margins.left() + offset.x(), padTop - margins.top() + offset.y());
    path.addPath(arrow);
    {
        QPainter painter(&mask);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(dpr, dpr);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawPath(path);
    }

    QImage shadow(pixelSize, QImage::Format_ARGB32_Premultiplied);
    shadow.fill(Qt::transparent);
    {
        QPainter painter(&shadow);
        qt_blurImage(&painter, mask, blurRadius * dpr, false, true, 0);
    }
    {
        QPainter painter(&shadow);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(shadow.rect(), color);
    }
    shadow.setDevicePixelRatio(dpr);
    return shadow;
}

QPainterPath ShadowWidget::createArrowPath() const {
    QPainterPath path;
    if (!d->m_showArrow)
        return path;

    const QMargins margins = shadowMargins();
    const QRectF content = QRectF(rect()).adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    const qreal inset = shadowCornerRadius + 12;
    const qreal halfWidth = 7;
    const qreal tipRadius = 2;
    QPointF base;

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
    case Qt::BottomEdge:
        base.setY(arrowEdgeAlign == Qt::TopEdge ? content.top() : content.bottom());
        base.setX(arrowPosAlign & Qt::AlignLeft ? content.left() + inset
                  : arrowPosAlign & Qt::AlignRight ? content.right() - inset : content.center().x());
        break;
    case Qt::LeftEdge:
    case Qt::RightEdge:
        base.setX(arrowEdgeAlign == Qt::LeftEdge ? content.left() : content.right());
        base.setY(arrowPosAlign & Qt::AlignTop ? content.top() + inset
                  : arrowPosAlign & Qt::AlignBottom ? content.bottom() - inset : content.center().y());
        break;
    }

    switch (arrowEdgeAlign) {
    case Qt::TopEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() - halfWidth + tipRadius);
        path.quadTo(base.x(), base.y() - halfWidth, base.x() + tipRadius, base.y() - halfWidth + tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::BottomEdge:
        path.moveTo(base.x() - halfWidth, base.y());
        path.lineTo(base.x(), base.y() + halfWidth - tipRadius);
        path.quadTo(base.x(), base.y() + halfWidth, base.x() + tipRadius, base.y() + halfWidth - tipRadius);
        path.lineTo(base.x() + halfWidth, base.y());
        break;
    case Qt::LeftEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() - halfWidth + tipRadius, base.y());
        path.quadTo(base.x() - halfWidth, base.y(), base.x() - halfWidth + tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    case Qt::RightEdge:
        path.moveTo(base.x(), base.y() - halfWidth);
        path.lineTo(base.x() + halfWidth - tipRadius, base.y());
        path.quadTo(base.x() + halfWidth, base.y(), base.x() + halfWidth - tipRadius, base.y() + tipRadius);
        path.lineTo(base.x(), base.y() + halfWidth);
        break;
    }
    path.closeSubpath();
    return path;
}

QMargins ShadowWidget::shadowMargins() const {
    if (!d->m_shadowVisible || shadowRadius <= 0)
        return QMargins();
    return QMargins(shadowEdges & Qt::LeftEdge ? shadowRadius + qMax(0, -d->m_shadowOffset.x()) : 0,
                    shadowEdges & Qt::TopEdge ? shadowRadius + qMax(0, -d->m_shadowOffset.y()) : 0,
                    shadowEdges & Qt::RightEdge ? shadowRadius + qMax(0, d->m_shadowOffset.x()) : 0,
                    shadowEdges & Qt::BottomEdge ? shadowRadius + qMax(0, d->m_shadowOffset.y()) : 0);
}

QSize ShadowWidget::outerSizeForContent(const QSize& contentSize) const {
    if (!d->m_shadowSizeExpanded)
        return contentSize;
    return contentSize + QSize(d->m_expandedShadowMargins.left() + d->m_expandedShadowMargins.right(),
                               d->m_expandedShadowMargins.top() + d->m_expandedShadowMargins.bottom());
}

void ShadowWidget::adjustSizeForShadowMargins(const QMargins& oldMargins, const QMargins& newMargins) {
    const QSize delta(newMargins.left() + newMargins.right() - oldMargins.left() - oldMargins.right(),
                      newMargins.top() + newMargins.bottom() - oldMargins.top() - oldMargins.bottom());
    const QPoint positionDelta(newMargins.left() - oldMargins.left(), newMargins.top() - oldMargins.top());
    if (delta.isNull() && positionDelta.isNull())
        return;

    const QSize oldSize = size();
    const QPoint oldPosition = pos();
    const QSize oldMinimum = minimumSize();
    const QSize oldMaximum = maximumSize();
    const QSize newMinimum(qBound(0, oldMinimum.width() + delta.width(), QWIDGETSIZE_MAX),
                           qBound(0, oldMinimum.height() + delta.height(), QWIDGETSIZE_MAX));
    const QSize newMaximum(oldMaximum.width() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.width(), oldMaximum.width() + delta.width(), QWIDGETSIZE_MAX),
                           oldMaximum.height() == QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX
                               : qBound(newMinimum.height(), oldMaximum.height() + delta.height(), QWIDGETSIZE_MAX));
    setMinimumSize(newMinimum);
    setMaximumSize(newMaximum);
    resize(qMax(newMinimum.width(), oldSize.width() + delta.width()),
           qMax(newMinimum.height(), oldSize.height() + delta.height()));
    if (d->m_autoAdjustShadowPosition)
        move(oldPosition - positionDelta);
}

void ShadowWidget::ensureShadowSizeExpanded() {
    if (d->m_shadowSizeExpanded || !d->m_autoExpandShadowSize)
        return;
    d->m_expandedShadowMargins = shadowMargins();
    d->m_shadowSizeExpanded = true;
    adjustSizeForShadowMargins(QMargins(), d->m_expandedShadowMargins);
}

} // namespace animatedwidgets
