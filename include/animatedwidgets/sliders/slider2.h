#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/sliders/sliderrenderer.h"
#include "animatedwidgets/sliders/sliderstyle.h"

#include <QEasingCurve>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QSlider>
#include <QVector>

class QKeyEvent;
class QMouseEvent;

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;

class Slider2 : public QSlider {
    Q_OBJECT
    Q_PROPERTY(bool animationEnabled READ animationEnabled WRITE setAnimationEnabled)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type animationEasingCurve READ animationEasingCurve WRITE setAnimationEasingCurve)
    Q_PROPERTY(bool included READ isIncluded WRITE setIncluded)
    Q_PROPERTY(bool dots READ showDots WRITE setShowDots)
    Q_PROPERTY(bool snapToMarksOnly READ snapToMarksOnly WRITE setSnapToMarksOnly)
    Q_PROPERTY(bool hasStartPoint READ hasStartPoint WRITE setHasStartPoint)
    Q_PROPERTY(int startPoint READ startPoint WRITE setStartPoint)
    Q_PROPERTY(bool reverse READ isReverse WRITE setReverse)
    Q_PROPERTY(int stateAnimationDuration READ stateAnimationDuration WRITE setStateAnimationDuration)

    Q_PROPERTY(QString railNormal READ railNormal WRITE setRailNormal)
    Q_PROPERTY(QString railHover READ railHover WRITE setRailHover)
    Q_PROPERTY(QString railDisabled READ railDisabled WRITE setRailDisabled)
    Q_PROPERTY(int railThickness READ railThickness WRITE setRailThickness)
    Q_PROPERTY(int railCornerRadius READ railCornerRadius WRITE setRailCornerRadius)

    Q_PROPERTY(QString trackNormal READ trackNormal WRITE setTrackNormal)
    Q_PROPERTY(QString trackHover READ trackHover WRITE setTrackHover)
    Q_PROPERTY(QString trackPressed READ trackPressed WRITE setTrackPressed)
    Q_PROPERTY(QString trackDisabled READ trackDisabled WRITE setTrackDisabled)
    Q_PROPERTY(int trackThickness READ trackThickness WRITE setTrackThickness)
    Q_PROPERTY(int trackCornerRadius READ trackCornerRadius WRITE setTrackCornerRadius)

    Q_PROPERTY(QString handleNormal READ handleNormal WRITE setHandleNormal)
    Q_PROPERTY(QString handleHover READ handleHover WRITE setHandleHover)
    Q_PROPERTY(QString handlePressed READ handlePressed WRITE setHandlePressed)
    Q_PROPERTY(QString handleDisabled READ handleDisabled WRITE setHandleDisabled)
    Q_PROPERTY(QColor handleBorderNormal READ handleBorderNormal WRITE setHandleBorderNormal)
    Q_PROPERTY(QColor handleBorderHover READ handleBorderHover WRITE setHandleBorderHover)
    Q_PROPERTY(QColor handleBorderPressed READ handleBorderPressed WRITE setHandleBorderPressed)
    Q_PROPERTY(QColor handleBorderDisabled READ handleBorderDisabled WRITE setHandleBorderDisabled)
    Q_PROPERTY(int handleBorderWidth READ handleBorderWidth WRITE setHandleBorderWidth)
    Q_PROPERTY(QColor handleFocusRingColor READ handleFocusRingColor WRITE setHandleFocusRingColor)
    Q_PROPERTY(int handleFocusRingWidth READ handleFocusRingWidth WRITE setHandleFocusRingWidth)
    Q_PROPERTY(int handleNormalSize READ handleNormalSize WRITE setHandleNormalSize)
    Q_PROPERTY(int handleHoverSize READ handleHoverSize WRITE setHandleHoverSize)
    Q_PROPERTY(int handlePressedSize READ handlePressedSize WRITE setHandlePressedSize)
    Q_PROPERTY(animatedwidgets::SliderHandleShape handleShape READ handleShape WRITE setHandleShape)
    Q_PROPERTY(int handleCornerRadius READ handleCornerRadius WRITE setHandleCornerRadius)
    Q_PROPERTY(QIcon handleIcon READ handleIcon WRITE setHandleIcon)
    Q_PROPERTY(QSize handleIconSize READ handleIconSize WRITE setHandleIconSize)
    Q_PROPERTY(bool handleIconHint READ handleIconHint WRITE setHandleIconHint)
    Q_PROPERTY(QColor handleIconNormal READ handleIconNormal WRITE setHandleIconNormal)
    Q_PROPERTY(QColor handleIconHover READ handleIconHover WRITE setHandleIconHover)
    Q_PROPERTY(QColor handleIconPressed READ handleIconPressed WRITE setHandleIconPressed)
    Q_PROPERTY(QColor handleIconDisabled READ handleIconDisabled WRITE setHandleIconDisabled)
    Q_PROPERTY(int handleHitRadius READ handleHitRadius WRITE setHandleHitRadius)

    Q_PROPERTY(QColor markDotNormal READ markDotNormal WRITE setMarkDotNormal)
    Q_PROPERTY(QColor markDotActive READ markDotActive WRITE setMarkDotActive)
    Q_PROPERTY(QColor markDotDisabled READ markDotDisabled WRITE setMarkDotDisabled)
    Q_PROPERTY(QColor markDotBorderNormal READ markDotBorderNormal WRITE setMarkDotBorderNormal)
    Q_PROPERTY(QColor markDotBorderActive READ markDotBorderActive WRITE setMarkDotBorderActive)
    Q_PROPERTY(QColor markDotBorderDisabled READ markDotBorderDisabled WRITE setMarkDotBorderDisabled)
    Q_PROPERTY(int markDotSize READ markDotSize WRITE setMarkDotSize)
    Q_PROPERTY(int markDotBorderWidth READ markDotBorderWidth WRITE setMarkDotBorderWidth)
    Q_PROPERTY(QColor markLabelColor READ markLabelColor WRITE setMarkLabelColor)
    Q_PROPERTY(QColor markActiveLabelColor READ markActiveLabelColor WRITE setMarkActiveLabelColor)
    Q_PROPERTY(QColor markDisabledLabelColor READ markDisabledLabelColor WRITE setMarkDisabledLabelColor)
    Q_PROPERTY(int markLabelSpacing READ markLabelSpacing WRITE setMarkLabelSpacing)

    Q_PROPERTY(QColor tickNormal READ tickNormal WRITE setTickNormal)
    Q_PROPERTY(QColor tickDisabled READ tickDisabled WRITE setTickDisabled)
    Q_PROPERTY(int tickWidth READ tickWidth WRITE setTickWidth)
    Q_PROPERTY(int tickHeight READ tickHeight WRITE setTickHeight)
    Q_PROPERTY(int tickSpacing READ tickSpacing WRITE setTickSpacing)

    Q_PROPERTY(animatedwidgets::SliderTooltipTrigger tooltipTrigger READ tooltipTrigger WRITE setTooltipTrigger)
    Q_PROPERTY(animatedwidgets::SliderTooltipPlacement tooltipPlacement READ tooltipPlacement WRITE setTooltipPlacement)
    Q_PROPERTY(QString tooltipBackground READ tooltipBackground WRITE setTooltipBackground)
    Q_PROPERTY(QColor tooltipTextColor READ tooltipTextColor WRITE setTooltipTextColor)
    Q_PROPERTY(QColor tooltipBorderColor READ tooltipBorderColor WRITE setTooltipBorderColor)
    Q_PROPERTY(int tooltipBorderWidth READ tooltipBorderWidth WRITE setTooltipBorderWidth)
    Q_PROPERTY(int tooltipCornerRadius READ tooltipCornerRadius WRITE setTooltipCornerRadius)
    Q_PROPERTY(int tooltipPaddingLeft READ tooltipPaddingLeft WRITE setTooltipPaddingLeft)
    Q_PROPERTY(int tooltipPaddingTop READ tooltipPaddingTop WRITE setTooltipPaddingTop)
    Q_PROPERTY(int tooltipPaddingRight READ tooltipPaddingRight WRITE setTooltipPaddingRight)
    Q_PROPERTY(int tooltipPaddingBottom READ tooltipPaddingBottom WRITE setTooltipPaddingBottom)
    Q_PROPERTY(QColor tooltipShadowColor READ tooltipShadowColor WRITE setTooltipShadowColor)
    Q_PROPERTY(int tooltipShadowRadius READ tooltipShadowRadius WRITE setTooltipShadowRadius)
    Q_PROPERTY(int tooltipOffset READ tooltipOffset WRITE setTooltipOffset)
    Q_PROPERTY(int tooltipArrowSize READ tooltipArrowSize WRITE setTooltipArrowSize)

    Q_PROPERTY(QIcon decorationStartIcon READ decorationStartIcon WRITE setDecorationStartIcon)
    Q_PROPERTY(QIcon decorationEndIcon READ decorationEndIcon WRITE setDecorationEndIcon)
    Q_PROPERTY(QSize decorationIconSize READ decorationIconSize WRITE setDecorationIconSize)
    Q_PROPERTY(int decorationSpacing READ decorationSpacing WRITE setDecorationSpacing)
    Q_PROPERTY(int decorationIconTextSpacing READ decorationIconTextSpacing WRITE setDecorationIconTextSpacing)
    Q_PROPERTY(QColor decorationIconColor READ decorationIconColor WRITE setDecorationIconColor)
    Q_PROPERTY(QColor decorationActiveIconColor READ decorationActiveIconColor WRITE setDecorationActiveIconColor)
    Q_PROPERTY(QColor decorationDisabledIconColor READ decorationDisabledIconColor WRITE setDecorationDisabledIconColor)
    Q_PROPERTY(bool decorationIconHint READ decorationIconHint WRITE setDecorationIconHint)
    Q_PROPERTY(QColor decorationTextColor READ decorationTextColor WRITE setDecorationTextColor)
    Q_PROPERTY(QColor decorationDisabledTextColor READ decorationDisabledTextColor WRITE setDecorationDisabledTextColor)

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
    using RendererPtr = QSharedPointer<const SliderRenderer>;

    explicit Slider2(QWidget* parent = nullptr);
    explicit Slider2(Qt::Orientation orientation, QWidget* parent = nullptr);
    ~Slider2() override;

    // Passing a null pointer or calling resetSliderRenderer() selects the shared default renderer.
    void setSliderRenderer(const RendererPtr& renderer);
    RendererPtr sliderRenderer() const;
    void resetSliderRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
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

    bool isIncluded() const;
    void setIncluded(bool included);
    bool showDots() const;
    void setShowDots(bool show);
    bool snapToMarksOnly() const;
    void setSnapToMarksOnly(bool enabled);

    bool hasStartPoint() const;
    void setHasStartPoint(bool enabled);
    int startPoint() const;
    void setStartPoint(int point);
    void clearStartPoint();

    bool isReverse() const;
    void setReverse(bool reverse);

    QVector<SliderMark> marks() const;
    void setMarks(const QVector<SliderMark>& marks);
    void clearMarks();

    const SliderStyle& sliderStyle() const;
    void setSliderStyle(const SliderStyle& style);

    int stateAnimationDuration() const;
    void setStateAnimationDuration(int duration);

    QString railNormal() const;
    void setRailNormal(const QString& css);
    void setRailNormal(const QColor& color);
    SurfaceFill railNormalFill() const;
    void setRailNormalFill(const SurfaceFill& fill);

    QString railHover() const;
    void setRailHover(const QString& css);
    void setRailHover(const QColor& color);
    SurfaceFill railHoverFill() const;
    void setRailHoverFill(const SurfaceFill& fill);

    QString railDisabled() const;
    void setRailDisabled(const QString& css);
    void setRailDisabled(const QColor& color);
    SurfaceFill railDisabledFill() const;
    void setRailDisabledFill(const SurfaceFill& fill);

    int railThickness() const;
    void setRailThickness(int thickness);
    int railCornerRadius() const;
    void setRailCornerRadius(int radius);

    QString trackNormal() const;
    void setTrackNormal(const QString& css);
    void setTrackNormal(const QColor& color);
    SurfaceFill trackNormalFill() const;
    void setTrackNormalFill(const SurfaceFill& fill);

    QString trackHover() const;
    void setTrackHover(const QString& css);
    void setTrackHover(const QColor& color);
    SurfaceFill trackHoverFill() const;
    void setTrackHoverFill(const SurfaceFill& fill);

    QString trackPressed() const;
    void setTrackPressed(const QString& css);
    void setTrackPressed(const QColor& color);
    SurfaceFill trackPressedFill() const;
    void setTrackPressedFill(const SurfaceFill& fill);

    QString trackDisabled() const;
    void setTrackDisabled(const QString& css);
    void setTrackDisabled(const QColor& color);
    SurfaceFill trackDisabledFill() const;
    void setTrackDisabledFill(const SurfaceFill& fill);

    int trackThickness() const;
    void setTrackThickness(int thickness);
    int trackCornerRadius() const;
    void setTrackCornerRadius(int radius);

    QString handleNormal() const;
    void setHandleNormal(const QString& css);
    void setHandleNormal(const QColor& color);
    SurfaceFill handleNormalFill() const;
    void setHandleNormalFill(const SurfaceFill& fill);

    QString handleHover() const;
    void setHandleHover(const QString& css);
    void setHandleHover(const QColor& color);
    SurfaceFill handleHoverFill() const;
    void setHandleHoverFill(const SurfaceFill& fill);

    QString handlePressed() const;
    void setHandlePressed(const QString& css);
    void setHandlePressed(const QColor& color);
    SurfaceFill handlePressedFill() const;
    void setHandlePressedFill(const SurfaceFill& fill);

    QString handleDisabled() const;
    void setHandleDisabled(const QString& css);
    void setHandleDisabled(const QColor& color);
    SurfaceFill handleDisabledFill() const;
    void setHandleDisabledFill(const SurfaceFill& fill);
    QColor handleBorderNormal() const;
    void setHandleBorderNormal(const QColor& color);
    QColor handleBorderHover() const;
    void setHandleBorderHover(const QColor& color);
    QColor handleBorderPressed() const;
    void setHandleBorderPressed(const QColor& color);
    QColor handleBorderDisabled() const;
    void setHandleBorderDisabled(const QColor& color);
    int handleBorderWidth() const;
    void setHandleBorderWidth(int width);
    QColor handleFocusRingColor() const;
    void setHandleFocusRingColor(const QColor& color);
    int handleFocusRingWidth() const;
    void setHandleFocusRingWidth(int width);
    int handleNormalSize() const;
    void setHandleNormalSize(int size);
    int handleHoverSize() const;
    void setHandleHoverSize(int size);
    int handlePressedSize() const;
    void setHandlePressedSize(int size);
    SliderHandleShape handleShape() const;
    void setHandleShape(SliderHandleShape shape);
    int handleCornerRadius() const;
    void setHandleCornerRadius(int radius);
    QIcon handleIcon() const;
    void setHandleIcon(const QIcon& icon);
    QSize handleIconSize() const;
    void setHandleIconSize(const QSize& size);
    bool handleIconHint() const;
    void setHandleIconHint(bool enabled);
    QColor handleIconNormal() const;
    void setHandleIconNormal(const QColor& color);
    QColor handleIconHover() const;
    void setHandleIconHover(const QColor& color);
    QColor handleIconPressed() const;
    void setHandleIconPressed(const QColor& color);
    QColor handleIconDisabled() const;
    void setHandleIconDisabled(const QColor& color);
    int handleHitRadius() const;
    void setHandleHitRadius(int radius);

    QColor markDotNormal() const;
    void setMarkDotNormal(const QColor& color);
    QColor markDotActive() const;
    void setMarkDotActive(const QColor& color);
    QColor markDotDisabled() const;
    void setMarkDotDisabled(const QColor& color);
    QColor markDotBorderNormal() const;
    void setMarkDotBorderNormal(const QColor& color);
    QColor markDotBorderActive() const;
    void setMarkDotBorderActive(const QColor& color);
    QColor markDotBorderDisabled() const;
    void setMarkDotBorderDisabled(const QColor& color);
    int markDotSize() const;
    void setMarkDotSize(int size);
    int markDotBorderWidth() const;
    void setMarkDotBorderWidth(int width);
    QColor markLabelColor() const;
    void setMarkLabelColor(const QColor& color);
    QColor markActiveLabelColor() const;
    void setMarkActiveLabelColor(const QColor& color);
    QColor markDisabledLabelColor() const;
    void setMarkDisabledLabelColor(const QColor& color);
    int markLabelSpacing() const;
    void setMarkLabelSpacing(int spacing);

    QColor tickNormal() const;
    void setTickNormal(const QColor& color);
    QColor tickDisabled() const;
    void setTickDisabled(const QColor& color);
    int tickWidth() const;
    void setTickWidth(int width);
    int tickHeight() const;
    void setTickHeight(int height);
    int tickSpacing() const;
    void setTickSpacing(int spacing);

    SliderTooltipTrigger tooltipTrigger() const;
    void setTooltipTrigger(SliderTooltipTrigger trigger);
    SliderTooltipPlacement tooltipPlacement() const;
    void setTooltipPlacement(SliderTooltipPlacement placement);
    QString tooltipBackground() const;
    void setTooltipBackground(const QString& css);
    void setTooltipBackground(const QColor& color);
    SurfaceFill tooltipBackgroundFill() const;
    void setTooltipBackgroundFill(const SurfaceFill& fill);
    QColor tooltipTextColor() const;
    void setTooltipTextColor(const QColor& color);
    QColor tooltipBorderColor() const;
    void setTooltipBorderColor(const QColor& color);
    int tooltipBorderWidth() const;
    void setTooltipBorderWidth(int width);
    int tooltipCornerRadius() const;
    void setTooltipCornerRadius(int radius);
    int tooltipPaddingLeft() const;
    void setTooltipPaddingLeft(int padding);
    int tooltipPaddingTop() const;
    void setTooltipPaddingTop(int padding);
    int tooltipPaddingRight() const;
    void setTooltipPaddingRight(int padding);
    int tooltipPaddingBottom() const;
    void setTooltipPaddingBottom(int padding);
    QColor tooltipShadowColor() const;
    void setTooltipShadowColor(const QColor& color);
    int tooltipShadowRadius() const;
    void setTooltipShadowRadius(int radius);
    int tooltipOffset() const;
    void setTooltipOffset(int offset);
    int tooltipArrowSize() const;
    void setTooltipArrowSize(int size);

    QIcon decorationStartIcon() const;
    void setDecorationStartIcon(const QIcon& icon);
    QIcon decorationEndIcon() const;
    void setDecorationEndIcon(const QIcon& icon);
    QSize decorationIconSize() const;
    void setDecorationIconSize(const QSize& size);
    int decorationSpacing() const;
    void setDecorationSpacing(int spacing);
    int decorationIconTextSpacing() const;
    void setDecorationIconTextSpacing(int spacing);
    QColor decorationIconColor() const;
    void setDecorationIconColor(const QColor& color);
    QColor decorationActiveIconColor() const;
    void setDecorationActiveIconColor(const QColor& color);
    QColor decorationDisabledIconColor() const;
    void setDecorationDisabledIconColor(const QColor& color);
    bool decorationIconHint() const;
    void setDecorationIconHint(bool enabled);
    QColor decorationTextColor() const;
    void setDecorationTextColor(const QColor& color);
    QColor decorationDisabledTextColor() const;
    void setDecorationDisabledTextColor(const QColor& color);

    SliderTooltipFormatter tooltipFormatter() const;
    void setTooltipFormatter(SliderTooltipFormatter formatter);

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

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Size hints, hit-testing, and painting use these layout inputs.
    virtual void initLayoutOption(SliderLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(SliderPaintOption& option) const;
    virtual QString formatTooltip(int value) const;

    double animatedPosition() const;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void sliderChange(SliderChange change) override;

private:
    void initialize();
    void rebuildMarks();
    void updateLayoutCache();
    void applyStyleUpdate(bool relayout);
    void refreshStateTargets(bool immediate = false);
    void updateTooltip(bool forceHide = false);
    void attachWindowFilter();
    void detachWindowFilter();
    int valueForPoint(const QPointF& pos) const;
    bool hitTestHandle(const QPointF& pos) const;
    QPointF handleCenterPoint(double value) const;
    QVector<QPair<double, double>> activeValueRanges(double currentPos) const;

    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using Slider2 = animatedwidgets::Slider2;
#endif
