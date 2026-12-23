#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/switches/switchrenderer.h"

#include <QCheckBox>
#include <QColor>
#include <QIcon>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;

class Switch : public QCheckBox {
    Q_OBJECT
    Q_PROPERTY(QString uncheckedTrackColor READ uncheckedTrackColor WRITE setUncheckedTrackColor)
    Q_PROPERTY(QString checkedTrackColor READ checkedTrackColor WRITE setCheckedTrackColor)
    Q_PROPERTY(QString disabledTrackColor READ disabledTrackColor WRITE setDisabledTrackColor)
    Q_PROPERTY(QString uncheckedThumbColor READ uncheckedThumbColor WRITE setUncheckedThumbColor)
    Q_PROPERTY(QString checkedThumbColor READ checkedThumbColor WRITE setCheckedThumbColor)
    Q_PROPERTY(QString disabledThumbColor READ disabledThumbColor WRITE setDisabledThumbColor)
    Q_PROPERTY(QSize trackSize READ trackSize WRITE setTrackSize)
    Q_PROPERTY(int thumbMargin READ thumbMargin WRITE setThumbMargin)
    Q_PROPERTY(int handleRadius READ handleRadius WRITE setHandleRadius)
    Q_PROPERTY(QIcon handleIcon READ handleIcon WRITE setHandleIcon)
    Q_PROPERTY(bool handleIconVisible READ handleIconVisible WRITE setHandleIconVisible)
    Q_PROPERTY(double handleIconRotation READ handleIconRotation WRITE setHandleIconRotation)
    Q_PROPERTY(bool handleIconRotating READ handleIconRotating WRITE setHandleIconRotating)
    Q_PROPERTY(double handleIconRotationSpeed READ handleIconRotationSpeed WRITE setHandleIconRotationSpeed)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(int textSpacing READ textSpacing WRITE setTextSpacing)
    Q_PROPERTY(Qt::Alignment contentAlignment READ contentAlignment WRITE setContentAlignment)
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
    using RendererPtr = QSharedPointer<const SwitchRenderer>;

    explicit Switch(QWidget* parent = nullptr);
    ~Switch() override;

    // Passing a null pointer or calling resetSwitchRenderer() selects the shared default renderer.
    void setSwitchRenderer(const RendererPtr& renderer);
    RendererPtr switchRenderer() const;
    void resetSwitchRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearAnimationDurationOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

    QString uncheckedTrackColor() const;
    void setUncheckedTrackColor(const QString& css);
    void setUncheckedTrackColor(const QColor& color);
    SurfaceFill uncheckedTrackFill() const;
    void setUncheckedTrackFill(const SurfaceFill& fill);

    QString checkedTrackColor() const;
    void setCheckedTrackColor(const QString& css);
    void setCheckedTrackColor(const QColor& color);
    SurfaceFill checkedTrackFill() const;
    void setCheckedTrackFill(const SurfaceFill& fill);

    QString disabledTrackColor() const;
    void setDisabledTrackColor(const QString& css);
    void setDisabledTrackColor(const QColor& color);
    SurfaceFill disabledTrackFill() const;
    void setDisabledTrackFill(const SurfaceFill& fill);

    QString uncheckedThumbColor() const;
    void setUncheckedThumbColor(const QString& css);
    void setUncheckedThumbColor(const QColor& color);
    SurfaceFill uncheckedThumbFill() const;
    void setUncheckedThumbFill(const SurfaceFill& fill);

    QString checkedThumbColor() const;
    void setCheckedThumbColor(const QString& css);
    void setCheckedThumbColor(const QColor& color);
    SurfaceFill checkedThumbFill() const;
    void setCheckedThumbFill(const SurfaceFill& fill);

    QString disabledThumbColor() const;
    void setDisabledThumbColor(const QString& css);
    void setDisabledThumbColor(const QColor& color);
    SurfaceFill disabledThumbFill() const;
    void setDisabledThumbFill(const SurfaceFill& fill);
    QSize trackSize() const;
    void setTrackSize(const QSize& size);
    int thumbMargin() const;
    void setThumbMargin(int margin);
    int handleRadius() const;
    void setHandleRadius(int radius);
    QIcon handleIcon() const;
    void setHandleIcon(const QIcon& icon);
    bool handleIconVisible() const;
    void setHandleIconVisible(bool visible);
    double handleIconRotation() const;
    void setHandleIconRotation(double degrees);
    bool handleIconRotating() const;
    void setHandleIconRotating(bool rotating);
    double handleIconRotationSpeed() const;
    void setHandleIconRotationSpeed(double revolutionsPerSecond);
    bool iconHint() const;
    void setIconHint(bool enabled);
    int textSpacing() const;
    void setTextSpacing(int spacing);
    Qt::Alignment contentAlignment() const;
    void setContentAlignment(Qt::Alignment alignment);
    int animationDuration() const;
    void setAnimationDuration(int duration);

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

protected:
    bool hitButton(const QPoint& pos) const override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Size hints, hit-testing, and painting use these layout inputs.
    virtual void initLayoutOption(SwitchLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(SwitchPaintOption& option) const;
    QColor animatedTrackColor() const;
    QColor animatedThumbColor() const;
    qreal animatedPosition() const;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void checkStateSet() override;
    void nextCheckState() override;

private:
    SwitchGeometry currentGeometry() const;
    void updateTargets(bool immediate = false);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using Switch = animatedwidgets::Switch;
#endif
