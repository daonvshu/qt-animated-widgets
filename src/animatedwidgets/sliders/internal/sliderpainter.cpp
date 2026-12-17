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

qreal SliderPainter::handleVisualRadius(const SliderStyle& style) {
    const int maxHandle = qMax(qMax(style.handle.normalSize, style.handle.hoverSize), qMax(style.handle.pressedSize, 6));
    if (style.handle.shape == SliderHandleShape::None && !style.handle.icon.isNull()) {
        const qreal maxScale = style.handle.normalSize > 0 ? qreal(maxHandle) / qreal(style.handle.normalSize) : 1.0;
        const qreal iconMax = qMax(qreal(qMax(1, style.handle.iconSize.width())), qreal(qMax(1, style.handle.iconSize.height())));
        return (iconMax * maxScale) / 2.0;
    }
    return maxHandle / 2.0;
}

qreal SliderPainter::effectiveHandleRadius(const SliderStyle& style) {
    const qreal visualRadius = handleVisualRadius(style);
    if (style.handle.shape == SliderHandleShape::None)
        return visualRadius + 1.0;
    const qreal focusHalo = qreal(qMax(0, style.handle.focusRingWidth));
    return visualRadius + focusHalo + 1.0;
}

SliderLayout SliderPainter::computeLayout(const QRect& widgetRect, Qt::Orientation orientation, bool reverse,
                                          const QVector<SliderMark>& sortedMarks, const SliderStyle& style,
                                          const QFont& widgetFont, int tickAboveExtent, int tickBelowExtent) {
    SliderLayout layout;
    if (widgetRect.isEmpty())
        return layout;

    const qreal visualRadius = handleVisualRadius(style);
    const qreal handleRadius = effectiveHandleRadius(style);
    const qreal railThickness = qMax(1, style.rail.thickness);
    const qreal trackThickness = qMax(1, style.track.thickness);
    const qreal maxBarThickness = qMax(railThickness, trackThickness);
    const qreal dotExtent = qreal(qMax(0, style.mark.dotSize));
    const qreal markBaseOffset = qMax(qMax(maxBarThickness, dotExtent) / 2.0, visualRadius);
    const qreal trackAreaExtent = qMax(qMax(handleRadius * 2.0, maxBarThickness + 2.0), dotExtent + 2.0);
    const qreal tickAbove = qreal(qMax(0, tickAboveExtent));
    const qreal tickBelow = qreal(qMax(0, tickBelowExtent));

    layout.handleRadius = handleRadius;
    layout.tickBaseOffset = markBaseOffset;
    layout.trackAreaExtent = trackAreaExtent;

    const QFontMetricsF baseMetrics(widgetFont);
    const QFont markFont = style.mark.hasCustomLabelFont ? style.mark.labelFont : widgetFont;
    const QFontMetricsF markMetrics(markFont);
    const bool labelsVisible = hasMarkLabels(sortedMarks);

    const bool hasStartIcon = !style.decoration.startIcon.isNull();
    const bool hasEndIcon = !style.decoration.endIcon.isNull();
    const bool hasMinText = !style.decoration.minimumText.isEmpty();
    const bool hasMaxText = !style.decoration.maximumText.isEmpty();
    const qreal decoSpacing = qMax(0, style.decoration.spacing);
    const qreal iconTextGap = qMax(0, style.decoration.iconTextSpacing);
    const QSizeF iconSize(qMax(1, style.decoration.iconSize.width()), qMax(1, style.decoration.iconSize.height()));
    const QSizeF minTextSize = hasMinText ? QSizeF(baseMetrics.horizontalAdvance(style.decoration.minimumText) + 2.0, baseMetrics.height()) : QSizeF();
    const QSizeF maxTextSize = hasMaxText ? QSizeF(baseMetrics.horizontalAdvance(style.decoration.maximumText) + 2.0, baseMetrics.height()) : QSizeF();

    if (orientation == Qt::Horizontal) {
        qreal markHeight = 0.0;
        if (labelsVisible) {
            markHeight = markMetrics.height();
            for (const SliderMark& mark : sortedMarks) {
                if (mark.hasCustomFont && !mark.label.isEmpty())
                    markHeight = qMax(markHeight, QFontMetricsF(mark.font).height());
            }
            markHeight += qMax(0, style.mark.labelSpacing);
        }

        const qreal aboveCenter = qMax(trackAreaExtent / 2.0, tickAbove > 0.0 ? (markBaseOffset + tickAbove) : 0.0);
        const qreal belowContent = markBaseOffset + tickBelow + (labelsVisible ? markHeight : 0.0);
        const qreal belowCenter = (labelsVisible || tickBelow > 0.0) ? qMax(trackAreaExtent / 2.0, belowContent) : (trackAreaExtent / 2.0);
        const qreal totalHeight = aboveCenter + belowCenter;
        const qreal topOffset = qMax(0.0, (widgetRect.height() - totalHeight) / 2.0);
        layout.crossCenter = widgetRect.top() + topOffset + aboveCenter;

        auto blockWidth = [&](bool hasIcon, const QSizeF& textSize) {
            qreal w = 0.0;
            if (hasIcon)
                w += iconSize.width();
            if (textSize.width() > 0.0)
                w += (hasIcon ? iconTextGap : 0.0) + textSize.width();
            return w;
        };

        const qreal startBlockW = blockWidth(hasStartIcon, minTextSize);
        const qreal endBlockW = blockWidth(hasEndIcon, maxTextSize);
        const qreal leftBlockW = reverse ? endBlockW : startBlockW;
        const qreal rightBlockW = reverse ? startBlockW : endBlockW;

        qreal leftEdge = widgetRect.left();
        qreal rightEdge = widgetRect.right() + 1.0;

        if (leftBlockW > 0.0) {
            qreal x = leftEdge;
            if (!reverse) {
                if (hasStartIcon) {
                    layout.startIconRect = QRectF(x, layout.crossCenter - iconSize.height() / 2.0, iconSize.width(), iconSize.height());
                    x += iconSize.width() + (hasMinText ? iconTextGap : 0.0);
                }
                if (hasMinText)
                    layout.minTextRect = QRectF(x, layout.crossCenter - minTextSize.height() / 2.0, minTextSize.width(), minTextSize.height());
            } else {
                if (hasEndIcon) {
                    layout.endIconRect = QRectF(x, layout.crossCenter - iconSize.height() / 2.0, iconSize.width(), iconSize.height());
                    x += iconSize.width() + (hasMaxText ? iconTextGap : 0.0);
                }
                if (hasMaxText)
                    layout.maxTextRect = QRectF(x, layout.crossCenter - maxTextSize.height() / 2.0, maxTextSize.width(), maxTextSize.height());
            }
            leftEdge += leftBlockW + decoSpacing;
        }

        if (rightBlockW > 0.0) {
            qreal x = rightEdge - rightBlockW;
            if (!reverse) {
                if (hasMaxText) {
                    layout.maxTextRect = QRectF(x, layout.crossCenter - maxTextSize.height() / 2.0, maxTextSize.width(), maxTextSize.height());
                    x += maxTextSize.width() + (hasEndIcon ? iconTextGap : 0.0);
                }
                if (hasEndIcon)
                    layout.endIconRect = QRectF(x, layout.crossCenter - iconSize.height() / 2.0, iconSize.width(), iconSize.height());
            } else {
                if (hasMinText) {
                    layout.minTextRect = QRectF(x, layout.crossCenter - minTextSize.height() / 2.0, minTextSize.width(), minTextSize.height());
                    x += minTextSize.width() + (hasStartIcon ? iconTextGap : 0.0);
                }
                if (hasStartIcon)
                    layout.startIconRect = QRectF(x, layout.crossCenter - iconSize.height() / 2.0, iconSize.width(), iconSize.height());
            }
            rightEdge -= rightBlockW + decoSpacing;
        }

        layout.grooveStart = leftEdge + (leftBlockW > 0.0 ? visualRadius : handleRadius);
        layout.grooveEnd = rightEdge - (rightBlockW > 0.0 ? visualRadius : handleRadius);
        if (layout.grooveEnd < layout.grooveStart) {
            const qreal mid = (leftEdge + rightEdge) / 2.0;
            layout.grooveStart = mid;
            layout.grooveEnd = mid;
        }

        layout.grooveRect = QRectF(layout.grooveStart, layout.crossCenter - trackAreaExtent / 2.0,
                                   layout.grooveEnd - layout.grooveStart, trackAreaExtent);
        layout.railRect = QRectF(layout.grooveStart, layout.crossCenter - railThickness / 2.0,
                                 layout.grooveEnd - layout.grooveStart, railThickness);
        if (labelsVisible) {
            const qreal marksTop = layout.crossCenter + markBaseOffset + tickBelow + qMax(0, style.mark.labelSpacing);
            layout.marksRect = QRectF(widgetRect.left(), marksTop, widgetRect.width(), qMax(0.0, widgetRect.bottom() + 1.0 - marksTop));
        }
    } else {
        qreal markWidth = 0.0;
        if (labelsVisible) {
            for (const SliderMark& mark : sortedMarks) {
                if (mark.label.isEmpty())
                    continue;
                const QFontMetricsF metrics(mark.hasCustomFont ? mark.font : markFont);
                markWidth = qMax(markWidth, metrics.horizontalAdvance(mark.label) + 4.0);
            }
            markWidth += qMax(0, style.mark.labelSpacing);
        }

        const qreal leftOfCenter = qMax(trackAreaExtent / 2.0, tickAbove > 0.0 ? (markBaseOffset + tickAbove) : 0.0);
        const qreal rightContent = markBaseOffset + tickBelow + (labelsVisible ? markWidth : 0.0);
        const qreal rightOfCenter = (labelsVisible || tickBelow > 0.0) ? qMax(trackAreaExtent / 2.0, rightContent) : (trackAreaExtent / 2.0);
        const qreal totalWidth = leftOfCenter + rightOfCenter;
        const qreal leftOffset = qMax(0.0, (widgetRect.width() - totalWidth) / 2.0);
        layout.crossCenter = widgetRect.left() + leftOffset + leftOfCenter;

        auto blockHeight = [&](bool hasIcon, const QSizeF& textSize) {
            qreal h = 0.0;
            if (hasIcon)
                h += iconSize.height();
            if (textSize.height() > 0.0)
                h += (hasIcon ? iconTextGap : 0.0) + textSize.height();
            return h;
        };

        const qreal startBlockH = blockHeight(hasStartIcon, minTextSize);
        const qreal endBlockH = blockHeight(hasEndIcon, maxTextSize);
        // Normal vertical: max at top, min at bottom. Reverse vertical: min at top, max at bottom.
        const qreal topBlockH = reverse ? startBlockH : endBlockH;
        const qreal bottomBlockH = reverse ? endBlockH : startBlockH;

        qreal topEdge = widgetRect.top();
        qreal bottomEdge = widgetRect.bottom() + 1.0;

        if (topBlockH > 0.0) {
            qreal y = topEdge;
            if (!reverse) {
                if (hasEndIcon) {
                    layout.endIconRect = QRectF(layout.crossCenter - iconSize.width() / 2.0, y, iconSize.width(), iconSize.height());
                    y += iconSize.height() + (hasMaxText ? iconTextGap : 0.0);
                }
                if (hasMaxText)
                    layout.maxTextRect = QRectF(layout.crossCenter - maxTextSize.width() / 2.0, y, maxTextSize.width(), maxTextSize.height());
            } else {
                if (hasStartIcon) {
                    layout.startIconRect = QRectF(layout.crossCenter - iconSize.width() / 2.0, y, iconSize.width(), iconSize.height());
                    y += iconSize.height() + (hasMinText ? iconTextGap : 0.0);
                }
                if (hasMinText)
                    layout.minTextRect = QRectF(layout.crossCenter - minTextSize.width() / 2.0, y, minTextSize.width(), minTextSize.height());
            }
            topEdge += topBlockH + decoSpacing;
        }

        if (bottomBlockH > 0.0) {
            qreal y = bottomEdge - bottomBlockH;
            if (!reverse) {
                if (hasMinText) {
                    layout.minTextRect = QRectF(layout.crossCenter - minTextSize.width() / 2.0, y, minTextSize.width(), minTextSize.height());
                    y += minTextSize.height() + (hasStartIcon ? iconTextGap : 0.0);
                }
                if (hasStartIcon)
                    layout.startIconRect = QRectF(layout.crossCenter - iconSize.width() / 2.0, y, iconSize.width(), iconSize.height());
            } else {
                if (hasMaxText) {
                    layout.maxTextRect = QRectF(layout.crossCenter - maxTextSize.width() / 2.0, y, maxTextSize.width(), maxTextSize.height());
                    y += maxTextSize.height() + (hasEndIcon ? iconTextGap : 0.0);
                }
                if (hasEndIcon)
                    layout.endIconRect = QRectF(layout.crossCenter - iconSize.width() / 2.0, y, iconSize.width(), iconSize.height());
            }
            bottomEdge -= bottomBlockH + decoSpacing;
        }

        layout.grooveStart = topEdge + (topBlockH > 0.0 ? visualRadius : handleRadius);
        layout.grooveEnd = bottomEdge - (bottomBlockH > 0.0 ? visualRadius : handleRadius);
        if (layout.grooveEnd < layout.grooveStart) {
            const qreal mid = (topEdge + bottomEdge) / 2.0;
            layout.grooveStart = mid;
            layout.grooveEnd = mid;
        }

        layout.grooveRect = QRectF(layout.crossCenter - trackAreaExtent / 2.0, layout.grooveStart,
                                   trackAreaExtent, layout.grooveEnd - layout.grooveStart);
        layout.railRect = QRectF(layout.crossCenter - railThickness / 2.0, layout.grooveStart,
                                 railThickness, layout.grooveEnd - layout.grooveStart);
        if (labelsVisible) {
            const qreal marksLeft = layout.crossCenter + markBaseOffset + tickBelow + qMax(0, style.mark.labelSpacing);
            layout.marksRect = QRectF(marksLeft, widgetRect.top(), qMax(0.0, widgetRect.right() + 1.0 - marksLeft), widgetRect.height());
        }
    }

    return layout;
}

