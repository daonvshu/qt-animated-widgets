#include "animatedwidgets/style/themepresets.h"

#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/calendarstyles.h"
#include "animatedwidgets/style/containerstyles.h"
#include "animatedwidgets/style/popupstyles.h"
#include "animatedwidgets/style/progressbarstyles.h"
#include "animatedwidgets/style/shadowstyle.h"

namespace animatedwidgets {

Theme ThemePresets::light() {
    Theme theme = Theme::create(QStringLiteral("Light"));
    theme.setColorScheme(ColorScheme::Light)
        .setBackgroundColor(QColor(0xf8fafc))
        .setSurfaceColor(QColor(0xffffff))
        .setAccentColor(QColor(0x2563eb))
        .setTextColor(QColor(0x0f172a))
        .setBorderColor(QColor(0xcbd5e1))
        .setSuccessColor(QColor(0x16a34a))
        .setWarningColor(QColor(0xd97706))
        .setErrorColor(QColor(0xdc2626))
        .setCornerRadius(6)
        .setBorderWidth(1.0)
        .setAnimationDuration(300)
        .setEasingCurve(QEasingCurve::OutCubic)
        .setHoverIntensity(0.08)
        .setPressedIntensity(0.16)
        .setCheckedIntensity(0.12)
        .setDisabledOpacity(0.45);
    theme.disabled().setTextColor(QColor(0x94a3b8));
    theme.add(FilledButtonStyle().setTextColor(Qt::white));
    theme.add(ProgressBarStyle().setInsideTextColor(Qt::white));
    theme.add(ShadowWidgetStyle().add(ShadowStyle().setColor(QColor(15, 23, 42, 42)).setBlurRadius(14)));
    return theme;
}

Theme ThemePresets::dark() {
    Theme theme = Theme::create(QStringLiteral("Dark"), light());
    theme.setColorScheme(ColorScheme::Dark)
        .setBackgroundColor(QColor(0x0f172a))
        .setSurfaceColor(QColor(0x1e293b))
        .setAccentColor(QColor(0x60a5fa))
        .setTextColor(QColor(0xf1f5f9))
        .setBorderColor(QColor(0x475569))
        .setSuccessColor(QColor(0x4ade80))
        .setWarningColor(QColor(0xfbbf24))
        .setErrorColor(QColor(0xf87171))
        .setHoverIntensity(-0.08)
        .setPressedIntensity(-0.16)
        .setCheckedIntensity(-0.12);
    theme.disabled().setTextColor(QColor(0x94a3b8));
    const QColor onAccent(0x0f172a);
    theme.add(FilledButtonStyle().setTextColor(onAccent));
    theme.add(ProgressBarStyle().setInsideTextColor(onAccent));
    theme.add(ShadowWidgetStyle().add(ShadowStyle().setColor(QColor(2, 6, 23, 128)).setBlurRadius(18)));

    PopupMenuStyle menu;
    menu.hover().setBackgroundColor(QColor(0x334155));
    menu.selected().setBackgroundColor(QColor(0x172f4d));
    theme.add(menu);

    CalendarStyle calendar;
    calendar.setWeekdayBackgroundColor(QColor(0x1e293b))
        .setWeekdayTextColor(QColor(0xcbd5e1))
        .setRangeBackgroundColor(QColor(0x334155))
        .setActionTextColor(onAccent);
    calendar.hover().setBackgroundColor(QColor(0x334155));
    calendar.selected().setTextColor(onAccent);
    theme.add(calendar);
    return theme;
}

} // namespace animatedwidgets
