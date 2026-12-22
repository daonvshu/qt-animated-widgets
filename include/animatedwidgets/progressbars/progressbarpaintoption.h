#pragma once

#include "animatedwidgets/progressbars/progressbarlayoutoption.h"

#include <QColor>
#include <QIcon>
#include <QMarginsF>
#include <QRectF>
#include <QString>

namespace animatedwidgets {

enum class ProgressBarStatus {
    Normal,
    Success,
    Warning,
    Error
};

enum class ProgressBarMotionEffect {
    None,
    Shimmer,
    Stripes
};

struct ProgressBarPaintOption : ProgressBarLayoutOption {
    QRectF rect;
    QRectF contentRect;
    bool enabled = true;
    ProgressBarStatus status = ProgressBarStatus::Normal;
    ProgressBarMotionEffect motionEffect = ProgressBarMotionEffect::None;
    bool bufferVisible = false;
    double progressRatio = 0.0;
    double bufferRatio = 0.0;
    double motionPhase = 0.0;
    double indeterminateSpan = 0.32;
    QString displayText;
    QColor borderColor;
    QColor textColor;
    QColor textInsideColor;
    QColor statusColor;
    QIcon statusIcon;
    bool iconHint = false;
    QColor motionHighlightColor = QColor(255, 255, 255, 96);
    int motionStripeWidth = 14;
    // Resolved once from the renderer's contentInsets() before layout runs.
    QMarginsF contentInsets;
};

} // namespace animatedwidgets
