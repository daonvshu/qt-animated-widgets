#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/inputs/internal/inputpalettesync.h"
#include "animatedwidgets/scrollbars/scrollbarappearance.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QColor>
#include <QEasingCurve>
#include <QMargins>
#include <QObject>
#include <QPointer>
#include <QSharedPointer>
#include <QSize>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>

class QAbstractScrollArea;
class QEvent;
class QPainter;
class QRect;
class QWidget;

namespace animatedwidgets {

class EffectRegistry;
class SurfacePipeline;
class ThemeContext;

class MultilineInputAppearance : public IThemeStyleAdapter {
public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    explicit MultilineInputAppearance(QAbstractScrollArea* owner,
                                      QStringList typeChain,
                                      std::function<bool()> isReadOnly,
                                      std::function<void(const QMargins&)> applyMargin);
    ~MultilineInputAppearance() override;

    void initialize();
    void setContentPaddingChangedCallback(std::function<void(int)> callback);
    bool ensureThemeCurrent(bool immediate = true) const;
    void handleEvent(QEvent* event);
    void handleViewportChanged(QWidget* viewport);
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

    const ScrollBarAppearance& scrollBarStyle() const;
    void setScrollBarStyle(const ScrollBarAppearance& style);

    void refreshGlassBackdrop() override;

private:
    struct Defaults {
        SurfaceFill normalBackground = SurfaceFill::solid(QColor(Qt::white));
        SurfaceFill focusBackground = SurfaceFill::solid(QColor(Qt::white));
        SurfaceFill errorBackground = SurfaceFill::solid(QColor(Qt::white));
        SurfaceFill disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f5f7fa")));
        QColor normalBorder = QColor(QStringLiteral("#c8cdd5"));
        QColor hoverBorder = QColor(QStringLiteral("#8da3c0"));
        QColor focusBorder = QColor(QStringLiteral("#3478f6"));
        QColor errorBorder = QColor(QStringLiteral("#e5484d"));
        QColor disabledBorder = QColor(QStringLiteral("#d5dae0"));
        QColor normalText = QColor(QStringLiteral("#20242a"));
        QColor disabledText = QColor(QStringLiteral("#9298a2"));
        qreal borderWidth = 1.0;
        int cornerRadius = 6;
        int contentPadding = 10;
        int animationDuration = 300;
        QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;
    };

    class ViewportEventWatcher;

    const EffectRegistry& effectRegistry() const;
    quint64 pipelineTopologyVersion() const override;
    bool hasActiveGlass() const override;
    ThemeWidgetDefaults captureThemeDefaults() const override;
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override;

    void applyTransitionsConfig(int duration, QEasingCurve::Type curve);
    void syncScalarPropertiesFromStyle(const ResolvedStyleV2& style, bool& geometryChanged,
                                       bool& scrollBarLayoutChanged, bool& visualChanged,
                                       bool& paddingChanged);
    void notifyContentPaddingChanged(const QPointer<QAbstractScrollArea>& ownerGuard,
                                     quint64 paddingEpoch,
                                     int padding);
    void recomputeLocalResolvedStyle(bool immediate = false);
    void updateVisuals();
    void attachViewport(QWidget* viewport);
    void refreshScrollBarContextBindings();

    void initializeScrollBars();
    void updateScrollBarStyles();
    void syncHiddenScrollBarTheme(bool repolish);
    void scheduleHiddenScrollBarThemeSync();
    ScrollBarAppearance fitScrollBarStyle(const ScrollBarAppearance& style, Qt::Orientation orientation) const;
    static void makeScrollSurfaceTransparent(QWidget* widget);

    void refreshInputState(bool immediate = false);
    void updateTextPalette();
    void updateContentMargins();
    void onThemeGlassChanged();

    QAbstractScrollArea* m_owner = nullptr;
    QStringList m_typeChain;
    std::function<bool()> m_isReadOnly;
    std::function<void(const QMargins&)> m_applyMargin;
    std::function<void(int)> m_onContentPaddingChanged;

    Defaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;

    InputPaletteSync m_paletteSync;
    ScrollBarAppearance m_scrollBarStyle;

    ValueTransition m_borderTransition;
    mutable InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    ThemeBinding* m_themeBinding = nullptr;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;

    qreal m_borderWidth = 1.0;
    qreal m_activeBorderWidth = 1.0;
    bool m_borderVisible = true;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    quint64 m_contentPaddingEpoch = 0;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    bool m_hasError = false;
    quint64 m_errorEpoch = 0;
    quint64 m_contextChangeSerial = 0;
    bool m_hovered = false;
    bool m_hiddenScrollBarSyncPending = false;

    QPointer<QWidget> m_observedViewport;
    std::unique_ptr<ViewportEventWatcher> m_viewportWatcher;
    QObject m_connections;
};

} // namespace animatedwidgets
