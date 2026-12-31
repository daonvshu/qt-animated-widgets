#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopedPointer>
#include <QWidget>

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

/**
 * @brief Year selection widget.
 */
class CalendarYearSelector : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(int selectedYear READ selectedYear WRITE setCurrentSelectedYear)

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarAppearance calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarAppearance& style);

    QString styleRole() const;
    void setStyleRole(const QString& role);
    ThemeContext* themeContext() const;
    void setThemeContext(ThemeContext* context);
    const ThemeBinding* themeBinding() const;
    const ResolvedStyleV2& resolvedStyle() const;
    void resetThemeOverrides();

    explicit CalendarYearSelector(QWidget* parent = nullptr);
    ~CalendarYearSelector() override;

    /** @brief Returns the selected year. */
    int selectedYear() const;
    void setCurrentSelectedYear(int year);

signals:
    void selectedYearChanged(int year);

protected:
    bool event(QEvent* event) override;

private:
    void applyVisualAppearance(const CalendarAppearance& style);
    QWidget* createTitle();
    QWidget* createYearSelector();

    void reloadYears() const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CalendarYearSelector = animatedwidgets::CalendarYearSelector;
#endif
