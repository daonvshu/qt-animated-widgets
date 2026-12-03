#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/calendars/calendarstyle.h"

#include <QScopedPointer>
#include <QWidget>
#include <QBoxLayout>
#include <QLabel>
#include <QButtonGroup>

namespace animatedwidgets {

/**
 * @brief Year selection widget.
 */
class CalendarYearSelector : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int selectedYear READ selectedYear WRITE setCurrentSelectedYear)

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarStyle calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarStyle& style);

    explicit CalendarYearSelector(QWidget* parent = nullptr);
    ~CalendarYearSelector() override;

    /** @brief Returns the selected year. */
    int selectedYear() const;
    void setCurrentSelectedYear(int year);

signals:
    void selectedYearChanged(int year);

private:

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
