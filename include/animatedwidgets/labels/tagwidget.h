#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/labels/tagrenderer.h"
#include "animatedwidgets/labels/tagstyle.h"
#include "animatedwidgets/namespacealias.h"

#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QWidget>

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;

class TagWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(QIcon icon READ icon WRITE setIcon)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(bool iconVisible READ iconVisible WRITE setIconVisible)
    Q_PROPERTY(double iconRotation READ iconRotation WRITE setIconRotation)
    Q_PROPERTY(bool iconRotating READ iconRotating WRITE setIconRotating)
    Q_PROPERTY(double iconRotationSpeed READ iconRotationSpeed WRITE setIconRotationSpeed)
    Q_PROPERTY(QString background READ background WRITE setBackground)
    Q_PROPERTY(QColor border READ border WRITE setBorder)
    Q_PROPERTY(QColor content READ content WRITE setContent)
    Q_PROPERTY(QColor disabledContent READ disabledContent WRITE setDisabledContent)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(QSize iconSize READ iconSize WRITE setIconSize)
    Q_PROPERTY(int iconSpacing READ iconSpacing WRITE setIconSpacing)
    Q_PROPERTY(QIcon closeIcon READ closeIcon WRITE setCloseIcon)
    Q_PROPERTY(QSize closeIconSize READ closeIconSize WRITE setCloseIconSize)
    Q_PROPERTY(int closeButtonSize READ closeButtonSize WRITE setCloseButtonSize)
    Q_PROPERTY(bool closeButtonVisible READ closeButtonVisible WRITE setCloseButtonVisible)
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
    using RendererPtr = QSharedPointer<const TagRenderer>;

    explicit TagWidget(QWidget* parent = nullptr);
    ~TagWidget() override;

    // Passing a null pointer or calling resetTagRenderer() selects the shared default renderer.
    void setTagRenderer(const RendererPtr& renderer);
    RendererPtr tagRenderer() const;
    void resetTagRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearBorderWidthOverride();
    void clearCornerRadiusOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

    QString text() const;
    void setText(const QString& text);
    QIcon icon() const;
    void setIcon(const QIcon& icon);
    bool iconVisible() const;
    void setIconVisible(bool visible);
    double iconRotation() const;
    void setIconRotation(double degrees);
    bool iconRotating() const;
    void setIconRotating(bool rotating);
    double iconRotationSpeed() const;
    void setIconRotationSpeed(double revolutionsPerSecond);

    bool iconHint() const;
    void setIconHint(bool enabled);

    TagStyle tagStyle() const;
    void setTagStyle(const TagStyle& style);
    QString background() const;
    QColor backgroundColor() const;
    void setBackground(const QString& css);
    void setBackground(const QColor& color);
    SurfaceFill backgroundFill() const;
    void setBackgroundFill(const SurfaceFill& fill);
    QColor border() const;
    void setBorder(const QColor& color);
    QColor content() const;
    void setContent(const QColor& color);
    QColor disabledContent() const;
    void setDisabledContent(const QColor& color);

    int borderWidth() const;
    void setBorderWidth(int width);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    QSize iconSize() const;
    void setIconSize(const QSize& size);
    int iconSpacing() const;
    void setIconSpacing(int spacing);

    QIcon closeIcon() const;
    void setCloseIcon(const QIcon& icon);
    QSize closeIconSize() const;
    void setCloseIconSize(const QSize& size);
    int closeButtonSize() const;
    void setCloseButtonSize(int size);
    bool closeButtonVisible() const;
    void setCloseButtonVisible(bool visible);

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
    void closeRequested();

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(TagLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(TagPaintOption& option) const;
    void resizeEvent(QResizeEvent* event) override;

private:
    QMargins rendererInsets() const;
    void applyStyle();
    void updateCloseGeometry();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using TagWidget = animatedwidgets::TagWidget;
#endif
