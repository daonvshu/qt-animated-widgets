#include "animatedwidgets/progressbars/internal/progressbarstylepainter.h"

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QFontMetricsF>
#include <QScopeGuard>
#include <QtMath>

namespace animatedwidgets {

namespace {

constexpr int kDefaultHorizontalWidth = 240;
constexpr int kDefaultVerticalHeight = 180;
constexpr int kIconTextGap = 4;

qreal resolvedCornerRadius(const QRectF& rect, int configuredRadius) {
    const qreal maxR = qMin(rect.width(), rect.height()) / 2.0;
    if (configuredRadius < 0)
        return maxR;
    return qBound(0.0, qreal(configuredRadius), maxR);
}

QRectF subProgressRect(const QRectF& rect, Qt::Orientation orientation, bool inverted,
                       double startRatio, double endRatio) {
    const double s = qMin(startRatio, endRatio);
    const double e = qMax(startRatio, endRatio);
    if (orientation == Qt::Horizontal) {
        const qreal len = rect.width();
        if (!inverted)
            return QRectF(rect.left() + len * s, rect.top(), len * (e - s), rect.height());
        return QRectF(rect.right() - len * e, rect.top(), len * (e - s), rect.height());
    }

    const qreal len = rect.height();
    if (!inverted)
        return QRectF(rect.left(), rect.bottom() - len * e, rect.width(), len * (e - s));
    return QRectF(rect.left(), rect.top() + len * s, rect.width(), len * (e - s));
}

QSize expandedSize(const QWidget& widget, const QSize& baseSize, const QMarginsF& insets) {
    // Round once per axis so fractional insets fit without rounding both edges up independently.
    const QSize expanded = baseSize + QSize(qCeil(insets.left() + insets.right()),
                                            qCeil(insets.top() + insets.bottom()));
    return WidgetMarginUtils::expandByMargins(expanded, WidgetMarginUtils::contentMargins(widget));
}

void computeHorizontalRects(const QRectF& bounds, const ProgressBarLayoutOption& option,
                            bool showText, bool outsideText, bool showIcon,
                            QRectF& trackRect, QRectF& infoRect, QRectF& iconRect) {
    const QFontMetricsF fm(option.font);
    const int textH = qCeil(fm.height());
    const int baseThickness = qMax(2, option.trackThickness);
    const int desiredThickness = (showText && !outsideText) ? qMax(baseThickness, textH + 4) : baseThickness;
    const qreal trackH = qMin(bounds.height(), qreal(desiredThickness));
    const qreal trackY = bounds.center().y() - trackH / 2.0;

    const QSize iconSz(qMax(1, option.iconSize.width()), qMax(1, option.iconSize.height()));
    const int spacing = qMax(0, option.textSpacing);

    qreal trailingW = 0.0;
    if (outsideText)
        trailingW += option.outsideTextSize.width();
    if (showIcon)
        trailingW += (outsideText ? kIconTextGap : 0) + iconSz.width();

    const qreal trackW = trailingW > 0.0 ? qMax(8.0, bounds.width() - trailingW - spacing) : bounds.width();
    trackRect = QRectF(bounds.left(), trackY, trackW, trackH);

    if (trailingW > 0.0) {
        qreal x = trackRect.right() + spacing;
        if (showIcon) {
            iconRect = QRectF(x, bounds.center().y() - iconSz.height() / 2.0, iconSz.width(), iconSz.height());
            x += iconSz.width() + (outsideText ? kIconTextGap : 0);
        }
        if (outsideText)
            infoRect = QRectF(x, bounds.top(), qMax(0.0, bounds.right() - x), bounds.height());
    }
}

void computeVerticalRects(const QRectF& bounds, const ProgressBarLayoutOption& option,
                          bool outsideText, bool showIcon,
                          QRectF& trackRect, QRectF& infoRect, QRectF& iconRect) {
    const qreal trackW = qMin(bounds.width(), qreal(qMax(2, option.trackThickness)));
    const qreal trackX = bounds.center().x() - trackW / 2.0;
    const QSize iconSz(qMax(1, option.iconSize.width()), qMax(1, option.iconSize.height()));
    const int spacing = qMax(0, option.textSpacing);

    qreal infoH = 0.0;
    if (showIcon)
        infoH += iconSz.height();
    if (outsideText)
        infoH += (showIcon ? kIconTextGap : 0) + option.outsideTextSize.height();

    const qreal trackH = infoH > 0.0 ? qMax(8.0, bounds.height() - infoH - spacing) : bounds.height();
    if (!option.invertedAppearance) {
        qreal y = bounds.top();
        if (showIcon) {
            iconRect = QRectF(bounds.center().x() - iconSz.width() / 2.0, y, iconSz.width(), iconSz.height());
            y += iconSz.height() + (outsideText ? kIconTextGap : 0);
        }
        if (outsideText)
            infoRect = QRectF(bounds.left(), y, bounds.width(), option.outsideTextSize.height());
        const qreal topY = infoH > 0.0 ? (bounds.top() + infoH + spacing) : bounds.top();
        trackRect = QRectF(trackX, topY, trackW, trackH);
    } else {
        trackRect = QRectF(trackX, bounds.top(), trackW, trackH);
        qreal y = trackRect.bottom() + spacing;
        if (showIcon) {
            iconRect = QRectF(bounds.center().x() - iconSz.width() / 2.0, y, iconSz.width(), iconSz.height());
            y += iconSz.height() + (outsideText ? kIconTextGap : 0);
        }
        if (outsideText)
            infoRect = QRectF(bounds.left(), y, bounds.width(), qMax(0.0, bounds.bottom() - y));
    }
}

ProgressBarSegmentGeometry buildSegmentGeometry(const ProgressBarPaintOption& option, const QRectF& segRect,
                                                double bufferRatio, double fillRatio, bool indeterminate) {
    ProgressBarSegmentGeometry seg;
    seg.trackRect = segRect;
    seg.bufferRatio = qBound(0.0, bufferRatio, 1.0);
    seg.fillRatio = qBound(0.0, fillRatio, 1.0);

    const bool hasBorder = option.borderColor.isValid() && option.borderColor.alpha() > 0 && option.trackBorderWidth > 0;
    const qreal bw = hasBorder ? qreal(option.trackBorderWidth) : 0.0;
    const qreal radius = resolvedCornerRadius(segRect, option.trackCornerRadius);

    if (bw > 0.0) {
        const qreal inset = bw / 2.0;
        const QRectF stroked = segRect.adjusted(inset, inset, -inset, -inset);
        const qreal strokedRadius = qMax(0.0, radius - inset);
        seg.trackSurface = SurfaceGeometry::fromRect(stroked, strokedRadius, false, bw);
        seg.borderPen = QPen(option.borderColor, bw);
    } else {
        seg.trackSurface = SurfaceGeometry::fromRect(segRect, radius, false, 0.0);
    }

    seg.trackPath = seg.trackSurface.fillClipPath();
    seg.innerRect = segRect.adjusted(bw, bw, -bw, -bw);
    if (seg.innerRect.width() <= 0.0 || seg.innerRect.height() <= 0.0)
        return seg;

    seg.innerRadius = qMax(0.0, radius - bw);
    seg.innerPath = SurfaceFillPainter::shapePath(seg.innerRect, seg.innerRadius, false);

    if (indeterminate) {
        const double span = qBound(0.1, option.indeterminateSpan, 0.8);
        const double start = -span + option.motionPhase * (1.0 + span);
        seg.indeterminateRect = subProgressRect(seg.innerRect, option.orientation, option.invertedAppearance, start, start + span);
        if (seg.indeterminateRect.width() > 0.0 && seg.indeterminateRect.height() > 0.0) {
            const qreal barRadius = qMin(seg.innerRadius, qMin(seg.indeterminateRect.width(), seg.indeterminateRect.height()) / 2.0);
            const QPainterPath rawBar = SurfaceFillPainter::shapePath(seg.indeterminateRect, barRadius, false);
            seg.indeterminatePath = seg.innerPath.intersected(rawBar);
        }
        return seg;
    }

    if (option.bufferVisible && seg.bufferRatio > 0.0) {
        seg.bufferRect = subProgressRect(seg.innerRect, option.orientation, option.invertedAppearance, 0.0, seg.bufferRatio);
        if (seg.bufferRect.width() > 0.0 && seg.bufferRect.height() > 0.0) {
            if (seg.bufferRatio >= 1.0) {
                seg.bufferPath = seg.innerPath;
            } else {
                const qreal bufRadius = qMin(seg.innerRadius, qMin(seg.bufferRect.width(), seg.bufferRect.height()) / 2.0);
                seg.bufferPath = seg.innerPath.intersected(SurfaceFillPainter::shapePath(seg.bufferRect, bufRadius, false));
            }
        }
    }

    if (seg.fillRatio > 0.0) {
        seg.fillRect = subProgressRect(seg.innerRect, option.orientation, option.invertedAppearance, 0.0, seg.fillRatio);
        if (seg.fillRect.width() > 0.0 && seg.fillRect.height() > 0.0) {
            if (seg.fillRatio >= 1.0) {
                seg.fillPath = seg.innerPath;
            } else {
                const qreal fillRadius = qMin(seg.innerRadius, qMin(seg.fillRect.width(), seg.fillRect.height()) / 2.0);
                seg.fillPath = seg.innerPath.intersected(SurfaceFillPainter::shapePath(seg.fillRect, fillRadius, false));
            }
        }
    }

    return seg;
}

bool hasActiveMotion(const ProgressBarPaintOption& option) {
    return !option.indeterminate && option.motionEffect != ProgressBarMotionEffect::None && option.enabled
        && option.status != ProgressBarStatus::Success && option.status != ProgressBarStatus::Error;
}

} // namespace

ProgressBarStylePainter::RendererPtr ProgressBarStylePainter::defaultRenderer() {
    static const RendererPtr renderer = QSharedPointer<ProgressBarRenderer>::create();
    return renderer;
}

QMarginsF ProgressBarStylePainter::contentInsets(const ProgressBarLayoutOption& option, const ProgressBarRenderer& renderer) {
    const QMarginsF margins = renderer.contentInsets(option);
    return QMarginsF(qMax(0.0, margins.left()), qMax(0.0, margins.top()),
                     qMax(0.0, margins.right()), qMax(0.0, margins.bottom()));
}

QSize ProgressBarStylePainter::sizeHint(const QWidget& widget, const ProgressBarLayoutOption& option,
                                        const ProgressBarRenderer& renderer) {
    const QFontMetricsF fm(option.font);
    const int textH = qCeil(fm.height());
    const bool showText = option.textVisible && !option.indeterminate;
    const bool showIcon = option.statusIconVisible;
    const QSize iconSz(qMax(1, option.iconSize.width()), qMax(1, option.iconSize.height()));
    const int spacing = qMax(0, option.textSpacing);
    const bool insideText = showText
        && (option.textPlacement == ProgressBarTextPlacement::Inside
            || option.textPlacement == ProgressBarTextPlacement::InsideFollow);

    int trackExtent = qMax(2, option.trackThickness);
    QSize baseSize;
    if (option.orientation == Qt::Horizontal) {
        if (insideText)
            trackExtent = qMax(trackExtent, textH + 4);
        int cross = trackExtent;
        if (showText && option.textPlacement == ProgressBarTextPlacement::Outside)
            cross = qMax(cross, textH);
        if (showIcon)
            cross = qMax(cross, iconSz.height());
        baseSize = QSize(kDefaultHorizontalWidth, cross + 2);
    } else {
        const QSize outsideText = (showText && option.textPlacement == ProgressBarTextPlacement::Outside)
            ? option.outsideTextSize
            : QSize();
        int cross = trackExtent;
        if (outsideText.isValid())
            cross = qMax(cross, outsideText.width());
        if (showIcon)
            cross = qMax(cross, iconSz.width());
        int extraH = 0;
        if (outsideText.isValid() || showIcon) {
            extraH += spacing;
            if (outsideText.isValid())
                extraH += outsideText.height();
            if (showIcon)
                extraH += (outsideText.isValid() ? kIconTextGap : 0) + iconSz.height();
        }
        baseSize = QSize(cross + 2, kDefaultVerticalHeight + extraH);
    }

    return expandedSize(widget, baseSize, contentInsets(option, renderer));
}

QSize ProgressBarStylePainter::minimumSizeHint(const QWidget& widget, const ProgressBarLayoutOption& option,
                                               const ProgressBarRenderer& renderer) {
    const QSize hint = sizeHint(widget, option, renderer);
    const QMarginsF insets = contentInsets(option, renderer);
    if (option.orientation == Qt::Horizontal) {
        const bool showText = option.textVisible && !option.indeterminate;
        const bool showIcon = option.statusIconVisible;
        const bool outsideText = showText && option.textPlacement == ProgressBarTextPlacement::Outside;
        int minW = 60;
        if (outsideText)
            minW += qMax(0, option.textSpacing) + option.outsideTextSize.width();
        if (showIcon)
            minW += (outsideText ? kIconTextGap : qMax(0, option.textSpacing)) + qMax(1, option.iconSize.width());
        const QSize expanded = expandedSize(widget, QSize(minW, 0), insets);
        return QSize(expanded.width(), hint.height());
    }

    const QSize expanded = expandedSize(widget, QSize(0, 60), insets);
    return QSize(hint.width(), expanded.height());
}

ProgressBarGeometry ProgressBarStylePainter::layout(const ProgressBarPaintOption& option) {
    const QRectF bounds = option.contentRect.marginsRemoved(option.contentInsets);
    if (bounds.isEmpty())
        return {};

    const bool showText = option.textVisible && !option.indeterminate;
    const bool outsideText = showText && option.textPlacement == ProgressBarTextPlacement::Outside;
    const bool showIcon = option.statusIconVisible;

    ProgressBarGeometry geometry;
    geometry.contentRect = bounds;
    if (option.orientation == Qt::Horizontal) {
        computeHorizontalRects(bounds, option, showText, outsideText, showIcon,
                               geometry.trackRect, geometry.infoRect, geometry.iconRect);
    } else {
        computeVerticalRects(bounds, option, outsideText, showIcon,
                             geometry.trackRect, geometry.infoRect, geometry.iconRect);
    }

    if (geometry.trackRect.isEmpty())
        return geometry;

    if (!option.indeterminate) {
        geometry.fillRect = subProgressRect(geometry.trackRect, option.orientation, option.invertedAppearance,
                                            0.0, qBound(0.0, option.progressRatio, 1.0));
    }

    if (option.stepCount >= 2 && !option.indeterminate) {
        const int steps = option.stepCount;
        const qreal gap = qreal(qMax(0, option.stepSpacing));
        const qreal totalLen = option.orientation == Qt::Horizontal ? geometry.trackRect.width() : geometry.trackRect.height();
        const qreal segLen = qMax(2.0, (totalLen - gap * (steps - 1)) / qreal(steps));

        geometry.segments.reserve(steps);
        for (int i = 0; i < steps; ++i) {
            const int visualIdx = option.invertedAppearance ? (steps - 1 - i) : i;
            QRectF segRect;
            if (option.orientation == Qt::Horizontal) {
                const qreal x = geometry.trackRect.left() + visualIdx * (segLen + gap);
                segRect = QRectF(x, geometry.trackRect.top(), segLen, geometry.trackRect.height());
            } else {
                const qreal y = geometry.trackRect.bottom() - (visualIdx + 1) * segLen - visualIdx * gap;
                segRect = QRectF(geometry.trackRect.left(), y, geometry.trackRect.width(), segLen);
            }

            const double segBuf = option.bufferVisible ? qBound(0.0, option.bufferRatio * steps - i, 1.0) : 0.0;
            const double segFill = qBound(0.0, option.progressRatio * steps - i, 1.0);
            geometry.segments.push_back(buildSegmentGeometry(option, segRect, segBuf, segFill, false));
        }

        const qreal trackRadius = resolvedCornerRadius(geometry.trackRect, option.trackCornerRadius);
        const bool hasBorder = option.borderColor.isValid() && option.borderColor.alpha() > 0 && option.trackBorderWidth > 0;
        geometry.trackSurface = SurfaceGeometry::fromRect(geometry.trackRect, trackRadius, false,
                                                          hasBorder ? qreal(option.trackBorderWidth) : 0.0);
    } else {
        geometry.segments.push_back(buildSegmentGeometry(option, geometry.trackRect,
                                                         option.bufferRatio, option.progressRatio, option.indeterminate));
        geometry.trackSurface = geometry.segments.first().trackSurface;
    }

    return geometry;
}

void ProgressBarStylePainter::draw(QPainter& painter, const ProgressBarPaintOption& option,
                                   const ProgressBarRenderer& renderer, const ProgressBarPaintResources& resources) {
    const ProgressBarGeometry geometry = layout(option);
    if (geometry.trackRect.isEmpty() || geometry.segments.isEmpty())
        return;

    painter.save();
    const auto restore = qScopeGuard([&] { painter.restore(); });
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool motionActive = hasActiveMotion(option);
    const bool segmented = geometry.segments.size() > 1;
    const bool showText = option.textVisible && !option.indeterminate && !option.displayText.isEmpty();
    const bool showIcon = option.statusIconVisible && !geometry.iconRect.isEmpty();

    const auto drawSegmentContent = [&](int index) {
        const ProgressBarSegmentGeometry& seg = geometry.segments.at(index);
        const ProgressBarPaintContext segCtx(painter, option, geometry, resources, index);

        if (option.indeterminate) {
            if (!seg.indeterminatePath.isEmpty()) {
                painter.save();
                const auto restoreInd = qScopeGuard([&] { painter.restore(); });
                renderer.drawIndeterminate(segCtx);
            }
            return;
        }

        if (option.bufferVisible && seg.bufferRatio > 0.0 && !seg.bufferPath.isEmpty()) {
            painter.save();
            const auto restoreBuf = qScopeGuard([&] { painter.restore(); });
            renderer.drawBuffer(segCtx);
        }

        if (seg.fillRatio > 0.0 && !seg.fillPath.isEmpty()) {
            {
                painter.save();
                const auto restoreFill = qScopeGuard([&] { painter.restore(); });
                renderer.drawFill(segCtx);
            }
            if (motionActive) {
                painter.save();
                const auto restoreMotion = qScopeGuard([&] { painter.restore(); });
                renderer.drawMotionOverlay(segCtx);
            }
        }
    };

    for (int i = 0; i < geometry.segments.size(); ++i) {
        const ProgressBarSegmentGeometry& seg = geometry.segments.at(i);

        // Bind each context to the painter supplied by the pipeline, which may target a separate device.
        const auto trackFill = [&](QPainter& target) {
            target.save();
            const auto restoreTrack = qScopeGuard([&] { target.restore(); });
            // Clipping to the fill path here would apply edge coverage twice when the renderer fills it.
            renderer.drawTrack(ProgressBarPaintContext(target, option, geometry, resources, i));
        };
        const auto trackBorder = [&](QPainter& target) {
            target.save();
            const auto restoreBorder = qScopeGuard([&] { target.restore(); });
            renderer.drawTrackBorder(ProgressBarPaintContext(target, option, geometry, resources, i));
        };
        resources.pipeline.paintBeforeContent(painter, seg.trackSurface, trackFill, trackBorder);

        drawSegmentContent(i);

        if (segmented)
            resources.pipeline.paintAfterContent(painter, seg.trackSurface);
    }

    const ProgressBarPaintContext ctx(painter, option, geometry, resources, -1);
    if (showIcon) {
        painter.save();
        const auto restoreIcon = qScopeGuard([&] { painter.restore(); });
        renderer.drawStatusIcon(ctx);
    }

    if (showText) {
        painter.save();
        const auto restoreText = qScopeGuard([&] { painter.restore(); });
        renderer.drawText(ctx);
    }

    if (!segmented)
        resources.pipeline.paintAfterContent(painter, geometry.segments.first().trackSurface);

    // Preserve the incoming clip so overlays can straddle rounded corners within the widget bounds.
    {
        painter.save();
        const auto restoreOverlay = qScopeGuard([&] { painter.restore(); });
        renderer.drawOverlay(ctx);
    }
}

} // namespace animatedwidgets
