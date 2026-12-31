#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopedPointer>
#include <QWidget>
#include <QDate>
#include <QSharedPointer>

#include <functional>

#include "animatedwidgets/calendars/calendarsectiondata.h"

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

/**
 * @brief Date selection widget.
 */
class CalendarDateSelector : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(QDate selectedDate READ selectedDate WRITE setSelectedDate)
    Q_PROPERTY(QDate displayDate READ currentDisplayDate WRITE setCurrentDisplayDate NOTIFY currentDisplayDateChanged)
    Q_PROPERTY(bool rangeMode READ rangeMode WRITE setRangeMode)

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

    explicit CalendarDateSelector(QWidget* parent = nullptr);
    ~CalendarDateSelector() override;

    void setSectionData(const QSharedPointer<CalendarSectionData>& data);

    /** @brief Sets the seven weekday header labels in Monday-first order. */
    void setWeekdayLabels(const QStringList& labels);
    /** @brief Returns the current weekday header labels. */
    QStringList weekdayLabels() const;
    /** @brief Sets the displayed year title formatter. */
    void setYearLabelFormatter(const std::function<QString(const QDate&)>& formatter);
    /** @brief Sets the displayed month title formatter. */
    void setMonthLabelFormatter(const std::function<QString(const QDate&)>& formatter);

    /** @brief Returns the selected date. */
    QDate selectedDate() const;
    /** @brief Sets the selected date without activating it. */
    void setSelectedDate(const QDate& date);

    /** @brief Returns whether range selection is enabled. */
    bool rangeMode() const;
    /** @brief Enables single-date or range selection. */
    void setRangeMode(bool enabled);
    /** @brief Sets an ordered date range, or clears it when both dates are invalid. */
    void setSelectedRange(const QDate& from, const QDate& to);
    /** @brief Repaints shared selection changes without rebuilding the month. */
    void refreshSelection();

    /**
     * @brief Sets the displayed month.
     * @param date
     */
    void setCurrentDisplayDate(const QDate& date);

    /**
     * @brief Returns the displayed month.
     * @return
     */
    QDate currentDisplayDate() const;

    /**
     * @brief Returns the year label's bottom-left screen position.
     * @return
     */
    QPoint yearGlobalPos() const;
    const QWidget* yearTarget() const;

    /**
     * @brief Returns the month label's bottom-left screen position.
     * @return
     */
    QPoint monthGlobalPos() const;
    const QWidget* monthTarget() const;

signals:
    void dateSelected(const QDate& date);
    void dateRangeSelected(const QDate& from, const QDate& to);
    void currentDisplayDateChanged(const QDate& date);
    void yearClicked();
    void monthClicked(int curYear);

protected:
    bool event(QEvent* event) override;

private:
    void applyVisualAppearance(const CalendarAppearance& style);
    QWidget* createTitle();
    QWidget* createDateSelector();
    void testCurrentSelected(QDate dateFromItem);
    void updateCurrentDate() const;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CalendarDateSelector = animatedwidgets::CalendarDateSelector;
#endif
