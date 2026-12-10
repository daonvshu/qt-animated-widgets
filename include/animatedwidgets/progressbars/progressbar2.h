#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/progressbars/progressbarstyle.h"

#include <QEasingCurve>
#include <QProgressBar>
#include <QScopedPointer>

class QPainter;
class QPainterPath;
class QRectF;

namespace animatedwidgets {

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

    Q_PROPERTY(QColor trackNormal READ trackNormal WRITE setTrackNormal)
    Q_PROPERTY(QColor trackDisabled READ trackDisabled WRITE setTrackDisabled)
    Q_PROPERTY(QColor trackBorder READ trackBorder WRITE setTrackBorder)
    Q_PROPERTY(QColor trackDisabledBorder READ trackDisabledBorder WRITE setTrackDisabledBorder)
    Q_PROPERTY(int trackBorderWidth READ trackBorderWidth WRITE setTrackBorderWidth)
    Q_PROPERTY(int trackThickness READ trackThickness WRITE setTrackThickness)
    Q_PROPERTY(int trackCornerRadius READ trackCornerRadius WRITE setTrackCornerRadius)

    Q_PROPERTY(QColor fillNormal READ fillNormal WRITE setFillNormal)
    Q_PROPERTY(QColor fillSuccess READ fillSuccess WRITE setFillSuccess)
    Q_PROPERTY(QColor fillWarning READ fillWarning WRITE setFillWarning)
    Q_PROPERTY(QColor fillError READ fillError WRITE setFillError)
    Q_PROPERTY(QColor fillDisabled READ fillDisabled WRITE setFillDisabled)
    Q_PROPERTY(QColor fillGradientEnd READ fillGradientEnd WRITE setFillGradientEnd)
    Q_PROPERTY(QColor fillBuffer READ fillBuffer WRITE setFillBuffer)
    Q_PROPERTY(QColor fillDisabledBuffer READ fillDisabledBuffer WRITE setFillDisabledBuffer)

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

public:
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

    QColor trackNormal() const;
    void setTrackNormal(const QColor& color);
    QColor trackDisabled() const;
    void setTrackDisabled(const QColor& color);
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

    QColor fillNormal() const;
    void setFillNormal(const QColor& color);
    QColor fillSuccess() const;
    void setFillSuccess(const QColor& color);
    QColor fillWarning() const;
    void setFillWarning(const QColor& color);
    QColor fillError() const;
    void setFillError(const QColor& color);
    QColor fillDisabled() const;
    void setFillDisabled(const QColor& color);
    QColor fillGradientEnd() const;
    void setFillGradientEnd(const QColor& color);
    QColor fillBuffer() const;
    void setFillBuffer(const QColor& color);
    QColor fillDisabledBuffer() const;
    void setFillDisabledBuffer(const QColor& color);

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

    virtual void drawTrack(QPainter& painter, const QRectF& trackRect, qreal radius);
    virtual void drawBuffer(QPainter& painter, const QRectF& trackRect, qreal radius, double bufferRatio);
    virtual void drawFill(QPainter& painter, const QRectF& trackRect, qreal radius, double progressRatio);
    virtual void drawMotionOverlay(QPainter& painter, const QRectF& fillClipRect, const QPainterPath& trackClipPath);
    virtual void drawIndeterminate(QPainter& painter, const QRectF& trackRect, qreal radius, double phase);
    virtual void drawText(QPainter& painter, const QRectF& trackRect, const QRectF& fillRect, const QRectF& infoRect, const QString& text);
    virtual void drawStatusIcon(QPainter& painter, const QRectF& iconRect);
    virtual QString formatDisplayText(double displayedValue) const;

    double animatedValue() const;
    double animatedSecondaryValue() const;

private:
    void synchronizeRange();
    void applyStyleUpdate(bool relayout);
    void refreshStateTargets(bool immediate = false);
    void updateMotionState();
    bool isIndeterminate() const;
    bool showsStatusIcon() const;
    qreal resolvedCornerRadius(const QRectF& rect) const;
    QRectF subProgressRect(const QRectF& trackRect, double startRatio, double endRatio) const;
    QSize measureOutsideText() const;

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using ProgressBar2 = animatedwidgets::ProgressBar2;
#endif
