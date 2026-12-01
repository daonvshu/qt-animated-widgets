#pragma once

#include <QColor>

namespace animatedwidgets {

/** Appearance of a horizontal or vertical scrollbar. Dimensions are in logical pixels. */
struct ScrollBarStyle {
    QColor handleNormal = QColor(122, 132, 148, 80); // #507A8494
    QColor handleHover = QColor(122, 132, 148, 128); // #807A8494
    QColor handlePressed = QColor(122, 132, 148, 168); // #A87A8494
    QColor handleDisabled = QColor(106, 116, 132, 96); // #606A7484

    int extent = 12; /**< Space reserved for the scrollbar across its orientation. */
    int handleThickness = 6; /**< Width of a vertical handle or height of a horizontal handle. */
    int minimumHandleLength = 24; /**< Minimum length along the scrollbar's orientation. */
    int cornerRadius = 3; /**< Radius of the handle corners. */
    int endInset = 2; /**< Space between the track and each end of the scrollbar. */

    int animationDuration = 300; /**< Handle color transition duration in milliseconds. */
    bool autoHideEnabled = false; /**< Whether the handle fades out when idle. */
    int autoHideDelay = 1000; /**< Time in milliseconds before the idle handle fades out. */
    int autoHideAnimationDuration = 800; /**< Handle fade-in and fade-out duration in milliseconds. */
    double idleOpacity = 0.0; /**< Idle multiplier for the handle opacity, from 0 (hidden) to 1 (unchanged). */
};

} // namespace animatedwidgets
