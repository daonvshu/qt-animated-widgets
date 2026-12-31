#pragma once

#include "animatedwidgets/style/popupstyles.h"

namespace animatedwidgets {

class CalendarStyle : public PopupStyleBase<CalendarStyle> {
public:
    explicit CalendarStyle(const QString& role = {});
    static QString staticWidgetType();

    CalendarStyle& setTextColor(const QColor& color) &;
    CalendarStyle&& setTextColor(const QColor& color) &&;
    CalendarStyle& setTextColor(InheritTag) &;
    CalendarStyle&& setTextColor(InheritTag) &&;

    CalendarStyle& setAdjacentMonthTextColor(const QColor& color) &;
    CalendarStyle&& setAdjacentMonthTextColor(const QColor& color) &&;
    CalendarStyle& setAdjacentMonthTextColor(InheritTag) &;
    CalendarStyle&& setAdjacentMonthTextColor(InheritTag) &&;

    CalendarStyle& setWeekdayBackgroundColor(const QColor& color) &;
    CalendarStyle&& setWeekdayBackgroundColor(const QColor& color) &&;
    CalendarStyle& setWeekdayBackgroundColor(InheritTag) &;
    CalendarStyle&& setWeekdayBackgroundColor(InheritTag) &&;

    CalendarStyle& setWeekdayTextColor(const QColor& color) &;
    CalendarStyle&& setWeekdayTextColor(const QColor& color) &&;
    CalendarStyle& setWeekdayTextColor(InheritTag) &;
    CalendarStyle&& setWeekdayTextColor(InheritTag) &&;

    CalendarStyle& setRangeBackgroundColor(const QColor& color) &;
    CalendarStyle&& setRangeBackgroundColor(const QColor& color) &&;
    CalendarStyle& setRangeBackgroundColor(InheritTag) &;
    CalendarStyle&& setRangeBackgroundColor(InheritTag) &&;

    CalendarStyle& setTodayBorderColor(const QColor& color) &;
    CalendarStyle&& setTodayBorderColor(const QColor& color) &&;
    CalendarStyle& setTodayBorderColor(InheritTag) &;
    CalendarStyle&& setTodayBorderColor(InheritTag) &&;

    CalendarStyle& setTodayBorderWidth(int width) &;
    CalendarStyle&& setTodayBorderWidth(int width) &&;
    CalendarStyle& setTodayBorderWidth(InheritTag) &;
    CalendarStyle&& setTodayBorderWidth(InheritTag) &&;

    CalendarStyle& setDateCornerRadius(int radius) &;
    CalendarStyle&& setDateCornerRadius(int radius) &&;
    CalendarStyle& setDateCornerRadius(InheritTag) &;
    CalendarStyle&& setDateCornerRadius(InheritTag) &&;

    CalendarStyle& setNavigationColor(const QColor& color) &;
    CalendarStyle&& setNavigationColor(const QColor& color) &&;
    CalendarStyle& setNavigationColor(InheritTag) &;
    CalendarStyle&& setNavigationColor(InheritTag) &&;

    CalendarStyle& setNavigationHoverColor(const QColor& color) &;
    CalendarStyle&& setNavigationHoverColor(const QColor& color) &&;
    CalendarStyle& setNavigationHoverColor(InheritTag) &;
    CalendarStyle&& setNavigationHoverColor(InheritTag) &&;

    CalendarStyle& setActionBackgroundColor(const QColor& color) &;
    CalendarStyle&& setActionBackgroundColor(const QColor& color) &&;
    CalendarStyle& setActionBackgroundColor(InheritTag) &;
    CalendarStyle&& setActionBackgroundColor(InheritTag) &&;

    CalendarStyle& setActionTextColor(const QColor& color) &;
    CalendarStyle&& setActionTextColor(const QColor& color) &&;
    CalendarStyle& setActionTextColor(InheritTag) &;
    CalendarStyle&& setActionTextColor(InheritTag) &&;

    CalendarStyle& setSeparatorColor(const QColor& color) &;
    CalendarStyle&& setSeparatorColor(const QColor& color) &&;
    CalendarStyle& setSeparatorColor(InheritTag) &;
    CalendarStyle&& setSeparatorColor(InheritTag) &&;

    CalendarStyle& setIconHint(bool enabled) &;
    CalendarStyle&& setIconHint(bool enabled) &&;
    CalendarStyle& setIconHint(InheritTag) &;
    CalendarStyle&& setIconHint(InheritTag) &&;
};

} // namespace animatedwidgets
