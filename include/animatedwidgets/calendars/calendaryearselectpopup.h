#pragma once

#include "animatedwidgets/calendars/calendarstyle.h"

#include "animatedwidgets/popups/basepopupdlg.h"
#include <QScopedPointer>
#include <QDateTime>

namespace animatedwidgets {

class CalendarYearSelectPopup : public BasePopupDlg {
    Q_OBJECT

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarStyle calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarStyle& style);

    explicit CalendarYearSelectPopup(QWidget* parent = nullptr);
    ~CalendarYearSelectPopup() override;

    void setCurrentYear(int year) const;

signals:
    void yearSelected(int year);

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
