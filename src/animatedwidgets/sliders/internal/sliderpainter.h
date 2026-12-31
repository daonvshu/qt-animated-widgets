#pragma once

#include "animatedwidgets/sliders/internal/slidermath.h"
#include "animatedwidgets/sliders/sliderappearance.h"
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

struct SliderLayoutOptions {
    QRect widgetRect;
    Qt::Orientation orientation = Qt::Horizontal;
    bool reverse = false;
    const QVector<SliderMark>* sortedMarks = nullptr;
    const SliderAppearance* style = nullptr;
    QFont widgetFont;
    int tickAboveExtent = 0;
    int tickBelowExtent = 0;

    const QVector<SliderMark>& marks() const {
        static const QVector<SliderMark> empty;
        return sortedMarks ? *sortedMarks : empty;
    }
};

struct SliderDrawContext {
    const SliderLayout* layout = nullptr;
    const SliderAppearance* style = nullptr;
    QFont widgetFont;
    QRect widgetRect;
    SliderRange range;
    SliderAxis axis;
    bool enabled = true;
};

struct SliderHandlePaintOptions {
    QRectF rect;
    const SliderHandleStyle* style = nullptr;
    SurfaceFillTransition* fillTransition = nullptr;
    QColor borderColor;
    QColor iconColor;
    bool focused = false;
    bool enabled = true;
};

struct SliderMarkPaintOptions {
    bool showDots = false;
    const QVector<SliderMark>* sortedMarks = nullptr;
    const QVector<QPair<double, double>>* activeRanges = nullptr;

    const QVector<SliderMark>& marks() const {
        static const QVector<SliderMark> empty;
        return sortedMarks ? *sortedMarks : empty;
    }

    const QVector<QPair<double, double>>& ranges() const {
        static const QVector<QPair<double, double>> empty;
        return activeRanges ? *activeRanges : empty;
    }
};

struct SliderDecorationPaintOptions {
    bool startActive = false;
    bool endActive = false;
};

struct SliderTickPaintOptions {
    int interval = 1;
    QSlider::TickPosition position = QSlider::NoTicks;
};

class SliderPainter final {
public:
    static SliderLayout computeLayout(const SliderLayoutOptions& options);
    static QSize computeSizeHint(const SliderLayoutOptions& options);
    static QSize computeMinimumSizeHint(const SliderLayoutOptions& options);

    static int tickAboveSpace(QSlider::TickPosition position, const SliderTickStyle& tick);
    static int tickBelowSpace(QSlider::TickPosition position, const SliderTickStyle& tick);

    static QRectF trackRectForRange(const SliderLayout& layout, Qt::Orientation orientation,
                                    qreal coordA, qreal coordB, int thickness);
    static QRectF handleRectAt(const SliderLayout& layout, Qt::Orientation orientation, qreal coord, qreal size);

    static void drawRail(QPainter& painter, const QRectF& railRect, SurfaceFillTransition& fillTransition, int cornerRadius);
    static void drawTrack(QPainter& painter, const QRectF& trackRect, SurfaceFillTransition& fillTransition, int cornerRadius);
    static void drawTrack(QPainter& painter, const QRectF& trackRect, const SurfaceFill& fill, int cornerRadius);
    static void drawHandle(QPainter& painter, const SliderHandlePaintOptions& options);
    static void drawDotsAndMarks(QPainter& painter, const SliderDrawContext& context, const SliderMarkPaintOptions& options);
    static void drawDecorations(QPainter& painter, const SliderDrawContext& context, const SliderDecorationPaintOptions& options);
    static void drawTicks(QPainter& painter, const SliderDrawContext& context, const SliderTickPaintOptions& options);

private:
    static bool hasMarkLabels(const QVector<SliderMark>& sortedMarks);
    static bool isValueInActiveRanges(double value, const QVector<QPair<double, double>>& activeRanges);
    static qreal handleVisualRadius(const SliderAppearance& style);
    static qreal effectiveHandleRadius(const SliderAppearance& style);
};

} // namespace animatedwidgets
