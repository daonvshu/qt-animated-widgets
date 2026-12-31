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
 * @brief Month selection widget.
 */
class CalendarMonthSelector : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)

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

    explicit CalendarMonthSelector(QWidget* parent = nullptr);
    ~CalendarMonthSelector() override;

    /** @brief Returns the displayed year. */
    int displayedYear() const;
    /** @brief Returns the selected month. */
    int selectedMonth() const;
    void setCurrentSelectedMonth(int year, int month);

signals:
    void selectedMonthChanged(int month);

protected:
    bool event(QEvent* event) override;

private:
    void applyVisualAppearance(const CalendarAppearance& style);
    QWidget* createTitle();
    QWidget* createMonthSelector();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CalendarMonthSelector = animatedwidgets::CalendarMonthSelector;
#endif
