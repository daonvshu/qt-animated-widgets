#pragma once

#include "animatedwidgets/buttons/buttonstate.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QScopedPointer>
#include <QPushButton>

namespace animatedwidgets {

class GlassSurface;
class SurfaceFillTransition;

class AnimatedButtonBase : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(QString backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QString backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QString backgroundPressed READ backgroundPressed WRITE setBackgroundPressed)
    Q_PROPERTY(QString backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(QString backgroundChecked READ backgroundChecked WRITE setBackgroundChecked)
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
    ~AnimatedButtonBase() override;

    enum IconPlacement { BeforeText, AfterText, AboveText, BelowText };
    Q_ENUM(IconPlacement)
    enum class Shape { Circle, RoundedRectangle };
    Q_ENUM(Shape)

    int animationDuration() const;
    void setAnimationDuration(int duration);
    int darkerStep() const;
    void setDarkerStep(int step);
    bool animateContentColor() const;
    void setAnimateContentColor(bool enabled);

    bool iconHint() const;
    void setIconHint(bool enabled);

    SurfaceFill backgroundFill(ButtonState state = ButtonState::Normal) const;
    void setBackgroundFill(ButtonState state, const SurfaceFill& fill);
    void setBackgroundFill(const SurfaceFill& fill);
    void clearBackgroundFill(ButtonState state);
    void clearBackgroundFills();
    bool hasBackgroundFill() const;
    QColor backgroundColor(ButtonState state = ButtonState::Normal) const;

    QString backgroundNormal() const;
    void setBackgroundNormal(const QString& css);
    void setBackgroundNormal(const QColor& color);
    QString backgroundHover() const;
    void setBackgroundHover(const QString& css);
    void setBackgroundHover(const QColor& color);
    QString backgroundPressed() const;
    void setBackgroundPressed(const QString& css);
    void setBackgroundPressed(const QColor& color);
    QString backgroundDisabled() const;
    void setBackgroundDisabled(const QString& css);
    void setBackgroundDisabled(const QColor& color);
    QString backgroundChecked() const;
    void setBackgroundChecked(const QString& css);
    void setBackgroundChecked(const QColor& color);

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
    void refreshGlassBackdrop();

protected:
    explicit AnimatedButtonBase(QWidget* parent = nullptr);
    ButtonState buttonState() const;
    void refreshButtonState(bool immediate = false);
    void animateBackgroundColor(const QColor& target, bool immediate = false);
    void animateBorderColor(const QColor& target, bool immediate = false);
    void animateContentColor(const QColor& target, bool immediate = false);
    QColor animatedBackgroundColor() const;
    QColor animatedBorderColor() const;
    QColor animatedContentColor() const;
    QColor solidBackgroundColor(ButtonState state) const;
    void setSolidBackgroundColor(ButtonState state, const QColor& color);
    SurfaceFillTransition* backgroundFillTransition() const;

    virtual void updateAnimationTargets(bool immediate) = 0;
    bool event(QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
