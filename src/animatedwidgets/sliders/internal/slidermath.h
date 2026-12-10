#pragma once

#include "animatedwidgets/sliders/sliderstyle.h"

#include <QVector>
#include <QtGlobal>

namespace animatedwidgets {

class SliderMath final {
public:
    enum class CrossingPolicy {
        Clamp,
        Swap
    };

    struct MoveResult {
        QVector<int> values;
        int activeIndex = -1;
    };

    static void normalizeRange(int& minimum, int& maximum);
    static int normalizeStep(int step);
    static QVector<SliderMark> normalizeMarks(const QVector<SliderMark>& marks, int minimum, int maximum);
    static QVector<int> markStopValues(const QVector<SliderMark>& sortedMarks, int minimum, int maximum);

    static int snapValue(int rawValue, int minimum, int maximum, int step, const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly);
    static int snapValueInBounds(int rawValue, int lowerBound, int upperBound, int minimum, int maximum, int step,
                                 const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly);
    static int stepValue(int currentValue, int deltaSteps, int minimum, int maximum, int step,
                         const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly);

    static qreal valueToRatio(double value, int minimum, int maximum);
    static double ratioToValue(qreal ratio, int minimum, int maximum);
    static qreal valueToCoordinate(double value, int minimum, int maximum, qreal grooveStart, qreal grooveEnd,
                                   bool reverse, Qt::Orientation orientation);
    static double coordinateToValue(qreal coordinate, int minimum, int maximum, qreal grooveStart, qreal grooveEnd,
                                    bool reverse, Qt::Orientation orientation);

    static QVector<int> normalizeValues(const QVector<int>& values, int minimum, int maximum, int step,
                                        const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly, int minimumDistance);
    static MoveResult moveHandle(const QVector<int>& values, const QVector<bool>& enabled, int index, int targetValue,
                                 int minimum, int maximum, int step, const QVector<SliderMark>& sortedMarks,
                                 bool snapToMarksOnly, int minimumDistance, CrossingPolicy policy);
    static QVector<int> dragTrackSegment(const QVector<int>& startValues, const QVector<bool>& enabled, int segmentIndex,
                                         int deltaValue, int minimum, int maximum, int step,
                                         const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly, int minimumDistance);

    static int findClosestHandle(const QVector<qreal>& coords, const QVector<bool>& enabled, qreal pointerCoord,
                                 qreal hitRadius, bool reverse, Qt::Orientation orientation, int preferredIndex);
    static int findTrackSegment(const QVector<qreal>& coords, qreal pointerCoord, bool reverse, Qt::Orientation orientation);
    static QVector<int> dotValues(int minimum, int maximum, int step, int maxDots = 200);
};

} // namespace animatedwidgets
