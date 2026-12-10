#include "animatedwidgets/sliders/internal/slidermath.h"

#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

namespace animatedwidgets {

void SliderMath::normalizeRange(int& minimum, int& maximum) {
    if (minimum > maximum)
        std::swap(minimum, maximum);
}

int SliderMath::normalizeStep(int step) {
    return qMax(1, step);
}

QVector<SliderMark> SliderMath::normalizeMarks(const QVector<SliderMark>& marks, int minimum, int maximum) {
    normalizeRange(minimum, maximum);

    QVector<SliderMark> result;
    result.reserve(marks.size());
    for (const SliderMark& mark : marks) {
        if (mark.value < minimum || mark.value > maximum)
            continue;
        result.append(mark);
    }

    std::stable_sort(result.begin(), result.end(), [](const SliderMark& a, const SliderMark& b) {
        return a.value < b.value;
    });

    QVector<SliderMark> unique;
    unique.reserve(result.size());
    for (const SliderMark& mark : result) {
        if (!unique.isEmpty() && unique.last().value == mark.value)
            unique.last() = mark;
        else
            unique.append(mark);
    }
    return unique;
}

QVector<int> SliderMath::markStopValues(const QVector<SliderMark>& sortedMarks, int minimum, int maximum) {
    normalizeRange(minimum, maximum);

    QVector<int> stops;
    stops.reserve(sortedMarks.size() + 2);
    stops.append(minimum);
    for (const SliderMark& mark : sortedMarks) {
        if (mark.value > minimum && mark.value < maximum) {
            if (stops.isEmpty() || stops.last() != mark.value)
                stops.append(mark.value);
        }
    }
    if (maximum != minimum)
        stops.append(maximum);
    return stops;
}

int SliderMath::snapValue(int rawValue, int minimum, int maximum, int step, const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly) {
    return snapValueInBounds(rawValue, minimum, maximum, minimum, maximum, step, sortedMarks, snapToMarksOnly);
}

int SliderMath::snapValueInBounds(int rawValue, int lowerBound, int upperBound, int minimum, int maximum, int step,
                                  const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly) {
    normalizeRange(minimum, maximum);
    lowerBound = qBound(minimum, lowerBound, maximum);
    upperBound = qBound(lowerBound, upperBound, maximum);
    if (lowerBound == upperBound)
        return lowerBound;

    const qint64 clamped = qBound(qint64(lowerBound), qint64(rawValue), qint64(upperBound));
    const qint64 safeStep = normalizeStep(step);

    if (snapToMarksOnly) {
        const QVector<int> stops = markStopValues(sortedMarks, minimum, maximum);
        bool found = false;
        qint64 best = clamped;
        qint64 bestDist = std::numeric_limits<qint64>::max();
        for (int stop : stops) {
            if (stop < lowerBound || stop > upperBound)
                continue;
            const qint64 dist = std::llabs(qint64(stop) - clamped);
            if (!found || dist < bestDist) {
                found = true;
                bestDist = dist;
                best = stop;
            }
        }
        return static_cast<int>(found ? best : clamped);
    }

    qint64 best = clamped;
    qint64 bestDist = std::numeric_limits<qint64>::max();
    bool hasCandidate = false;
    const auto consider = [&](qint64 candidate) {
        if (candidate < lowerBound || candidate > upperBound)
            return;
        const qint64 dist = std::llabs(candidate - clamped);
        if (!hasCandidate || dist < bestDist) {
            hasCandidate = true;
            bestDist = dist;
            best = candidate;
        }
    };

    const qint64 offset = clamped - qint64(minimum);
    const qint64 lowIndex = offset / safeStep;
    consider(qint64(minimum) + lowIndex * safeStep);
    consider(qint64(minimum) + (lowIndex + 1) * safeStep);
    if (lowIndex > 0)
        consider(qint64(minimum) + (lowIndex - 1) * safeStep);
    consider(maximum);

    for (const SliderMark& mark : sortedMarks) {
        if (mark.value < lowerBound)
            continue;
        if (mark.value > upperBound)
            break;
        consider(mark.value);
    }

    return static_cast<int>(hasCandidate ? best : clamped);
}

int SliderMath::stepValue(int currentValue, int deltaSteps, int minimum, int maximum, int step,
                          const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly) {
    normalizeRange(minimum, maximum);
    if (minimum == maximum || deltaSteps == 0)
        return qBound(minimum, currentValue, maximum);

    if (snapToMarksOnly) {
        const QVector<int> stops = markStopValues(sortedMarks, minimum, maximum);
        if (stops.isEmpty())
            return qBound(minimum, currentValue, maximum);

        int nearestIndex = 0;
        qint64 bestDist = std::numeric_limits<qint64>::max();
        for (int i = 0; i < stops.size(); ++i) {
            const qint64 dist = std::llabs(qint64(stops.at(i)) - qint64(currentValue));
            if (dist < bestDist) {
                bestDist = dist;
                nearestIndex = i;
            }
        }
        const int targetIndex = qBound(0, nearestIndex + deltaSteps, stops.size() - 1);
        return stops.at(targetIndex);
    }

    const qint64 safeStep = normalizeStep(step);
    const qint64 raw = qBound(qint64(minimum), qint64(currentValue) + qint64(deltaSteps) * safeStep, qint64(maximum));
    int snapped = snapValue(static_cast<int>(raw), minimum, maximum, static_cast<int>(safeStep), sortedMarks, false);

    // Ensure stepping away from an off-grid maximum always moves by at least one stop.
    if (deltaSteps < 0 && snapped == currentValue && currentValue > minimum) {
        const qint64 prevGrid = qint64(minimum) + ((qint64(currentValue) - qint64(minimum) - 1) / safeStep) * safeStep;
        snapped = static_cast<int>(qMax(qint64(minimum), prevGrid));
    } else if (deltaSteps > 0 && snapped == currentValue && currentValue < maximum) {
        const qint64 nextGrid = qint64(minimum) + ((qint64(currentValue) - qint64(minimum)) / safeStep + 1) * safeStep;
        snapped = static_cast<int>(qMin(qint64(maximum), nextGrid));
    }
    return snapped;
}

qreal SliderMath::valueToRatio(double value, int minimum, int maximum) {
    normalizeRange(minimum, maximum);
    const double span = double(maximum) - double(minimum);
    if (span <= 0.0)
        return 0.0;
    return qBound(0.0, (value - double(minimum)) / span, 1.0);
}

double SliderMath::ratioToValue(qreal ratio, int minimum, int maximum) {
    normalizeRange(minimum, maximum);
    const double span = double(maximum) - double(minimum);
    if (span <= 0.0)
        return double(minimum);
    return double(minimum) + qBound(0.0, double(ratio), 1.0) * span;
}

qreal SliderMath::valueToCoordinate(double value, int minimum, int maximum, qreal grooveStart, qreal grooveEnd,
                                    bool reverse, Qt::Orientation orientation) {
    qreal ratio = valueToRatio(value, minimum, maximum);
    if (orientation == Qt::Vertical)
        ratio = reverse ? ratio : (1.0 - ratio);
    else if (reverse)
        ratio = 1.0 - ratio;
    return grooveStart + ratio * (grooveEnd - grooveStart);
}

double SliderMath::coordinateToValue(qreal coordinate, int minimum, int maximum, qreal grooveStart, qreal grooveEnd,
                                     bool reverse, Qt::Orientation orientation) {
    const qreal length = grooveEnd - grooveStart;
    if (qFuzzyIsNull(length))
        return double(minimum);

    qreal ratio = qBound(qreal(0.0), (coordinate - grooveStart) / length, qreal(1.0));
    if (orientation == Qt::Vertical)
        ratio = reverse ? ratio : (1.0 - ratio);
    else if (reverse)
        ratio = 1.0 - ratio;
    return ratioToValue(ratio, minimum, maximum);
}

QVector<int> SliderMath::normalizeValues(const QVector<int>& values, int minimum, int maximum, int step,
                                         const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly, int minimumDistance) {
    normalizeRange(minimum, maximum);
    if (values.isEmpty())
        return {};

    const int safeMinDist = qMax(0, minimumDistance);
    QVector<int> result;
    result.reserve(values.size());
    for (int value : values)
        result.append(snapValue(value, minimum, maximum, step, sortedMarks, snapToMarksOnly));

    std::sort(result.begin(), result.end());
    if (safeMinDist == 0 || result.size() <= 1)
        return result;

    for (int i = 1; i < result.size(); ++i) {
        const qint64 minAllowed = qint64(result.at(i - 1)) + safeMinDist;
        if (result.at(i) < minAllowed) {
            const int target = static_cast<int>(qMin(qint64(maximum), minAllowed));
            result[i] = snapValueInBounds(target, target, maximum, minimum, maximum, step, sortedMarks, snapToMarksOnly);
        }
    }

    for (int i = result.size() - 2; i >= 0; --i) {
        const qint64 maxAllowed = qint64(result.at(i + 1)) - safeMinDist;
        if (result.at(i) > maxAllowed) {
            const int target = static_cast<int>(qMax(qint64(minimum), maxAllowed));
            result[i] = snapValueInBounds(target, minimum, target, minimum, maximum, step, sortedMarks, snapToMarksOnly);
        }
    }

    return result;
}

SliderMath::MoveResult SliderMath::moveHandle(const QVector<int>& values, const QVector<bool>& enabled, int index, int targetValue,
                                              int minimum, int maximum, int step, const QVector<SliderMark>& sortedMarks,
                                              bool snapToMarksOnly, int minimumDistance, CrossingPolicy policy) {
    normalizeRange(minimum, maximum);
    MoveResult result{values, index};
    const int count = values.size();
    if (index < 0 || index >= count)
        return result;
    if (index < enabled.size() && !enabled.at(index))
        return result;

    const int safeMinDist = qMax(0, minimumDistance);
    const auto isEnabled = [&](int i) {
        return i >= 0 && i < count && (i >= enabled.size() || enabled.at(i));
    };

    if (policy == CrossingPolicy::Clamp) {
        const qint64 lower64 = index > 0 ? qint64(values.at(index - 1)) + safeMinDist : qint64(minimum);
        const qint64 upper64 = index + 1 < count ? qint64(values.at(index + 1)) - safeMinDist : qint64(maximum);
        if (lower64 > upper64)
            return result;

        const int lower = static_cast<int>(qBound(qint64(minimum), lower64, qint64(maximum)));
        const int upper = static_cast<int>(qBound(qint64(lower), upper64, qint64(maximum)));
        result.values[index] = snapValueInBounds(targetValue, lower, upper, minimum, maximum, step, sortedMarks, snapToMarksOnly);
        return result;
    }

    // Swap mode: find the contiguous block of enabled handles containing index.
    // Disabled handles act as immutable barriers that cannot be crossed.
    int blockStart = index;
    while (blockStart > 0 && isEnabled(blockStart - 1))
        --blockStart;

    int blockEnd = index;
    while (blockEnd + 1 < count && isEnabled(blockEnd + 1))
        ++blockEnd;

    const qint64 blockMin64 = blockStart > 0 ? qint64(values.at(blockStart - 1)) + safeMinDist : qint64(minimum);
    const qint64 blockMax64 = blockEnd + 1 < count ? qint64(values.at(blockEnd + 1)) - safeMinDist : qint64(maximum);
    if (blockMin64 > blockMax64)
        return result;

    const int blockMin = static_cast<int>(qBound(qint64(minimum), blockMin64, qint64(maximum)));
    const int blockMax = static_cast<int>(qBound(qint64(blockMin), blockMax64, qint64(maximum)));
    const int snappedTarget = snapValueInBounds(targetValue, blockMin, blockMax, minimum, maximum, step, sortedMarks, snapToMarksOnly);

    QVector<int> others;
    others.reserve(blockEnd - blockStart);
    for (int i = blockStart; i <= blockEnd; ++i) {
        if (i != index)
            others.append(values.at(i));
    }

    int slot = 0;
    while (slot < others.size() && others.at(slot) < snappedTarget)
        ++slot;
    if (slot < others.size() && others.at(slot) == snappedTarget && index > blockStart + slot)
        ++slot;

    const qint64 leftReq64 = slot > 0 ? qint64(others.at(slot - 1)) + safeMinDist : qint64(blockMin);
    const qint64 rightReq64 = slot < others.size() ? qint64(others.at(slot)) - safeMinDist : qint64(blockMax);

    int placedValue = snappedTarget;
    if (leftReq64 <= rightReq64) {
        const int low = static_cast<int>(qMax(qint64(blockMin), leftReq64));
        const int high = static_cast<int>(qMin(qint64(blockMax), rightReq64));
        placedValue = snapValueInBounds(snappedTarget, low, high, minimum, maximum, step, sortedMarks, snapToMarksOnly);
    } else {
        // Not enough room in this slot for minimumDistance; keep stationary handles fixed and jump across if moving past.
        const bool movingRight = targetValue >= values.at(index);
        if (movingRight) {
            while (slot < others.size()) {
                ++slot;
                const qint64 nextLeft = qint64(others.at(slot - 1)) + safeMinDist;
                const qint64 nextRight = slot < others.size() ? qint64(others.at(slot)) - safeMinDist : qint64(blockMax);
                if (nextLeft <= nextRight) {
                    placedValue = snapValueInBounds(static_cast<int>(nextLeft), static_cast<int>(nextLeft),
                                                    static_cast<int>(nextRight), minimum, maximum, step, sortedMarks, snapToMarksOnly);
                    break;
                }
            }
            if (slot == others.size() && !others.isEmpty() && qint64(others.last()) + safeMinDist > blockMax)
                return result;
        } else {
            while (slot > 0) {
                --slot;
                const qint64 prevLeft = slot > 0 ? qint64(others.at(slot - 1)) + safeMinDist : qint64(blockMin);
                const qint64 prevRight = qint64(others.at(slot)) - safeMinDist;
                if (prevLeft <= prevRight) {
                    placedValue = snapValueInBounds(static_cast<int>(prevRight), static_cast<int>(prevLeft),
                                                    static_cast<int>(prevRight), minimum, maximum, step, sortedMarks, snapToMarksOnly);
                    break;
                }
            }
            if (slot == 0 && !others.isEmpty() && qint64(others.first()) - safeMinDist < blockMin)
                return result;
        }
    }

    QVector<int> updatedBlock = others;
    updatedBlock.insert(slot, placedValue);
    for (int i = 0; i < updatedBlock.size(); ++i)
        result.values[blockStart + i] = updatedBlock.at(i);
    result.activeIndex = blockStart + slot;
    return result;
}

QVector<int> SliderMath::dragTrackSegment(const QVector<int>& startValues, const QVector<bool>& enabled, int segmentIndex,
                                          int deltaValue, int minimum, int maximum, int step,
                                          const QVector<SliderMark>& sortedMarks, bool snapToMarksOnly, int minimumDistance) {
    normalizeRange(minimum, maximum);
    const int count = startValues.size();
    if (segmentIndex < 0 || segmentIndex + 1 >= count)
        return startValues;

    const int left = segmentIndex;
    const int right = segmentIndex + 1;
    if ((left < enabled.size() && !enabled.at(left)) || (right < enabled.size() && !enabled.at(right)))
        return startValues;

    const int safeMinDist = qMax(0, minimumDistance);
    const qint64 span = qint64(startValues.at(right)) - qint64(startValues.at(left));
    const qint64 minLeft64 = left > 0 ? qint64(startValues.at(left - 1)) + safeMinDist : qint64(minimum);
    const qint64 maxRight64 = right + 1 < count ? qint64(startValues.at(right + 1)) - safeMinDist : qint64(maximum);
    const qint64 maxLeft64 = maxRight64 - span;
    if (minLeft64 > maxLeft64)
        return startValues;

    const int minLeft = static_cast<int>(qBound(qint64(minimum), minLeft64, qint64(maximum)));
    const int maxLeft = static_cast<int>(qBound(qint64(minLeft), maxLeft64, qint64(maximum)));
    const qint64 rawLeft = qBound(qint64(minLeft), qint64(startValues.at(left)) + qint64(deltaValue), qint64(maxLeft));

    int newLeft = static_cast<int>(rawLeft);
    if (!snapToMarksOnly) {
        const qint64 safeStep = normalizeStep(step);
        const qint64 snappedDelta = qRound64(double(rawLeft - startValues.at(left)) / double(safeStep)) * safeStep;
        newLeft = static_cast<int>(qBound(qint64(minLeft), qint64(startValues.at(left)) + snappedDelta, qint64(maxLeft)));
    } else {
        newLeft = snapValueInBounds(static_cast<int>(rawLeft), minLeft, maxLeft, minimum, maximum, step, sortedMarks, true);
    }

    QVector<int> result = startValues;
    result[left] = newLeft;
    result[right] = static_cast<int>(qint64(newLeft) + span);
    return result;
}

int SliderMath::findClosestHandle(const QVector<qreal>& coords, const QVector<bool>& enabled, qreal pointerCoord,
                                  qreal hitRadius, bool reverse, Qt::Orientation orientation, int preferredIndex) {
    const int count = coords.size();
    if (count == 0)
        return -1;

    const auto isEnabled = [&](int i) {
        return i >= enabled.size() || enabled.at(i);
    };

    qreal bestDist = std::numeric_limits<qreal>::max();
    QVector<int> candidates;
    for (int i = 0; i < count; ++i) {
        if (!isEnabled(i))
            continue;
        const qreal dist = std::abs(coords.at(i) - pointerCoord);
        if (dist > hitRadius)
            continue;
        if (dist + 0.5 < bestDist) {
            bestDist = dist;
            candidates.clear();
            candidates.append(i);
        } else if (std::abs(dist - bestDist) <= 0.5) {
            candidates.append(i);
        }
    }

    if (candidates.isEmpty())
        return -1;
    if (candidates.size() == 1)
        return candidates.first();

    // When handles overlap, pick the handle in the direction of the pointer offset so they can be separated.
    const qreal anchor = coords.at(candidates.first());
    const qreal offset = pointerCoord - anchor;
    if (std::abs(offset) > 0.5) {
        const bool positiveIncreasesValue = (orientation == Qt::Horizontal) ? !reverse : reverse;
        const bool wantHigherIndex = (offset > 0.0) == positiveIncreasesValue;
        return wantHigherIndex ? candidates.last() : candidates.first();
    }

    if (candidates.contains(preferredIndex))
        return preferredIndex;
    return candidates.last();
}

int SliderMath::findTrackSegment(const QVector<qreal>& coords, qreal pointerCoord, bool reverse, Qt::Orientation orientation) {
    Q_UNUSED(reverse)
    Q_UNUSED(orientation)
    if (coords.size() < 2)
        return -1;

    for (int i = 0; i + 1 < coords.size(); ++i) {
        const qreal a = qMin(coords.at(i), coords.at(i + 1));
        const qreal b = qMax(coords.at(i), coords.at(i + 1));
        if (pointerCoord >= a && pointerCoord <= b)
            return i;
    }
    return -1;
}

QVector<int> SliderMath::dotValues(int minimum, int maximum, int step, int maxDots) {
    normalizeRange(minimum, maximum);
    if (minimum == maximum || maxDots <= 0)
        return {};

    const qint64 safeStep = normalizeStep(step);
    const qint64 span = qint64(maximum) - qint64(minimum);
    const qint64 count = span / safeStep + 1;
    if (count > maxDots)
        return {};

    QVector<int> dots;
    dots.reserve(static_cast<int>(count + 1));
    for (qint64 value = minimum; value <= maximum; value += safeStep)
        dots.append(static_cast<int>(value));
    if (dots.isEmpty() || dots.last() != maximum)
        dots.append(maximum);
    return dots;
}

} // namespace animatedwidgets
