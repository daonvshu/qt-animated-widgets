#pragma once

#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QScopedPointer>
#include <QSharedPointer>
#include <QPushButton>

namespace animatedwidgets {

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

    void resetThemeOverrides();
    void clearBackgroundOverride(ButtonState state);
    void clearBorderOverride(ButtonState state);
    void clearContentOverride(ButtonState state);
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();
    void clearAnimationDurationOverride();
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
    virtual void updateAnimationTargets(bool immediate) = 0;
    bool event(QEvent* event) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