QSize SliderPainter::computeSizeHint(Qt::Orientation orientation, const QVector<SliderMark>& sortedMarks,
                                     const SliderStyle& style, const QFont& widgetFont,
                                     int tickAboveExtent, int tickBelowExtent) {
    const qreal visualRadius = handleVisualRadius(style);
    const qreal handleRadius = effectiveHandleRadius(style);
    const qreal maxBar = qMax(qMax(1, style.rail.thickness), qMax(1, style.track.thickness));
    const qreal dotExtent = qreal(qMax(0, style.mark.dotSize));
    const qreal markBaseOffset = qMax(qMax(maxBar, dotExtent) / 2.0, visualRadius);
    const qreal trackExtent = qMax(qMax(handleRadius * 2.0, maxBar + 2.0), dotExtent + 2.0);
    const qreal tickAbove = qreal(qMax(0, tickAboveExtent));
    const qreal tickBelow = qreal(qMax(0, tickBelowExtent));

    const QFontMetricsF baseMetrics(widgetFont);
    const QFont markFont = style.mark.hasCustomLabelFont ? style.mark.labelFont : widgetFont;
    const QFontMetricsF markMetrics(markFont);
    const bool labelsVisible = hasMarkLabels(sortedMarks);

    const bool hasStartIcon = !style.decoration.startIcon.isNull();
    const bool hasEndIcon = !style.decoration.endIcon.isNull();
    const bool hasMinText = !style.decoration.minimumText.isEmpty();
    const bool hasMaxText = !style.decoration.maximumText.isEmpty();
    const int spacing = qMax(0, style.decoration.spacing);
    const int iconTextGap = qMax(0, style.decoration.iconTextSpacing);

    if (orientation == Qt::Horizontal) {
        int extraWidth = 0;
        if (hasStartIcon || hasMinText) {
            extraWidth += spacing;
            if (hasStartIcon)
                extraWidth += qMax(1, style.decoration.iconSize.width());
            if (hasMinText)
                extraWidth += (hasStartIcon ? iconTextGap : 0) + qCeil(baseMetrics.horizontalAdvance(style.decoration.minimumText)) + 2;
        }
        if (hasEndIcon || hasMaxText) {
            extraWidth += spacing;
            if (hasEndIcon)
                extraWidth += qMax(1, style.decoration.iconSize.width());
            if (hasMaxText)
                extraWidth += (hasEndIcon ? iconTextGap : 0) + qCeil(baseMetrics.horizontalAdvance(style.decoration.maximumText)) + 2;
        }

        qreal markHeight = 0.0;
        if (labelsVisible) {
            markHeight = markMetrics.height();
            for (const SliderMark& mark : sortedMarks) {
                if (mark.hasCustomFont && !mark.label.isEmpty())
                    markHeight = qMax(markHeight, QFontMetricsF(mark.font).height());
            }
            markHeight += qMax(0, style.mark.labelSpacing);
        }

        const qreal decoCross = qMax(hasStartIcon || hasEndIcon ? qreal(style.decoration.iconSize.height()) : 0.0,
                                     hasMinText || hasMaxText ? baseMetrics.height() : 0.0);
        const qreal baseCross = qMax(trackExtent, decoCross);
        const qreal aboveCenter = qMax(baseCross / 2.0, tickAbove > 0.0 ? (markBaseOffset + tickAbove) : 0.0);
        const qreal belowContent = markBaseOffset + tickBelow + (labelsVisible ? markHeight : 0.0);
        const qreal belowCenter = (labelsVisible || tickBelow > 0.0) ? qMax(baseCross / 2.0, belowContent) : (baseCross / 2.0);
        const int height = qCeil(aboveCenter + belowCenter) + 4;
        return QSize(180 + extraWidth, height);
    }

    int extraHeight = 0;
    if (hasStartIcon || hasMinText) {
        extraHeight += spacing;
        if (hasStartIcon)
            extraHeight += qMax(1, style.decoration.iconSize.height());
        if (hasMinText)
            extraHeight += (hasStartIcon ? iconTextGap : 0) + qCeil(baseMetrics.height());
    }
    if (hasEndIcon || hasMaxText) {
        extraHeight += spacing;
        if (hasEndIcon)
            extraHeight += qMax(1, style.decoration.iconSize.height());
        if (hasMaxText)
            extraHeight += (hasEndIcon ? iconTextGap : 0) + qCeil(baseMetrics.height());
    }

    qreal markWidth = 0.0;
    if (labelsVisible) {
        for (const SliderMark& mark : sortedMarks) {
            if (mark.label.isEmpty())
                continue;
            const QFontMetricsF metrics(mark.hasCustomFont ? mark.font : markFont);
            markWidth = qMax(markWidth, metrics.horizontalAdvance(mark.label) + 4.0);
        }
        markWidth += qMax(0, style.mark.labelSpacing);
    }

    qreal decoCross = 0.0;
    if (hasStartIcon || hasEndIcon)
        decoCross = qMax(decoCross, qreal(style.decoration.iconSize.width()));
    if (hasMinText)
        decoCross = qMax(decoCross, baseMetrics.horizontalAdvance(style.decoration.minimumText) + 2.0);
    if (hasMaxText)
        decoCross = qMax(decoCross, baseMetrics.horizontalAdvance(style.decoration.maximumText) + 2.0);

    const qreal baseCross = qMax(trackExtent, decoCross);
    const qreal leftOfCenter = qMax(baseCross / 2.0, tickAbove > 0.0 ? (markBaseOffset + tickAbove) : 0.0);
    const qreal rightContent = markBaseOffset + tickBelow + (labelsVisible ? markWidth : 0.0);
    const qreal rightOfCenter = (labelsVisible || tickBelow > 0.0) ? qMax(baseCross / 2.0, rightContent) : (baseCross / 2.0);
    const int width = qCeil(leftOfCenter + rightOfCenter) + 4;
    return QSize(width, 160 + extraHeight);
}

