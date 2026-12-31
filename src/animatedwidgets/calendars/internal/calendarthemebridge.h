#pragma once

#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QPointer>

#include <functional>

class QWidget;

namespace animatedwidgets {

class BasePopupDlg;
class ThemeContext;

class CalendarThemeBridge final {
public:
    static WidgetThemeSpec buildSelectorSpec();
    static WidgetThemeSpec buildPopupSpec();

    static void captureDefaults(const CalendarAppearance& appearance,
                                bool isPopup,
                                ThemeWidgetDefaults& defaults);

    static void setPopupOverrides(ThemeBinding& binding, const CalendarAppearance& style);

    static void recordExplicitOverrides(const CalendarAppearance& appearance,
                                        bool isPopup,
                                        WidgetStyleData& overrides,
                                        ShadowFieldOverrides* shadowOverrides = nullptr);

    static bool applyResolvedStyle(const ResolvedStyleV2& target,
                                   const StyleDiffV2& diff,
                                   bool forceFullSync,
                                   bool isPopup,
                                   CalendarAppearance& appearance,
                                   bool& geometryChanged);

    static void configureHostedSelector(QWidget* selector,
                                        const CalendarAppearance& appearance,
                                        QWidget* hostAnchor,
                                        ThemeContext* hostContext);

    static void propagateSubPopup(BasePopupDlg* parentPopup,
                                  BasePopupDlg* childPopup,
                                  const CalendarAppearance& appearance,
                                  bool hasExplicitOverrides,
                                  QWidget* anchor);
};

// Lightweight ThemeBinding adapter shared by the 4 standalone calendar selectors.
class CalendarSelectorThemeAdapter final : public IThemeStyleAdapter {
public:
    using ApplyCallback = std::function<void(const CalendarAppearance&)>;

    CalendarSelectorThemeAdapter(QWidget* owner,
                                 CalendarAppearance* appearance,
                                 ApplyCallback applyVisual);
    ~CalendarSelectorThemeAdapter() override;

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    ThemeBinding* mutableThemeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;

    void setUserAppearance(const CalendarAppearance& style);
    void applyHostedAppearance(const CalendarAppearance& style,
                               QWidget* hostAnchor,
                               ThemeContext* hostContext);
    void resetThemeOverrides();
    void handleParentChange();

    ThemeWidgetDefaults captureThemeDefaults() const override;
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target,
                                          const StyleDiffV2& diff,
                                          const StyleApplyOptions& options,
                                          QString* errorOut) override;

private:
    void recordSelectorOverrides(const CalendarAppearance& style, WidgetStyleData& overrides) const;
    bool updateAppearance(const ResolvedStyleV2& target, const StyleDiffV2& diff, bool forceFullSync);

    bool m_hosted = false;
    QPointer<QWidget> m_owner;
    CalendarAppearance* m_appearance = nullptr;
    ApplyCallback m_applyVisual;
    ThemeBinding* m_themeBinding = nullptr;
    ResolvedStyleV2 m_resolvedStyle;
};

} // namespace animatedwidgets
