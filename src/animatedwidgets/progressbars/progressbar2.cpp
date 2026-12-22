#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/progressbars/internal/progressbarstylepainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QLocale>
#include <QPainter>
#include <QVariantAnimation>
#include <QtMath>

#include <cmath>
#include <memory>
#include <utility>

namespace animatedwidgets {

namespace {

ProgressBarTextPlacement toOptionTextPlacement(ProgressBar2::TextPlacement placement) {
    switch (placement) {
        case ProgressBar2::TextPlacement::Inside:
            return ProgressBarTextPlacement::Inside;
        case ProgressBar2::TextPlacement::InsideFollow:
            return ProgressBarTextPlacement::InsideFollow;
        case ProgressBar2::TextPlacement::Outside:
            break;
    }
    return ProgressBarTextPlacement::Outside;
}

ProgressBarStatus toOptionStatus(ProgressBar2::Status status) {
    switch (status) {
        case ProgressBar2::Status::Success:
            return ProgressBarStatus::Success;
        case ProgressBar2::Status::Warning:
            return ProgressBarStatus::Warning;
        case ProgressBar2::Status::Error:
            return ProgressBarStatus::Error;
        case ProgressBar2::Status::Normal:
            break;
    }
    return ProgressBarStatus::Normal;
}

ProgressBarMotionEffect toOptionMotionEffect(ProgressBar2::MotionEffect effect) {
    switch (effect) {
        case ProgressBar2::MotionEffect::Shimmer:
            return ProgressBarMotionEffect::Shimmer;
        case ProgressBar2::MotionEffect::Stripes:
            return ProgressBarMotionEffect::Stripes;
        case ProgressBar2::MotionEffect::None:
            break;
    }
    return ProgressBarMotionEffect::None;
}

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
        : m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
        m_pipeline->setGlassInitializer([owner](GlassSurface& glass) {
            glass.setTargetRectProvider([owner] {
                return owner->currentTrackRect();
            });
        });
    }

    ValueTransition m_valueTransition;
    ValueTransition m_secondaryTransition;
    SurfaceFillTransition m_trackFill;
    ValueTransition m_borderColor;
    SurfaceFillTransition m_fill;
    SurfaceFillTransition m_bufferFill;
    ValueTransition m_textColor;
    QVariantAnimation m_motion;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    RendererPtr m_renderer;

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

void ProgressBar2::setProgressBarRenderer(const RendererPtr& renderer) {
    const auto previous = progressBarRenderer();
    d->m_renderer = renderer;
    if (previous != progressBarRenderer()) {
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
        updateGeometry();
        update();
    }
}

ProgressBar2::RendererPtr ProgressBar2::progressBarRenderer() const {
    return d->m_renderer ? d->m_renderer : ProgressBarStylePainter::defaultRenderer();
}

void ProgressBar2::resetProgressBarRenderer() {
    setProgressBarRenderer({});
}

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
    updateGeometry();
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
    updateGeometry();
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
    applyStyleUpdate(true);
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
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void ProgressBar2::setGlassStyle(const GlassStyle& style) {
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
}

bool ProgressBar2::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void ProgressBar2::setGlassEnabled(bool enabled) {
    PipelineGlassUtils::setGlassEnabled(d->m_pipeline.get(), enabled);
}

double ProgressBar2::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void ProgressBar2::setGlassBlurRadius(double radius) {
    PipelineGlassUtils::setBlurRadius(d->m_pipeline.get(), radius);
}

double ProgressBar2::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void ProgressBar2::setGlassDownsampleRatio(double ratio) {
    PipelineGlassUtils::setDownsampleRatio(d->m_pipeline.get(), ratio);
}

QColor ProgressBar2::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void ProgressBar2::setGlassTint(const QColor& color) {
    PipelineGlassUtils::setTint(d->m_pipeline.get(), color);
}

double ProgressBar2::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void ProgressBar2::setGlassSaturation(double saturation) {
    PipelineGlassUtils::setSaturation(d->m_pipeline.get(), saturation);
}

double ProgressBar2::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void ProgressBar2::setGlassBrightness(double brightness) {
    PipelineGlassUtils::setBrightness(d->m_pipeline.get(), brightness);
}

double ProgressBar2::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void ProgressBar2::setGlassHue(double degrees) {
    PipelineGlassUtils::setHueDegrees(d->m_pipeline.get(), degrees);
}

bool ProgressBar2::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void ProgressBar2::setGlassEdgeHighlight(bool enabled) {
    PipelineGlassUtils::setEdgeHighlight(d->m_pipeline.get(), enabled);
}

QColor ProgressBar2::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void ProgressBar2::setGlassEdgeHighlightColor(const QColor& color) {
    PipelineGlassUtils::setEdgeHighlightColor(d->m_pipeline.get(), color);
}

bool ProgressBar2::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void ProgressBar2::setGlassRealtime(bool realtime) {
    PipelineGlassUtils::setRealtime(d->m_pipeline.get(), realtime);
}

GlassSurface* ProgressBar2::glassSurface() const {
    return PipelineGlassUtils::glassSurface(d->m_pipeline.get());
}

SurfacePipeline* ProgressBar2::surfacePipeline() const {
    return d->m_pipeline.get();
}

void ProgressBar2::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
}

