#pragma once

#include "animatedwidgets/style/surfacefill.h"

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
    SurfaceFill normalFill;
    SurfaceFill disabledFill;
    bool hasNormalFill = false;
    bool hasDisabledFill = false;
    QColor border = Qt::transparent;
    QColor disabledBorder = Qt::transparent;
    int borderWidth = 0;
    int thickness = 10;
    int cornerRadius = -1;

    SurfaceFill resolvedNormalFill() const {
        return resolveFill(normal, normalFill, hasNormalFill);
    }

    SurfaceFill resolvedDisabledFill() const {
        return resolveFill(disabled, disabledFill, hasDisabledFill);
    }

    QString normalCss() const {
        return resolvedNormalFill().toCssString();
    }

    QString disabledCss() const {
        return resolvedDisabledFill().toCssString();
    }

    void setNormalFillValue(const SurfaceFill& fill) {
        setFillValue(normal, normalFill, hasNormalFill, fill);
    }

    void setDisabledFillValue(const SurfaceFill& fill) {
        setFillValue(disabled, disabledFill, hasDisabledFill, fill);
    }

    void setNormalCss(const QString& css) {
        setNormalFillValue(SurfaceFill::fromCssString(css));
    }

    void setDisabledCss(const QString& css) {
        setDisabledFillValue(SurfaceFill::fromCssString(css));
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

struct ProgressBarFillStyle {
    QColor normal = QColor(QStringLiteral("#3478f6"));
    QColor success = QColor(QStringLiteral("#22c55e"));
    QColor warning = QColor(QStringLiteral("#f59e0b"));
    QColor error = QColor(QStringLiteral("#ef4444"));
    QColor disabled = QColor(QStringLiteral("#cbd5e1"));
    QColor buffer = QColor(52, 120, 246, 72);
    QColor disabledBuffer = QColor(203, 213, 225, 96);
    SurfaceFill normalFill;
    SurfaceFill successFill;
    SurfaceFill warningFill;
    SurfaceFill errorFill;
    SurfaceFill disabledFill;
    SurfaceFill bufferFill;
    SurfaceFill disabledBufferFill;
    bool hasNormalFill = false;
    bool hasSuccessFill = false;
    bool hasWarningFill = false;
    bool hasErrorFill = false;
    bool hasDisabledFill = false;
    bool hasBufferFill = false;
    bool hasDisabledBufferFill = false;

    SurfaceFill resolvedNormalFill() const {
        return resolveFill(normal, normalFill, hasNormalFill);
    }

    SurfaceFill resolvedSuccessFill() const {
        return resolveFill(success, successFill, hasSuccessFill);
    }

    SurfaceFill resolvedWarningFill() const {
        return resolveFill(warning, warningFill, hasWarningFill);
    }

    SurfaceFill resolvedErrorFill() const {
        return resolveFill(error, errorFill, hasErrorFill);
    }

    SurfaceFill resolvedDisabledFill() const {
        return resolveFill(disabled, disabledFill, hasDisabledFill);
    }

    SurfaceFill resolvedBufferFill() const {
        return resolveFill(buffer, bufferFill, hasBufferFill);
    }

    SurfaceFill resolvedDisabledBufferFill() const {
        return resolveFill(disabledBuffer, disabledBufferFill, hasDisabledBufferFill);
    }

    QString normalCss() const {
        return resolvedNormalFill().toCssString();
    }

    QString successCss() const {
        return resolvedSuccessFill().toCssString();
    }

    QString warningCss() const {
        return resolvedWarningFill().toCssString();
    }

    QString errorCss() const {
        return resolvedErrorFill().toCssString();
    }

    QString disabledCss() const {
        return resolvedDisabledFill().toCssString();
    }

    QString bufferCss() const {
        return resolvedBufferFill().toCssString();
    }

    QString disabledBufferCss() const {
        return resolvedDisabledBufferFill().toCssString();
    }

    void setNormalFillValue(const SurfaceFill& fill) {
        setFillValue(normal, normalFill, hasNormalFill, fill);
    }

    void setSuccessFillValue(const SurfaceFill& fill) {
        setFillValue(success, successFill, hasSuccessFill, fill);
    }

    void setWarningFillValue(const SurfaceFill& fill) {
        setFillValue(warning, warningFill, hasWarningFill, fill);
    }

    void setErrorFillValue(const SurfaceFill& fill) {
        setFillValue(error, errorFill, hasErrorFill, fill);
    }

    void setDisabledFillValue(const SurfaceFill& fill) {
        setFillValue(disabled, disabledFill, hasDisabledFill, fill);
    }

    void setBufferFillValue(const SurfaceFill& fill) {
        setFillValue(buffer, bufferFill, hasBufferFill, fill);
    }

    void setDisabledBufferFillValue(const SurfaceFill& fill) {
        setFillValue(disabledBuffer, disabledBufferFill, hasDisabledBufferFill, fill);
    }

    void setNormalCss(const QString& css) {
        setNormalFillValue(SurfaceFill::fromCssString(css));
    }

    void setSuccessCss(const QString& css) {
        setSuccessFillValue(SurfaceFill::fromCssString(css));
    }

    void setWarningCss(const QString& css) {
        setWarningFillValue(SurfaceFill::fromCssString(css));
    }

    void setErrorCss(const QString& css) {
        setErrorFillValue(SurfaceFill::fromCssString(css));
    }

    void setDisabledCss(const QString& css) {
        setDisabledFillValue(SurfaceFill::fromCssString(css));
    }

    void setBufferCss(const QString& css) {
        setBufferFillValue(SurfaceFill::fromCssString(css));
    }

    void setDisabledBufferCss(const QString& css) {
        setDisabledBufferFillValue(SurfaceFill::fromCssString(css));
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

struct ProgressBarAppearance {
    ProgressBarTrackStyle track;
    ProgressBarFillStyle fill;
    ProgressBarTextStyle text;
    ProgressBarIconStyle icon;
    ProgressBarMotionStyle motion;
    int stateAnimationDuration = 300;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::ProgressBarAppearance)
