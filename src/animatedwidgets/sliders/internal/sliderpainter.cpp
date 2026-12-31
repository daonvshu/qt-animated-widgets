#include "animatedwidgets/sliders/internal/sliderpainter.h"
#include "animatedwidgets/sliders/internal/slidermath.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace animatedwidgets {
namespace {

struct LayoutMetrics {
    qreal visualRadius = 0.0;
    qreal handleRadius = 0.0;
    qreal railThickness = 4.0;
    qreal markBaseOffset = 0.0;
    qreal trackAreaExtent = 0.0;
    qreal tickAbove = 0.0;
    qreal tickBelow = 0.0;
    bool labelsVisible = false;
    bool hasStartIcon = false;
    bool hasEndIcon = false;
    bool hasMinText = false;
    bool hasMaxText = false;
    qreal decoSpacing = 0.0;
    qreal iconTextGap = 0.0;
    QSizeF iconSize;
    QSizeF minTextSize;
    QSizeF maxTextSize;
    QFont markFont;
};

LayoutMetrics computeLayoutMetrics(const SliderLayoutOptions& options, qreal visualRadius, qreal handleRadius, bool labelsVisible) {
    const SliderAppearance& style = *options.style;
    LayoutMetrics m;
    m.visualRadius = visualRadius;
    m.handleRadius = handleRadius;
    m.railThickness = qMax(1, style.rail.thickness);
    const qreal trackThickness = qMax(1, style.track.thickness);
    const qreal maxBarThickness = qMax(m.railThickness, trackThickness);
    const qreal dotExtent = qreal(qMax(0, style.mark.dotSize));
    m.markBaseOffset = qMax(qMax(maxBarThickness, dotExtent) / 2.0, visualRadius);
    m.trackAreaExtent = qMax(qMax(handleRadius * 2.0, maxBarThickness + 2.0), dotExtent + 2.0);
    m.tickAbove = qreal(qMax(0, options.tickAboveExtent));
    m.tickBelow = qreal(qMax(0, options.tickBelowExtent));
    m.labelsVisible = labelsVisible;

    const QFontMetricsF baseMetrics(options.widgetFont);
    m.markFont = style.mark.hasCustomLabelFont ? style.mark.labelFont : options.widgetFont;
    m.hasStartIcon = !style.decoration.startIcon.isNull();
    m.hasEndIcon = !style.decoration.endIcon.isNull();
    m.hasMinText = !style.decoration.minimumText.isEmpty();
    m.hasMaxText = !style.decoration.maximumText.isEmpty();
    m.decoSpacing = qMax(0, style.decoration.spacing);
    m.iconTextGap = qMax(0, style.decoration.iconTextSpacing);
    m.iconSize = QSizeF(qMax(1, style.decoration.iconSize.width()), qMax(1, style.decoration.iconSize.height()));
    m.minTextSize = m.hasMinText ? QSizeF(baseMetrics.horizontalAdvance(style.decoration.minimumText) + 2.0, baseMetrics.height()) : QSizeF();
    m.maxTextSize = m.hasMaxText ? QSizeF(baseMetrics.horizontalAdvance(style.decoration.maximumText) + 2.0, baseMetrics.height()) : QSizeF();
    return m;
}

qreal horizontalMarkHeight(const QVector<SliderMark>& sortedMarks, const QFont& markFont, int labelSpacing) {
    qreal height = QFontMetricsF(markFont).height();
    for (const SliderMark& mark : sortedMarks) {
        if (mark.hasCustomFont && !mark.label.isEmpty())
            height = qMax(height, QFontMetricsF(mark.font).height());
    }
    return height + qMax(0, labelSpacing);
}

qreal verticalMarkWidth(const QVector<SliderMark>& sortedMarks, const QFont& markFont, int labelSpacing) {
    qreal width = 0.0;
    for (const SliderMark& mark : sortedMarks) {
        if (mark.label.isEmpty())
            continue;
        const QFontMetricsF metrics(mark.hasCustomFont ? mark.font : markFont);
        width = qMax(width, metrics.horizontalAdvance(mark.label) + 4.0);
    }
    return width + qMax(0, labelSpacing);
}

void computeHorizontalLayout(const SliderLayoutOptions& options, const LayoutMetrics& m, SliderLayout& layout) {
    const SliderAppearance& style = *options.style;
    const qreal markHeight = m.labelsVisible ? horizontalMarkHeight(options.marks(), m.markFont, style.mark.labelSpacing) : 0.0;
    const qreal aboveCenter = qMax(m.trackAreaExtent / 2.0, m.tickAbove > 0.0 ? (m.markBaseOffset + m.tickAbove) : 0.0);
    const qreal belowContent = m.markBaseOffset + m.tickBelow + markHeight;
    const qreal belowCenter = (m.labelsVisible || m.tickBelow > 0.0) ? qMax(m.trackAreaExtent / 2.0, belowContent) : (m.trackAreaExtent / 2.0);
    const qreal topOffset = qMax(0.0, (options.widgetRect.height() - (aboveCenter + belowCenter)) / 2.0);
    layout.crossCenter = options.widgetRect.top() + topOffset + aboveCenter;

    auto blockWidth = [&](bool hasIcon, const QSizeF& textSize) {
        qreal w = hasIcon ? m.iconSize.width() : 0.0;
        if (textSize.width() > 0.0)
            w += (hasIcon ? m.iconTextGap : 0.0) + textSize.width();
        return w;
    };

    const qreal startBlockW = blockWidth(m.hasStartIcon, m.minTextSize);
    const qreal endBlockW = blockWidth(m.hasEndIcon, m.maxTextSize);
    const qreal leftBlockW = options.reverse ? endBlockW : startBlockW;
    const qreal rightBlockW = options.reverse ? startBlockW : endBlockW;

    qreal leftEdge = options.widgetRect.left();
    qreal rightEdge = options.widgetRect.right() + 1.0;

    if (leftBlockW > 0.0) {
        qreal x = leftEdge;
        const bool showStart = !options.reverse;
        const bool hasIcon = showStart ? m.hasStartIcon : m.hasEndIcon;
        const bool hasText = showStart ? m.hasMinText : m.hasMaxText;
        const QSizeF& textSize = showStart ? m.minTextSize : m.maxTextSize;
        QRectF& iconRect = showStart ? layout.startIconRect : layout.endIconRect;
        QRectF& textRect = showStart ? layout.minTextRect : layout.maxTextRect;
        if (hasIcon) {
            iconRect = QRectF(x, layout.crossCenter - m.iconSize.height() / 2.0, m.iconSize.width(), m.iconSize.height());
            x += m.iconSize.width() + (hasText ? m.iconTextGap : 0.0);
        }
        if (hasText)
            textRect = QRectF(x, layout.crossCenter - textSize.height() / 2.0, textSize.width(), textSize.height());
        leftEdge += leftBlockW + m.decoSpacing;
    }

    if (rightBlockW > 0.0) {
        qreal x = rightEdge - rightBlockW;
        const bool showEnd = !options.reverse;
        const bool hasIcon = showEnd ? m.hasEndIcon : m.hasStartIcon;
        const bool hasText = showEnd ? m.hasMaxText : m.hasMinText;
        const QSizeF& textSize = showEnd ? m.maxTextSize : m.minTextSize;
        QRectF& iconRect = showEnd ? layout.endIconRect : layout.startIconRect;
        QRectF& textRect = showEnd ? layout.maxTextRect : layout.minTextRect;
        if (hasText) {
            textRect = QRectF(x, layout.crossCenter - textSize.height() / 2.0, textSize.width(), textSize.height());
            x += textSize.width() + (hasIcon ? m.iconTextGap : 0.0);
        }
        if (hasIcon)
            iconRect = QRectF(x, layout.crossCenter - m.iconSize.height() / 2.0, m.iconSize.width(), m.iconSize.height());
        rightEdge -= rightBlockW + m.decoSpacing;
    }

    layout.grooveStart = leftEdge + (leftBlockW > 0.0 ? m.visualRadius : m.handleRadius);
    layout.grooveEnd = rightEdge - (rightBlockW > 0.0 ? m.visualRadius : m.handleRadius);
    if (layout.grooveEnd < layout.grooveStart) {
        const qreal mid = (leftEdge + rightEdge) / 2.0;
        layout.grooveStart = mid;
        layout.grooveEnd = mid;
    }

    layout.grooveRect = QRectF(layout.grooveStart, layout.crossCenter - m.trackAreaExtent / 2.0,
                               layout.grooveEnd - layout.grooveStart, m.trackAreaExtent);
    layout.railRect = QRectF(layout.grooveStart, layout.crossCenter - m.railThickness / 2.0,
                             layout.grooveEnd - layout.grooveStart, m.railThickness);
    if (m.labelsVisible) {
        const qreal marksTop = layout.crossCenter + m.markBaseOffset + m.tickBelow + qMax(0, style.mark.labelSpacing);
        layout.marksRect = QRectF(options.widgetRect.left(), marksTop, options.widgetRect.width(),
                                  qMax(0.0, options.widgetRect.bottom() + 1.0 - marksTop));
    }
}

void computeVerticalLayout(const SliderLayoutOptions& options, const LayoutMetrics& m, SliderLayout& layout) {
    const SliderAppearance& style = *options.style;
    const qreal markWidth = m.labelsVisible ? verticalMarkWidth(options.marks(), m.markFont, style.mark.labelSpacing) : 0.0;
    const qreal leftOfCenter = qMax(m.trackAreaExtent / 2.0, m.tickAbove > 0.0 ? (m.markBaseOffset + m.tickAbove) : 0.0);
    const qreal rightContent = m.markBaseOffset + m.tickBelow + markWidth;
    const qreal rightOfCenter = (m.labelsVisible || m.tickBelow > 0.0) ? qMax(m.trackAreaExtent / 2.0, rightContent) : (m.trackAreaExtent / 2.0);
    const qreal leftOffset = qMax(0.0, (options.widgetRect.width() - (leftOfCenter + rightOfCenter)) / 2.0);
    layout.crossCenter = options.widgetRect.left() + leftOffset + leftOfCenter;

    auto blockHeight = [&](bool hasIcon, const QSizeF& textSize) {
        qreal h = hasIcon ? m.iconSize.height() : 0.0;
        if (textSize.height() > 0.0)
            h += (hasIcon ? m.iconTextGap : 0.0) + textSize.height();
        return h;
    };

    const qreal startBlockH = blockHeight(m.hasStartIcon, m.minTextSize);
    const qreal endBlockH = blockHeight(m.hasEndIcon, m.maxTextSize);
    // Normal vertical: max at top, min at bottom. Reverse vertical: min at top, max at bottom.
    const qreal topBlockH = options.reverse ? startBlockH : endBlockH;
    const qreal bottomBlockH = options.reverse ? endBlockH : startBlockH;

    qreal topEdge = options.widgetRect.top();
    qreal bottomEdge = options.widgetRect.bottom() + 1.0;

    if (topBlockH > 0.0) {
        qreal y = topEdge;
        const bool showEnd = !options.reverse;
        const bool hasIcon = showEnd ? m.hasEndIcon : m.hasStartIcon;
        const bool hasText = showEnd ? m.hasMaxText : m.hasMinText;
        const QSizeF& textSize = showEnd ? m.maxTextSize : m.minTextSize;
        QRectF& iconRect = showEnd ? layout.endIconRect : layout.startIconRect;
        QRectF& textRect = showEnd ? layout.maxTextRect : layout.minTextRect;
        if (hasIcon) {
            iconRect = QRectF(layout.crossCenter - m.iconSize.width() / 2.0, y, m.iconSize.width(), m.iconSize.height());
            y += m.iconSize.height() + (hasText ? m.iconTextGap : 0.0);
        }
        if (hasText)
            textRect = QRectF(layout.crossCenter - textSize.width() / 2.0, y, textSize.width(), textSize.height());
        topEdge += topBlockH + m.decoSpacing;
    }

    if (bottomBlockH > 0.0) {
        qreal y = bottomEdge - bottomBlockH;
        const bool showStart = !options.reverse;
        const bool hasIcon = showStart ? m.hasStartIcon : m.hasEndIcon;
        const bool hasText = showStart ? m.hasMinText : m.hasMaxText;
        const QSizeF& textSize = showStart ? m.minTextSize : m.maxTextSize;
        QRectF& iconRect = showStart ? layout.startIconRect : layout.endIconRect;
        QRectF& textRect = showStart ? layout.minTextRect : layout.maxTextRect;
        if (hasText) {
            textRect = QRectF(layout.crossCenter - textSize.width() / 2.0, y, textSize.width(), textSize.height());
            y += textSize.height() + (hasIcon ? m.iconTextGap : 0.0);
        }
        if (hasIcon)
            iconRect = QRectF(layout.crossCenter - m.iconSize.width() / 2.0, y, m.iconSize.width(), m.iconSize.height());
        bottomEdge -= bottomBlockH + m.decoSpacing;
    }

    layout.grooveStart = topEdge + (topBlockH > 0.0 ? m.visualRadius : m.handleRadius);
    layout.grooveEnd = bottomEdge - (bottomBlockH > 0.0 ? m.visualRadius : m.handleRadius);
    if (layout.grooveEnd < layout.grooveStart) {
        const qreal mid = (topEdge + bottomEdge) / 2.0;
        layout.grooveStart = mid;
        layout.grooveEnd = mid;
    }

    layout.grooveRect = QRectF(layout.crossCenter - m.trackAreaExtent / 2.0, layout.grooveStart,
                               m.trackAreaExtent, layout.grooveEnd - layout.grooveStart);
    layout.railRect = QRectF(layout.crossCenter - m.railThickness / 2.0, layout.grooveStart,
                             m.railThickness, layout.grooveEnd - layout.grooveStart);
    if (m.labelsVisible) {
        const qreal marksLeft = layout.crossCenter + m.markBaseOffset + m.tickBelow + qMax(0, style.mark.labelSpacing);
        layout.marksRect = QRectF(marksLeft, options.widgetRect.top(),
                                  qMax(0.0, options.widgetRect.right() + 1.0 - marksLeft), options.widgetRect.height());
    }
}

void drawMarkDot(QPainter& painter, const SliderDrawContext& context, const SliderMarkPaintOptions& options,
                 int val, const QColor& customNormal, const QColor& customActive) {
    const SliderLayout& layout = *context.layout;
    const SliderAppearance& style = *context.style;
    const qreal dotSize = qMax(2, style.mark.dotSize);
    const qreal coord = SliderMath::valueToCoordinate(double(val), context.range, context.axis);
    const QRectF dotRect = SliderPainter::handleRectAt(layout, context.axis.orientation, coord, dotSize);

    bool active = false;
    constexpr double eps = 1e-6;
    for (const auto& range : options.ranges()) {
        if (double(val) >= qMin(range.first, range.second) - eps && double(val) <= qMax(range.first, range.second) + eps) {
            active = true;
            break;
        }
    }

    const QColor fill = context.enabled ? (active ? style.mark.dotActive : style.mark.dotNormal) : style.mark.dotDisabled;
    QColor border = context.enabled ? (active ? style.mark.dotBorderActive : style.mark.dotBorderNormal) : style.mark.dotBorderDisabled;
    if (context.enabled) {
        if (active && customActive.isValid())
            border = customActive;
        else if (!active && customNormal.isValid())
            border = customNormal;
    }

    const qreal borderWidth = (style.mark.dotBorderWidth > 0 && border.isValid() && border.alpha() > 0)
        ? qreal(style.mark.dotBorderWidth)
        : 0.0;
    const qreal halfStroke = qMin(borderWidth / 2.0, qMin(dotRect.width(), dotRect.height()) / 2.0);
    const QRectF bodyRect = borderWidth > 0.0 ? dotRect.adjusted(halfStroke, halfStroke, -halfStroke, -halfStroke) : dotRect;

    painter.setBrush(fill);
    if (borderWidth > 0.0)
        painter.setPen(QPen(border, borderWidth, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    else
        painter.setPen(Qt::NoPen);
    painter.drawEllipse(bodyRect);
}

QColor resolveMarkLabelColor(const SliderMark& mark, const SliderMarkStyle& style, bool active, bool enabled) {
    if (!enabled)
        return style.disabledLabelColor;
    if (active) {
        if (mark.activeLabelColor.isValid())
            return mark.activeLabelColor;
        if (mark.activeColor.isValid())
            return mark.activeColor;
        return style.activeLabelColor;
    }
    if (mark.labelColor.isValid())
        return mark.labelColor;
    if (mark.color.isValid())
        return mark.color;
    return style.labelColor;
}

void drawMarkLabels(QPainter& painter, const SliderDrawContext& context, const SliderMarkPaintOptions& options) {
    const SliderLayout& layout = *context.layout;
    const SliderAppearance& style = *context.style;
    const QVector<SliderMark>& sortedMarks = options.marks();
    if (sortedMarks.isEmpty() || layout.marksRect.isEmpty())
        return;

    struct VisualMark {
        const SliderMark* mark = nullptr;
        qreal coord = 0.0;
    };

    // Sort labels visually along the drawing axis so collision suppression works in reverse mode too.
    QVector<VisualMark> visual;
    visual.reserve(sortedMarks.size());
    for (const SliderMark& mark : sortedMarks) {
        if (mark.label.isEmpty())
            continue;
        visual.append({&mark, SliderMath::valueToCoordinate(double(mark.value), context.range, context.axis)});
    }
    std::sort(visual.begin(), visual.end(), [](const VisualMark& a, const VisualMark& b) {
        return a.coord < b.coord;
    });

    const QFont baseMarkFont = style.mark.hasCustomLabelFont ? style.mark.labelFont : context.widgetFont;
    qreal lastLabelEnd = -1e9;
    bool hasLastLabel = false;
    constexpr double eps = 1e-6;

    for (const VisualMark& item : visual) {
        const SliderMark& mark = *item.mark;
        const QFont font = mark.hasCustomFont ? mark.font : baseMarkFont;
        const QFontMetricsF metrics(font);
        const qreal textW = metrics.horizontalAdvance(mark.label) + 2.0;
        const qreal textH = metrics.height();

        bool active = false;
        for (const auto& range : options.ranges()) {
            if (double(mark.value) >= qMin(range.first, range.second) - eps
                && double(mark.value) <= qMax(range.first, range.second) + eps) {
                active = true;
                break;
            }
        }
        const QColor color = resolveMarkLabelColor(mark, style.mark, active, context.enabled);

        if (context.axis.orientation == Qt::Horizontal) {
            const qreal maxLeft = qMax(qreal(context.widgetRect.left()), qreal(context.widgetRect.right() + 1) - textW);
            const qreal left = qBound(qreal(context.widgetRect.left()), item.coord - textW / 2.0, maxLeft);
            if (hasLastLabel && left < lastLabelEnd + 4.0)
                continue;
            lastLabelEnd = left + textW;
            hasLastLabel = true;

            painter.setFont(font);
            painter.setPen(color);
            const QRectF textRect(left, layout.marksRect.top(), textW, qMax(textH, layout.marksRect.height()));
            painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, mark.label);
        } else {
            const qreal maxTop = qMax(qreal(context.widgetRect.top()), qreal(context.widgetRect.bottom() + 1) - textH);
            const qreal top = qBound(qreal(context.widgetRect.top()), item.coord - textH / 2.0, maxTop);
            if (hasLastLabel && top < lastLabelEnd + 2.0)
                continue;
            lastLabelEnd = top + textH;
            hasLastLabel = true;

            painter.setFont(font);
            painter.setPen(color);
            const QRectF textRect(layout.marksRect.left(), top, qMax(textW, layout.marksRect.width()), textH);
            painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, mark.label);
        }
    }
}

} // namespace

