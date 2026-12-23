#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QLineEdit>
#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;

class LineEdit : public QLineEdit {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool hasError READ hasError WRITE setHasError NOTIFY hasErrorChanged)
    Q_PROPERTY(QColor borderNormal READ borderNormal WRITE setBorderNormal)
    Q_PROPERTY(QColor borderHover READ borderHover WRITE setBorderHover)
    Q_PROPERTY(QColor borderFocus READ borderFocus WRITE setBorderFocus)
    Q_PROPERTY(QColor borderError READ borderError WRITE setBorderError)
    Q_PROPERTY(QColor borderDisabled READ borderDisabled WRITE setBorderDisabled)
    Q_PROPERTY(QString backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QString backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QString backgroundFocus READ backgroundFocus WRITE setBackgroundFocus)
    Q_PROPERTY(QString backgroundError READ backgroundError WRITE setBackgroundError)
    Q_PROPERTY(QString backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor)
    Q_PROPERTY(QColor disabledTextColor READ disabledTextColor WRITE setDisabledTextColor)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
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
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit LineEdit(QWidget* parent = nullptr);
    ~LineEdit() override;

    // Passing a null pointer or calling resetInputRenderer() selects the shared default renderer.
    void setInputRenderer(const RendererPtr& renderer);
    RendererPtr inputRenderer() const;
    void resetInputRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();
    void clearAnimationDurationOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

    bool hasError() const;
    void setHasError(bool error);

    QColor borderNormal() const;
    void setBorderNormal(const QColor& color);
    QColor borderHover() const;
    void setBorderHover(const QColor& color);
    QColor borderFocus() const;
    void setBorderFocus(const QColor& color);
    QColor borderError() const;
    void setBorderError(const QColor& color);
    QColor borderDisabled() const;
    void setBorderDisabled(const QColor& color);

    QString backgroundNormal() const;
    void setBackgroundNormal(const QString& css);
    void setBackgroundNormal(const QColor& color);
    void setBackgroundNormal(const SurfaceFill& fill);
    QString backgroundHover() const;
    void setBackgroundHover(const QString& css);
    void setBackgroundHover(const QColor& color);
    void setBackgroundHover(const SurfaceFill& fill);
    QString backgroundFocus() const;
    void setBackgroundFocus(const QString& css);
    void setBackgroundFocus(const QColor& color);
    void setBackgroundFocus(const SurfaceFill& fill);
    QString backgroundError() const;
    void setBackgroundError(const QString& css);
    void setBackgroundError(const QColor& color);
    void setBackgroundError(const SurfaceFill& fill);
    QString backgroundDisabled() const;
    void setBackgroundDisabled(const QString& css);
    void setBackgroundDisabled(const QColor& color);
    void setBackgroundDisabled(const SurfaceFill& fill);

    QColor textColor() const;
    void setTextColor(const QColor& color);
    QColor disabledTextColor() const;
    void setDisabledTextColor(const QColor& color);

    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    int animationDuration() const;
    virtual void setAnimationDuration(int duration);

    GlassStyle glassStyle() const;
    virtual void setGlassStyle(const GlassStyle& style);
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
    void hasErrorChanged(bool error);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(InputLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(InputPaintOption& option) const;
    QMargins rendererInsets() const;
    QColor animatedBorderColor() const;
    QColor animatedBackgroundColor() const;
    void refreshInputState(bool immediate = false);
    virtual void updateContentMargins();
    virtual void onThemeGlassChanged();

private:
    QColor targetBorderColor() const;
    QColor targetBackgroundColor() const;
    void updateTextPalette();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using LineEdit = animatedwidgets::LineEdit;
#endif
