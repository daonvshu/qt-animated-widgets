#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/calendars/calendarstyle.h"

#include <QScopedPointer>
#include <QWidget>
#include <QLabel>
#include <QBoxLayout>

namespace animatedwidgets {

/**
 * @brief Month selection widget.
 */
class CalendarMonthSelector : public QWidget {
    Q_OBJECT

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarStyle calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarStyle& style);

    explicit CalendarMonthSelector(QWidget* parent = nullptr);
    ~CalendarMonthSelector() override;

    /** @brief Returns the displayed year. */
    int displayedYear() const;
    /** @brief Returns the selected month. */
    int selectedMonth() const;
    void setCurrentSelectedMonth(int year, int month);

signals:
    void selectedMonthChanged(int month);

private:

    QWidget* createTitle();
    QWidget* createMonthSelector();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CalendarMonthSelector = animatedwidgets::CalendarMonthSelector;
#endif
