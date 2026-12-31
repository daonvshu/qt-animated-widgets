#pragma once

#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QDoubleSpinBox>
#include <QEasingCurve>
#include <QIcon>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>

namespace animatedwidgets {

class HoverIconButton;
class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
struct ResolvedStyleV2;

class DoubleSpinBox : public QDoubleSpinBox {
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
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding NOTIFY contentPaddingChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type easingCurve READ easingCurve WRITE setEasingCurve)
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

public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit DoubleSpinBox(QWidget* parent = nullptr);
    ~DoubleSpinBox() override;

    // Passing a null pointer or calling resetInputRenderer() selects the shared default renderer.
    void setInputRenderer(const RendererPtr& renderer);
    RendererPtr inputRenderer() const;
    void resetInputRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;

    StateSet currentStyleStates() const;
    SurfaceFill resolvedBackgroundFill(StateSet states = {}) const;
    QColor resolvedBorderColor(StateSet states = {}) const;
    qreal resolvedBorderWidth(StateSet states = {}) const;
    QColor resolvedTextColor(StateSet states = {}) const;

    void setBackgroundFill(StateSet states, const SurfaceFill& fill);
    void setBorderColor(StateSet states, const QColor& color);
    void setTextColor(StateSet states, const QColor& color);

    void resetThemeOverrides();
    void clearBackgroundOverride(StateSet states = {});
    void clearBorderOverride(StateSet states = {});
    void clearTextOverride(StateSet states = {});
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride(StateSet states = {});
    void clearContentPaddingOverride();
    void clearAnimationDurationOverride();
    void clearEasingCurveOverride();
    void clearRendererOverride();
    void clearIconHintOverride();
    void clearStepButtonColorsOverride();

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
    qreal borderWidth() const;
    void setBorderWidth(qreal width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type easingCurve() const;
    void setEasingCurve(QEasingCurve::Type curve);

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

    SurfaceEffects* effects() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void hasErrorChanged(bool error);
    void contentPaddingChanged(int padding);

protected:
    void setLineEdit(QLineEdit* edit);
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(InputLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(InputPaintOption& option) const;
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
