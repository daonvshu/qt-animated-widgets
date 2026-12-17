#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>

#include <cmath>
#include <memory>
#include <utility>

namespace animatedwidgets {

namespace {

constexpr int kDefaultHorizontalWidth = 240;
constexpr int kDefaultVerticalHeight = 180;
constexpr int kIconTextGap = 4;

QColor representativeColor(const SurfaceFill& fill, const QColor& fallback) {
    switch (fill.type()) {
        case SurfaceFill::Type::Solid:
            if (fill.solidColor().isValid())
                return fill.solidColor();
            break;
        case SurfaceFill::Type::LinearGradient:
        case SurfaceFill::Type::RadialGradient:
        case SurfaceFill::Type::ConicalGradient:
            if (!fill.stops().isEmpty() && fill.stops().first().second.isValid())
                return fill.stops().first().second;
            break;
        case SurfaceFill::Type::MeshGradient:
            if (!fill.meshPoints().isEmpty() && fill.meshPoints().first().color.isValid())
                return fill.meshPoints().first().color;
            break;
        case SurfaceFill::Type::AuroraGradient:
            if (!fill.auroraRibbons().isEmpty() && fill.auroraRibbons().first().color.isValid())
                return fill.auroraRibbons().first().color;
            if (fill.auroraBaseColor().isValid())
                return fill.auroraBaseColor();
            break;
        case SurfaceFill::Type::Image:
        case SurfaceFill::Type::None:
            break;
    }
    return fallback;
}

} // namespace

struct ProgressBar2::Private {
    explicit Private(ProgressBar2* owner)
        : m_glass(std::make_unique<GlassSurface>(owner))
    {
    }

    ValueTransition m_valueTransition;
    ValueTransition m_secondaryTransition;
    SurfaceFillTransition m_trackFill;
    ValueTransition m_borderColor;
    SurfaceFillTransition m_fill;
    SurfaceFillTransition m_bufferFill;
    ValueTransition m_textColor;
    QVariantAnimation m_motion;
    std::unique_ptr<GlassSurface> m_glass;

    ProgressBarStyle m_style;
    ProgressBarTextFormatter m_textFormatter;

    bool m_animationEnabled = true;
    bool m_settingRealValue = false;
    double m_realValue = 0.0;
    int m_valueDecimals = 0;
    double m_secondaryValue = 0.0;
    bool m_secondaryValueVisible = false;

    Status m_status = Status::Normal;
    bool m_statusIconVisible = false;
    TextPlacement m_textPlacement = TextPlacement::Outside;
    MotionEffect m_motionEffect = MotionEffect::None;
    int m_stepCount = 0;
    int m_stepSpacing = 4;

    int m_lastMinimum = 0;
    int m_lastMaximum = 100;
    double m_motionPhase = 0.0;
};

ProgressBar2::ProgressBar2(QWidget* parent)
    : QProgressBar(parent)
    , d(new Private(this))
{
    d->m_glass->setTargetRectProvider([this] {
        QRectF trackRect;
        QRectF infoRect;
        QRectF iconRect;
        computeLayoutRects(trackRect, infoRect, iconRect);
        return trackRect;
    });
    d->m_valueTransition.setParent(this);
    d->m_secondaryTransition.setParent(this);
    d->m_trackFill.setParent(this);
    d->m_borderColor.setParent(this);
    d->m_fill.setParent(this);
    d->m_bufferFill.setParent(this);
    d->m_textColor.setParent(this);
    d->m_motion.setParent(this);

    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = qMax(double(minimum()), double(value()));
    d->m_secondaryValue = double(minimum());

    d->m_valueTransition.setDuration(300);
    d->m_valueTransition.setEasingCurve(QEasingCurve::OutCubic);
    d->m_valueTransition.setTarget(d->m_realValue, true);

    d->m_secondaryTransition.setDuration(300);
    d->m_secondaryTransition.setEasingCurve(QEasingCurve::OutCubic);
    d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);

    d->m_trackFill.setDuration(300);
    d->m_fill.setDuration(300);
    d->m_bufferFill.setDuration(300);
    ColorTransitionUtils::configure(d->m_borderColor);
    ColorTransitionUtils::configure(d->m_textColor);

    d->m_motion.setStartValue(0.0);
    d->m_motion.setEndValue(1.0);
    d->m_motion.setLoopCount(-1);

    connect(&d->m_valueTransition, &ValueTransition::valueChanged, this, [this] {
        updateMotionState();
        update();
    });
    connect(&d->m_secondaryTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_trackFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_borderColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_fill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_bufferFill, &SurfaceFillTransition::updated, this, [this] { update(); });
    connect(&d->m_textColor, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(&d->m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        d->m_motionPhase = value.toDouble();
        update();
    });

    connect(this, &QProgressBar::valueChanged, this, [this](int newValue) {
        if (d->m_settingRealValue)
            return;
        if (d->m_realValue != double(newValue)) {
            d->m_realValue = double(newValue);
            emit realValueChanged(d->m_realValue);
        }
        if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum()) {
            synchronizeRange();
        } else {
            d->m_valueTransition.setTarget(d->m_realValue, !d->m_animationEnabled || isIndeterminate() || !isVisible());
            updateMotionState();
        }
    });

    refreshStateTargets(true);
}

ProgressBar2::~ProgressBar2() = default;

bool ProgressBar2::animationEnabled() const {
    return d->m_animationEnabled;
}

void ProgressBar2::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled) {
        d->m_valueTransition.setTarget(d->m_realValue, true);
        d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
        refreshStateTargets(true);
    }
    updateMotionState();
}

int ProgressBar2::animationDuration() const {
    return d->m_valueTransition.duration();
}

void ProgressBar2::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    d->m_valueTransition.setDuration(clamped);
    d->m_secondaryTransition.setDuration(clamped);
    if (clamped <= 0) {
        d->m_valueTransition.setTarget(d->m_realValue, true);
        d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
    }
}

QEasingCurve::Type ProgressBar2::animationEasingCurve() const {
    return d->m_valueTransition.easingCurve().type();
}

void ProgressBar2::setAnimationEasingCurve(QEasingCurve::Type type) {
    const QEasingCurve curve(type);
    d->m_valueTransition.setEasingCurve(curve);
    d->m_secondaryTransition.setEasingCurve(curve);
}

double ProgressBar2::realValue() const {
    return d->m_realValue;
}

void ProgressBar2::setRealValue(double value) {
    if (!std::isfinite(value) || isIndeterminate())
        return;
    const double bounded = qBound(double(minimum()), value, double(maximum()));
    if (d->m_realValue == bounded)
        return;
    d->m_realValue = bounded;
    d->m_settingRealValue = true;
    QProgressBar::setValue(int(qRound64(bounded)));
    d->m_settingRealValue = false;
    d->m_valueTransition.setTarget(bounded, !d->m_animationEnabled || !isVisible());
    updateMotionState();
    emit realValueChanged(bounded);
}

int ProgressBar2::valueDecimals() const {
    return d->m_valueDecimals;
}

void ProgressBar2::setValueDecimals(int decimals) {
    const int clamped = qBound(0, decimals, 6);
    if (d->m_valueDecimals == clamped)
        return;
    d->m_valueDecimals = clamped;
    updateGeometry();
    update();
}

double ProgressBar2::secondaryValue() const {
    return d->m_secondaryValue;
}

