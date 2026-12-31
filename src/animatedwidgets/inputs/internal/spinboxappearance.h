#pragma once

#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/inputs/inputrenderer.h"
#include "animatedwidgets/inputs/internal/inputpalettesync.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"

#include <QAbstractSpinBox>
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

class QEvent;
class QLineEdit;
class QPainter;

namespace animatedwidgets {

class EffectRegistry;
class HoverIconButton;
class SurfacePipeline;
class ThemeContext;

class SpinBoxAppearance : public IThemeStyleAdapter {
public:
    using RendererPtr = QSharedPointer<const InputRenderer>;

    struct Callbacks {
        std::function<QLineEdit*()> editorProvider;
        std::function<void()> onLayoutChanged;
        std::function<QAbstractSpinBox::StepEnabled()> stepEnabledProvider;
        std::function<void(int)> onContentPaddingChanged;
    };

    explicit SpinBoxAppearance(QAbstractSpinBox* owner,
                               QStringList typeChain,
                               Callbacks callbacks);
    ~SpinBoxAppearance() override;

    void initialize(HoverIconButton* upButton, HoverIconButton* downButton);
    void syncActiveEditor(bool refreshAfterAttach);
    void syncStepButtonStates();
    bool ensureThemeCurrent(bool immediate = true) const;
    void handleEvent(QEvent* event);
    void initLayoutOption(InputLayoutOption& option) const;
    void initPaintOption(InputPaintOption& option) const;
    void paint(QPainter& painter, const InputPaintOption& option, const InputRenderer& renderer) const;
    QMargins rendererInsets() const;
    QColor currentBorderColor() const;
    QColor currentBackgroundColor() const;
    QSize sizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const;
    QSize minimumSizeHintWithControls(const QSize& baseHint, int stepButtonsHeight) const;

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
    void setTrailingControlWidth(int width);
    int animationDuration() const;
    void setAnimationDuration(int duration);
    QEasingCurve::Type easingCurve() const;
    void setEasingCurve(QEasingCurve::Type curve);

    bool iconHint() const;
    void setIconHint(bool enabled);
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

    SurfaceEffects* effects() const;
    void refreshGlassBackdrop() override;
    void syncAuxiliaryState() override;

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
        bool iconHint = false;
        QColor stepButtonColor = QColor(QStringLiteral("#202124"));
        QColor stepButtonDisabledColor = QColor(QStringLiteral("#9298a2"));
        QColor stepButtonHoverBackground = QColor(QStringLiteral("#e9f1ff"));
        QColor stepButtonDisabledBackground = QColor(0, 0, 0, 0);
    };

    class EditorEventWatcher;

    const EffectRegistry& effectRegistry() const;
    quint64 pipelineTopologyVersion() const override;
    bool hasActiveGlass() const override;
    ThemeWidgetDefaults captureThemeDefaults() const override;
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override;

    void applyTransitionsConfig(int duration, QEasingCurve::Type curve);
    void syncScalarPropertiesFromStyle(const ResolvedStyleV2& style, bool& geometryChanged,
                                       bool& visualChanged, bool& paddingChanged);
    void notifyContentPaddingChanged(const QPointer<QAbstractSpinBox>& ownerGuard,
                                     quint64 paddingEpoch,
                                     int padding);
    bool syncStepButtonsFromStyle(const ResolvedStyleV2& target);
    bool queryStepButtonStates(const QPointer<QAbstractSpinBox>& ownerGuard,
                               bool& upEnabledOut,
                               bool& downEnabledOut) const;
    HoverIconButton* preferredStepButton() const;
    QLineEdit* currentEditor() const;
    void recomputeLocalResolvedStyle(bool immediate = false);
    void refreshInputState(bool immediate = false);
    void updateEditorPalette();
    void updateEditorMargins();
    void notifyLayoutChanged();

    QAbstractSpinBox* m_owner = nullptr;
    QStringList m_typeChain;
    Callbacks m_callbacks;
    QPointer<QLineEdit> m_editor;
    QMetaObject::Connection m_editorReturnConnection;
    QPointer<HoverIconButton> m_upButton;
    QPointer<HoverIconButton> m_downButton;

    Defaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;

    InputPaletteSync m_paletteSync;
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
    int m_trailingControlWidth = 0;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    bool m_hasError = false;
    quint64 m_errorEpoch = 0;
    quint64 m_contextChangeSerial = 0;
    bool m_syncingStepButtons = false;
    bool m_stepButtonsResyncPending = false;
    bool m_hovered = false;

    std::unique_ptr<EditorEventWatcher> m_editorWatcher;
    QObject m_connections;
};

} // namespace animatedwidgets
