#include "animatedwidgets/style/calendarstyles.h"

namespace animatedwidgets {

CalendarStyle::CalendarStyle(const QString& role)
    : PopupStyleBase<CalendarStyle>(staticWidgetType(), role)
{
}

QString CalendarStyle::staticWidgetType() {
    return QStringLiteral("Calendar");
}

CalendarStyle& CalendarStyle::setTextColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::textColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setTextColor(const QColor& color) && {
    setTextColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setTextColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::textColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setAdjacentMonthTextColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::adjacentMonthTextColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setAdjacentMonthTextColor(const QColor& color) && {
    setAdjacentMonthTextColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setAdjacentMonthTextColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::adjacentMonthTextColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setAdjacentMonthTextColor(InheritTag) && {
    setAdjacentMonthTextColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setWeekdayBackgroundColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::weekdayBackgroundColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setWeekdayBackgroundColor(const QColor& color) && {
    setWeekdayBackgroundColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setWeekdayBackgroundColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::weekdayBackgroundColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setWeekdayBackgroundColor(InheritTag) && {
    setWeekdayBackgroundColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setWeekdayTextColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::weekdayTextColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setWeekdayTextColor(const QColor& color) && {
    setWeekdayTextColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setWeekdayTextColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::weekdayTextColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setWeekdayTextColor(InheritTag) && {
    setWeekdayTextColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setRangeBackgroundColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::rangeBackgroundColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setRangeBackgroundColor(const QColor& color) && {
    setRangeBackgroundColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setRangeBackgroundColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::rangeBackgroundColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setRangeBackgroundColor(InheritTag) && {
    setRangeBackgroundColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setTodayBorderColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::todayBorderColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setTodayBorderColor(const QColor& color) && {
    setTodayBorderColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setTodayBorderColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::todayBorderColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setTodayBorderColor(InheritTag) && {
    setTodayBorderColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setTodayBorderWidth(int width) & {
    storage().setProperty(StylePropertyNames::todayBorderWidth(), width);
    return *this;
}

CalendarStyle&& CalendarStyle::setTodayBorderWidth(int width) && {
    setTodayBorderWidth(width);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setTodayBorderWidth(InheritTag) & {
    storage().clearProperty(StylePropertyNames::todayBorderWidth());
    return *this;
}

CalendarStyle&& CalendarStyle::setTodayBorderWidth(InheritTag) && {
    setTodayBorderWidth(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setDateCornerRadius(int radius) & {
    storage().setProperty(StylePropertyNames::dateCornerRadius(), radius);
    return *this;
}

CalendarStyle&& CalendarStyle::setDateCornerRadius(int radius) && {
    setDateCornerRadius(radius);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setDateCornerRadius(InheritTag) & {
    storage().clearProperty(StylePropertyNames::dateCornerRadius());
    return *this;
}

CalendarStyle&& CalendarStyle::setDateCornerRadius(InheritTag) && {
    setDateCornerRadius(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setNavigationColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::navigationColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setNavigationColor(const QColor& color) && {
    setNavigationColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setNavigationColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::navigationColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setNavigationColor(InheritTag) && {
    setNavigationColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setNavigationHoverColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::navigationHoverColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setNavigationHoverColor(const QColor& color) && {
    setNavigationHoverColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setNavigationHoverColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::navigationHoverColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setNavigationHoverColor(InheritTag) && {
    setNavigationHoverColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setActionBackgroundColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::actionBackgroundColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setActionBackgroundColor(const QColor& color) && {
    setActionBackgroundColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setActionBackgroundColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::actionBackgroundColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setActionBackgroundColor(InheritTag) && {
    setActionBackgroundColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setActionTextColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::actionTextColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setActionTextColor(const QColor& color) && {
    setActionTextColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setActionTextColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::actionTextColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setActionTextColor(InheritTag) && {
    setActionTextColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setSeparatorColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::separatorColor(), color);
    return *this;
}

CalendarStyle&& CalendarStyle::setSeparatorColor(const QColor& color) && {
    setSeparatorColor(color);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setSeparatorColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::separatorColor());
    return *this;
}

CalendarStyle&& CalendarStyle::setSeparatorColor(InheritTag) && {
    setSeparatorColor(Inherit);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::iconHint(), enabled);
    return *this;
}

CalendarStyle&& CalendarStyle::setIconHint(bool enabled) && {
    setIconHint(enabled);
    return std::move(*this);
}

CalendarStyle& CalendarStyle::setIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::iconHint());
    return *this;
}

CalendarStyle&& CalendarStyle::setIconHint(InheritTag) && {
    setIconHint(Inherit);
    return std::move(*this);
}

} // namespace animatedwidgets