bool SliderPainter::hasMarkLabels(const QVector<SliderMark>& sortedMarks) {
    for (const SliderMark& mark : sortedMarks) {
        if (!mark.label.isEmpty())
            return true;
    }
    return false;
}

bool SliderPainter::isValueInActiveRanges(double value, const QVector<QPair<double, double>>& activeRanges) {
    constexpr double eps = 1e-6;
    for (const auto& range : activeRanges) {
        const double low = qMin(range.first, range.second) - eps;
        const double high = qMax(range.first, range.second) + eps;
        if (value >= low && value <= high)
            return true;
    }
    return false;
}

qreal SliderPainter::handleVisualRadius(const SliderAppearance& style) {
    const int maxHandle = qMax(qMax(style.handle.normalSize, style.handle.hoverSize), qMax(style.handle.pressedSize, 6));
    if (style.handle.shape == SliderHandleShape::None && !style.handle.icon.isNull()) {
        const qreal maxScale = style.handle.normalSize > 0 ? qreal(maxHandle) / qreal(style.handle.normalSize) : 1.0;
        const qreal iconMax = qMax(qreal(qMax(1, style.handle.iconSize.width())), qreal(qMax(1, style.handle.iconSize.height())));
        return (iconMax * maxScale) / 2.0;
    }
    return maxHandle / 2.0;
}

