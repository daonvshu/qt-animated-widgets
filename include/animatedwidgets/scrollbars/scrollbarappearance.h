#pragma once

#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QString>

namespace animatedwidgets {

/** Appearance of a horizontal or vertical scrollbar. Dimensions are in logical pixels. */
struct ScrollBarAppearance {
    QColor handleNormal = QColor(122, 132, 148, 80); // #507A8494
    QColor handleHover;
    QColor handlePressed;
    QColor handleDisabled = QColor(106, 116, 132, 96); // #606A7484
    SurfaceFill handleNormalFill;
    SurfaceFill handleHoverFill;
    SurfaceFill handlePressedFill;
    SurfaceFill handleDisabledFill;
    bool hasHandleNormalFill = false;
    bool hasHandleHoverFill = false;
    bool hasHandlePressedFill = false;
    bool hasHandleDisabledFill = false;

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

    SurfaceFill resolvedHandleNormalFill() const {
        return resolveFill(handleNormal, handleNormalFill, hasHandleNormalFill);
    }

    SurfaceFill resolvedHandleHoverFill() const {
        return resolveFill(handleHover, handleHoverFill, hasHandleHoverFill);
    }

    SurfaceFill resolvedHandlePressedFill() const {
        return resolveFill(handlePressed, handlePressedFill, hasHandlePressedFill);
    }

    SurfaceFill resolvedHandleDisabledFill() const {
        return resolveFill(handleDisabled, handleDisabledFill, hasHandleDisabledFill);
    }

    QString handleNormalCss() const {
        return resolvedHandleNormalFill().toCssString();
    }

    QString handleHoverCss() const {
        return resolvedHandleHoverFill().toCssString();
    }

    QString handlePressedCss() const {
        return resolvedHandlePressedFill().toCssString();
    }

    QString handleDisabledCss() const {
        return resolvedHandleDisabledFill().toCssString();
    }

    void setHandleNormalFillValue(const SurfaceFill& fill) {
        setFillValue(handleNormal, handleNormalFill, hasHandleNormalFill, fill);
    }

    void setHandleHoverFillValue(const SurfaceFill& fill) {
        setFillValue(handleHover, handleHoverFill, hasHandleHoverFill, fill);
    }

    void setHandlePressedFillValue(const SurfaceFill& fill) {
        setFillValue(handlePressed, handlePressedFill, hasHandlePressedFill, fill);
    }

    void setHandleDisabledFillValue(const SurfaceFill& fill) {
        setFillValue(handleDisabled, handleDisabledFill, hasHandleDisabledFill, fill);
    }

    void setHandleNormalCss(const QString& css) {
        setHandleNormalFillValue(SurfaceFill::fromCssString(css));
    }

    void setHandleHoverCss(const QString& css) {
        setHandleHoverFillValue(SurfaceFill::fromCssString(css));
    }

    void setHandlePressedCss(const QString& css) {
        setHandlePressedFillValue(SurfaceFill::fromCssString(css));
    }

    void setHandleDisabledCss(const QString& css) {
        setHandleDisabledFillValue(SurfaceFill::fromCssString(css));
    }

    bool usesSurfaceFill() const {
        const auto needsCustomPaint = [](const SurfaceFill& fill) {
            return !fill.isEmpty()
                && (fill.type() != SurfaceFill::Type::Solid
                    || fill.grainStrength() > 1e-4
                    || fill.opacity() < 1.0 - 1e-4);
        };
        const SurfaceFill normal = resolvedHandleNormalFill();
        const SurfaceFill hover = resolvedHandleHoverFill();
        const SurfaceFill pressed = resolvedHandlePressedFill();
        const SurfaceFill disabled = resolvedHandleDisabledFill();
        if (needsCustomPaint(normal) || needsCustomPaint(hover)
            || needsCustomPaint(pressed) || needsCustomPaint(disabled))
            return true;
        return !normal.isEmpty() && (hover.isEmpty() || pressed.isEmpty() || disabled.isEmpty());
    }

private:
    static SurfaceFill resolveFill(const QColor& color, const SurfaceFill& fill, bool hasFill) {
        if (hasFill)
            return fill;
        return color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none();
    }

    static void setFillValue(QColor& color, SurfaceFill& fillSlot, bool& hasFill, const SurfaceFill& fill) {
        fillSlot = fill;
        hasFill = true;
        color = fill.type() == SurfaceFill::Type::Solid ? fill.solidColor() : QColor();
    }
};

} // namespace animatedwidgets
