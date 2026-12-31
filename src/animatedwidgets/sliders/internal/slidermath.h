#pragma once

#include "animatedwidgets/sliders/sliderappearance.h"

#include <QVector>
#include <QtGlobal>

namespace animatedwidgets {

struct SliderRange {
    int minimum = 0;
    int maximum = 100;
    int step = 1;
};

struct SliderAxis {
    Qt::Orientation orientation = Qt::Horizontal;
    bool reverse = false;
    qreal start = 0.0;
    qreal end = 0.0;
};

struct SliderHitOptions {
    qreal hitRadius = 0.0;
    int preferredIndex = -1;
};

class SliderMath final {
public:
    enum class CrossingPolicy {
        Clamp,
        Swap
    };

    struct Constraints {
        SliderRange range;
        const QVector<SliderMark>* sortedMarks = nullptr;
        bool snapToMarksOnly = false;
        int minimumDistance = 0;
        CrossingPolicy crossingPolicy = CrossingPolicy::Clamp;

        const QVector<SliderMark>& marks() const {
            static const QVector<SliderMark> empty;
            return sortedMarks ? *sortedMarks : empty;
        }
    };

    struct MoveResult {
        QVector<int> values;
        int activeIndex = -1;
    };

    static void normalizeRange(int& minimum, int& maximum);
    static int normalizeStep(int step);
    static QVector<SliderMark> normalizeMarks(const QVector<SliderMark>& marks, int minimum, int maximum);
    static QVector<int> markStopValues(const QVector<SliderMark>& sortedMarks, int minimum, int maximum);

    static int snapValue(int rawValue, const Constraints& constraints);
    static int snapValueInBounds(int rawValue, int lowerBound, int upperBound, const Constraints& constraints);
    static int stepValue(int currentValue, int deltaSteps, const Constraints& constraints);

    static qreal valueToRatio(double value, int minimum, int maximum);
    static double ratioToValue(qreal ratio, int minimum, int maximum);
    static qreal valueToCoordinate(double value, const SliderRange& range, const SliderAxis& axis);
    static double coordinateToValue(qreal coordinate, const SliderRange& range, const SliderAxis& axis);

    static QVector<int> normalizeValues(const QVector<int>& values, const Constraints& constraints);
    static MoveResult moveHandle(const QVector<int>& values, const QVector<bool>& enabled, int index,
                                 int targetValue, const Constraints& constraints);
    static QVector<int> dragTrackSegment(const QVector<int>& startValues, const QVector<bool>& enabled,
                                         int segmentIndex, int deltaValue, const Constraints& constraints);

    static int findClosestHandle(const QVector<qreal>& coords, const QVector<bool>& enabled,
                                 qreal pointerCoord, const SliderAxis& axis, const SliderHitOptions& options);
    static int findTrackSegment(const QVector<qreal>& coords, qreal pointerCoord);
    static QVector<int> dotValues(const SliderRange& range, int maxDots = 200);

private:
    static MoveResult moveHandleClamped(const QVector<int>& values, int index, int targetValue,
                                        const Constraints& constraints, int minimum, int maximum);
    static MoveResult moveHandleSwappable(const QVector<int>& values, const QVector<bool>& enabled, int index,
                                          int targetValue, const Constraints& constraints, int minimum, int maximum);
};

} // namespace animatedwidgets