qreal SliderPainter::effectiveHandleRadius(const SliderAppearance& style) {
    const qreal visualRadius = handleVisualRadius(style);
    if (style.handle.shape == SliderHandleShape::None)
        return visualRadius + 1.0;
    const qreal focusHalo = qreal(qMax(0, style.handle.focusRingWidth));
    return visualRadius + focusHalo + 1.0;
}

SliderLayout SliderPainter::computeLayout(const SliderLayoutOptions& options) {
    SliderLayout layout;
    if (options.widgetRect.isEmpty() || !options.style)
        return layout;

    const SliderAppearance& style = *options.style;
    const LayoutMetrics m = computeLayoutMetrics(options, handleVisualRadius(style), effectiveHandleRadius(style),
                                                 hasMarkLabels(options.marks()));
    layout.handleRadius = m.handleRadius;
    layout.tickBaseOffset = m.markBaseOffset;
    layout.trackAreaExtent = m.trackAreaExtent;

    if (options.orientation == Qt::Horizontal)
        computeHorizontalLayout(options, m, layout);
    else
        computeVerticalLayout(options, m, layout);
    return layout;
}

QSize SliderPainter::computeSizeHint(const SliderLayoutOptions& options) {
    if (!options.style)
        return QSize(180, 24);

    const SliderAppearance& style = *options.style;
    const LayoutMetrics m = computeLayoutMetrics(options, handleVisualRadius(style), effectiveHandleRadius(style),
                                                 hasMarkLabels(options.marks()));
    const QFontMetricsF baseMetrics(options.widgetFont);
    const int spacing = qMax(0, style.decoration.spacing);
    const int iconTextGap = qMax(0, style.decoration.iconTextSpacing);

    if (options.orientation == Qt::Horizontal) {
        int extraWidth = 0;
        if (m.hasStartIcon || m.hasMinText) {
            extraWidth += spacing;
            if (m.hasStartIcon)
                extraWidth += qMax(1, style.decoration.iconSize.width());
            if (m.hasMinText)
                extraWidth += (m.hasStartIcon ? iconTextGap : 0) + qCeil(baseMetrics.horizontalAdvance(style.decoration.minimumText)) + 2;
        }
        if (m.hasEndIcon || m.hasMaxText) {
            extraWidth += spacing;
            if (m.hasEndIcon)
                extraWidth += qMax(1, style.decoration.iconSize.width());
            if (m.hasMaxText)
                extraWidth += (m.hasEndIcon ? iconTextGap : 0) + qCeil(baseMetrics.horizontalAdvance(style.decoration.maximumText)) + 2;
        }

        const qreal markHeight = m.labelsVisible ? horizontalMarkHeight(options.marks(), m.markFont, style.mark.labelSpacing) : 0.0;
        const qreal decoCross = qMax(m.hasStartIcon || m.hasEndIcon ? qreal(style.decoration.iconSize.height()) : 0.0,
                                     m.hasMinText || m.hasMaxText ? baseMetrics.height() : 0.0);
        const qreal baseCross = qMax(m.trackAreaExtent, decoCross);
        const qreal aboveCenter = qMax(baseCross / 2.0, m.tickAbove > 0.0 ? (m.markBaseOffset + m.tickAbove) : 0.0);
        const qreal belowContent = m.markBaseOffset + m.tickBelow + markHeight;
        const qreal belowCenter = (m.labelsVisible || m.tickBelow > 0.0) ? qMax(baseCross / 2.0, belowContent) : (baseCross / 2.0);
        return QSize(180 + extraWidth, qCeil(aboveCenter + belowCenter) + 4);
    }

    int extraHeight = 0;
    if (m.hasStartIcon || m.hasMinText) {
        extraHeight += spacing;
        if (m.hasStartIcon)
            extraHeight += qMax(1, style.decoration.iconSize.height());
        if (m.hasMinText)
            extraHeight += (m.hasStartIcon ? iconTextGap : 0) + qCeil(baseMetrics.height());
    }
    if (m.hasEndIcon || m.hasMaxText) {
        extraHeight += spacing;
        if (m.hasEndIcon)
            extraHeight += qMax(1, style.decoration.iconSize.height());
        if (m.hasMaxText)
            extraHeight += (m.hasEndIcon ? iconTextGap : 0) + qCeil(baseMetrics.height());
    }

    const qreal markWidth = m.labelsVisible ? verticalMarkWidth(options.marks(), m.markFont, style.mark.labelSpacing) : 0.0;
    qreal decoCross = 0.0;
    if (m.hasStartIcon || m.hasEndIcon)
        decoCross = qMax(decoCross, qreal(style.decoration.iconSize.width()));
    if (m.hasMinText)
        decoCross = qMax(decoCross, baseMetrics.horizontalAdvance(style.decoration.minimumText) + 2.0);
    if (m.hasMaxText)
        decoCross = qMax(decoCross, baseMetrics.horizontalAdvance(style.decoration.maximumText) + 2.0);

    const qreal baseCross = qMax(m.trackAreaExtent, decoCross);
    const qreal leftOfCenter = qMax(baseCross / 2.0, m.tickAbove > 0.0 ? (m.markBaseOffset + m.tickAbove) : 0.0);
    const qreal rightContent = m.markBaseOffset + m.tickBelow + markWidth;
    const qreal rightOfCenter = (m.labelsVisible || m.tickBelow > 0.0) ? qMax(baseCross / 2.0, rightContent) : (baseCross / 2.0);
    return QSize(qCeil(leftOfCenter + rightOfCenter) + 4, 160 + extraHeight);
}