void ProgressBar2::setSecondaryValue(double value) {
    if (!std::isfinite(value))
        return;
    const double bounded = isIndeterminate() ? value : qBound(double(minimum()), value, double(maximum()));
    if (d->m_secondaryValue == bounded)
        return;
    d->m_secondaryValue = bounded;
    d->m_secondaryTransition.setTarget(bounded, !d->m_animationEnabled || !isVisible());
    update();
    emit secondaryValueChanged(bounded);
}

bool ProgressBar2::isSecondaryValueVisible() const {
    return d->m_secondaryValueVisible;
}

void ProgressBar2::setSecondaryValueVisible(bool visible) {
    if (d->m_secondaryValueVisible == visible)
        return;
    d->m_secondaryValueVisible = visible;
    update();
}

ProgressBar2::Status ProgressBar2::status() const {
    return d->m_status;
}

void ProgressBar2::setStatus(Status status) {
    if (int(status) < int(Status::Normal) || int(status) > int(Status::Error))
        return;
    if (d->m_status == status)
        return;
    const bool hadIcon = showsStatusIcon();
    d->m_status = status;
    refreshStateTargets();
    updateMotionState();
    if (hadIcon != showsStatusIcon())
        updateGeometry();
    update();
    emit statusChanged(status);
}

bool ProgressBar2::isStatusIconVisible() const {
    return d->m_statusIconVisible;
}

void ProgressBar2::setStatusIconVisible(bool visible) {
    if (d->m_statusIconVisible == visible)
        return;
    d->m_statusIconVisible = visible;
    updateGeometry();
    update();
}

ProgressBar2::TextPlacement ProgressBar2::textPlacement() const {
    return d->m_textPlacement;
}

void ProgressBar2::setTextPlacement(TextPlacement placement) {
    if (int(placement) < int(TextPlacement::Outside) || int(placement) > int(TextPlacement::InsideFollow))
        return;
    if (d->m_textPlacement == placement)
        return;
    d->m_textPlacement = placement;
    updateGeometry();
    update();
}

ProgressBar2::MotionEffect ProgressBar2::motionEffect() const {
    return d->m_motionEffect;
}

void ProgressBar2::setMotionEffect(MotionEffect effect) {
    if (int(effect) < int(MotionEffect::None) || int(effect) > int(MotionEffect::Stripes))
        return;
    if (d->m_motionEffect == effect)
        return;
    d->m_motionEffect = effect;
    updateMotionState();
    update();
}

int ProgressBar2::stepCount() const {
    return d->m_stepCount;
}

void ProgressBar2::setStepCount(int count) {
    const int clamped = qMax(0, count);
    if (d->m_stepCount == clamped)
        return;
    d->m_stepCount = clamped;
    update();
}

int ProgressBar2::stepSpacing() const {
    return d->m_stepSpacing;
}

void ProgressBar2::setStepSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (d->m_stepSpacing == clamped)
        return;
    d->m_stepSpacing = clamped;
    update();
}

ProgressBarTextFormatter ProgressBar2::textFormatter() const {
    return d->m_textFormatter;
}

void ProgressBar2::setTextFormatter(ProgressBarTextFormatter formatter) {
    d->m_textFormatter = std::move(formatter);
    updateGeometry();
    update();
}

const ProgressBarStyle& ProgressBar2::progressBarStyle() const {
    return d->m_style;
}

void ProgressBar2::setProgressBarStyle(const ProgressBarStyle& style) {
    d->m_style = style;
    applyStyleUpdate(true);
}

int ProgressBar2::stateAnimationDuration() const {
    return d->m_style.stateAnimationDuration;
}

void ProgressBar2::setStateAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_style.stateAnimationDuration == clamped)
        return;
    d->m_style.stateAnimationDuration = clamped;
    applyStyleUpdate(false);
}

QString ProgressBar2::trackNormal() const {
    return d->m_style.track.normalCss();
}

