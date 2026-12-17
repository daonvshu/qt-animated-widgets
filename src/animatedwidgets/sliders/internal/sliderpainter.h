#pragma once

#include "animatedwidgets/sliders/sliderstyle.h"
#include "animatedwidgets/style/surfacefilltransition.h"

#include <QFont>
#include <QPair>
#include <QRectF>
#include <QSize>
#include <QSlider>
#include <QVector>

class QPainter;

namespace animatedwidgets {

struct SliderLayout {
    QRectF startIconRect;
    QRectF endIconRect;
    QRectF minTextRect;
    QRectF maxTextRect;
    QRectF grooveRect;
    QRectF railRect;
    QRectF marksRect;
    qreal grooveStart = 0.0;
    qreal grooveEnd = 0.0;
    qreal crossCenter = 0.0;
    qreal handleRadius = 8.0;
    qreal tickBaseOffset = 8.0;
    qreal trackAreaExtent = 20.0;
};

class SliderPainter final {
public:
    static SliderLayout computeLayout(const QRect& widgetRect, Qt::Orientation orientation, bool reverse,
                                      const QVector<SliderMark>& sortedMarks, const SliderStyle& style,
                                      const QFont& widgetFont, int tickAboveExtent = 0, int tickBelowExtent = 0);
    static QSize computeSizeHint(Qt::Orientation orientation, const QVector<SliderMark>& sortedMarks,
                                 const SliderStyle& style, const QFont& widgetFont,
                                 int tickAboveExtent = 0, int tickBelowExtent = 0);
    static QSize computeMinimumSizeHint(Qt::Orientation orientation, const QVector<SliderMark>& sortedMarks,
                                        const SliderStyle& style, const QFont& widgetFont,
                                        int tickAboveExtent = 0, int tickBelowExtent = 0);

    static int tickAboveSpace(QSlider::TickPosition position, const SliderTickStyle& tick);
    static int tickBelowSpace(QSlider::TickPosition position, const SliderTickStyle& tick);

    static QRectF trackRectForRange(const SliderLayout& layout, Qt::Orientation orientation,
                                    qreal coordA, qreal coordB, int thickness);
    static QRectF handleRectAt(const SliderLayout& layout, Qt::Orientation orientation, qreal coord, qreal size);

    static void drawRail(QPainter& painter, const QRectF& railRect, SurfaceFillTransition& fillTransition, int cornerRadius);
    static void drawTrack(QPainter& painter, const QRectF& trackRect, SurfaceFillTransition& fillTransition, int cornerRadius);
    static void drawTrack(QPainter& painter, const QRectF& trackRect, const SurfaceFill& fill, int cornerRadius);
    static void drawHandle(QPainter& painter, const QRectF& handleRect, const SliderHandleStyle& style,
                           SurfaceFillTransition& fillTransition, const QColor& borderColor, const QColor& iconColor,
                           bool focused, bool enabled);
    static void drawDotsAndMarks(QPainter& painter, const SliderLayout& layout, const QRect& widgetRect,
                                 Qt::Orientation orientation, bool reverse, int minimum, int maximum, int step,
                                 bool showDots, const QVector<SliderMark>& sortedMarks,
                                 const QVector<QPair<double, double>>& activeRanges, bool enabled,
                                 const SliderStyle& style, const QFont& widgetFont);
    static void drawDecorations(QPainter& painter, const SliderLayout& layout, bool startActive, bool endActive,
                                bool enabled, const SliderStyle& style, const QFont& widgetFont);
    static void drawTicks(QPainter& painter, const SliderLayout& layout, Qt::Orientation orientation, bool reverse,
                          int minimum, int maximum, int interval, QSlider::TickPosition position,
                          bool enabled, const SliderStyle& style);

private:
    static bool hasMarkLabels(const QVector<SliderMark>& sortedMarks);
    static bool isValueInActiveRanges(double value, const QVector<QPair<double, double>>& activeRanges);
    static qreal handleVisualRadius(const SliderStyle& style);
    static qreal effectiveHandleRadius(const SliderStyle& style);
};

} // namespace animatedwidgets
