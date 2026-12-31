#pragma once

#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QColor>
#include <QMargins>
#include <QPainterPath>
#include <QPoint>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QWidget>

namespace animatedwidgets {

class DropShadowEffect;
class SurfaceEffects;
class ThemeBinding;
class ThemeContext;
struct ThemeWidgetDefaults;
struct WidgetThemeSpec;

class ShadowWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)

public:
    using RendererPtr = QSharedPointer<const ShadowSurfaceRenderer>;

    explicit ShadowWidget(QWidget* parent = nullptr);
    ~ShadowWidget() override;

    // Passing a null pointer or calling resetSurfaceRenderer() selects the shared default renderer.
    void setSurfaceRenderer(const RendererPtr& renderer);
    RendererPtr surfaceRenderer() const;
    void resetSurfaceRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;
    virtual StateSet currentStyleStates() const;

    void resetThemeOverrides();
    void clearShadowOverride();
    void clearShadowColorOverride();
    void clearShadowRadiusOverride();
    void clearShadowVisibleOverride();
    void clearShadowOffsetOverride();
    void clearShadowEdgesOverride();
    void clearRendererOverride();

    SurfaceEffects* effects() const;

    QColor shadowColor() const;
    void setShadowColor(const QColor& color);
    int shadowRadius() const;
    void setShadowRadius(int radius);
    bool isShadowVisible() const;
    void setShadowVisible(bool visible);
    QPoint shadowOffset() const;
    void setShadowOffset(const QPoint& offset);
    int shadowCornerRadius() const;
    void setShadowCornerRadius(int radius);
    Qt::Edges shadowEdges() const;
    DropShadowEffect* dropShadowEffect() const;

    // Sets fallback glass defaults inherited from a host control without locking theme or explicit overrides.
    void setInheritedGlassBase(const GlassStyle& style);

    bool isArrowVisible() const;
    void showArrow(bool show = true);
    void resizeContent(int width, int height);
    void setContentFixedSize(int width, int height);
    void setContentFixedWidth(int width);
    void setContentFixedHeight(int height);

protected:
    explicit ShadowWidget(QWidget* parent, bool deferThemeInit);
    void initThemeBinding();
    bool isApplyingTheme() const;
    ThemeBinding* mutableThemeBinding() const;
    void setThemeAnchorWidget(QWidget* anchor);
    bool ensureThemeCurrent(bool immediate = true) const;
    void setSuppressShadowOverrideRecording(bool suppress);

    virtual WidgetThemeSpec buildSurfaceWidgetSpec() const;
    virtual QString themeFamily() const;
    virtual QString themeVariant() const;
    virtual void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const;
    virtual bool precheckSurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                      bool forceFullSync, QString* errorOut) const;
    virtual void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                   bool forceFullSync, bool& geometryChanged, bool& visualChanged);
    virtual void onThemeGeometryChanged();
    virtual void onThemeGlassChanged();
    virtual void onThemeOverridesReset();
    virtual void onThemeEnabledChanged();
    virtual void onThemeContextChanged(ThemeContext* context);
    virtual void onThemeAnchorChanged(QWidget* anchor);

    void setShadowEdges(Qt::Edges edges);
    void setAutoExpandShadowSize(bool enabled);
    void setAutoAdjustShadowPosition(bool enabled);
    void ensureShadowSizeExpanded();
    void updateShadowLayoutMargins();
    virtual QMargins effectiveContentsMargins() const;
    virtual qreal glassEdgeHighlightBorderWidth() const;

    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    // Call the base implementation first. Layout margins and painting use these layout inputs.
    virtual void initLayoutOption(ShadowSurfaceLayoutOption& option) const;
    // Extend the base paint state after insets have been resolved. Keep layout fields intact.
    virtual void initPaintOption(ShadowSurfacePaintOption& option) const;
    virtual SurfaceFillPainter::Cache* surfaceFillCache() const;

    Qt::Alignment arrowPosAlign = Qt::AlignHCenter;
    Qt::Edge arrowEdgeAlign = Qt::TopEdge;
    QColor arrowFilledColor = Qt::white;

    QPainterPath createArrowPath() const;
    QMargins shadowMargins() const;
    QMargins rendererInsets() const;

private:
    using QWidget::setFixedHeight;
    using QWidget::setFixedSize;
    using QWidget::setFixedWidth;

    DropShadowEffect* ensureDropShadowEffect(bool enableIfCreated = false) const;
    void syncShadowLayout();
    QSize outerSizeForContent(const QSize& contentSize) const;
    void adjustSizeForShadowMargins(const QMargins& oldMargins, const QMargins& newMargins);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