void ProgressBar2::setTrackNormal(const QString& css) {
    setTrackNormalFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setTrackNormal(const QColor& color) {
    setTrackNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::trackNormalFill() const {
    return d->m_style.track.resolvedNormalFill();
}

void ProgressBar2::setTrackNormalFill(const SurfaceFill& fill) {
    if (d->m_style.track.resolvedNormalFill() == fill && d->m_style.track.hasNormalFill)
        return;
    d->m_style.track.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::trackDisabled() const {
    return d->m_style.track.disabledCss();
}

void ProgressBar2::setTrackDisabled(const QString& css) {
    setTrackDisabledFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setTrackDisabled(const QColor& color) {
    setTrackDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::trackDisabledFill() const {
    return d->m_style.track.resolvedDisabledFill();
}

void ProgressBar2::setTrackDisabledFill(const SurfaceFill& fill) {
    if (d->m_style.track.resolvedDisabledFill() == fill && d->m_style.track.hasDisabledFill)
        return;
    d->m_style.track.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QColor ProgressBar2::trackBorder() const {
    return d->m_style.track.border;
}

void ProgressBar2::setTrackBorder(const QColor& color) {
    if (d->m_style.track.border == color)
        return;
    d->m_style.track.border = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::trackDisabledBorder() const {
    return d->m_style.track.disabledBorder;
}

void ProgressBar2::setTrackDisabledBorder(const QColor& color) {
    if (d->m_style.track.disabledBorder == color)
        return;
    d->m_style.track.disabledBorder = color;
    applyStyleUpdate(false);
}

int ProgressBar2::trackBorderWidth() const {
    return d->m_style.track.borderWidth;
}

void ProgressBar2::setTrackBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (d->m_style.track.borderWidth == clamped)
        return;
    d->m_style.track.borderWidth = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::trackThickness() const {
    return d->m_style.track.thickness;
}

void ProgressBar2::setTrackThickness(int thickness) {
    const int clamped = qMax(2, thickness);
    if (d->m_style.track.thickness == clamped)
        return;
    d->m_style.track.thickness = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::trackCornerRadius() const {
    return d->m_style.track.cornerRadius;
}

void ProgressBar2::setTrackCornerRadius(int radius) {
    const int clamped = qMax(-1, radius);
    if (d->m_style.track.cornerRadius == clamped)
        return;
    d->m_style.track.cornerRadius = clamped;
    applyStyleUpdate(false);
}

QString ProgressBar2::fillNormal() const {
    return d->m_style.fill.normalCss();
}

void ProgressBar2::setFillNormal(const QString& css) {
    setFillNormalFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillNormal(const QColor& color) {
    setFillNormalFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillNormalFill() const {
    return d->m_style.fill.resolvedNormalFill();
}

void ProgressBar2::setFillNormalFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedNormalFill() == fill && d->m_style.fill.hasNormalFill)
        return;
    d->m_style.fill.setNormalFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillSuccess() const {
    return d->m_style.fill.successCss();
}

void ProgressBar2::setFillSuccess(const QString& css) {
    setFillSuccessFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillSuccess(const QColor& color) {
    setFillSuccessFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillSuccessFill() const {
    return d->m_style.fill.resolvedSuccessFill();
}

void ProgressBar2::setFillSuccessFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedSuccessFill() == fill && d->m_style.fill.hasSuccessFill)
        return;
    d->m_style.fill.setSuccessFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillWarning() const {
    return d->m_style.fill.warningCss();
}

void ProgressBar2::setFillWarning(const QString& css) {
    setFillWarningFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillWarning(const QColor& color) {
    setFillWarningFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillWarningFill() const {
    return d->m_style.fill.resolvedWarningFill();
}

void ProgressBar2::setFillWarningFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedWarningFill() == fill && d->m_style.fill.hasWarningFill)
        return;
    d->m_style.fill.setWarningFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillError() const {
    return d->m_style.fill.errorCss();
}

void ProgressBar2::setFillError(const QString& css) {
    setFillErrorFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillError(const QColor& color) {
    setFillErrorFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillErrorFill() const {
    return d->m_style.fill.resolvedErrorFill();
}

void ProgressBar2::setFillErrorFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedErrorFill() == fill && d->m_style.fill.hasErrorFill)
        return;
    d->m_style.fill.setErrorFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillDisabled() const {
    return d->m_style.fill.disabledCss();
}

void ProgressBar2::setFillDisabled(const QString& css) {
    setFillDisabledFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillDisabled(const QColor& color) {
    setFillDisabledFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillDisabledFill() const {
    return d->m_style.fill.resolvedDisabledFill();
}

void ProgressBar2::setFillDisabledFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedDisabledFill() == fill && d->m_style.fill.hasDisabledFill)
        return;
    d->m_style.fill.setDisabledFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillBuffer() const {
    return d->m_style.fill.bufferCss();
}

void ProgressBar2::setFillBuffer(const QString& css) {
    setFillBufferFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillBuffer(const QColor& color) {
    setFillBufferFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillBufferFill() const {
    return d->m_style.fill.resolvedBufferFill();
}

void ProgressBar2::setFillBufferFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedBufferFill() == fill && d->m_style.fill.hasBufferFill)
        return;
    d->m_style.fill.setBufferFillValue(fill);
    applyStyleUpdate(false);
}

QString ProgressBar2::fillDisabledBuffer() const {
    return d->m_style.fill.disabledBufferCss();
}

void ProgressBar2::setFillDisabledBuffer(const QString& css) {
    setFillDisabledBufferFill(SurfaceFill::fromCssString(css));
}

void ProgressBar2::setFillDisabledBuffer(const QColor& color) {
    setFillDisabledBufferFill(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

SurfaceFill ProgressBar2::fillDisabledBufferFill() const {
    return d->m_style.fill.resolvedDisabledBufferFill();
}

void ProgressBar2::setFillDisabledBufferFill(const SurfaceFill& fill) {
    if (d->m_style.fill.resolvedDisabledBufferFill() == fill && d->m_style.fill.hasDisabledBufferFill)
        return;
    d->m_style.fill.setDisabledBufferFillValue(fill);
    applyStyleUpdate(false);
}

QColor ProgressBar2::textNormal() const {
    return d->m_style.text.normal;
}

void ProgressBar2::setTextNormal(const QColor& color) {
    if (d->m_style.text.normal == color)
        return;
    d->m_style.text.normal = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::textInside() const {
    return d->m_style.text.inside;
}

void ProgressBar2::setTextInside(const QColor& color) {
    if (d->m_style.text.inside == color)
        return;
    d->m_style.text.inside = color;
    applyStyleUpdate(false);
}

QColor ProgressBar2::textDisabled() const {
    return d->m_style.text.disabled;
}

void ProgressBar2::setTextDisabled(const QColor& color) {
    if (d->m_style.text.disabled == color)
        return;
    d->m_style.text.disabled = color;
    applyStyleUpdate(false);
}

int ProgressBar2::textSpacing() const {
    return d->m_style.text.spacing;
}

void ProgressBar2::setTextSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (d->m_style.text.spacing == clamped)
        return;
    d->m_style.text.spacing = clamped;
    applyStyleUpdate(true);
}

int ProgressBar2::textInsidePadding() const {
    return d->m_style.text.insidePadding;
}

void ProgressBar2::setTextInsidePadding(int padding) {
    const int clamped = qMax(0, padding);
    if (d->m_style.text.insidePadding == clamped)
        return;
    d->m_style.text.insidePadding = clamped;
    applyStyleUpdate(true);
}

QIcon ProgressBar2::iconSuccess() const {
    return d->m_style.icon.successIcon;
}

void ProgressBar2::setIconSuccess(const QIcon& icon) {
    d->m_style.icon.successIcon = icon;
    applyStyleUpdate(false);
}

QIcon ProgressBar2::iconWarning() const {
    return d->m_style.icon.warningIcon;
}

void ProgressBar2::setIconWarning(const QIcon& icon) {
    d->m_style.icon.warningIcon = icon;
    applyStyleUpdate(false);
}

QIcon ProgressBar2::iconError() const {
    return d->m_style.icon.errorIcon;
}

void ProgressBar2::setIconError(const QIcon& icon) {
    d->m_style.icon.errorIcon = icon;
    applyStyleUpdate(false);
}

QSize ProgressBar2::iconSize() const {
    return d->m_style.icon.size;
}

void ProgressBar2::setIconSize(const QSize& size) {
    if (d->m_style.icon.size == size)
        return;
    d->m_style.icon.size = size;
    applyStyleUpdate(true);
}

bool ProgressBar2::iconHint() const {
    return d->m_style.icon.iconHint;
}

void ProgressBar2::setIconHint(bool enabled) {
    if (d->m_style.icon.iconHint == enabled)
        return;
    d->m_style.icon.iconHint = enabled;
    applyStyleUpdate(false);
}

QColor ProgressBar2::motionHighlightColor() const {
    return d->m_style.motion.highlightColor;
}

void ProgressBar2::setMotionHighlightColor(const QColor& color) {
    if (d->m_style.motion.highlightColor == color)
        return;
    d->m_style.motion.highlightColor = color;
    applyStyleUpdate(false);
}

int ProgressBar2::motionShimmerDuration() const {
    return d->m_style.motion.shimmerDuration;
}

void ProgressBar2::setMotionShimmerDuration(int duration) {
    const int clamped = qMax(100, duration);
    if (d->m_style.motion.shimmerDuration == clamped)
        return;
    d->m_style.motion.shimmerDuration = clamped;
    updateMotionState();
}

int ProgressBar2::motionStripeWidth() const {
    return d->m_style.motion.stripeWidth;
}

void ProgressBar2::setMotionStripeWidth(int width) {
    const int clamped = qMax(4, width);
    if (d->m_style.motion.stripeWidth == clamped)
        return;
    d->m_style.motion.stripeWidth = clamped;
    update();
}

int ProgressBar2::motionStripeDuration() const {
    return d->m_style.motion.stripeDuration;
}

void ProgressBar2::setMotionStripeDuration(int duration) {
    const int clamped = qMax(100, duration);
    if (d->m_style.motion.stripeDuration == clamped)
        return;
    d->m_style.motion.stripeDuration = clamped;
    updateMotionState();
}

int ProgressBar2::motionIndeterminateDuration() const {
    return d->m_style.motion.indeterminateDuration;
}

void ProgressBar2::setMotionIndeterminateDuration(int duration) {
    const int clamped = qMax(200, duration);
    if (d->m_style.motion.indeterminateDuration == clamped)
        return;
    d->m_style.motion.indeterminateDuration = clamped;
    updateMotionState();
}

double ProgressBar2::motionIndeterminateSpan() const {
    return d->m_style.motion.indeterminateSpan;
}

void ProgressBar2::setMotionIndeterminateSpan(double span) {
    if (!std::isfinite(span))
        return;
    const double clamped = qBound(0.1, span, 0.8);
    if (qFuzzyCompare(d->m_style.motion.indeterminateSpan, clamped))
        return;
    d->m_style.motion.indeterminateSpan = clamped;
    update();
}

GlassStyle ProgressBar2::glassStyle() const {
    return d->m_glass->glassStyle();
}

void ProgressBar2::setGlassStyle(const GlassStyle& style) {
    d->m_glass->setGlassStyle(style);
}

bool ProgressBar2::isGlassEnabled() const {
    return d->m_glass->isEnabled();
}

void ProgressBar2::setGlassEnabled(bool enabled) {
    d->m_glass->setEnabled(enabled);
}

double ProgressBar2::glassBlurRadius() const {
    return d->m_glass->blurRadius();
}

void ProgressBar2::setGlassBlurRadius(double radius) {
    d->m_glass->setBlurRadius(radius);
}

double ProgressBar2::glassDownsampleRatio() const {
    return d->m_glass->downsampleRatio();
}

void ProgressBar2::setGlassDownsampleRatio(double ratio) {
    d->m_glass->setDownsampleRatio(ratio);
}

QColor ProgressBar2::glassTint() const {
    return d->m_glass->tint();
}

void ProgressBar2::setGlassTint(const QColor& color) {
    d->m_glass->setTint(color);
}

double ProgressBar2::glassSaturation() const {
    return d->m_glass->saturation();
}

void ProgressBar2::setGlassSaturation(double saturation) {
    d->m_glass->setSaturation(saturation);
}

double ProgressBar2::glassBrightness() const {
    return d->m_glass->brightness();
}

void ProgressBar2::setGlassBrightness(double brightness) {
    d->m_glass->setBrightness(brightness);
}

double ProgressBar2::glassHue() const {
    return d->m_glass->hueDegrees();
}

void ProgressBar2::setGlassHue(double degrees) {
    d->m_glass->setHueDegrees(degrees);
}

bool ProgressBar2::glassEdgeHighlight() const {
    return d->m_glass->edgeHighlight();
}

void ProgressBar2::setGlassEdgeHighlight(bool enabled) {
    d->m_glass->setEdgeHighlight(enabled);
}

QColor ProgressBar2::glassEdgeHighlightColor() const {
    return d->m_glass->edgeHighlightColor();
}

void ProgressBar2::setGlassEdgeHighlightColor(const QColor& color) {
    d->m_glass->setEdgeHighlightColor(color);
}

bool ProgressBar2::isGlassRealtime() const {
    return d->m_glass->isRealtime();
}

void ProgressBar2::setGlassRealtime(bool realtime) {
    d->m_glass->setRealtime(realtime);
}

GlassSurface* ProgressBar2::glassSurface() const {
    return d->m_glass.get();
}

void ProgressBar2::refreshGlassBackdrop() {
    d->m_glass->refreshBackdrop();
}

QSize ProgressBar2::sizeHint() const {
    const QFontMetricsF fm(font());
    const int textH = qCeil(fm.height());
    const bool showText = isTextVisible() && !isIndeterminate();
    const bool showIcon = showsStatusIcon();
    const QSize iconSz(qMax(1, d->m_style.icon.size.width()), qMax(1, d->m_style.icon.size.height()));
    const int spacing = qMax(0, d->m_style.text.spacing);
    const bool insideText = showText && (d->m_textPlacement == TextPlacement::Inside || d->m_textPlacement == TextPlacement::InsideFollow);

    int trackExtent = qMax(2, d->m_style.track.thickness);
    if (orientation() == Qt::Horizontal) {
        if (insideText)
            trackExtent = qMax(trackExtent, textH + 4);
        int cross = trackExtent;
        if (showText && d->m_textPlacement == TextPlacement::Outside)
            cross = qMax(cross, textH);
        if (showIcon)
            cross = qMax(cross, iconSz.height());
        return QSize(kDefaultHorizontalWidth, cross + 2);
    }

    const QSize outsideText = (showText && d->m_textPlacement == TextPlacement::Outside) ? measureOutsideText() : QSize();
    int cross = trackExtent;
    if (outsideText.isValid())
        cross = qMax(cross, outsideText.width());
    if (showIcon)
        cross = qMax(cross, iconSz.width());
    int extraH = 0;
    if (outsideText.isValid() || showIcon) {
        extraH += spacing;
        if (outsideText.isValid())
            extraH += outsideText.height();
        if (showIcon)
            extraH += (outsideText.isValid() ? kIconTextGap : 0) + iconSz.height();
    }
    return QSize(cross + 2, kDefaultVerticalHeight + extraH);
}

QSize ProgressBar2::minimumSizeHint() const {
    const QSize hint = sizeHint();
    if (orientation() == Qt::Horizontal) {
        const bool showText = isTextVisible() && !isIndeterminate();
        const bool showIcon = showsStatusIcon();
        int minW = 60;
        if (showText && d->m_textPlacement == TextPlacement::Outside)
            minW += qMax(0, d->m_style.text.spacing) + measureOutsideText().width();
        if (showIcon)
            minW += (showText && d->m_textPlacement == TextPlacement::Outside ? kIconTextGap : qMax(0, d->m_style.text.spacing))
                + qMax(1, d->m_style.icon.size.width());
        return QSize(minW, hint.height());
    }
    return QSize(hint.width(), 60);
}

bool ProgressBar2::event(QEvent* event) {
    if (d) {
        switch (event->type()) {
            case QEvent::EnabledChange:
                refreshStateTargets();
                updateMotionState();
                update();
                break;
            case QEvent::FontChange:
            case QEvent::StyleChange:
            case QEvent::LayoutDirectionChange:
                updateGeometry();
                update();
                break;
            default:
                break;
        }
    }
    return QProgressBar::event(event);
}

void ProgressBar2::showEvent(QShowEvent* event) {
    QProgressBar::showEvent(event);
    refreshStateTargets(true);
    updateMotionState();
}

void ProgressBar2::hideEvent(QHideEvent* event) {
    QProgressBar::hideEvent(event);
    d->m_motion.stop();
}

void ProgressBar2::paintEvent(QPaintEvent*) {
    if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum())
        synchronizeRange();

    const bool indeterminate = isIndeterminate();
    const bool showText = isTextVisible() && !indeterminate;
    const bool showIcon = showsStatusIcon();
    const double displayed = indeterminate ? 0.0 : qBound(double(minimum()), animatedValue(), double(maximum()));
    const double span = double(maximum()) - double(minimum());
    const double ratio = (!indeterminate && span > 0.0) ? qBound(0.0, (displayed - double(minimum())) / span, 1.0) : 0.0;
    const double bufVal = (!indeterminate && d->m_secondaryValueVisible)
        ? qBound(double(minimum()), animatedSecondaryValue(), double(maximum()))
        : double(minimum());
    const double bufRatio = (!indeterminate && d->m_secondaryValueVisible && span > 0.0)
        ? qBound(0.0, (bufVal - double(minimum())) / span, 1.0)
        : 0.0;
    const QString text = showText ? formatDisplayText(displayed) : QString();

    QRectF trackRect;
    QRectF infoRect;
    QRectF iconRect;
    computeLayoutRects(trackRect, infoRect, iconRect);

    const qreal radius = resolvedCornerRadius(trackRect);
    const QRectF fillRect = indeterminate ? QRectF() : subProgressRect(trackRect, 0.0, ratio);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (d->m_stepCount >= 2 && !indeterminate) {
        const int steps = d->m_stepCount;
        const qreal gap = qreal(qMax(0, d->m_stepSpacing));
        const qreal totalLen = orientation() == Qt::Horizontal ? trackRect.width() : trackRect.height();
        const qreal segLen = qMax(2.0, (totalLen - gap * (steps - 1)) / qreal(steps));

        for (int i = 0; i < steps; ++i) {
            const int visualIdx = invertedAppearance() ? (steps - 1 - i) : i;
            QRectF segRect;
            if (orientation() == Qt::Horizontal) {
                const qreal x = trackRect.left() + visualIdx * (segLen + gap);
                segRect = QRectF(x, trackRect.top(), segLen, trackRect.height());
            } else {
                const qreal y = trackRect.bottom() - (visualIdx + 1) * segLen - visualIdx * gap;
                segRect = QRectF(trackRect.left(), y, trackRect.width(), segLen);
            }
            const qreal segRadius = resolvedCornerRadius(segRect);
            drawTrack(painter, segRect, segRadius);

            const double segBuf = d->m_secondaryValueVisible ? qBound(0.0, bufRatio * steps - i, 1.0) : 0.0;
            if (segBuf > 0.0)
                drawBuffer(painter, segRect, segRadius, segBuf);

            const double segFill = qBound(0.0, ratio * steps - i, 1.0);
            if (segFill > 0.0)
                drawFill(painter, segRect, segRadius, segFill);
        }
    } else {
        drawTrack(painter, trackRect, radius);
        if (indeterminate) {
            drawIndeterminate(painter, trackRect, radius, d->m_motionPhase);
        } else {
            if (d->m_secondaryValueVisible && bufRatio > 0.0)
                drawBuffer(painter, trackRect, radius, bufRatio);
            if (ratio > 0.0)
                drawFill(painter, trackRect, radius, ratio);
        }
    }

    if (showIcon && !iconRect.isEmpty())
        drawStatusIcon(painter, iconRect);
    if (showText && !text.isEmpty())
        drawText(painter, trackRect, fillRect, infoRect, text);
}

void ProgressBar2::drawTrack(QPainter& painter, const QRectF& trackRect, qreal radius) {
    const QColor borderCol = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    const int bw = (borderCol.isValid() && borderCol.alpha() > 0) ? qMax(0, d->m_style.track.borderWidth) : 0;

    painter.save();
    if (bw > 0) {
        const qreal inset = bw / 2.0;
        const QRectF stroked = trackRect.adjusted(inset, inset, -inset, -inset);
        const qreal strokedRadius = qMax(0.0, radius - inset);
        if (d->m_glass->isEnabled())
            d->m_glass->paintBackdrop(painter, stroked, strokedRadius, false);
        if (d->m_trackFill.isActive())
            d->m_trackFill.paint(painter, stroked, strokedRadius, false);
        painter.setPen(QPen(borderCol, qreal(bw)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(stroked, strokedRadius, strokedRadius);
        if (d->m_glass->isEnabled())
            d->m_glass->paintEdgeHighlight(painter, stroked, strokedRadius, qreal(bw), false);
    } else {
        if (d->m_glass->isEnabled())
            d->m_glass->paintBackdrop(painter, trackRect, radius, false);
        if (d->m_trackFill.isActive())
            d->m_trackFill.paint(painter, trackRect, radius, false);
        if (d->m_glass->isEnabled())
            d->m_glass->paintEdgeHighlight(painter, trackRect, radius, 1.0, false);
    }
    painter.restore();
}

void ProgressBar2::drawBuffer(QPainter& painter, const QRectF& trackRect, qreal radius, double bufferRatio) {
    const QColor borderCol = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    const qreal bw = (borderCol.isValid() && borderCol.alpha() > 0) ? qreal(qMax(0, d->m_style.track.borderWidth)) : 0.0;
    const QRectF innerRect = trackRect.adjusted(bw, bw, -bw, -bw);
    if (innerRect.width() <= 0.0 || innerRect.height() <= 0.0)
        return;

    const qreal innerRadius = qMax(0.0, radius - bw);
    const QRectF bufRect = subProgressRect(innerRect, 0.0, bufferRatio);
    if (bufRect.width() <= 0.0 || bufRect.height() <= 0.0 || !d->m_bufferFill.isActive())
        return;

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(innerRect, innerRadius, innerRadius);
    painter.setClipPath(clip);
    const qreal bufRadius = qMin(innerRadius, qMin(bufRect.width(), bufRect.height()) / 2.0);
    QPainterPath bufPath;
    bufPath.addRoundedRect(bufRect, bufRadius, bufRadius);
    d->m_bufferFill.paint(painter, bufPath, innerRect);
    painter.restore();
}

void ProgressBar2::drawFill(QPainter& painter, const QRectF& trackRect, qreal radius, double progressRatio) {
    const QColor borderCol = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    const qreal bw = (borderCol.isValid() && borderCol.alpha() > 0) ? qreal(qMax(0, d->m_style.track.borderWidth)) : 0.0;
    const QRectF innerRect = trackRect.adjusted(bw, bw, -bw, -bw);
    if (innerRect.width() <= 0.0 || innerRect.height() <= 0.0)
        return;

    const qreal innerRadius = qMax(0.0, radius - bw);
    const QRectF fillRect = subProgressRect(innerRect, 0.0, progressRatio);
    if (fillRect.width() <= 0.0 || fillRect.height() <= 0.0)
        return;

    const qreal fillRadius = qMin(innerRadius, qMin(fillRect.width(), fillRect.height()) / 2.0);
    QPainterPath clip;
    clip.addRoundedRect(innerRect, innerRadius, innerRadius);
    QPainterPath fillPath;
    fillPath.addRoundedRect(fillRect, fillRadius, fillRadius);

    if (d->m_fill.isActive()) {
        painter.save();
        painter.setClipPath(clip);
        d->m_fill.paint(painter, fillPath, innerRect);
        painter.restore();
    }

    if (d->m_motionEffect != MotionEffect::None && isEnabled() && d->m_status != Status::Success && d->m_status != Status::Error) {
        drawMotionOverlay(painter, fillRect, clip.intersected(fillPath));
    }
}

void ProgressBar2::drawMotionOverlay(QPainter& painter, const QRectF& fillClipRect, const QPainterPath& trackClipPath) {
    if (fillClipRect.width() <= 0.0 || fillClipRect.height() <= 0.0)
        return;

    const QColor highlight = d->m_style.motion.highlightColor;
    if (!highlight.isValid() || highlight.alpha() <= 0)
        return;

    painter.save();
    painter.setClipPath(trackClipPath);
    painter.setPen(Qt::NoPen);

    if (d->m_motionEffect == MotionEffect::Shimmer) {
        const qreal len = orientation() == Qt::Horizontal ? fillClipRect.width() : fillClipRect.height();
        const qreal band = qMax(24.0, len * 0.45);
        const qreal pos = -band + d->m_motionPhase * (len + band * 2.0);
        QColor edgeColor = highlight;
        edgeColor.setAlpha(0);

        QLinearGradient grad;
        if (orientation() == Qt::Horizontal) {
            const qreal startX = invertedAppearance() ? (fillClipRect.right() - pos) : (fillClipRect.left() + pos);
            const qreal endX = invertedAppearance() ? (startX - band) : (startX + band);
            grad = QLinearGradient(startX, fillClipRect.center().y(), endX, fillClipRect.center().y());
        } else {
            const qreal startY = invertedAppearance() ? (fillClipRect.top() + pos) : (fillClipRect.bottom() - pos);
            const qreal endY = invertedAppearance() ? (startY + band) : (startY - band);
            grad = QLinearGradient(fillClipRect.center().x(), startY, fillClipRect.center().x(), endY);
        }
        grad.setColorAt(0.0, edgeColor);
        grad.setColorAt(0.5, highlight);
        grad.setColorAt(1.0, edgeColor);
        painter.fillRect(fillClipRect, grad);
    } else if (d->m_motionEffect == MotionEffect::Stripes) {
        const qreal stripeW = qreal(qMax(4, d->m_style.motion.stripeWidth));
        const qreal period = stripeW * 2.0;
        const qreal offset = d->m_motionPhase * period;
        const qreal slant = fillClipRect.height();

        painter.setBrush(highlight);
        if (orientation() == Qt::Horizontal) {
            const qreal dirOffset = invertedAppearance() ? (period - offset) : offset;
            for (qreal x = fillClipRect.left() - slant - period + dirOffset; x < fillClipRect.right() + slant + period; x += period) {
                QPolygonF quad;
                quad << QPointF(x, fillClipRect.bottom())
                     << QPointF(x + stripeW, fillClipRect.bottom())
                     << QPointF(x + stripeW + slant, fillClipRect.top())
                     << QPointF(x + slant, fillClipRect.top());
                painter.drawPolygon(quad);
            }
        } else {
            const qreal vSlant = fillClipRect.width();
            const qreal dirOffset = invertedAppearance() ? offset : (period - offset);
            for (qreal y = fillClipRect.top() - vSlant - period + dirOffset; y < fillClipRect.bottom() + vSlant + period; y += period) {
                QPolygonF quad;
                quad << QPointF(fillClipRect.left(), y)
                     << QPointF(fillClipRect.left(), y + stripeW)
                     << QPointF(fillClipRect.right(), y + stripeW + vSlant)
                     << QPointF(fillClipRect.right(), y + vSlant);
                painter.drawPolygon(quad);
            }
        }
    }

    painter.restore();
}

void ProgressBar2::drawIndeterminate(QPainter& painter, const QRectF& trackRect, qreal radius, double phase) {
    const QColor borderCol = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    const qreal bw = (borderCol.isValid() && borderCol.alpha() > 0) ? qreal(qMax(0, d->m_style.track.borderWidth)) : 0.0;
    const QRectF innerRect = trackRect.adjusted(bw, bw, -bw, -bw);
    if (innerRect.width() <= 0.0 || innerRect.height() <= 0.0)
        return;

    const qreal innerRadius = qMax(0.0, radius - bw);
    const double span = qBound(0.1, d->m_style.motion.indeterminateSpan, 0.8);
    const double start = -span + phase * (1.0 + span);
    const double end = start + span;
    const QRectF barRect = subProgressRect(innerRect, start, end);
    if (!d->m_fill.isActive())
        return;

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(innerRect, innerRadius, innerRadius);
    painter.setClipPath(clip);
    const qreal barRadius = qMin(innerRadius, qMin(barRect.width(), barRect.height()) / 2.0);
    d->m_fill.paint(painter, barRect, barRadius, false);
    painter.restore();
}

void ProgressBar2::drawText(QPainter& painter, const QRectF& trackRect, const QRectF& fillRect, const QRectF& infoRect, const QString& text) {
    const QColor outsideColor = d->m_textColor.current().isValid() ? d->m_textColor.current().value<QColor>() : d->m_style.text.normal;
    const QColor insideColor = isEnabled() ? d->m_style.text.inside : d->m_style.text.disabled;

    painter.save();
    painter.setFont(font());

    if (d->m_textPlacement == TextPlacement::Outside) {
        if (!infoRect.isEmpty()) {
            painter.setPen(outsideColor);
            const Qt::Alignment align = orientation() == Qt::Horizontal ? (Qt::AlignLeft | Qt::AlignVCenter) : Qt::AlignCenter;
            painter.drawText(infoRect, align, text);
        }
        painter.restore();
        return;
    }

    const QFontMetricsF fm(font());
    const qreal textW = fm.horizontalAdvance(text);
    const qreal pad = qreal(qMax(0, d->m_style.text.insidePadding));

    if (d->m_textPlacement == TextPlacement::InsideFollow && orientation() == Qt::Horizontal) {
        if (fillRect.width() >= textW + pad * 2.0) {
            painter.setPen(insideColor);
            const QRectF textBox = fillRect.adjusted(pad, 0.0, -pad, 0.0);
            const Qt::Alignment align = invertedAppearance() ? (Qt::AlignLeft | Qt::AlignVCenter) : (Qt::AlignRight | Qt::AlignVCenter);
            painter.drawText(textBox, align, text);
        } else {
            painter.setPen(outsideColor);
            QRectF textBox;
            if (!invertedAppearance()) {
                const qreal left = qMin(fillRect.right() + pad, qMax(trackRect.left() + pad, trackRect.right() - textW - pad));
                textBox = QRectF(left, trackRect.top(), qMax(0.0, trackRect.right() - left - pad), trackRect.height());
                painter.drawText(textBox, Qt::AlignLeft | Qt::AlignVCenter, text);
            } else {
                const qreal right = qMax(fillRect.left() - pad, qMin(trackRect.right() - pad, trackRect.left() + textW + pad));
                textBox = QRectF(trackRect.left() + pad, trackRect.top(), qMax(0.0, right - trackRect.left() - pad), trackRect.height());
                painter.drawText(textBox, Qt::AlignRight | Qt::AlignVCenter, text);
            }
        }
        painter.restore();
        return;
    }

    // TextPlacement::Inside (centered inside track with dual-clip contrast across fill boundary).
    const QRectF textRect = trackRect.adjusted(pad, 0.0, -pad, 0.0);
    if (!fillRect.isEmpty()) {
        painter.save();
        painter.setClipRect(fillRect);
        painter.setPen(insideColor);
        painter.drawText(textRect, Qt::AlignCenter, text);
        painter.restore();

        QPainterPath trackPath;
        trackPath.addRect(trackRect);
        QPainterPath fillPath;
        fillPath.addRect(fillRect);
        painter.save();
        painter.setClipPath(trackPath.subtracted(fillPath));
        painter.setPen(outsideColor);
        painter.drawText(textRect, Qt::AlignCenter, text);
        painter.restore();
    } else {
        painter.setPen(outsideColor);
        painter.drawText(textRect, Qt::AlignCenter, text);
    }

    painter.restore();
}

void ProgressBar2::drawStatusIcon(QPainter& painter, const QRectF& iconRect) {
    QIcon customIcon;
    switch (d->m_status) {
        case Status::Success:
            customIcon = d->m_style.icon.successIcon;
            break;
        case Status::Warning:
            customIcon = d->m_style.icon.warningIcon;
            break;
        case Status::Error:
            customIcon = d->m_style.icon.errorIcon;
            break;
        case Status::Normal:
            return;
    }

    const QColor statusColor = representativeColor(d->m_fill.currentFill(), d->m_style.fill.normal);
    if (!customIcon.isNull()) {
        const QColor tint = d->m_style.icon.iconHint ? statusColor : QColor();
        IconPainter::draw(painter, iconRect, customIcon, tint, isEnabled() ? QIcon::Normal : QIcon::Disabled);
        return;
    }

    const qreal side = qMin(iconRect.width(), iconRect.height());
    const QRectF circle(iconRect.center().x() - side / 2.0, iconRect.center().y() - side / 2.0, side, side);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (d->m_fill.isActive()) {
        d->m_fill.paint(painter, circle, 0.0, true);
    } else {
        painter.setPen(Qt::NoPen);
        painter.setBrush(statusColor);
        painter.drawEllipse(circle);
    }

    QPen glyphPen(QColor(Qt::white), qMax(1.4, side * 0.12), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(glyphPen);
    painter.setBrush(Qt::NoBrush);

    const QPointF c = circle.center();
    const qreal r = side * 0.28;
    if (d->m_status == Status::Success) {
        QPainterPath check;
        check.moveTo(c.x() - r * 0.95, c.y() + r * 0.05);
        check.lineTo(c.x() - r * 0.2, c.y() + r * 0.8);
        check.lineTo(c.x() + r * 1.0, c.y() - r * 0.65);
        painter.drawPath(check);
    } else if (d->m_status == Status::Error) {
        const qreal dxy = r * 0.75;
        painter.drawLine(QPointF(c.x() - dxy, c.y() - dxy), QPointF(c.x() + dxy, c.y() + dxy));
        painter.drawLine(QPointF(c.x() + dxy, c.y() - dxy), QPointF(c.x() - dxy, c.y() + dxy));
    } else if (d->m_status == Status::Warning) {
        painter.drawLine(QPointF(c.x(), c.y() - r * 0.85), QPointF(c.x(), c.y() + r * 0.2));
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        const qreal dotR = qMax(1.0, side * 0.075);
        painter.drawEllipse(QPointF(c.x(), c.y() + r * 0.78), dotR, dotR);
    }

    painter.restore();
}

QString ProgressBar2::formatDisplayText(double displayedValue) const {
    const double span = double(maximum()) - double(minimum());
    const double percent = span > 0.0 ? (displayedValue - double(minimum())) * 100.0 / span : 0.0;
    if (d->m_textFormatter)
        return d->m_textFormatter(displayedValue, percent);

    QString result = format();
    result.replace(QStringLiteral("%p"), locale().toString(percent, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%v"), locale().toString(displayedValue, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%m"), locale().toString(qint64(maximum()) - qint64(minimum())));
    return result;
}

double ProgressBar2::animatedValue() const {
    return d->m_valueTransition.current().isValid() ? d->m_valueTransition.current().toDouble() : d->m_realValue;
}

double ProgressBar2::animatedSecondaryValue() const {
    return d->m_secondaryTransition.current().isValid() ? d->m_secondaryTransition.current().toDouble() : d->m_secondaryValue;
}

void ProgressBar2::synchronizeRange() {
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = isIndeterminate() ? double(minimum()) : qBound(double(minimum()), double(value()), double(maximum()));
    d->m_secondaryValue = isIndeterminate() ? double(minimum()) : qBound(double(minimum()), d->m_secondaryValue, double(maximum()));
    d->m_valueTransition.setTarget(d->m_realValue, true);
    d->m_secondaryTransition.setTarget(d->m_secondaryValue, true);
    updateMotionState();
    updateGeometry();
}

void ProgressBar2::applyStyleUpdate(bool relayout) {
    if (relayout) {
        updateGeometry();
        if (d->m_glass->isEnabled())
            d->m_glass->refreshBackdrop();
    }
    refreshStateTargets(true);
    updateMotionState();
    update();
}

void ProgressBar2::refreshStateTargets(bool immediate) {
    const int duration = d->m_animationEnabled ? qMax(0, d->m_style.stateAnimationDuration) : 0;
    const bool instant = immediate || !d->m_animationEnabled || duration <= 0 || !isVisible();

    d->m_trackFill.setDuration(duration);
    d->m_fill.setDuration(duration);
    d->m_bufferFill.setDuration(duration);
    d->m_borderColor.setDuration(duration);
    d->m_textColor.setDuration(duration);

    const bool enabled = isEnabled();
    const SurfaceFill normalTrack = d->m_style.track.resolvedNormalFill();
    const SurfaceFill disabledTrack = d->m_style.track.resolvedDisabledFill();
    const SurfaceFill trackTarget = enabled
        ? normalTrack
        : (!disabledTrack.isEmpty() ? disabledTrack : (!normalTrack.isEmpty() ? normalTrack.adjusted(100, 0.45) : SurfaceFill::none()));

    const SurfaceFill normalFill = d->m_style.fill.resolvedNormalFill();
    SurfaceFill statusFill = normalFill;
    switch (d->m_status) {
        case Status::Success: {
            const SurfaceFill success = d->m_style.fill.resolvedSuccessFill();
            if (!success.isEmpty())
                statusFill = success;
            break;
        }
        case Status::Warning: {
            const SurfaceFill warning = d->m_style.fill.resolvedWarningFill();
            if (!warning.isEmpty())
                statusFill = warning;
            break;
        }
        case Status::Error: {
            const SurfaceFill error = d->m_style.fill.resolvedErrorFill();
            if (!error.isEmpty())
                statusFill = error;
            break;
        }
        case Status::Normal:
            break;
    }

    const SurfaceFill disabledFill = d->m_style.fill.resolvedDisabledFill();
    const SurfaceFill fillTarget = enabled
        ? statusFill
        : (!disabledFill.isEmpty() ? disabledFill : (!statusFill.isEmpty() ? statusFill.adjusted(100, 0.45) : SurfaceFill::none()));

    const SurfaceFill normalBuffer = d->m_style.fill.resolvedBufferFill();
    const SurfaceFill disabledBuffer = d->m_style.fill.resolvedDisabledBufferFill();
    SurfaceFill bufferTarget;
    if (enabled) {
        bufferTarget = !normalBuffer.isEmpty()
            ? normalBuffer
            : (!normalFill.isEmpty() ? normalFill.adjusted(100, 0.30) : SurfaceFill::none());
    } else if (!disabledBuffer.isEmpty()) {
        bufferTarget = disabledBuffer;
    } else if (!normalBuffer.isEmpty()) {
        bufferTarget = normalBuffer.adjusted(100, 0.45);
    } else if (!disabledFill.isEmpty()) {
        bufferTarget = disabledFill.adjusted(100, 0.38);
    } else if (!normalFill.isEmpty()) {
        bufferTarget = normalFill.adjusted(100, 0.20);
    }

    const QColor borderTarget = enabled ? d->m_style.track.border : d->m_style.track.disabledBorder;
    const QColor textTarget = enabled ? d->m_style.text.normal : d->m_style.text.disabled;

    const QSizeF snapshotSize = size();
    const qreal dpr = devicePixelRatioF();
    d->m_trackFill.setTarget(trackTarget, instant, snapshotSize, dpr);
    d->m_fill.setTarget(fillTarget, instant, snapshotSize, dpr);
    d->m_bufferFill.setTarget(bufferTarget, instant, snapshotSize, dpr);
    ColorTransitionUtils::setTarget(d->m_borderColor, borderTarget, instant);
    ColorTransitionUtils::setTarget(d->m_textColor, textTarget, instant);
}

void ProgressBar2::updateMotionState() {
    const bool indeterminate = isIndeterminate();
    const double span = double(maximum()) - double(minimum());
    const double ratio = (!indeterminate && span > 0.0) ? qBound(0.0, (animatedValue() - double(minimum())) / span, 1.0) : 0.0;
    const bool needEffect = !indeterminate && d->m_motionEffect != MotionEffect::None && ratio > 0.0
        && d->m_status != Status::Success && d->m_status != Status::Error;
    const bool shouldRun = isVisible() && isEnabled() && d->m_animationEnabled && (indeterminate || needEffect);

    if (!shouldRun) {
        if (d->m_motion.state() == QAbstractAnimation::Running)
            d->m_motion.stop();
        return;
    }

    int targetDuration = d->m_style.motion.shimmerDuration;
    QEasingCurve::Type curve = QEasingCurve::Linear;
    if (indeterminate) {
        targetDuration = d->m_style.motion.indeterminateDuration;
        curve = QEasingCurve::InOutCubic;
    } else if (d->m_motionEffect == MotionEffect::Stripes) {
        targetDuration = d->m_style.motion.stripeDuration;
    }

    if (d->m_motion.duration() != targetDuration)
        d->m_motion.setDuration(qMax(100, targetDuration));
    if (d->m_motion.easingCurve().type() != curve)
        d->m_motion.setEasingCurve(QEasingCurve(curve));
    if (d->m_motion.state() != QAbstractAnimation::Running)
        d->m_motion.start();
}

bool ProgressBar2::isIndeterminate() const {
    return minimum() == maximum();
}

bool ProgressBar2::showsStatusIcon() const {
    return d->m_statusIconVisible && d->m_status != Status::Normal;
}

qreal ProgressBar2::resolvedCornerRadius(const QRectF& rect) const {
    const qreal maxR = qMin(rect.width(), rect.height()) / 2.0;
    if (d->m_style.track.cornerRadius < 0)
        return maxR;
    return qBound(0.0, qreal(d->m_style.track.cornerRadius), maxR);
}

QRectF ProgressBar2::subProgressRect(const QRectF& trackRect, double startRatio, double endRatio) const {
    const double s = qMin(startRatio, endRatio);
    const double e = qMax(startRatio, endRatio);
    if (orientation() == Qt::Horizontal) {
        const qreal len = trackRect.width();
        if (!invertedAppearance())
            return QRectF(trackRect.left() + len * s, trackRect.top(), len * (e - s), trackRect.height());
        return QRectF(trackRect.right() - len * e, trackRect.top(), len * (e - s), trackRect.height());
    }
    const qreal len = trackRect.height();
    if (!invertedAppearance())
        return QRectF(trackRect.left(), trackRect.bottom() - len * e, trackRect.width(), len * (e - s));
    return QRectF(trackRect.left(), trackRect.top() + len * s, trackRect.width(), len * (e - s));
}

void ProgressBar2::computeLayoutRects(QRectF& trackRect, QRectF& infoRect, QRectF& iconRect) const {
    const bool indeterminate = isIndeterminate();
    const bool showText = isTextVisible() && !indeterminate;
    const bool showIcon = showsStatusIcon();
    const QRectF bounds(rect());
    const QSize iconSz(qMax(1, d->m_style.icon.size.width()), qMax(1, d->m_style.icon.size.height()));
    const int spacing = qMax(0, d->m_style.text.spacing);
    const bool outsideText = showText && d->m_textPlacement == TextPlacement::Outside;

    trackRect = QRectF();
    infoRect = QRectF();
    iconRect = QRectF();

    if (orientation() == Qt::Horizontal) {
        const QFontMetricsF fm(font());
        const int textH = qCeil(fm.height());
        const int desiredThickness = (showText && !outsideText)
            ? qMax(qMax(2, d->m_style.track.thickness), textH + 4)
            : qMax(2, d->m_style.track.thickness);
        const qreal trackH = qMin(bounds.height(), qreal(desiredThickness));
        const qreal trackY = bounds.center().y() - trackH / 2.0;

        qreal trailingW = 0.0;
        const QSize measuredText = outsideText ? measureOutsideText() : QSize();
        if (outsideText)
            trailingW += measuredText.width();
        if (showIcon)
            trailingW += (outsideText ? kIconTextGap : 0) + iconSz.width();

        const qreal trackW = trailingW > 0.0 ? qMax(8.0, bounds.width() - trailingW - spacing) : bounds.width();
        trackRect = QRectF(bounds.left(), trackY, trackW, trackH);

        if (trailingW > 0.0) {
            qreal x = trackRect.right() + spacing;
            if (showIcon) {
                iconRect = QRectF(x, bounds.center().y() - iconSz.height() / 2.0, iconSz.width(), iconSz.height());
                x += iconSz.width() + (outsideText ? kIconTextGap : 0);
            }
            if (outsideText)
                infoRect = QRectF(x, bounds.top(), qMax(0.0, bounds.right() - x), bounds.height());
        }
        return;
    }

    const qreal trackW = qMin(bounds.width(), qreal(qMax(2, d->m_style.track.thickness)));
    const qreal trackX = bounds.center().x() - trackW / 2.0;
    const QSize measuredText = outsideText ? measureOutsideText() : QSize();

    qreal infoH = 0.0;
    if (showIcon)
        infoH += iconSz.height();
    if (outsideText)
        infoH += (showIcon ? kIconTextGap : 0) + measuredText.height();

    const qreal trackH = infoH > 0.0 ? qMax(8.0, bounds.height() - infoH - spacing) : bounds.height();
    if (!invertedAppearance()) {
        qreal y = bounds.top();
        if (showIcon) {
            iconRect = QRectF(bounds.center().x() - iconSz.width() / 2.0, y, iconSz.width(), iconSz.height());
            y += iconSz.height() + (outsideText ? kIconTextGap : 0);
        }
        if (outsideText) {
            infoRect = QRectF(bounds.left(), y, bounds.width(), measuredText.height());
            y += measuredText.height();
        }
        const qreal topY = infoH > 0.0 ? (bounds.top() + infoH + spacing) : bounds.top();
        trackRect = QRectF(trackX, topY, trackW, trackH);
    } else {
        trackRect = QRectF(trackX, bounds.top(), trackW, trackH);
        qreal y = trackRect.bottom() + spacing;
        if (showIcon) {
            iconRect = QRectF(bounds.center().x() - iconSz.width() / 2.0, y, iconSz.width(), iconSz.height());
            y += iconSz.height() + (outsideText ? kIconTextGap : 0);
        }
        if (outsideText)
            infoRect = QRectF(bounds.left(), y, bounds.width(), qMax(0.0, bounds.bottom() - y));
    }
}

QSize ProgressBar2::measureOutsideText() const {
    const QFontMetricsF fm(font());
    const QString sampleMax = formatDisplayText(double(maximum()));
    const QString sampleCur = formatDisplayText(qBound(double(minimum()), d->m_realValue, double(maximum())));
    const qreal w = qMax(fm.horizontalAdvance(sampleMax), fm.horizontalAdvance(sampleCur));
    return QSize(qCeil(w) + 2, qCeil(fm.height()));
}

} // namespace animatedwidgets
