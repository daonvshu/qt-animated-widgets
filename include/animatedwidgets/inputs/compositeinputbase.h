#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>
#include <QWidget>

class QBoxLayout;

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;

class CompositeInputBase : public QWidget {
    Q_OBJECT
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
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(bool drawInputLeftBorder READ drawInputLeftBorder WRITE setDrawInputLeftBorder)
    Q_PROPERTY(bool drawInputRightBorder READ drawInputRightBorder WRITE setDrawInputRightBorder)
    Q_PROPERTY(bool drawInputTopBorder READ drawInputTopBorder WRITE setDrawInputTopBorder)
    Q_PROPERTY(bool drawInputBottomBorder READ drawInputBottomBorder WRITE setDrawInputBottomBorder)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing)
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

    explicit CompositeInputBase(QWidget* parent = nullptr);
    ~CompositeInputBase() override;

    // Passing a null pointer or calling resetInputRenderer() selects the shared default renderer.
    void setInputRenderer(const RendererPtr& renderer);
    RendererPtr inputRenderer() const;
    void resetInputRenderer();

    QWidget* topWidget() const;
    QWidget* bottomWidget() const;
    QWidget* leadingWidget() const;
    QWidget* trailingWidget() const;

    void setTopWidget(QWidget* widget);
    void setBottomWidget(QWidget* widget);
    void setLeadingWidget(QWidget* widget);
    void setTrailingWidget(QWidget* widget);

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
    QColor currentBorderColor() const;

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

    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);

    bool drawInputLeftBorder() const;
    void setDrawInputLeftBorder(bool draw);
    bool drawInputRightBorder() const;
    void setDrawInputRightBorder(bool draw);
    bool drawInputTopBorder() const;
    void setDrawInputTopBorder(bool draw);
    bool drawInputBottomBorder() const;
    void setDrawInputBottomBorder(bool draw);

    int spacing() const;
    void setSpacing(int spacing);
    int animationDuration() const;
    void setAnimationDuration(int duration);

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

signals:
    void hasErrorChanged(bool error);
    void currentBorderColorChanged(const QColor& color);

protected:
    void setEditorWidget(QWidget* editor);
    void setSlotMargins(const QMargins& top, const QMargins& bottom);
    void setHorizontalFrameInset(int extra);
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(InputLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(InputPaintOption& option) const;
    QColor animatedBackgroundColor() const;

private:
    enum class Slot { Top, Bottom, Leading, Trailing };

    QWidget* slotWidget(Slot slot) const;
    QWidget* slotHost(Slot slot) const;
    QBoxLayout* slotLayout(Slot slot) const;
    void setSlotWidget(Slot slot, QWidget* widget);

    QColor targetBorderColor() const;
    QColor targetBackgroundColor() const;
    void refreshState(bool immediate = false);
    void updateFrameMargins();
    void updateDividers();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CompositeInputBase = animatedwidgets::CompositeInputBase;
#endif
