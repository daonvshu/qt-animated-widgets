#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/scrollbars/scrollbarstyle.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QColor>
#include <QMargins>
#include <QObject>
#include <QSharedPointer>
#include <QSize>
#include <QString>

#include <functional>
#include <memory>

class QAbstractScrollArea;
class QEvent;
class QPaintEvent;
class QPainter;
class QRect;
class QWidget;

namespace animatedwidgets {

class EffectRegistry;
class GlassSurface;
class SurfacePipeline;
class ThemeContext;

class MultilineInputAppearance : public IThemeStyleAdapter {
public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit MultilineInputAppearance(QAbstractScrollArea* owner, std::function<void(const QMargins&)> applyMargin);
    ~MultilineInputAppearance() override;

    void initialize();
    void ensureThemeCurrent(bool immediate = true) const;
    void handleEvent(QEvent* event);
    void initLayoutOption(InputLayoutOption& option) const;
    void initPaintOption(InputPaintOption& option) const;
    void paintFrame(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const;
    void paintViewportBackground(QPainter& painter, const QRect& rect) const;
    QMargins rendererInsets() const;
    QColor currentBorderColor() const;
    QColor currentBackgroundColor() const;
    QSize sizeHint(const QSize& baseHint, const QString& text, const QString& placeholder) const;
    QSize minimumSizeHint(const QSize& baseHint) const;

    void setInputRenderer(const RendererPtr& renderer);
    RendererPtr inputRenderer() const;
    void resetInputRenderer();

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;

    void resetThemeOverrides();
    void clearCornerRadiusOverride();
    void clearBorderWidthOverride();
    void clearAnimationDurationOverride();
    void clearGlassOverride();
    void clearRendererOverride();
    void resetEffectOverrides(const QString& effectId);

    bool hasError() const;
    bool setHasError(bool error);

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

    int borderWidth() const;
    void setBorderWidth(int width);
    bool isBorderVisible() const;
    void setBorderVisible(bool visible);
    int cornerRadius() const;
    void setCornerRadius(int radius);
    int contentPadding() const;
    void setContentPadding(int padding);
    int animationDuration() const;
    void setAnimationDuration(int duration);

    const ScrollBarStyle& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarStyle& style);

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
    SurfacePipeline* surfacePipeline() const;
    void refreshGlassBackdrop() override;

private:
    const EffectRegistry& effectRegistry() const;
    quint64 pipelineTopologyVersion() const override;
    bool hasActiveGlass() const override;
    ResolvedStyle captureThemeDefaults() const override;
    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool immediate, bool forceFullSync,
                                          bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override;
    GlassSurface* ensureGlassInitialized();
    void updateVisuals();

    void initializeScrollBars();
    void updateScrollBarStyles();
    void syncHiddenScrollBarTheme(bool repolish);
    void scheduleHiddenScrollBarThemeSync();
    ScrollBarStyle fitScrollBarStyle(const ScrollBarStyle& style, Qt::Orientation orientation) const;
    static void makeScrollSurfaceTransparent(QWidget* widget);

    QColor targetBorderColor() const;
    void refreshInputState(bool immediate = false);
    void updateTextPalette();
    void updateContentMargins();

    QAbstractScrollArea* m_owner;
    std::function<void(const QMargins&)> m_applyMargin;

    ScrollBarStyle m_scrollBarStyle;

    ValueTransition m_borderTransition;
    mutable InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    ThemeBinding* m_themeBinding = nullptr;
    PipelineEffectSync m_effectSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;

    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));

    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));

    int m_borderWidth = 1;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    bool m_hasError = false;
    bool m_hovered = false;
    bool m_hiddenScrollBarSyncPending = false;

    QObject m_connections;
};

} // namespace animatedwidgets
