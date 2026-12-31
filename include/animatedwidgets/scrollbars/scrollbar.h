#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"

#include <QScopedPointer>
#include <QScrollBar>
#include <QSharedPointer>

class QAbstractScrollArea;

namespace animatedwidgets {

class MultilineInputAppearance;
class OverlayScrollBar;
class ScrollBarHandleAnimation;
class SurfaceEffects;
class ThemeBinding;
class ThemeContext;

class ScrollBar : public QScrollBar {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(QString handleNormal READ handleNormal WRITE setHandleNormal NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QString handleHover READ handleHover WRITE setHandleHover NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QString handlePressed READ handlePressed WRITE setHandlePressed NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(QString handleDisabled READ handleDisabled WRITE setHandleDisabled NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int extent READ extent WRITE setExtent NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int handleThickness READ handleThickness WRITE setHandleThickness NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int minimumHandleLength READ minimumHandleLength WRITE setMinimumHandleLength NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int endInset READ endInset WRITE setEndInset NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(bool autoHideEnabled READ isAutoHideEnabled WRITE setAutoHideEnabled NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int autoHideDelay READ autoHideDelay WRITE setAutoHideDelay NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(int autoHideAnimationDuration READ autoHideAnimationDuration WRITE setAutoHideAnimationDuration NOTIFY scrollBarStyleChanged)
    Q_PROPERTY(double idleOpacity READ idleOpacity WRITE setIdleOpacity NOTIFY scrollBarStyleChanged)

public:
    using RendererPtr = QSharedPointer<const ScrollBarRenderer>;

    explicit ScrollBar(QWidget* parent);
    explicit ScrollBar(Qt::Orientation orientation = Qt::Vertical, QWidget* parent = nullptr);
    ~ScrollBar() override;

    // Passing a null pointer or calling resetScrollBarRenderer() selects the shared default renderer.
    void setScrollBarRenderer(const RendererPtr& renderer);
    RendererPtr scrollBarRenderer() const;
    void resetScrollBarRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearCornerRadiusOverride();
    void clearAnimationDurationOverride();
    void clearRendererOverride();

    SurfaceEffects* effects() const;

    const ScrollBarAppearance& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarAppearance& style);

    QString handleNormal() const;
    void setHandleNormal(const QString& css);
    void setHandleNormal(const QColor& color);
    SurfaceFill handleNormalFill() const;
    void setHandleNormalFill(const SurfaceFill& fill);

    QString handleHover() const;
    void setHandleHover(const QString& css);
    void setHandleHover(const QColor& color);
    SurfaceFill handleHoverFill() const;
    void setHandleHoverFill(const SurfaceFill& fill);

    QString handlePressed() const;
    void setHandlePressed(const QString& css);
    void setHandlePressed(const QColor& color);
    SurfaceFill handlePressedFill() const;
    void setHandlePressedFill(const SurfaceFill& fill);

    QString handleDisabled() const;
    void setHandleDisabled(const QString& css);
    void setHandleDisabled(const QColor& color);
    SurfaceFill handleDisabledFill() const;
    void setHandleDisabledFill(const SurfaceFill& fill);
    int extent() const;
    void setExtent(int value);
    int handleThickness() const;
    void setHandleThickness(int value);
    int minimumHandleLength() const;
    void setMinimumHandleLength(int value);
    int cornerRadius() const;
    void setCornerRadius(int value);
    int endInset() const;
    void setEndInset(int value);

    int animationDuration() const;
    void setAnimationDuration(int duration);

    bool isAutoHideEnabled() const;
    void setAutoHideEnabled(bool enabled);
    int autoHideDelay() const;
    void setAutoHideDelay(int delay);
    int autoHideAnimationDuration() const;
    void setAutoHideAnimationDuration(int duration);
    double idleOpacity() const;
    void setIdleOpacity(double opacity);

    void setCustomStyleSheet(const QString& styleSheet);

    static void installOn(QAbstractScrollArea& area, Qt::Orientations orientations = Qt::Horizontal | Qt::Vertical);
    static void applyStyle(QScrollBar& bar, const ScrollBarAppearance& style);

signals:
    void scrollBarStyleChanged();

protected:
    bool event(QEvent* event) override;
    // Call the base implementation first. Subclasses can override scrollbar layout inputs here.
    virtual void initLayoutOption(ScrollBarLayoutOption& option) const;
    // Extend the base paint state before the renderer runs. Keep layout fields intact.
    virtual void initPaintOption(ScrollBarPaintOption& option) const;

private:
    friend class MultilineInputAppearance;
    friend class OverlayScrollBar;
    friend class ScrollBarHandleAnimation;

    void setManagedByMultilineInput();
    void applyInheritedBaseStyle(const ScrollBar& source);
    void applyHostAppearance(const ScrollBarAppearance& appearance);
    void setInheritedBaseRenderer(const RendererPtr& renderer);
    RendererPtr explicitScrollBarRenderer() const;
    void syncHandleAnimation();
    static void applyStyleSheet(QScrollBar& bar, const ScrollBarAppearance& style);
    void scheduleStyleUpdate();

    template <typename T>
    void setStyleValue(T& field, const T& value) {
        if (field == value)
            return;

        field = value;
        scheduleStyleUpdate();
    }
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