QSize SliderPainter::computeMinimumSizeHint(const SliderLayoutOptions& options) {
    const QSize hint = computeSizeHint(options);
    if (!options.style)
        return hint;
    const int minSpan = qCeil(effectiveHandleRadius(*options.style) * 2.0) + 32;
    if (options.orientation == Qt::Horizontal)
        return QSize(qMin(hint.width(), qMax(minSpan, hint.width() - 120)), hint.height());
    return QSize(hint.width(), qMin(hint.height(), qMax(minSpan, hint.height() - 100)));
}

QRectF SliderPainter::trackRectForRange(const SliderLayout& layout, Qt::Orientation orientation,
                                        qreal coordA, qreal coordB, int thickness) {
    const qreal safeThickness = qMax(1, thickness);
    const qreal low = qMin(coordA, coordB);
    const qreal span = qAbs(coordB - coordA);
    if (orientation == Qt::Horizontal)
        return QRectF(low, layout.crossCenter - safeThickness / 2.0, span, safeThickness);
    return QRectF(layout.crossCenter - safeThickness / 2.0, low, safeThickness, span);
}

QRectF SliderPainter::handleRectAt(const SliderLayout& layout, Qt::Orientation orientation, qreal coord, qreal size) {
    const qreal safeSize = qMax(qreal(2.0), size);
    if (orientation == Qt::Horizontal)
        return QRectF(coord - safeSize / 2.0, layout.crossCenter - safeSize / 2.0, safeSize, safeSize);
    return QRectF(layout.crossCenter - safeSize / 2.0, coord - safeSize / 2.0, safeSize, safeSize);
}

