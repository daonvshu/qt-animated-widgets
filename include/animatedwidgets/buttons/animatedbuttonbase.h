#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QScopedPointer>
#include <QSharedPointer>
#include <QPushButton>

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;
struct ResolvedStyle;
struct StyleDiff;

class AnimatedButtonBase : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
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
    Q_PROPERTY(bool sheenEnabled READ isSheenEnabled WRITE setSheenEnabled)
    Q_PROPERTY(animatedwidgets::SheenEffect::Trigger sheenTrigger READ sheenTrigger WRITE setSheenTrigger)
    Q_PROPERTY(QColor sheenColor READ sheenColor WRITE setSheenColor)
    Q_PROPERTY(double sheenAngle READ sheenAngle WRITE setSheenAngle)
    Q_PROPERTY(double sheenWidth READ sheenWidth WRITE setSheenWidth)
    Q_PROPERTY(int sheenDuration READ sheenDuration WRITE setSheenDuration)
    Q_PROPERTY(int sheenInterval READ sheenInterval WRITE setSheenInterval)
    Q_PROPERTY(bool spotlightEnabled READ isSpotlightEnabled WRITE setSpotlightEnabled)
    Q_PROPERTY(QColor spotlightColor READ spotlightColor WRITE setSpotlightColor)
    Q_PROPERTY(double spotlightRadius READ spotlightRadius WRITE setSpotlightRadius)
    Q_PROPERTY(bool spotlightBorderHighlight READ spotlightBorderHighlight WRITE setSpotlightBorderHighlight)
    Q_PROPERTY(QColor spotlightBorderColor READ spotlightBorderColor WRITE setSpotlightBorderColor)
    Q_PROPERTY(int spotlightFadeDuration READ spotlightFadeDuration WRITE setSpotlightFadeDuration)

public:
    using RendererPtr = QSharedPointer<const ButtonRenderer>;

    ~AnimatedButtonBase() override;

    // Passing a null pointer or calling resetButtonRenderer() selects the shared default renderer.
    void setButtonRenderer(const RendererPtr& renderer);
    RendererPtr buttonRenderer() const;
    void resetButtonRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearBackgroundOverride(ButtonState state);
    void clearBorderOverride(ButtonState state);
    void clearContentOverride(ButtonState state);
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();
    void clearAnimationDurationOverride();
    void clearRendererOverride();
    void clearGlassOverride();
    void resetEffectOverrides(const QString& effectId);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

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

    bool isSheenEnabled() const;
    void setSheenEnabled(bool enabled);
    SheenEffect::Trigger sheenTrigger() const;
    void setSheenTrigger(SheenEffect::Trigger trigger);
    QColor sheenColor() const;
    void setSheenColor(const QColor& color);
    double sheenAngle() const;
    void setSheenAngle(double degrees);
    double sheenWidth() const;
    void setSheenWidth(double normalizedWidth);
    int sheenDuration() const;
    void setSheenDuration(int milliseconds);
    int sheenInterval() const;
    void setSheenInterval(int milliseconds);
    bool isSpotlightEnabled() const;
    void setSpotlightEnabled(bool enabled);
    QColor spotlightColor() const;
    void setSpotlightColor(const QColor& color);
    double spotlightRadius() const;
    void setSpotlightRadius(double radius);
    bool spotlightBorderHighlight() const;
    void setSpotlightBorderHighlight(bool enabled);
    QColor spotlightBorderColor() const;
    void setSpotlightBorderColor(const QColor& color);
    int spotlightFadeDuration() const;
    void setSpotlightFadeDuration(int milliseconds);
    SurfacePipeline* surfacePipeline() const;

public slots:
    void playSheen();
    void stopSheen();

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

    void initThemeBinding();
    bool isApplyingTheme() const;
    void recordExplicitCornerRadius(int radius);
    void recordExplicitBorderWidth(qreal width);
    void recordExplicitBorderColor(ButtonState state, const QColor& color);
    void recordExplicitContentColor(ButtonState state, const QColor& color);

    virtual QString themeVariant() const;
    virtual void captureButtonThemeDefaults(ResolvedStyle& defaults) const;
    virtual void applyButtonThemeSurface(const ResolvedStyle& target, const StyleDiff& diff,
                                         bool& geometryChanged, bool& visualChanged);

    void paintEvent(QPaintEvent* event) override;
    static IconTextOptions::Placement contentPlacement(IconPlacement placement);
    // Synchronize animation inputs before taking the frame snapshot. Size queries skip this hook.
    virtual void preparePaint();
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(ButtonLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(ButtonPaintOption& option) const;
    virtual void updateAnimationTargets(bool immediate) = 0;
    bool event(QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
