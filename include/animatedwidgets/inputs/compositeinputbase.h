#pragma once

#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QEasingCurve>
#include <QMargins>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include <functional>

class QBoxLayout;

namespace animatedwidgets {

class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
class WidgetStyleData;
struct ResolvedStyleV2;
struct SemanticPropertyBinding;
struct StyleDiffV2;

class CompositeInputBase : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(bool hasError READ hasError WRITE setHasError NOTIFY hasErrorChanged)
    Q_PROPERTY(QColor borderNormal READ borderNormal WRITE setBorderNormal)
    Q_PROPERTY(QColor borderHover READ borderHover WRITE setBorderHover)
    Q_PROPERTY(QColor borderFocus READ borderFocus WRITE setBorderFocus)
    Q_PROPERTY(QColor borderError READ borderError WRITE setBorderError)
    Q_PROPERTY(QColor borderDisabled READ borderDisabled WRITE setBorderDisabled)
    Q_PROPERTY(QColor dividerColor READ dividerColor WRITE setDividerColor)
    Q_PROPERTY(QString backgroundNormal READ backgroundNormal WRITE setBackgroundNormal)
    Q_PROPERTY(QString backgroundHover READ backgroundHover WRITE setBackgroundHover)
    Q_PROPERTY(QString backgroundFocus READ backgroundFocus WRITE setBackgroundFocus)
    Q_PROPERTY(QString backgroundError READ backgroundError WRITE setBackgroundError)
    Q_PROPERTY(QString backgroundDisabled READ backgroundDisabled WRITE setBackgroundDisabled)
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth)
    Q_PROPERTY(bool borderVisible READ isBorderVisible WRITE setBorderVisible)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)
    Q_PROPERTY(bool drawInputLeftBorder READ drawInputLeftBorder WRITE setDrawInputLeftBorder)
    Q_PROPERTY(bool drawInputRightBorder READ drawInputRightBorder WRITE setDrawInputRightBorder)
    Q_PROPERTY(bool drawInputTopBorder READ drawInputTopBorder WRITE setDrawInputTopBorder)
    Q_PROPERTY(bool drawInputBottomBorder READ drawInputBottomBorder WRITE setDrawInputBottomBorder)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(QEasingCurve::Type easingCurve READ easingCurve WRITE setEasingCurve)

public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit CompositeInputBase(QWidget* parent = nullptr);
    ~CompositeInputBase() override;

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
    QColor resolvedDividerColor(StateSet states = {}) const;

    void setBackgroundFill(StateSet states, const SurfaceFill& fill);
    void setBorderColor(StateSet states, const QColor& color);
    void setDividerColor(StateSet states, const QColor& color);

    void resetThemeOverrides();
    void clearBackgroundOverride(StateSet states = {});
    void clearBorderOverride(StateSet states = {});
    void clearDividerColorOverride(StateSet states = {});
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride(StateSet states = {});
    void clearAnimationDurationOverride();
    void clearEasingCurveOverride();
    void clearRendererOverride();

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

    QColor dividerColor() const;
    void setDividerColor(const QColor& color);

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

    qreal borderWidth() const;
    void setBorderWidth(qreal width);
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
    QEasingCurve::Type easingCurve() const;
    void setEasingCurve(QEasingCurve::Type curve);

    SurfaceEffects* effects() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void hasErrorChanged(bool error);
    void currentBorderColorChanged(const QColor& color);

protected:
    enum class InitMode {
        Standalone,
        DeferredBinding
    };

    struct ManagedEditorHooks {
        std::function<bool()> readOnlyProvider;
        std::function<void(ThemeContext*)> contextSync;
        std::function<void()> paddingSync;
    };

    explicit CompositeInputBase(InitMode initMode, QWidget* parent = nullptr);

    void initializeThemeBinding(const QStringList& typeChain);
    void configureManagedEditor(QWidget* editor, ManagedEditorHooks hooks);
    ThemeBinding* mutableThemeBinding() const;
    bool isApplyingTheme() const;
    void recomputeCompositeResolvedStyle(bool immediate = false);
    virtual QVector<SemanticPropertyBinding> compositeSemanticBindings(const QString& widgetType) const;
    virtual void captureCompositeThemeDefaults(WidgetStyleData& defaults) const;
    virtual void applyCompositeThemeStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          bool& geometryChanged, bool& visualChanged);
    void setEditorWidget(QWidget* editor);
    void setSlotMargins(const QMargins& top, const QMargins& bottom);
    void setHorizontalFrameInset(int extra);
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Both measurement and painting use these layout inputs.
    virtual void initLayoutOption(InputLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(InputPaintOption& option) const;
    QColor animatedBackgroundColor() const;
    virtual void onGlassChanged();

private:
    enum class Slot { Top, Bottom, Leading, Trailing };

    QWidget* slotWidget(Slot slot) const;
    QWidget* slotHost(Slot slot) const;
    QBoxLayout* slotLayout(Slot slot) const;
    void setSlotWidget(Slot slot, QWidget* widget);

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
