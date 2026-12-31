#pragma once

#include "animatedwidgets/buttons/internal/checkableiconanimator.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/checkablelayout.h"
#include "animatedwidgets/utils/iconspin.h"

#include <QAbstractButton>
#include <QColor>
#include <QEvent>
#include <QIcon>
#include <QPixmap>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QStringList>

#include <functional>

class QPainter;

namespace animatedwidgets {

class ThemeContext;

// Shared lightweight theme binding, icon animation, layout, and painting helper for CheckBox and RadioButton.
class SelectionAppearance final : public IThemeStyleAdapter {
public:
    struct Config {
        QStringList typeChain;
        bool supportsPartiallyChecked = false;
        std::function<int()> checkStateProvider;
    };

    SelectionAppearance(QAbstractButton* owner, Config config);
    ~SelectionAppearance() override;

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;

    StateSet currentStyleStates() const;
    QColor resolvedCheckedIconColor(StateSet states = {}) const;
    QColor resolvedUncheckedIconColor(StateSet states = {}) const;
    QColor resolvedPartiallyCheckedIconColor(StateSet states = {}) const;
    QColor resolvedTextColor(StateSet states = {}) const;

    void setCheckedIconColor(StateSet states, const QColor& color);
    void setUncheckedIconColor(StateSet states, const QColor& color);
    void setPartiallyCheckedIconColor(StateSet states, const QColor& color);
    void setTextColor(StateSet states, const QColor& color);

    void resetThemeOverrides();
    void clearCheckedIconColorOverride(StateSet states = {});
    void clearUncheckedIconColorOverride(StateSet states = {});
    void clearPartiallyCheckedIconColorOverride(StateSet states = {});
    void clearTextColorOverride(StateSet states = {});
    void clearAnimationDurationOverride();
    void clearIconHintOverride();

    QPixmap icon(CheckableIconAnimator::State state) const;
    void setIcon(CheckableIconAnimator::State state, const QPixmap& icon);
    void setIcon(CheckableIconAnimator::State state, const QIcon& icon);

    bool iconHint() const;
    void setIconHint(bool enabled);
    bool iconVisible() const;
    void setIconVisible(bool visible);
    double iconRotation() const;
    void setIconRotation(double degrees);
    bool iconRotating() const;
    void setIconRotating(bool rotating);
    double iconRotationSpeed() const;
    void setIconRotationSpeed(double revolutionsPerSecond);
    QSize iconSize() const;
    void setIconSize(const QSize& size);
    int iconSpacing() const;
    void setIconSpacing(int spacing);
    Qt::Alignment contentAlignment() const;
    void setContentAlignment(Qt::Alignment alignment);
    int animationDuration() const;
    void setAnimationDuration(int duration);

    CheckableLayoutOptions layoutOptions() const;
    bool ensureThemeCurrent(bool immediate = true) const;
    void syncCheckState(int animatorState);
    void refreshVisualState();
    void ensureVisualStateFresh();

    void handleEventBeforeBase(QEvent* event);
    void handleEventAfterBase(QEvent::Type eventType);
    void handleChangeEvent(QEvent::Type eventType);

    void preparePaint();
    void paintIndicator(QPainter& painter, const QRectF& indicatorRect);
    void paintText(QPainter& painter, const QRectF& textRect);

private:
    ThemeWidgetDefaults captureThemeDefaults() const override;
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target,
                                          const StyleDiffV2& diff,
                                          const StyleApplyOptions& options,
                                          QString* errorOut) override;

    static WidgetThemeSpec buildSelectionSpec(const Config& config);
    StateSet currentInteractionStates() const;
    int currentAnimatorCheckState() const;
    bool syncCheckStateIfOutOfSync(bool immediate);
    qreal effectiveDisabledOpacity() const;
    void setColorOverride(const QString& propertyName, StateSet states, const QColor& color);
    void clearPropertyOverride(const QString& propertyName, StateSet states);
    void syncScalarPropertiesFromStyle(const ResolvedStyleV2& style, bool& visualChanged, bool& durationChanged);
    void recomputeLocalResolvedStyle();
    void syncVisualAppearanceFromCachedStyle(bool emitUpdate);

    QAbstractButton* m_owner = nullptr;
    Config m_config;
    StateSet m_supportedStates;
    CheckableIconAnimator m_animator;
    IconSpin m_iconSpin;
    ThemeBinding* m_themeBinding = nullptr;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    StateSet m_appliedVisualStates;
    bool m_hasAppliedVisualStates = false;
    QColor m_resolvedTextColor;
    bool m_textHasExplicitDisabled = false;
    Qt::Alignment m_contentAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    int m_iconSpacing = 8;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
    bool m_hovered = false;
};

} // namespace animatedwidgets
