#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/progressbars/progressbarrenderer.h"
#include "animatedwidgets/progressbars/progressbarstyle.h"

#include <QEasingCurve>
#include <QProgressBar>
#include <QScopedPointer>
#include <QSharedPointer>

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;

class ProgressBar2 : public QProgressBar {
    Q_OBJECT
    Q_PROPERTY(bool animationEnabled READ animationEnabled WRITE setAnimationEnabled)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type animationEasingCurve READ animationEasingCurve WRITE setAnimationEasingCurve)
    Q_PROPERTY(int stateAnimationDuration READ stateAnimationDuration WRITE setStateAnimationDuration)
    Q_PROPERTY(double realValue READ realValue WRITE setRealValue NOTIFY realValueChanged)
    Q_PROPERTY(int valueDecimals READ valueDecimals WRITE setValueDecimals)
    Q_PROPERTY(double secondaryValue READ secondaryValue WRITE setSecondaryValue NOTIFY secondaryValueChanged)
    Q_PROPERTY(bool secondaryValueVisible READ isSecondaryValueVisible WRITE setSecondaryValueVisible)
    Q_PROPERTY(Status status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(bool statusIconVisible READ isStatusIconVisible WRITE setStatusIconVisible)
    Q_PROPERTY(TextPlacement textPlacement READ textPlacement WRITE setTextPlacement)
    Q_PROPERTY(MotionEffect motionEffect READ motionEffect WRITE setMotionEffect)
    Q_PROPERTY(int stepCount READ stepCount WRITE setStepCount)
    Q_PROPERTY(int stepSpacing READ stepSpacing WRITE setStepSpacing)

    Q_PROPERTY(QString trackNormal READ trackNormal WRITE setTrackNormal)
    Q_PROPERTY(QString trackDisabled READ trackDisabled WRITE setTrackDisabled)
    Q_PROPERTY(QColor trackBorder READ trackBorder WRITE setTrackBorder)
    Q_PROPERTY(QColor trackDisabledBorder READ trackDisabledBorder WRITE setTrackDisabledBorder)
    Q_PROPERTY(int trackBorderWidth READ trackBorderWidth WRITE setTrackBorderWidth)
    Q_PROPERTY(int trackThickness READ trackThickness WRITE setTrackThickness)
    Q_PROPERTY(int trackCornerRadius READ trackCornerRadius WRITE setTrackCornerRadius)

    Q_PROPERTY(QString fillNormal READ fillNormal WRITE setFillNormal)
    Q_PROPERTY(QString fillSuccess READ fillSuccess WRITE setFillSuccess)
    Q_PROPERTY(QString fillWarning READ fillWarning WRITE setFillWarning)
    Q_PROPERTY(QString fillError READ fillError WRITE setFillError)
    Q_PROPERTY(QString fillDisabled READ fillDisabled WRITE setFillDisabled)
    Q_PROPERTY(QString fillBuffer READ fillBuffer WRITE setFillBuffer)
    Q_PROPERTY(QString fillDisabledBuffer READ fillDisabledBuffer WRITE setFillDisabledBuffer)

    Q_PROPERTY(QColor textNormal READ textNormal WRITE setTextNormal)
    Q_PROPERTY(QColor textInside READ textInside WRITE setTextInside)
    Q_PROPERTY(QColor textDisabled READ textDisabled WRITE setTextDisabled)
    Q_PROPERTY(int textSpacing READ textSpacing WRITE setTextSpacing)
    Q_PROPERTY(int textInsidePadding READ textInsidePadding WRITE setTextInsidePadding)

    Q_PROPERTY(QIcon iconSuccess READ iconSuccess WRITE setIconSuccess)
    Q_PROPERTY(QIcon iconWarning READ iconWarning WRITE setIconWarning)
    Q_PROPERTY(QIcon iconError READ iconError WRITE setIconError)
    Q_PROPERTY(QSize iconSize READ iconSize WRITE setIconSize)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)

    Q_PROPERTY(QColor motionHighlightColor READ motionHighlightColor WRITE setMotionHighlightColor)
    Q_PROPERTY(int motionShimmerDuration READ motionShimmerDuration WRITE setMotionShimmerDuration)
    Q_PROPERTY(int motionStripeWidth READ motionStripeWidth WRITE setMotionStripeWidth)
    Q_PROPERTY(int motionStripeDuration READ motionStripeDuration WRITE setMotionStripeDuration)
    Q_PROPERTY(int motionIndeterminateDuration READ motionIndeterminateDuration WRITE setMotionIndeterminateDuration)
    Q_PROPERTY(double motionIndeterminateSpan READ motionIndeterminateSpan WRITE setMotionIndeterminateSpan)

    Q_PROPERTY(bool glassEnabled READ isGlassEnabled WRITE setGlassEnabled)
    Q_PROPERTY(double glassBlurRadius READ glassBlurRadius WRITE setGlassBlurRadius)
    Q_PROPERTY(double glassDownsampleRatio READ glassDownsampleRatio WRITE setGlassDownsampleRatio)
    Q_PROPERTY(QColor glassTint READ glassTint WRITE setGlassTint)
    Q_PROPERTY(double glassSaturation READ glassSaturation WRITE setGlassSaturation)
    Q_PROPERTY(double glassBrightness READ glassBrightness WRITE setGlassBrightness)
    Q_PROPERTY(double glassHue READ glassHue WRITE setGlassHue)
    Q_PROPERTY(bool glassEdgeHighlight READ glassEdgeHighlight WRITE setGlassEdgeHighlight)
    Q_PROPERTY(QColor glassEdgeHighlightColor READ glassEdgeHighlightColor WRITE setGlassEdgeHighlightColor)
    Q_PROPERTY(bool glassRealtime READ isGlassRealtime WRITE setGlassRealtime)

