#pragma once

#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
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
class GlassSurface;
class SurfacePipeline;
class ThemeBinding;
class ThemeContext;
struct ResolvedStyle;
struct StyleDiff;

class ShadowWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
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

    void resetThemeOverrides();
    void clearShadowOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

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

    GlassStyle glassStyle() const;
    virtual void setGlassStyle(const GlassStyle& style);
    // Sets fallback glass defaults inherited from a host control without locking theme or explicit overrides.
    void setInheritedGlassBase(const GlassStyle& style);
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
    QWidget* glassBackdropOwner() const;
    void setGlassBackdropOwner(QWidget* owner);
    void refreshGlassBackdrop();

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

    bool isManagedEffectEnabled(const QString& effectId) const;
    void setManagedEffectEnabled(const QString& effectId, bool enabled);
    QVariant managedEffectProperty(const QString& effectId, const QString& propertyName,
                                   const QVariant& defaultValue) const;
    bool setManagedEffectProperty(const QString& effectId, const QString& propertyName,
                                  const QVariant& value);

    virtual QString themeFamily() const;
    virtual QString themeVariant() const;
    virtual void captureSurfaceThemeDefaults(ResolvedStyle& defaults) const;
    virtual bool precheckSurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
                                      bool forceFullSync, QString* errorOut) const;
    virtual void applySurfaceTheme(const ResolvedStyle& target, const StyleDiff& diff,
                                   bool forceFullSync, bool& geometryChanged, bool& visualChanged);
    virtual void onThemeGeometryChanged();
    virtual void onThemeGlassChanged();
    virtual void onThemeOverridesReset();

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