QSize SliderPainter::computeMinimumSizeHint(Qt::Orientation orientation, const QVector<SliderMark>& sortedMarks,
                                            const SliderStyle& style, const QFont& widgetFont,
                                            int tickAboveExtent, int tickBelowExtent) {
    const QSize hint = computeSizeHint(orientation, sortedMarks, style, widgetFont, tickAboveExtent, tickBelowExtent);
    const int minSpan = qCeil(effectiveHandleRadius(style) * 2.0) + 32;
    if (orientation == Qt::Horizontal)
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

void SliderPainter::drawHandle(QPainter& painter, const QRectF& handleRect, const SliderHandleStyle& style,
                               SurfaceFillTransition& fillTransition, const QColor& borderColor, const QColor& iconColor,
                               bool focused, bool enabled) {
    if (handleRect.isEmpty())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (style.shape != SliderHandleShape::None) {
        if (focused && enabled && style.focusRingColor.isValid() && style.focusRingColor.alpha() > 0 && style.focusRingWidth > 0) {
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

        const qreal borderWidth = (style.borderWidth > 0 && borderColor.isValid() && borderColor.alpha() > 0)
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

        if (fillTransition.isActive())
            fillTransition.paint(painter, bodyRect, r, isCircle);

        if (borderWidth > 0.0) {
            painter.setPen(QPen(borderColor, borderWidth, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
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
            const QColor tint = style.iconHint ? (iconColor.isValid() ? iconColor : borderColor) : QColor();
            IconPainter::draw(painter, iconRect, style.icon, tint, enabled ? QIcon::Normal : QIcon::Disabled);
        }
    }

    painter.restore();
}

void SliderPainter::drawDotsAndMarks(QPainter& painter, const SliderLayout& layout, const QRect& widgetRect,
                                     Qt::Orientation orientation, bool reverse, int minimum, int maximum, int step,
                                     bool showDots, const QVector<SliderMark>& sortedMarks,
                                     const QVector<QPair<double, double>>& activeRanges, bool enabled,
                                     const SliderStyle& style, const QFont& widgetFont) {
    if (layout.grooveRect.isEmpty() && qFuzzyCompare(layout.grooveStart, layout.grooveEnd))
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal dotSize = qMax(2, style.mark.dotSize);
    const auto drawDotAt = [&](int val, const QColor& customNormal, const QColor& customActive) {
        const qreal coord = SliderMath::valueToCoordinate(double(val), minimum, maximum,
                                                          layout.grooveStart, layout.grooveEnd, reverse, orientation);
        const QRectF dotRect = handleRectAt(layout, orientation, coord, dotSize);
        const bool active = isValueInActiveRanges(double(val), activeRanges);

        QColor fill = enabled ? (active ? style.mark.dotActive : style.mark.dotNormal) : style.mark.dotDisabled;
        QColor border = enabled ? (active ? style.mark.dotBorderActive : style.mark.dotBorderNormal) : style.mark.dotBorderDisabled;
        if (enabled) {
            if (active && customActive.isValid())
                border = customActive;
            else if (!active && customNormal.isValid())
                border = customNormal;
        }

        const qreal borderWidth = (style.mark.dotBorderWidth > 0 && border.isValid() && border.alpha() > 0)
            ? qreal(style.mark.dotBorderWidth)
            : 0.0;
        const qreal halfStroke = qMin(borderWidth / 2.0, qMin(dotRect.width(), dotRect.height()) / 2.0);
        const QRectF bodyRect = borderWidth > 0.0
            ? dotRect.adjusted(halfStroke, halfStroke, -halfStroke, -halfStroke)
            : dotRect;

        painter.setBrush(fill);
        if (borderWidth > 0.0)
            painter.setPen(QPen(border, borderWidth, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
        else
            painter.setPen(Qt::NoPen);
        painter.drawEllipse(bodyRect);
    };

    if (showDots) {
        const qreal grooveLen = qAbs(layout.grooveEnd - layout.grooveStart);
        const int maxVisibleDots = qMax(2, qMin(200, int(grooveLen / qMax(qreal(4.0), dotSize + 2.0)) + 1));
        const QVector<int> dots = SliderMath::dotValues(minimum, maximum, step, maxVisibleDots);
        for (int dotVal : dots)
            drawDotAt(dotVal, QColor(), QColor());
    }

    for (const SliderMark& mark : sortedMarks)
        drawDotAt(mark.value, mark.color, mark.activeColor);

    if (!sortedMarks.isEmpty() && !layout.marksRect.isEmpty()) {
        const QFont baseMarkFont = style.mark.hasCustomLabelFont ? style.mark.labelFont : widgetFont;
        qreal lastLabelEnd = -1e9;
        bool hasLastLabel = false;

        // Collect label positions sorted visually along the drawing axis so collision suppression works in reverse mode too.
        struct VisualMark {
            const SliderMark* mark = nullptr;
            qreal coord = 0.0;
        };
        QVector<VisualMark> visual;
        visual.reserve(sortedMarks.size());
        for (const SliderMark& mark : sortedMarks) {
            if (mark.label.isEmpty())
                continue;
            const qreal coord = SliderMath::valueToCoordinate(double(mark.value), minimum, maximum,
                                                              layout.grooveStart, layout.grooveEnd, reverse, orientation);
            visual.append({&mark, coord});
        }
        std::sort(visual.begin(), visual.end(), [](const VisualMark& a, const VisualMark& b) {
            return a.coord < b.coord;
        });

        for (int i = 0; i < visual.size(); ++i) {
            const SliderMark& mark = *visual.at(i).mark;
            const qreal coord = visual.at(i).coord;
            const QFont font = mark.hasCustomFont ? mark.font : baseMarkFont;
            const QFontMetricsF metrics(font);
            const qreal textW = metrics.horizontalAdvance(mark.label) + 2.0;
            const qreal textH = metrics.height();
            const bool active = isValueInActiveRanges(double(mark.value), activeRanges);

            QColor color = enabled ? (active ? style.mark.activeLabelColor : style.mark.labelColor) : style.mark.disabledLabelColor;
            if (enabled) {
                if (active && mark.activeLabelColor.isValid())
                    color = mark.activeLabelColor;
                else if (active && mark.activeColor.isValid())
                    color = mark.activeColor;
                else if (!active && mark.labelColor.isValid())
                    color = mark.labelColor;
                else if (!active && mark.color.isValid())
                    color = mark.color;
            }

            if (orientation == Qt::Horizontal) {
                qreal left = coord - textW / 2.0;
                left = qBound(qreal(widgetRect.left()), left, qMax(qreal(widgetRect.left()), qreal(widgetRect.right() + 1) - textW));
                const qreal right = left + textW;
                if (hasLastLabel && left < lastLabelEnd + 4.0)
                    continue;
                lastLabelEnd = right;
                hasLastLabel = true;

                painter.setFont(font);
                painter.setPen(color);
                const QRectF textRect(left, layout.marksRect.top(), textW, qMax(textH, layout.marksRect.height()));
                painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, mark.label);
            } else {
                qreal top = coord - textH / 2.0;
                top = qBound(qreal(widgetRect.top()), top, qMax(qreal(widgetRect.top()), qreal(widgetRect.bottom() + 1) - textH));
                const qreal bottom = top + textH;
                if (hasLastLabel && top < lastLabelEnd + 2.0)
                    continue;
                lastLabelEnd = bottom;
                hasLastLabel = true;

                painter.setFont(font);
                painter.setPen(color);
                const QRectF textRect(layout.marksRect.left(), top, qMax(textW, layout.marksRect.width()), textH);
                painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, mark.label);
            }
        }
    }

    painter.restore();
}

void SliderPainter::drawDecorations(QPainter& painter, const SliderLayout& layout, bool startActive, bool endActive,
                                    bool enabled, const SliderStyle& style, const QFont& widgetFont) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
    if (!style.decoration.startIcon.isNull() && !layout.startIconRect.isEmpty()) {
        const QColor tint = style.decoration.iconHint
            ? (enabled ? (startActive ? style.decoration.activeIconColor : style.decoration.iconColor) : style.decoration.disabledIconColor)
            : QColor();
        IconPainter::draw(painter, layout.startIconRect, style.decoration.startIcon, tint, mode);
    }

    if (!style.decoration.endIcon.isNull() && !layout.endIconRect.isEmpty()) {
        const QColor tint = style.decoration.iconHint
            ? (enabled ? (endActive ? style.decoration.activeIconColor : style.decoration.iconColor) : style.decoration.disabledIconColor)
            : QColor();
        IconPainter::draw(painter, layout.endIconRect, style.decoration.endIcon, tint, mode);
    }

    const QColor textColor = enabled ? style.decoration.textColor : style.decoration.disabledTextColor;
    painter.setFont(widgetFont);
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

void SliderPainter::drawTicks(QPainter& painter, const SliderLayout& layout, Qt::Orientation orientation, bool reverse,
                              int minimum, int maximum, int interval, QSlider::TickPosition position,
                              bool enabled, const SliderStyle& style) {
    if (position == QSlider::NoTicks || maximum <= minimum)
        return;

    const SliderTickStyle& tickStyle = style.tick;
    if (tickStyle.width <= 0 || tickStyle.height <= 0)
        return;

    const QVector<int> ticks = SliderMath::dotValues(minimum, maximum, qMax(1, interval), 200);
    if (ticks.isEmpty())
        return;

    const int tickW = tickStyle.width;
    const int tickH = tickStyle.height;
    const qreal offset = layout.tickBaseOffset + qreal(qMax(0, tickStyle.spacing));
    const QColor rawColor = enabled ? tickStyle.normal : tickStyle.disabled;
    const QColor fallbackColor = enabled ? style.mark.labelColor : style.mark.disabledLabelColor;
    const QColor color = rawColor.isValid() ? rawColor : fallbackColor;
    const bool above = position == QSlider::TicksAbove || position == QSlider::TicksBothSides;
    const bool below = position == QSlider::TicksBelow || position == QSlider::TicksBothSides;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    const int aboveOrigin = qRound(layout.crossCenter - offset) - tickH;
    const int belowOrigin = qRound(layout.crossCenter + offset);

    for (int tickVal : ticks) {
        const qreal coord = SliderMath::valueToCoordinate(double(tickVal), minimum, maximum, layout.grooveStart, layout.grooveEnd,
                                                          reverse, orientation);
        const int axisStart = qRound(coord - tickW / 2.0);
        if (orientation == Qt::Horizontal) {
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
