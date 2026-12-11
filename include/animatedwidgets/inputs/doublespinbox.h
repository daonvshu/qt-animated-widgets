#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>
#include <QDoubleSpinBox>
#include <QIcon>

class QPainter;

namespace animatedwidgets {

class GlassSurface;
class HoverIconButton;

class DoubleSpinBox : public QDoubleSpinBox {
    Q_OBJECT
    Q_PROPERTY(bool hasError READ hasError WRITE setHasError NOTIFY hasErrorChanged)
    Q_PROPERTY(QColor borderNormal READ borderNormal WRITE setBorderNormal)
    Q_PROPERTY(QColor borderHover READ borderHover WRITE setBorderHover)
    Q_PROPERTY(QColor borderFocus READ borderFocus WRITE setBorderFocus)
    Q_PROPERTY(QColor borderError READ borderError WRITE setBorderError)
    Q_PROPERTY(QColor borderDisabled READ borderDisabled WRITE setBorderDisabled)
    Q_PROPERTY(QColor backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QColor backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QColor backgroundFocus READ backgroundFocus WRITE setBackgroundFocus)
    Q_PROPERTY(QColor backgroundError READ backgroundError WRITE setBackgroundError)
    Q_PROPERTY(QColor backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor)
    Q_PROPERTY(QColor disabledTextColor READ disabledTextColor WRITE setDisabledTextColor)
    Q_PROPERTY(int borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QSize stepButtonSize READ stepButtonSize WRITE setStepButtonSize)
    Q_PROPERTY(int stepButtonSpacing READ stepButtonSpacing WRITE setStepButtonSpacing)
    Q_PROPERTY(int stepButtonRightMargin READ stepButtonRightMargin WRITE setStepButtonRightMargin)
    Q_PROPERTY(QSize stepIconSize READ stepIconSize WRITE setStepIconSize)
    Q_PROPERTY(QIcon stepUpIcon READ stepUpIcon WRITE setStepUpIcon)
    Q_PROPERTY(QIcon stepDownIcon READ stepDownIcon WRITE setStepDownIcon)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(bool stepButtonsVisible READ stepButtonsVisible WRITE setStepButtonsVisible)
    Q_PROPERTY(QColor stepButtonNormalColor READ stepButtonNormalColor WRITE setStepButtonNormalColor)
    Q_PROPERTY(QColor stepButtonHoverColor READ stepButtonHoverColor WRITE setStepButtonHoverColor)
    Q_PROPERTY(QColor stepButtonPressedColor READ stepButtonPressedColor WRITE setStepButtonPressedColor)
    Q_PROPERTY(QColor stepButtonDisabledColor READ stepButtonDisabledColor WRITE setStepButtonDisabledColor)
    Q_PROPERTY(QColor stepButtonBackgroundHover READ stepButtonBackgroundHover WRITE setStepButtonBackgroundHover)
    Q_PROPERTY(QColor stepButtonBackgroundPressed READ stepButtonBackgroundPressed WRITE setStepButtonBackgroundPressed)
    Q_PROPERTY(QColor stepButtonBackgroundDisabled READ stepButtonBackgroundDisabled WRITE setStepButtonBackgroundDisabled)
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
    explicit DoubleSpinBox(QWidget* parent = nullptr);
    ~DoubleSpinBox() override;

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
    QColor backgroundNormal() const;
    void setBackgroundNormal(const QColor& color);
    QColor backgroundHover() const;
    void setBackgroundHover(const QColor& color);
    QColor backgroundFocus() const;
    void setBackgroundFocus(const QColor& color);
    QColor backgroundError() const;
    void setBackgroundError(const QColor& color);
    QColor backgroundDisabled() const;
    void setBackgroundDisabled(const QColor& color);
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

    QSize stepButtonSize() const;
    void setStepButtonSize(const QSize& size);
    int stepButtonSpacing() const;
    void setStepButtonSpacing(int spacing);
    int stepButtonRightMargin() const;
    void setStepButtonRightMargin(int margin);
    QSize stepIconSize() const;
    void setStepIconSize(const QSize& size);
    QIcon stepUpIcon() const;
    void setStepUpIcon(const QIcon& icon);
    QIcon stepDownIcon() const;
    void setStepDownIcon(const QIcon& icon);
    bool iconHint() const;
    void setIconHint(bool enabled);
    bool stepButtonsVisible() const;
    void setStepButtonsVisible(bool visible);
    QColor stepButtonNormalColor() const;
    void setStepButtonNormalColor(const QColor& color);
    QColor stepButtonHoverColor() const;
    void setStepButtonHoverColor(const QColor& color);
    QColor stepButtonPressedColor() const;
    void setStepButtonPressedColor(const QColor& color);
    QColor stepButtonDisabledColor() const;
    void setStepButtonDisabledColor(const QColor& color);
    QColor stepButtonBackgroundHover() const;
    void setStepButtonBackgroundHover(const QColor& color);
    QColor stepButtonBackgroundPressed() const;
    void setStepButtonBackgroundPressed(const QColor& color);
    QColor stepButtonBackgroundDisabled() const;
    void setStepButtonBackgroundDisabled(const QColor& color);
    HoverIconButton* stepUpButton() const;
    HoverIconButton* stepDownButton() const;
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
    void refreshGlassBackdrop();
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void hasErrorChanged(bool error);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawFrame(QPainter& painter, const QRectF& rect);
    QColor animatedBorderColor() const;
    QColor animatedBackgroundColor() const;
    void resizeEvent(QResizeEvent* event) override;

private:
    static constexpr int stepButtonsVerticalClearance = 4;

    void updateStepButtons();
    void updateStepButtonGeometry();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using DoubleSpinBox = animatedwidgets::DoubleSpinBox;
#endif
