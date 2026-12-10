#pragma once

#include <QColor>
#include <QIcon>
#include <QMetaType>
#include <QSize>
#include <QString>

#include <functional>

namespace animatedwidgets {

using ProgressBarTextFormatter = std::function<QString(double value, double percent)>;

struct ProgressBarTrackStyle {
    QColor normal = QColor(QStringLiteral("#e5e7eb"));
    QColor disabled = QColor(QStringLiteral("#f1f5f9"));
    QColor border = Qt::transparent;
    QColor disabledBorder = Qt::transparent;
    int borderWidth = 0;
    int thickness = 10;
    int cornerRadius = -1;
};

struct ProgressBarFillStyle {
    QColor normal = QColor(QStringLiteral("#3478f6"));
    QColor success = QColor(QStringLiteral("#22c55e"));
    QColor warning = QColor(QStringLiteral("#f59e0b"));
    QColor error = QColor(QStringLiteral("#ef4444"));
    QColor disabled = QColor(QStringLiteral("#cbd5e1"));
    QColor gradientEnd;
    QColor buffer = QColor(52, 120, 246, 72);
    QColor disabledBuffer = QColor(203, 213, 225, 96);
};

struct ProgressBarTextStyle {
    QColor normal = QColor(QStringLiteral("#334155"));
    QColor inside = QColor(QStringLiteral("#ffffff"));
    QColor disabled = QColor(QStringLiteral("#94a3b8"));
    int spacing = 8;
    int insidePadding = 8;
};

struct ProgressBarIconStyle {
    QIcon successIcon;
    QIcon warningIcon;
    QIcon errorIcon;
    QSize size = QSize(16, 16);
    bool iconHint = false;
};

struct ProgressBarMotionStyle {
    QColor highlightColor = QColor(255, 255, 255, 96);
    int shimmerDuration = 1600;
    int stripeWidth = 14;
    int stripeDuration = 1000;
    int indeterminateDuration = 1400;
    double indeterminateSpan = 0.32;
};

struct ProgressBarStyle {
    ProgressBarTrackStyle track;
    ProgressBarFillStyle fill;
    ProgressBarTextStyle text;
    ProgressBarIconStyle icon;
    ProgressBarMotionStyle motion;
    int stateAnimationDuration = 300;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::ProgressBarStyle)
