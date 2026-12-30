#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QEasingCurve>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QPushButton>

namespace animatedwidgets {

class ButtonStateStyle;
class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
class WidgetStyleData;
struct ResolvedStyleV2;
struct StyleDiffV2;

class AnimatedButtonBase : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool iconHint READ iconHint WRITE setIconHint)
    Q_PROPERTY(QEasingCurve::Type easingCurve READ easingCurve WRITE setEasingCurve)
    Q_PROPERTY(QString backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QString backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QString backgroundPressed READ backgroundPressed WRITE setBackgroundPressed)
    Q_PROPERTY(QString backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(QString backgroundChecked READ backgroundChecked WRITE setBackgroundChecked)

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
    const ResolvedStyleV2& resolvedStyle() const;

    StateSet currentStyleStates() const;
    SurfaceFill resolvedBackgroundFill(StateSet states = {}) const;
    QColor resolvedBorderColor(StateSet states = {}) const;
    qreal resolvedBorderWidth(StateSet states = {}) const;
    QColor resolvedContentColor(StateSet states = {}) const;

    void resetThemeOverrides();
    void clearBackgroundOverride(ButtonState state);
    void clearBackgroundOverride(StateSet states);
    void clearBorderOverride(ButtonState state);
    void clearBorderOverride(StateSet states);
    void clearContentOverride(ButtonState state);
    void clearContentOverride(StateSet states);
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();
    void clearBorderWidthOverride(StateSet states);
    void clearAnimationDurationOverride();
    void clearEasingCurveOverride();
    void clearIconHintOverride();
    void clearIconSpacingOverride();
    void clearRendererOverride();

    SurfaceEffects* effects() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    enum IconPlacement { BeforeText, AfterText, AboveText, BelowText };
    Q_ENUM(IconPlacement)
    enum class Shape { Circle, RoundedRectangle };
    Q_ENUM(Shape)

    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type easingCurve() const;
    void setEasingCurve(QEasingCurve::Type curve);
    int darkerStep() const;
    void setDarkerStep(int step);
    bool animateContentColor() const;
    void setAnimateContentColor(bool enabled);

    bool iconHint() const;
    void setIconHint(bool enabled);

    SurfaceFill backgroundFill(ButtonState state = ButtonState::Normal) const;
    void setBackgroundFill(ButtonState state, const SurfaceFill& fill);
    void setBackgroundFill(StateSet states, const SurfaceFill& fill);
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

protected:
    struct ButtonDefaults {
        QString variant;
        bool drawsBackground = false;
        bool drawsBorder = false;
        bool supportsIconSpacing = true;
        SurfaceFill normalBackground;
        SurfaceFill hoverBackground;
        SurfaceFill disabledBackground;
        QColor normalBorder;
        QColor disabledBorder;
        QColor normalContent;
        QColor disabledContent;
        int cornerRadius = 6;
        qreal borderWidth = 1.0;
        int animationDuration = 300;
        QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;
        bool iconHint = false;
        int iconSpacing = 6;
    };

    struct ButtonStateStyleMask {
        bool applyBackground = false;
        bool applyBorder = false;
        bool applyContent = false;
        bool clearTransparentBackground = false;

        static constexpr ButtonStateStyleMask backgroundAndContent() {
            return {true, false, true, false};
        }
        static constexpr ButtonStateStyleMask borderAndContent() {
            return {false, true, true, false};
        }
        static constexpr ButtonStateStyleMask all() {
            return {true, true, true, false};
        }
        static constexpr ButtonStateStyleMask hoverDisabled() {
            return {true, false, true, true};
        }
    };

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
    void applyButtonStateStyle(ButtonState state, const ButtonStateStyle& style, ButtonStateStyleMask mask);

    int buttonCornerRadius() const;
    void setButtonCornerRadius(int radius);
    qreal buttonBorderWidth() const;
    void setButtonBorderWidth(qreal width);
    int buttonIconSpacing() const;
    void setButtonIconSpacing(int spacing);
    QColor buttonBorderColor(ButtonState state) const;
    void setButtonBorderColor(ButtonState state, const QColor& color);
    QColor buttonContentColor(ButtonState state) const;
    void setButtonContentColor(ButtonState state, const QColor& color);

    void initThemeBinding();
    bool isApplyingTheme() const;
    void recordExplicitCornerRadius(int radius);
    void recordExplicitBorderWidth(qreal width);
    void recordExplicitIconSpacing(int spacing);
    void recordExplicitBorderColor(ButtonState state, const QColor& color);
    void recordExplicitContentColor(ButtonState state, const QColor& color);

    virtual ButtonDefaults buttonDefaults() const;
    virtual QString themeVariant() const;
    virtual void captureButtonThemeDefaults(WidgetStyleData& defaults) const;
    virtual void applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                         bool& geometryChanged, bool& visualChanged);

    void paintEvent(QPaintEvent* event) override;
    static IconTextOptions::Placement contentPlacement(IconPlacement placement);
    // Synchronize animation inputs before taking the frame snapshot. Size queries skip this hook.
    virtual void preparePaint();
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(ButtonLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(ButtonPaintOption& option) const;
    virtual void updateAnimationTargets(bool immediate);
    bool event(QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