void SliderPainter::drawRail(QPainter& painter, const QRectF& railRect, SurfaceFillTransition& fillTransition, int cornerRadius) {
    if (railRect.isEmpty() || !fillTransition.isActive())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = qMin(qreal(qMax(0, cornerRadius)), qMin(railRect.width(), railRect.height()) / 2.0);
    fillTransition.paint(painter, railRect, radius, false);
    painter.restore();
}

void SliderPainter::drawTrack(QPainter& painter, const QRectF& trackRect, SurfaceFillTransition& fillTransition, int cornerRadius) {
    if (trackRect.width() <= 0.0 || trackRect.height() <= 0.0 || !fillTransition.isActive())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = qMin(qreal(qMax(0, cornerRadius)), qMin(trackRect.width(), trackRect.height()) / 2.0);
    fillTransition.paint(painter, trackRect, radius, false);
    painter.restore();
}

void SliderPainter::drawTrack(QPainter& painter, const QRectF& trackRect, const SurfaceFill& fill, int cornerRadius) {
    if (trackRect.width() <= 0.0 || trackRect.height() <= 0.0 || fill.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = qMin(qreal(qMax(0, cornerRadius)), qMin(trackRect.width(), trackRect.height()) / 2.0);
    SurfaceFillPainter::paint(painter, trackRect, fill, radius, false);
    painter.restore();
}

void SliderPainter::drawHandle(QPainter& painter, const SliderHandlePaintOptions& options) {
    if (options.rect.isEmpty() || !options.style)
        return;

    const SliderHandleStyle& style = *options.style;
    const QRectF& handleRect = options.rect;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (style.shape != SliderHandleShape::None) {
        if (options.focused && options.enabled && style.focusRingColor.isValid()
            && style.focusRingColor.alpha() > 0 && style.focusRingWidth > 0) {
            const qreal ring = qreal(style.focusRingWidth);
            const QRectF ringRect = handleRect.adjusted(-ring, -ring, ring, ring);
            painter.setPen(Qt::NoPen);
            painter.setBrush(style.focusRingColor);
            if (style.shape == SliderHandleShape::Circle) {
                painter.drawEllipse(ringRect);
            } else {
                const qreal ringR = style.shape == SliderHandleShape::RoundedRect
                    ? qMin(qreal(qMax(0, style.cornerRadius)) + ring, qMin(ringRect.width(), ringRect.height()) / 2.0)
                    : 0.0;
                painter.drawRoundedRect(ringRect, ringR, ringR);
            }
        }

        const qreal borderWidth = (style.borderWidth > 0 && options.borderColor.isValid() && options.borderColor.alpha() > 0)
            ? qreal(style.borderWidth)
            : 0.0;
        const qreal halfStroke = qMin(borderWidth / 2.0, qMin(handleRect.width(), handleRect.height()) / 2.0);
        const QRectF bodyRect = borderWidth > 0.0
            ? handleRect.adjusted(halfStroke, halfStroke, -halfStroke, -halfStroke)
            : handleRect;
        const bool isCircle = style.shape == SliderHandleShape::Circle;
        const qreal r = style.shape == SliderHandleShape::RoundedRect
            ? qMax(qreal(0.0), qMin(qreal(qMax(0, style.cornerRadius)) - halfStroke, qMin(bodyRect.width(), bodyRect.height()) / 2.0))
            : 0.0;

        if (options.fillTransition && options.fillTransition->isActive())
            options.fillTransition->paint(painter, bodyRect, r, isCircle);

        if (borderWidth > 0.0) {
            painter.setPen(QPen(options.borderColor, borderWidth, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            if (isCircle)
                painter.drawEllipse(bodyRect);
            else
                painter.drawRoundedRect(bodyRect, r, r);
        }
    }

    if (!style.icon.isNull()) {
        QRectF iconRect;
        if (style.shape == SliderHandleShape::None) {
            const qreal scale = style.normalSize > 0 ? (handleRect.width() / qreal(style.normalSize)) : 1.0;
            const QSizeF targetSize(qMax(1, style.iconSize.width()) * scale, qMax(1, style.iconSize.height()) * scale);
            iconRect = QRectF(handleRect.center().x() - targetSize.width() / 2.0,
                              handleRect.center().y() - targetSize.height() / 2.0,
                              targetSize.width(), targetSize.height());
        } else {
            const qreal inset = qMax(1, style.borderWidth) + 1.0;
            const QRectF inner = handleRect.adjusted(inset, inset, -inset, -inset);
            if (inner.width() > 1.0 && inner.height() > 1.0) {
                const QSizeF targetSize(qMin(inner.width(), qreal(qMax(1, style.iconSize.width()))),
                                        qMin(inner.height(), qreal(qMax(1, style.iconSize.height()))));
                iconRect = QRectF(inner.center().x() - targetSize.width() / 2.0,
                                  inner.center().y() - targetSize.height() / 2.0,
                                  targetSize.width(), targetSize.height());
            }
        }
        if (!iconRect.isEmpty()) {
            const QColor tint = style.iconHint ? (options.iconColor.isValid() ? options.iconColor : options.borderColor) : QColor();
            IconPainter::draw(painter, iconRect, style.icon, tint, options.enabled ? QIcon::Normal : QIcon::Disabled);
        }
    }

    painter.restore();
}

void SliderPainter::drawDotsAndMarks(QPainter& painter, const SliderDrawContext& context, const SliderMarkPaintOptions& options) {
    if (!context.layout || !context.style)
        return;
    const SliderLayout& layout = *context.layout;
    if (layout.grooveRect.isEmpty() && qFuzzyCompare(layout.grooveStart, layout.grooveEnd))
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (options.showDots) {
        const qreal dotSize = qMax(2, context.style->mark.dotSize);
        const qreal grooveLen = qAbs(layout.grooveEnd - layout.grooveStart);
        const int maxVisibleDots = qMax(2, qMin(200, int(grooveLen / qMax(qreal(4.0), dotSize + 2.0)) + 1));
        const QVector<int> dots = SliderMath::dotValues(context.range, maxVisibleDots);
        for (int dotVal : dots)
            drawMarkDot(painter, context, options, dotVal, QColor(), QColor());
    }

    for (const SliderMark& mark : options.marks())
        drawMarkDot(painter, context, options, mark.value, mark.color, mark.activeColor);

    drawMarkLabels(painter, context, options);
    painter.restore();
}

void SliderPainter::drawDecorations(QPainter& painter, const SliderDrawContext& context, const SliderDecorationPaintOptions& options) {
    if (!context.layout || !context.style)
        return;
    const SliderLayout& layout = *context.layout;
    const SliderAppearance& style = *context.style;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QIcon::Mode mode = context.enabled ? QIcon::Normal : QIcon::Disabled;
    if (!style.decoration.startIcon.isNull() && !layout.startIconRect.isEmpty()) {
        const QColor tint = style.decoration.iconHint
            ? (context.enabled ? (options.startActive ? style.decoration.activeIconColor : style.decoration.iconColor) : style.decoration.disabledIconColor)
            : QColor();
        IconPainter::draw(painter, layout.startIconRect, style.decoration.startIcon, tint, mode);
    }

    if (!style.decoration.endIcon.isNull() && !layout.endIconRect.isEmpty()) {
        const QColor tint = style.decoration.iconHint
            ? (context.enabled ? (options.endActive ? style.decoration.activeIconColor : style.decoration.iconColor) : style.decoration.disabledIconColor)
            : QColor();
        IconPainter::draw(painter, layout.endIconRect, style.decoration.endIcon, tint, mode);
    }

    const QColor textColor = context.enabled ? style.decoration.textColor : style.decoration.disabledTextColor;
    painter.setFont(context.widgetFont);
    painter.setPen(textColor);
    if (!style.decoration.minimumText.isEmpty() && !layout.minTextRect.isEmpty())
        painter.drawText(layout.minTextRect, Qt::AlignCenter, style.decoration.minimumText);
    if (!style.decoration.maximumText.isEmpty() && !layout.maxTextRect.isEmpty())
        painter.drawText(layout.maxTextRect, Qt::AlignCenter, style.decoration.maximumText);

    painter.restore();
}

int SliderPainter::tickAboveSpace(QSlider::TickPosition position, const SliderTickStyle& tick) {
    if (tick.width <= 0 || tick.height <= 0)
        return 0;
    return (position == QSlider::TicksAbove || position == QSlider::TicksBothSides) ? (qMax(0, tick.spacing) + tick.height) : 0;
}

int SliderPainter::tickBelowSpace(QSlider::TickPosition position, const SliderTickStyle& tick) {
    if (tick.width <= 0 || tick.height <= 0)
        return 0;
    return (position == QSlider::TicksBelow || position == QSlider::TicksBothSides) ? (qMax(0, tick.spacing) + tick.height) : 0;
}

void SliderPainter::drawTicks(QPainter& painter, const SliderDrawContext& context, const SliderTickPaintOptions& options) {
    if (!context.layout || !context.style || options.position == QSlider::NoTicks || context.range.maximum <= context.range.minimum)
        return;

    const SliderLayout& layout = *context.layout;
    const SliderAppearance& style = *context.style;
    const SliderTickStyle& tickStyle = style.tick;
    if (tickStyle.width <= 0 || tickStyle.height <= 0)
        return;

    const SliderRange tickRange{context.range.minimum, context.range.maximum, qMax(1, options.interval)};
    const QVector<int> ticks = SliderMath::dotValues(tickRange, 200);
    if (ticks.isEmpty())
        return;

    const int tickW = tickStyle.width;
    const int tickH = tickStyle.height;
    const qreal offset = layout.tickBaseOffset + qreal(qMax(0, tickStyle.spacing));
    const QColor rawColor = context.enabled ? tickStyle.normal : tickStyle.disabled;
    const QColor fallbackColor = context.enabled ? style.mark.labelColor : style.mark.disabledLabelColor;
    const QColor color = rawColor.isValid() ? rawColor : fallbackColor;
    const bool above = options.position == QSlider::TicksAbove || options.position == QSlider::TicksBothSides;
    const bool below = options.position == QSlider::TicksBelow || options.position == QSlider::TicksBothSides;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    const int aboveOrigin = qRound(layout.crossCenter - offset) - tickH;
    const int belowOrigin = qRound(layout.crossCenter + offset);

    for (int tickVal : ticks) {
        const qreal coord = SliderMath::valueToCoordinate(double(tickVal), context.range, context.axis);
        const int axisStart = qRound(coord - tickW / 2.0);
        if (context.axis.orientation == Qt::Horizontal) {
            if (above)
                painter.fillRect(QRect(axisStart, aboveOrigin, tickW, tickH), color);
            if (below)
                painter.fillRect(QRect(axisStart, belowOrigin, tickW, tickH), color);
        } else {
            if (above)
                painter.fillRect(QRect(aboveOrigin, axisStart, tickH, tickW), color);
            if (below)
                painter.fillRect(QRect(belowOrigin, axisStart, tickH, tickW), color);
        }
    }
    painter.restore();
}

} // namespace animatedwidgets
