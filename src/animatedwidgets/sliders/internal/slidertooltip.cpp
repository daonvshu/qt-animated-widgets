#include "animatedwidgets/sliders/internal/slidertooltip.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QFontMetrics>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QScreen>
#include <QtMath>

namespace animatedwidgets {

SliderTooltipPopup::SliderTooltipPopup(QWidget* owner)
    : QWidget(owner, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFocusPolicy(Qt::NoFocus);
}

SliderTooltipPopup::ResolvedSide SliderTooltipPopup::resolveSide(SliderTooltipPlacement placement, Qt::Orientation orientation) const {
    switch (placement) {
        case SliderTooltipPlacement::Top:
            return ResolvedSide::Top;
        case SliderTooltipPlacement::Bottom:
            return ResolvedSide::Bottom;
        case SliderTooltipPlacement::Left:
            return ResolvedSide::Left;
        case SliderTooltipPlacement::Right:
            return ResolvedSide::Right;
        case SliderTooltipPlacement::Auto:
            return orientation == Qt::Horizontal ? ResolvedSide::Top : ResolvedSide::Right;
    }
    return ResolvedSide::Top;
}

QPoint SliderTooltipPopup::computeBubbleOrigin(const QPoint& globalAnchor, const QSizeF& handleSize, const QSize& bubbleSize,
                                               ResolvedSide side, int offset, int arrowSize) const {
    const int halfW = qRound(handleSize.width() / 2.0);
    const int halfH = qRound(handleSize.height() / 2.0);
    const int gap = qMax(0, offset) + qMax(0, arrowSize);

    switch (side) {
        case ResolvedSide::Top:
            return QPoint(globalAnchor.x() - bubbleSize.width() / 2, globalAnchor.y() - halfH - gap - bubbleSize.height());
        case ResolvedSide::Bottom:
            return QPoint(globalAnchor.x() - bubbleSize.width() / 2, globalAnchor.y() + halfH + gap);
        case ResolvedSide::Left:
            return QPoint(globalAnchor.x() - halfW - gap - bubbleSize.width(), globalAnchor.y() - bubbleSize.height() / 2);
        case ResolvedSide::Right:
            return QPoint(globalAnchor.x() + halfW + gap, globalAnchor.y() - bubbleSize.height() / 2);
    }
    return globalAnchor;
}

void SliderTooltipPopup::showForAnchor(QWidget* owner, const QPoint& globalAnchor, const QSizeF& handleSize,
                                       Qt::Orientation orientation, const QString& text, const SliderTooltipStyle& style) {
    if (!owner || !owner->isVisible() || text.isEmpty() || style.trigger == SliderTooltipTrigger::Never) {
        hideTooltip();
        return;
    }

    m_text = text;
    m_style = style;

    const QFont effectiveFont = style.hasCustomFont ? style.font : owner->font();
    setFont(effectiveFont);
    const QFontMetrics metrics(effectiveFont);
    const QSize textSize = metrics.size(Qt::TextSingleLine, text);
    const QSize bubbleSize(textSize.width() + style.padding.left() + style.padding.right() + 2 * qMax(0, style.borderWidth) + 2,
                           textSize.height() + style.padding.top() + style.padding.bottom() + 2 * qMax(0, style.borderWidth));

    const int arrow = qMax(0, style.arrowSize);
    const int shadowPad = (style.shadowColor.isValid() && style.shadowColor.alpha() > 0) ? qMax(0, style.shadowRadius) : 0;

    QScreen* screen = QGuiApplication::screenAt(globalAnchor);
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const QRect avail = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    ResolvedSide side = resolveSide(style.placement, orientation);
    QPoint bubblePos = computeBubbleOrigin(globalAnchor, handleSize, bubbleSize, side, style.offset, arrow);

    // Flip to opposite side if the preferred side overflows the available screen area.
    if (side == ResolvedSide::Top && bubblePos.y() < avail.top()) {
        side = ResolvedSide::Bottom;
        bubblePos = computeBubbleOrigin(globalAnchor, handleSize, bubbleSize, side, style.offset, arrow);
    } else if (side == ResolvedSide::Bottom && bubblePos.y() + bubbleSize.height() > avail.bottom()) {
        side = ResolvedSide::Top;
        bubblePos = computeBubbleOrigin(globalAnchor, handleSize, bubbleSize, side, style.offset, arrow);
    } else if (side == ResolvedSide::Left && bubblePos.x() < avail.left()) {
        side = ResolvedSide::Right;
        bubblePos = computeBubbleOrigin(globalAnchor, handleSize, bubbleSize, side, style.offset, arrow);
    } else if (side == ResolvedSide::Right && bubblePos.x() + bubbleSize.width() > avail.right()) {
        side = ResolvedSide::Left;
        bubblePos = computeBubbleOrigin(globalAnchor, handleSize, bubbleSize, side, style.offset, arrow);
    }

    const int maxX = qMax(avail.left(), avail.right() - bubbleSize.width() + 1);
    const int maxY = qMax(avail.top(), avail.bottom() - bubbleSize.height() + 1);
    bubblePos.setX(qBound(avail.left(), bubblePos.x(), maxX));
    bubblePos.setY(qBound(avail.top(), bubblePos.y(), maxY));

    const int marginLeft = shadowPad + (side == ResolvedSide::Right ? arrow : 0);
    const int marginRight = shadowPad + (side == ResolvedSide::Left ? arrow : 0);
    const int marginTop = shadowPad + (side == ResolvedSide::Bottom ? arrow : 0);
    const int marginBottom = shadowPad + (side == ResolvedSide::Top ? arrow : 0);

    const QSize totalSize(bubbleSize.width() + marginLeft + marginRight,
                          bubbleSize.height() + marginTop + marginBottom);
    const QPoint windowPos(bubblePos.x() - marginLeft, bubblePos.y() - marginTop);

    m_side = side;
    m_bubbleRect = QRectF(marginLeft, marginTop, bubbleSize.width(), bubbleSize.height());

    const qreal cornerClamp = qMin(qreal(qMax(0, style.cornerRadius)), qMin(m_bubbleRect.width(), m_bubbleRect.height()) / 2.0) + arrow;
    if (side == ResolvedSide::Top || side == ResolvedSide::Bottom) {
        const qreal localAnchorX = globalAnchor.x() - windowPos.x();
        const qreal low = qMin(m_bubbleRect.center().x(), m_bubbleRect.left() + cornerClamp);
        const qreal high = qMax(m_bubbleRect.center().x(), m_bubbleRect.right() - cornerClamp);
        m_arrowOffset = qBound(low, localAnchorX, high);
    } else {
        const qreal localAnchorY = globalAnchor.y() - windowPos.y();
        const qreal low = qMin(m_bubbleRect.center().y(), m_bubbleRect.top() + cornerClamp);
        const qreal high = qMax(m_bubbleRect.center().y(), m_bubbleRect.bottom() - cornerClamp);
        m_arrowOffset = qBound(low, localAnchorY, high);
    }

    setGeometry(QRect(windowPos, totalSize));
    if (!isVisible())
        show();
    raise();
    update();
}

void SliderTooltipPopup::hideTooltip() {
    if (isVisible())
        hide();
}

void SliderTooltipPopup::paintEvent(QPaintEvent*) {
    if (m_bubbleRect.isEmpty() || m_text.isEmpty())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal radius = qMin(qreal(qMax(0, m_style.cornerRadius)), qMin(m_bubbleRect.width(), m_bubbleRect.height()) / 2.0);
    const qreal arrow = qMax(0, m_style.arrowSize);

    if (m_style.shadowColor.isValid() && m_style.shadowColor.alpha() > 0 && m_style.shadowRadius > 0) {
        const int layers = qBound(1, m_style.shadowRadius / 2, 5);
        for (int i = layers; i >= 1; --i) {
            const qreal spread = qreal(i) * (qreal(m_style.shadowRadius) / layers) * 0.65;
            const QRectF shadowRect = m_bubbleRect.adjusted(-spread, -spread + 1.0, spread, spread + 1.0);
            QColor layerColor = m_style.shadowColor;
            layerColor.setAlpha(qRound(m_style.shadowColor.alpha() * (1.0 - qreal(i - 1) / (layers + 1)) / layers * 1.2));
            painter.setPen(Qt::NoPen);
            painter.setBrush(layerColor);
            painter.drawRoundedRect(shadowRect, radius + spread * 0.4, radius + spread * 0.4);
        }
    }

    QPainterPath bubblePath;
    bubblePath.addRoundedRect(m_bubbleRect, radius, radius);

    if (arrow > 0.0) {
        QPolygonF tri;
        switch (m_side) {
            case ResolvedSide::Top:
                tri << QPointF(m_arrowOffset - arrow, m_bubbleRect.bottom() - 0.5)
                    << QPointF(m_arrowOffset + arrow, m_bubbleRect.bottom() - 0.5)
                    << QPointF(m_arrowOffset, m_bubbleRect.bottom() + arrow);
                break;
            case ResolvedSide::Bottom:
                tri << QPointF(m_arrowOffset - arrow, m_bubbleRect.top() + 0.5)
                    << QPointF(m_arrowOffset + arrow, m_bubbleRect.top() + 0.5)
                    << QPointF(m_arrowOffset, m_bubbleRect.top() - arrow);
                break;
            case ResolvedSide::Left:
                tri << QPointF(m_bubbleRect.right() - 0.5, m_arrowOffset - arrow)
                    << QPointF(m_bubbleRect.right() - 0.5, m_arrowOffset + arrow)
                    << QPointF(m_bubbleRect.right() + arrow, m_arrowOffset);
                break;
            case ResolvedSide::Right:
                tri << QPointF(m_bubbleRect.left() + 0.5, m_arrowOffset - arrow)
                    << QPointF(m_bubbleRect.left() + 0.5, m_arrowOffset + arrow)
                    << QPointF(m_bubbleRect.left() - arrow, m_arrowOffset);
                break;
        }
        QPainterPath arrowPath;
        arrowPath.addPolygon(tri);
        bubblePath = bubblePath.united(arrowPath);
    }

    const SurfaceFill bgFill = m_style.resolvedBackgroundFill();
    if (!bgFill.isEmpty())
        SurfaceFillPainter::paint(painter, bubblePath, bubblePath.boundingRect(), bgFill);

    if (m_style.borderWidth > 0 && m_style.borderColor.isValid() && m_style.borderColor.alpha() > 0) {
        QPen borderPen(m_style.borderColor, m_style.borderWidth);
        borderPen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(borderPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(bubblePath);
    }

    const QRectF textRect = m_bubbleRect.adjusted(m_style.padding.left(), m_style.padding.top(),
                                                  -m_style.padding.right(), -m_style.padding.bottom());
    painter.setFont(font());
    painter.setPen(m_style.textColor);
    painter.drawText(textRect, Qt::AlignCenter, m_text);
}

} // namespace animatedwidgets
