#pragma once

#include "animatedwidgets/calendars/calendarstyle.h"

#include "animatedwidgets/popups/basepopupdlg.h"
#include <QDateTime>
#include <QSharedPointer>
#include <QLabel>

#include <functional>

namespace animatedwidgets {

class CalendarDateTimeSelectPopup : public BasePopupDlg {
    Q_OBJECT
    Q_PROPERTY(QColor scrollBarHandleNormal READ scrollBarHandleNormal WRITE setScrollBarHandleNormal)
    Q_PROPERTY(QColor scrollBarHandleHover READ scrollBarHandleHover WRITE setScrollBarHandleHover)
    Q_PROPERTY(QColor scrollBarHandlePressed READ scrollBarHandlePressed WRITE setScrollBarHandlePressed)
    Q_PROPERTY(QColor scrollBarHandleDisabled READ scrollBarHandleDisabled WRITE setScrollBarHandleDisabled)
    Q_PROPERTY(int scrollBarExtent READ scrollBarExtent WRITE setScrollBarExtent)
    Q_PROPERTY(int scrollBarHandleThickness READ scrollBarHandleThickness WRITE setScrollBarHandleThickness)
    Q_PROPERTY(int scrollBarMinimumHandleLength READ scrollBarMinimumHandleLength WRITE setScrollBarMinimumHandleLength)
    Q_PROPERTY(int scrollBarCornerRadius READ scrollBarCornerRadius WRITE setScrollBarCornerRadius)
    Q_PROPERTY(int scrollBarEndInset READ scrollBarEndInset WRITE setScrollBarEndInset)
    Q_PROPERTY(int scrollBarAnimationDuration READ scrollBarAnimationDuration WRITE setScrollBarAnimationDuration)
    Q_PROPERTY(bool scrollBarAutoHideEnabled READ scrollBarAutoHideEnabled WRITE setScrollBarAutoHideEnabled)
    Q_PROPERTY(int scrollBarAutoHideDelay READ scrollBarAutoHideDelay WRITE setScrollBarAutoHideDelay)
    Q_PROPERTY(int scrollBarAutoHideAnimationDuration READ scrollBarAutoHideAnimationDuration WRITE setScrollBarAutoHideAnimationDuration)
    Q_PROPERTY(double scrollBarIdleOpacity READ scrollBarIdleOpacity WRITE setScrollBarIdleOpacity)

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarStyle calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarStyle& style);

    /** @brief Returns the configured time-list scrollbar appearance. */
    ScrollBarStyle scrollBarStyle() const;
    /** @brief Sets the scrollbar appearance of the time selector. */
    void setScrollBarStyle(const ScrollBarStyle& style);

    QColor scrollBarHandleNormal() const;
    void setScrollBarHandleNormal(const QColor& value);
    QColor scrollBarHandleHover() const;
    void setScrollBarHandleHover(const QColor& value);
    QColor scrollBarHandlePressed() const;
    void setScrollBarHandlePressed(const QColor& value);
    QColor scrollBarHandleDisabled() const;
    void setScrollBarHandleDisabled(const QColor& value);

    int scrollBarExtent() const;
    void setScrollBarExtent(int value);
    int scrollBarHandleThickness() const;
    void setScrollBarHandleThickness(int value);
    int scrollBarMinimumHandleLength() const;
    void setScrollBarMinimumHandleLength(int value);
    int scrollBarCornerRadius() const;
    void setScrollBarCornerRadius(int value);
    int scrollBarEndInset() const;
    void setScrollBarEndInset(int value);

    int scrollBarAnimationDuration() const;
    void setScrollBarAnimationDuration(int value);

    bool scrollBarAutoHideEnabled() const;
    void setScrollBarAutoHideEnabled(bool value);
    int scrollBarAutoHideDelay() const;
    void setScrollBarAutoHideDelay(int value);
    int scrollBarAutoHideAnimationDuration() const;
    void setScrollBarAutoHideAnimationDuration(int value);
    double scrollBarIdleOpacity() const;
    void setScrollBarIdleOpacity(double value);

    explicit CalendarDateTimeSelectPopup(QWidget* parent = nullptr);

    void setSelectedDatetime(const QDateTime& datetime) const;

    void setDateFormat(const QString& format);

    void setTimeFormat(const QString& format);
    /** @brief Sets a formatter for the selected date/time summary label. */
    void setDateTimeLabelFormatter(const std::function<QString(const QDateTime&)>& formatter);

signals:
    void datetimeSelected(const QDateTime& datetime);

private:
    CalendarStyle m_calendarStyle;

    QSharedPointer<struct CalendarSectionData> sectionData;
    class CalendarDateSelector* dateSelector = nullptr;
    class CalendarTimeSelector* timeSelector = nullptr;
    QLabel* dateTimeLabel = nullptr;

    QString dateFormat = QStringLiteral("yyyy-MM-dd");
    QString timeFormat = QStringLiteral("HH:mm:ss");
    std::function<QString(const QDateTime&)> m_dateTimeLabelFormatter;

private:
    void showYearSelector();
    void showMonthSelector();
    void updateDateTimeLabel() const;
};

} // namespace animatedwidgets
