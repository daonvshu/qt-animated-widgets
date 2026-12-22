#include "animatedwidgets/progressbars/progressbarrenderer.h"

#include "animatedwidgets/progressbars/internal/progressbarstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPolygonF>
#include <QScopeGuard>

namespace animatedwidgets {

namespace {

void drawShimmerOverlay(QPainter& painter, const ProgressBarPaintOption& option, const QRectF& fillRect, const QColor& highlight) {
    const qreal len = option.orientation == Qt::Horizontal ? fillRect.width() : fillRect.height();
    const qreal band = qMax(24.0, len * 0.45);
    const qreal pos = -band + option.motionPhase * (len + band * 2.0);
    QColor edgeColor = highlight;
    edgeColor.setAlpha(0);

    QLinearGradient grad;
    if (option.orientation == Qt::Horizontal) {
        const qreal startX = option.invertedAppearance ? (fillRect.right() - pos) : (fillRect.left() + pos);
        const qreal endX = option.invertedAppearance ? (startX - band) : (startX + band);
        grad = QLinearGradient(startX, fillRect.center().y(), endX, fillRect.center().y());
    } else {
        const qreal startY = option.invertedAppearance ? (fillRect.top() + pos) : (fillRect.bottom() - pos);
        const qreal endY = option.invertedAppearance ? (startY + band) : (startY - band);
        grad = QLinearGradient(fillRect.center().x(), startY, fillRect.center().x(), endY);
    }
    grad.setColorAt(0.0, edgeColor);
    grad.setColorAt(0.5, highlight);
    grad.setColorAt(1.0, edgeColor);
    painter.fillRect(fillRect, grad);
}

void drawStripesOverlay(QPainter& painter, const ProgressBarPaintOption& option, const QRectF& fillRect, const QColor& highlight) {
    const qreal stripeW = qreal(qMax(4, option.motionStripeWidth));
    const qreal period = stripeW * 2.0;
    const qreal offset = option.motionPhase * period;

    painter.setBrush(highlight);
    if (option.orientation == Qt::Horizontal) {
        const qreal slant = fillRect.height();
        const qreal dirOffset = option.invertedAppearance ? (period - offset) : offset;
        for (qreal x = fillRect.left() - slant - period + dirOffset; x < fillRect.right() + slant + period; x += period) {
            QPolygonF quad;
            quad << QPointF(x, fillRect.bottom())
                 << QPointF(x + stripeW, fillRect.bottom())
                 << QPointF(x + stripeW + slant, fillRect.top())
                 << QPointF(x + slant, fillRect.top());
            painter.drawPolygon(quad);
        }
    } else {
        const qreal slant = fillRect.width();
        const qreal dirOffset = option.invertedAppearance ? offset : (period - offset);
        for (qreal y = fillRect.top() - slant - period + dirOffset; y < fillRect.bottom() + slant + period; y += period) {
            QPolygonF quad;
            quad << QPointF(fillRect.left(), y)
                 << QPointF(fillRect.left(), y + stripeW)
                 << QPointF(fillRect.right(), y + stripeW + slant)
                 << QPointF(fillRect.right(), y + slant);
            painter.drawPolygon(quad);
        }
    }
}

void drawInsideFollowText(QPainter& painter, const ProgressBarPaintOption& option, const ProgressBarGeometry& geometry) {
    const QFontMetricsF fm(option.font);
    const qreal textW = fm.horizontalAdvance(option.displayText);
    const qreal pad = qreal(qMax(0, option.textInsidePadding));
    const QRectF& fillRect = geometry.fillRect;
    const QRectF& trackRect = geometry.trackRect;

    if (fillRect.width() >= textW + pad * 2.0) {
        painter.setPen(option.textInsideColor);
        const QRectF textBox = fillRect.adjusted(pad, 0.0, -pad, 0.0);
        const Qt::Alignment align = option.invertedAppearance ? (Qt::AlignLeft | Qt::AlignVCenter) : (Qt::AlignRight | Qt::AlignVCenter);
        painter.drawText(textBox, align, option.displayText);
        return;
    }

    painter.setPen(option.textColor);
    if (!option.invertedAppearance) {
        const qreal left = qMin(fillRect.right() + pad, qMax(trackRect.left() + pad, trackRect.right() - textW - pad));
        const QRectF textBox(left, trackRect.top(), qMax(0.0, trackRect.right() - left - pad), trackRect.height());
        painter.drawText(textBox, Qt::AlignLeft | Qt::AlignVCenter, option.displayText);
    } else {
        const qreal right = qMax(fillRect.left() - pad, qMin(trackRect.right() - pad, trackRect.left() + textW + pad));
        const QRectF textBox(trackRect.left() + pad, trackRect.top(), qMax(0.0, right - trackRect.left() - pad), trackRect.height());
        painter.drawText(textBox, Qt::AlignRight | Qt::AlignVCenter, option.displayText);
    }
}

void drawInsideCenteredText(QPainter& painter, const ProgressBarPaintOption& option, const ProgressBarGeometry& geometry) {
    const qreal pad = qreal(qMax(0, option.textInsidePadding));
    const QRectF textRect = geometry.trackRect.adjusted(pad, 0.0, -pad, 0.0);
    if (geometry.fillRect.isEmpty()) {
        painter.setPen(option.textColor);
        painter.drawText(textRect, Qt::AlignCenter, option.displayText);
        return;
    }

    // Split text contrast across the fill boundary while preserving any incoming widget clip.
    {
        painter.save();
        const auto restoreInside = qScopeGuard([&] { painter.restore(); });
        painter.setClipRect(geometry.fillRect, Qt::IntersectClip);
        painter.setPen(option.textInsideColor);
        painter.drawText(textRect, Qt::AlignCenter, option.displayText);
    }

    QPainterPath trackPath;
    trackPath.addRect(geometry.trackRect);
    QPainterPath fillPath;
    fillPath.addRect(geometry.fillRect);
    {
        painter.save();
        const auto restoreOutside = qScopeGuard([&] { painter.restore(); });
        painter.setClipPath(trackPath.subtracted(fillPath), Qt::IntersectClip);
        painter.setPen(option.textColor);
        painter.drawText(textRect, Qt::AlignCenter, option.displayText);
    }
}

} // namespace

ProgressBarPaintContext::ProgressBarPaintContext(QPainter& painter, const ProgressBarPaintOption& option,
                                                 const ProgressBarGeometry& geometry,
                                                 const ProgressBarPaintResources& resources,
                                                 int segmentIndex)
    : painter(painter)
    , option(option)
    , geometry(geometry)
    , widget(&resources.widget)
    , segmentIndex(segmentIndex)
    , m_resources(resources)
{
}

const ProgressBarSegmentGeometry* ProgressBarPaintContext::currentSegment() const {
    if (segmentIndex < 0 || segmentIndex >= geometry.segments.size())
        return nullptr;
    return &geometry.segments.at(segmentIndex);
}

void ProgressBarPaintContext::paintDefaultTrackFill() const {
    const ProgressBarSegmentGeometry* seg = currentSegment();
    if (!seg || seg->trackPath.isEmpty() || !m_resources.trackFill.isActive())
        return;
    m_resources.trackFill.paint(painter, seg->trackPath, seg->trackSurface.outerRect());
}

void ProgressBarPaintContext::paintDefaultBufferFill() const {
    const ProgressBarSegmentGeometry* seg = currentSegment();
    if (!seg || seg->bufferPath.isEmpty() || !m_resources.bufferFill.isActive())
        return;
    m_resources.bufferFill.paint(painter, seg->bufferPath, seg->innerRect);
}

void ProgressBarPaintContext::paintDefaultProgressFill() const {
    const ProgressBarSegmentGeometry* seg = currentSegment();
    if (!seg || seg->fillPath.isEmpty() || !m_resources.progressFill.isActive())
        return;
    m_resources.progressFill.paint(painter, seg->fillPath, seg->innerRect);
}

void ProgressBarPaintContext::paintDefaultIndeterminateFill() const {
    const ProgressBarSegmentGeometry* seg = currentSegment();
    if (!seg || seg->indeterminatePath.isEmpty() || !m_resources.progressFill.isActive())
        return;
    m_resources.progressFill.paint(painter, seg->indeterminatePath, seg->indeterminateRect);
}

void ProgressBarPaintContext::paintDefaultStatusBadge(const QRectF& circleRect) const {
    if (circleRect.isEmpty())
        return;
    if (m_resources.progressFill.isActive()) {
        m_resources.progressFill.paint(painter, circleRect, 0.0, true);
    } else if (option.statusColor.isValid()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(option.statusColor);
        painter.drawEllipse(circleRect);
    }
}

QMarginsF ProgressBarRenderer::contentInsets(const ProgressBarLayoutOption&) const {
    return {};
}

void ProgressBarRenderer::drawTrack(const ProgressBarPaintContext& ctx) const {
    ctx.paintDefaultTrackFill();
}

void ProgressBarRenderer::drawTrackBorder(const ProgressBarPaintContext& ctx) const {
    const ProgressBarSegmentGeometry* seg = ctx.currentSegment();
    if (!seg || seg->borderPen.style() == Qt::NoPen || seg->borderPen.widthF() <= 0.0)
        return;
    ctx.painter.setPen(seg->borderPen);
    ctx.painter.setBrush(Qt::NoBrush);
    ctx.painter.drawPath(seg->trackPath);
}

void ProgressBarRenderer::drawBuffer(const ProgressBarPaintContext& ctx) const {
    ctx.paintDefaultBufferFill();
}

void ProgressBarRenderer::drawFill(const ProgressBarPaintContext& ctx) const {
    ctx.paintDefaultProgressFill();
}

void ProgressBarRenderer::drawMotionOverlay(const ProgressBarPaintContext& ctx) const {
    const ProgressBarSegmentGeometry* seg = ctx.currentSegment();
    if (!seg || seg->fillRect.width() <= 0.0 || seg->fillRect.height() <= 0.0 || seg->fillPath.isEmpty())
        return;

    const QColor highlight = ctx.option.motionHighlightColor;
    if (!highlight.isValid() || highlight.alpha() <= 0)
        return;

    ctx.painter.setClipPath(seg->fillPath, Qt::IntersectClip);
    ctx.painter.setPen(Qt::NoPen);

    if (ctx.option.motionEffect == ProgressBarMotionEffect::Shimmer)
        drawShimmerOverlay(ctx.painter, ctx.option, seg->fillRect, highlight);
    else if (ctx.option.motionEffect == ProgressBarMotionEffect::Stripes)
        drawStripesOverlay(ctx.painter, ctx.option, seg->fillRect, highlight);
}

void ProgressBarRenderer::drawIndeterminate(const ProgressBarPaintContext& ctx) const {
    ctx.paintDefaultIndeterminateFill();
}

void ProgressBarRenderer::drawStatusIcon(const ProgressBarPaintContext& ctx) const {
    if (ctx.option.status == ProgressBarStatus::Normal || ctx.geometry.iconRect.isEmpty())
        return;

    if (!ctx.option.statusIcon.isNull()) {
        const QColor tint = ctx.option.iconHint ? ctx.option.statusColor : QColor();
        IconPainter::draw(ctx.painter, ctx.geometry.iconRect, ctx.option.statusIcon, tint,
                          ctx.option.enabled ? QIcon::Normal : QIcon::Disabled);
        return;
    }

    const qreal side = qMin(ctx.geometry.iconRect.width(), ctx.geometry.iconRect.height());
    const QRectF circle(ctx.geometry.iconRect.center().x() - side / 2.0,
                        ctx.geometry.iconRect.center().y() - side / 2.0,
                        side, side);
    ctx.paintDefaultStatusBadge(circle);

    QPen glyphPen(QColor(Qt::white), qMax(1.4, side * 0.12), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    ctx.painter.setPen(glyphPen);
    ctx.painter.setBrush(Qt::NoBrush);

    const QPointF c = circle.center();
    const qreal r = side * 0.28;
    if (ctx.option.status == ProgressBarStatus::Success) {
        QPainterPath check;
        check.moveTo(c.x() - r * 0.95, c.y() + r * 0.05);
        check.lineTo(c.x() - r * 0.2, c.y() + r * 0.8);
        check.lineTo(c.x() + r * 1.0, c.y() - r * 0.65);
        ctx.painter.drawPath(check);
    } else if (ctx.option.status == ProgressBarStatus::Error) {
        const qreal dxy = r * 0.75;
        ctx.painter.drawLine(QPointF(c.x() - dxy, c.y() - dxy), QPointF(c.x() + dxy, c.y() + dxy));
        ctx.painter.drawLine(QPointF(c.x() + dxy, c.y() - dxy), QPointF(c.x() - dxy, c.y() + dxy));
    } else if (ctx.option.status == ProgressBarStatus::Warning) {
        ctx.painter.drawLine(QPointF(c.x(), c.y() - r * 0.85), QPointF(c.x(), c.y() + r * 0.2));
        ctx.painter.setPen(Qt::NoPen);
        ctx.painter.setBrush(Qt::white);
        const qreal dotR = qMax(1.0, side * 0.075);
        ctx.painter.drawEllipse(QPointF(c.x(), c.y() + r * 0.78), dotR, dotR);
    }
}

void ProgressBarRenderer::drawText(const ProgressBarPaintContext& ctx) const {
    if (ctx.option.displayText.isEmpty())
        return;

    ctx.painter.setFont(ctx.option.font);
    if (ctx.option.textPlacement == ProgressBarTextPlacement::Outside) {
        if (!ctx.geometry.infoRect.isEmpty()) {
            ctx.painter.setPen(ctx.option.textColor);
            const Qt::Alignment align = ctx.option.orientation == Qt::Horizontal
                ? (Qt::AlignLeft | Qt::AlignVCenter)
                : Qt::AlignCenter;
            ctx.painter.drawText(ctx.geometry.infoRect, align, ctx.option.displayText);
        }
        return;
    }

    if (ctx.option.textPlacement == ProgressBarTextPlacement::InsideFollow
        && ctx.option.orientation == Qt::Horizontal) {
        drawInsideFollowText(ctx.painter, ctx.option, ctx.geometry);
        return;
    }

    drawInsideCenteredText(ctx.painter, ctx.option, ctx.geometry);
}

void ProgressBarRenderer::drawOverlay(const ProgressBarPaintContext&) const {
}

} // namespace animatedwidgets