QSize ProgressBar2::sizeHint() const {
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarLayoutOption option;
    initLayoutOption(option);
    return ProgressBarStylePainter::sizeHint(*this, option, *renderer);
}

QSize ProgressBar2::minimumSizeHint() const {
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarLayoutOption option;
    initLayoutOption(option);
    return ProgressBarStylePainter::minimumSizeHint(*this, option, *renderer);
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

    const RendererPtr renderer = progressBarRenderer();
    ProgressBarPaintOption option;
    initLayoutOption(option);
    option.contentInsets = ProgressBarStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    ProgressBarPaintResources resources{*this, *d->m_pipeline, d->m_trackFill, d->m_bufferFill, d->m_fill};
    ProgressBarStylePainter::draw(painter, option, *renderer, resources);
}

void ProgressBar2::initLayoutOption(ProgressBarLayoutOption& option) const {
    const bool indeterminate = isIndeterminate();
    const bool outsideText = isTextVisible() && !indeterminate && d->m_textPlacement == TextPlacement::Outside;

    option.orientation = orientation();
    option.invertedAppearance = invertedAppearance();
    option.indeterminate = indeterminate;
    option.textVisible = isTextVisible();
    option.statusIconVisible = showsStatusIcon();
    option.textPlacement = toOptionTextPlacement(d->m_textPlacement);
    option.stepCount = d->m_stepCount;
    option.stepSpacing = d->m_stepSpacing;
    option.trackThickness = d->m_style.track.thickness;
    option.trackCornerRadius = d->m_style.track.cornerRadius;
    option.trackBorderWidth = d->m_style.track.borderWidth;
    option.textSpacing = d->m_style.text.spacing;
    option.textInsidePadding = d->m_style.text.insidePadding;
    option.iconSize = d->m_style.icon.size;
    option.outsideTextSize = outsideText ? measureOutsideText() : QSize();
    option.font = font();
    option.direction = layoutDirection();
}

void ProgressBar2::initPaintOption(ProgressBarPaintOption& option) const {
    const bool indeterminate = option.indeterminate;
    const double displayed = indeterminate ? 0.0 : qBound(double(minimum()), animatedValue(), double(maximum()));
    const double span = double(maximum()) - double(minimum());
    const double ratio = (!indeterminate && span > 0.0) ? qBound(0.0, (displayed - double(minimum())) / span, 1.0) : 0.0;
    const double bufVal = (!indeterminate && d->m_secondaryValueVisible)
        ? qBound(double(minimum()), animatedSecondaryValue(), double(maximum()))
        : double(minimum());
    const double bufRatio = (!indeterminate && d->m_secondaryValueVisible && span > 0.0)
        ? qBound(0.0, (bufVal - double(minimum())) / span, 1.0)
        : 0.0;

    option.rect = QRectF(rect());
    option.contentRect = QRectF(contentsRect());
    option.enabled = isEnabled();
    option.status = toOptionStatus(d->m_status);
    option.motionEffect = toOptionMotionEffect(d->m_motionEffect);
    option.bufferVisible = d->m_secondaryValueVisible;
    option.progressRatio = ratio;
    option.bufferRatio = bufRatio;
    option.motionPhase = d->m_motionPhase;
    option.indeterminateSpan = d->m_style.motion.indeterminateSpan;
    option.displayText = (option.textVisible && !indeterminate) ? formatDisplayText(displayed) : QString();
    option.borderColor = d->m_borderColor.current().isValid() ? d->m_borderColor.current().value<QColor>() : d->m_style.track.border;
    option.textColor = d->m_textColor.current().isValid() ? d->m_textColor.current().value<QColor>() : d->m_style.text.normal;
    option.textInsideColor = option.enabled ? d->m_style.text.inside : d->m_style.text.disabled;
    option.statusColor = representativeColor(d->m_fill.currentFill(), d->m_style.fill.normal);
    option.iconHint = d->m_style.icon.iconHint;
    option.motionHighlightColor = d->m_style.motion.highlightColor;
    option.motionStripeWidth = d->m_style.motion.stripeWidth;

    switch (d->m_status) {
        case Status::Success:
            option.statusIcon = d->m_style.icon.successIcon;
            break;
        case Status::Warning:
            option.statusIcon = d->m_style.icon.warningIcon;
            break;
        case Status::Error:
            option.statusIcon = d->m_style.icon.errorIcon;
            break;
        case Status::Normal:
            option.statusIcon = QIcon();
            break;
    }
}

QRectF ProgressBar2::currentTrackRect() const {
    const RendererPtr renderer = progressBarRenderer();
    ProgressBarPaintOption option;
    initLayoutOption(option);
    option.contentInsets = ProgressBarStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);
    return ProgressBarStylePainter::layout(option).trackRect;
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
        if (d->m_pipeline->isGlassEnabled())
            PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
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

QSize ProgressBar2::measureOutsideText() const {
    const QFontMetricsF fm(font());
    const QString sampleMax = formatDisplayText(double(maximum()));
    const QString sampleCur = formatDisplayText(qBound(double(minimum()), d->m_realValue, double(maximum())));
    const qreal w = qMax(fm.horizontalAdvance(sampleMax), fm.horizontalAdvance(sampleCur));
    return QSize(qCeil(w) + 2, qCeil(fm.height()));
}

} // namespace animatedwidgets
