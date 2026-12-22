#pragma once

#include "animatedwidgets/sliders/sliderlayoutoption.h"

#include <QColor>
#include <QMarginsF>
#include <QPair>
#include <QRectF>
#include <QVector>

namespace animatedwidgets {

struct SliderHandlePaintState {
    int index = 0;
    double value = 0.0;
    qreal size = 14.0;
    bool enabled = true;
    bool hovered = false;
    bool pressed = false;
    bool focused = false;
    QColor borderColor;
    QColor iconColor;
};

struct SliderTrackSegmentState {
    int index = 0;
    double startValue = 0.0;
    double endValue = 0.0;
    bool hovered = false;
    bool pressed = false;
    // Optional explicit fill when a segment overrides the shared track transition.
    SurfaceFill overrideFill;
    bool hasOverrideFill = false;
};

struct SliderPaintOption : SliderLayoutOption {
    QRectF rect;
    QRectF contentRect;
    bool enabled = true;
    bool hovered = false;
    bool included = true;
    bool showDots = false;
    bool draggableTrack = false;
    int minimum = 0;
    int maximum = 100;
    int singleStep = 1;
    int pageStep = 10;
    bool startDecorationActive = false;
    bool endDecorationActive = false;
    int topHandleIndex = -1;
    QVector<QPair<double, double>> activeRanges;
    QVector<SliderTrackSegmentState> trackSegments;
    QVector<SliderHandlePaintState> handles;
    // Resolved once from the renderer's contentInsets() before layout runs.
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