public:
    using RendererPtr = QSharedPointer<const ProgressBarRenderer>;

    enum class Status {
        Normal,
        Success,
        Warning,
        Error
    };
    Q_ENUM(Status)

    enum class TextPlacement {
        Outside,
        Inside,
        InsideFollow
    };
    Q_ENUM(TextPlacement)

    enum class MotionEffect {
        None,
        Shimmer,
        Stripes
    };
    Q_ENUM(MotionEffect)

    explicit ProgressBar2(QWidget* parent = nullptr);
    ~ProgressBar2() override;

    // Passing a null pointer or calling resetProgressBarRenderer() selects the shared default renderer.
    void setProgressBarRenderer(const RendererPtr& renderer);
    RendererPtr progressBarRenderer() const;
    void resetProgressBarRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearTrackBorderWidthOverride();
    void clearTrackCornerRadiusOverride();
    void clearStateAnimationDurationOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

    bool animationEnabled() const;
    void setAnimationEnabled(bool enabled);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type animationEasingCurve() const;
    void setAnimationEasingCurve(QEasingCurve::Type type);

    double realValue() const;
    void setRealValue(double value);
    int valueDecimals() const;
    void setValueDecimals(int decimals);

    double secondaryValue() const;
    void setSecondaryValue(double value);
    bool isSecondaryValueVisible() const;
    void setSecondaryValueVisible(bool visible);

    Status status() const;
    void setStatus(Status status);
    bool isStatusIconVisible() const;
    void setStatusIconVisible(bool visible);

    TextPlacement textPlacement() const;
    void setTextPlacement(TextPlacement placement);
    MotionEffect motionEffect() const;
    void setMotionEffect(MotionEffect effect);

    int stepCount() const;
    void setStepCount(int count);
    int stepSpacing() const;
    void setStepSpacing(int spacing);

    ProgressBarTextFormatter textFormatter() const;
    void setTextFormatter(ProgressBarTextFormatter formatter);

    const ProgressBarStyle& progressBarStyle() const;
    void setProgressBarStyle(const ProgressBarStyle& style);

    int stateAnimationDuration() const;
    void setStateAnimationDuration(int duration);

    QString trackNormal() const;
    void setTrackNormal(const QString& css);
    void setTrackNormal(const QColor& color);
    SurfaceFill trackNormalFill() const;
    void setTrackNormalFill(const SurfaceFill& fill);

    QString trackDisabled() const;
    void setTrackDisabled(const QString& css);
    void setTrackDisabled(const QColor& color);
    SurfaceFill trackDisabledFill() const;
    void setTrackDisabledFill(const SurfaceFill& fill);

    QColor trackBorder() const;
    void setTrackBorder(const QColor& color);
    QColor trackDisabledBorder() const;
    void setTrackDisabledBorder(const QColor& color);
    int trackBorderWidth() const;
    void setTrackBorderWidth(int width);
    int trackThickness() const;
    void setTrackThickness(int thickness);
    int trackCornerRadius() const;
    void setTrackCornerRadius(int radius);

    QString fillNormal() const;
    void setFillNormal(const QString& css);
    void setFillNormal(const QColor& color);
    SurfaceFill fillNormalFill() const;
    void setFillNormalFill(const SurfaceFill& fill);

    QString fillSuccess() const;
    void setFillSuccess(const QString& css);
    void setFillSuccess(const QColor& color);
    SurfaceFill fillSuccessFill() const;
    void setFillSuccessFill(const SurfaceFill& fill);

    QString fillWarning() const;
    void setFillWarning(const QString& css);
    void setFillWarning(const QColor& color);
    SurfaceFill fillWarningFill() const;
    void setFillWarningFill(const SurfaceFill& fill);

    QString fillError() const;
    void setFillError(const QString& css);
    void setFillError(const QColor& color);
    SurfaceFill fillErrorFill() const;
    void setFillErrorFill(const SurfaceFill& fill);

    QString fillDisabled() const;
    void setFillDisabled(const QString& css);
    void setFillDisabled(const QColor& color);
    SurfaceFill fillDisabledFill() const;
    void setFillDisabledFill(const SurfaceFill& fill);

    QString fillBuffer() const;
    void setFillBuffer(const QString& css);
    void setFillBuffer(const QColor& color);
    SurfaceFill fillBufferFill() const;
    void setFillBufferFill(const SurfaceFill& fill);

    QString fillDisabledBuffer() const;
    void setFillDisabledBuffer(const QString& css);
    void setFillDisabledBuffer(const QColor& color);
    SurfaceFill fillDisabledBufferFill() const;
    void setFillDisabledBufferFill(const SurfaceFill& fill);

    QColor textNormal() const;
    void setTextNormal(const QColor& color);
    QColor textInside() const;
    void setTextInside(const QColor& color);
    QColor textDisabled() const;
    void setTextDisabled(const QColor& color);
    int textSpacing() const;
    void setTextSpacing(int spacing);
    int textInsidePadding() const;
    void setTextInsidePadding(int padding);

    QIcon iconSuccess() const;
    void setIconSuccess(const QIcon& icon);
    QIcon iconWarning() const;
    void setIconWarning(const QIcon& icon);
    QIcon iconError() const;
    void setIconError(const QIcon& icon);
    QSize iconSize() const;
    void setIconSize(const QSize& size);
    bool iconHint() const;
    void setIconHint(bool enabled);

    QColor motionHighlightColor() const;
    void setMotionHighlightColor(const QColor& color);
    int motionShimmerDuration() const;
    void setMotionShimmerDuration(int duration);
    int motionStripeWidth() const;
    void setMotionStripeWidth(int width);
    int motionStripeDuration() const;
    void setMotionStripeDuration(int duration);
    int motionIndeterminateDuration() const;
    void setMotionIndeterminateDuration(int duration);
    double motionIndeterminateSpan() const;
    void setMotionIndeterminateSpan(double span);

    GlassStyle glassStyle() const;
    void setGlassStyle(const GlassStyle& style);
    bool isGlassEnabled() const;
    void setGlassEnabled(bool enabled);
    double glassBlurRadius() const;
    void setGlassBlurRadius(double radius);
    double glassDownsampleRatio() const;
    void setGlassDownsampleRatio(double ratio);
    QColor glassTint() const;
    void setGlassTint(const QColor& color);
    double glassSaturation() const;
    void setGlassSaturation(double saturation);
    double glassBrightness() const;
    void setGlassBrightness(double brightness);
    double glassHue() const;
    void setGlassHue(double degrees);
    bool glassEdgeHighlight() const;
    void setGlassEdgeHighlight(bool enabled);
    QColor glassEdgeHighlightColor() const;
    void setGlassEdgeHighlightColor(const QColor& color);
    bool isGlassRealtime() const;
    void setGlassRealtime(bool realtime);
    GlassSurface* glassSurface() const;
    SurfacePipeline* surfacePipeline() const;
    void refreshGlassBackdrop();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void realValueChanged(double value);
    void secondaryValueChanged(double value);
    void statusChanged(animatedwidgets::ProgressBar2::Status status);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(ProgressBarLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(ProgressBarPaintOption& option) const;
    virtual QString formatDisplayText(double displayedValue) const;

    double animatedValue() const;
    double animatedSecondaryValue() const;

private:
    QRectF currentTrackRect() const;
    void synchronizeRange();
    void applyStyleUpdate(bool relayout);
    void refreshStateTargets(bool immediate = false);
    void updateMotionState();
    bool isIndeterminate() const;
    bool showsStatusIcon() const;
    QSize measureOutsideText() const;

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ProgressBar2 = animatedwidgets::ProgressBar2;
#endif
