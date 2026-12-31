#pragma once

#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QEasingCurve>
#include <QLineEdit>
#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>
#include <QStringList>

namespace animatedwidgets {

class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
class WidgetStyleData;
struct ResolvedStyleV2;
struct StyleDiffV2;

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
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(int contentPadding READ contentPadding WRITE setContentPadding NOTIFY contentPaddingChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type easingCurve READ easingCurve WRITE setEasingCurve)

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

    SurfaceEffects* effects() const;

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
    virtual void setAnimationDuration(int duration);
    QEasingCurve::Type easingCurve() const;
    virtual void setEasingCurve(QEasingCurve::Type curve);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void hasErrorChanged(bool error);
    void contentPaddingChanged(int padding);

protected:
    enum class InitMode {
        Standalone,
        Subclassed
    };

    explicit LineEdit(InitMode initMode, QWidget* parent = nullptr);

    void initThemeBinding();
    bool isApplyingTheme() const;
    ThemeBinding* mutableThemeBinding() const;
    void recomputeLocalResolvedStyle(bool immediate = false);

    virtual QStringList themeTypeChain() const;
    virtual void captureInputThemeDefaults(WidgetStyleData& defaults) const;
    virtual void applyInputThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                      bool& geometryChanged, bool& visualChanged);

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
    void updateTextPalette();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using LineEdit = animatedwidgets::LineEdit;
#endif
