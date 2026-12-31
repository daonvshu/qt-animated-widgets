#pragma once

#include "animatedwidgets/namespacealias.h"

#include "animatedwidgets/calendars/calendarappearance.h"
#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopedPointer>
#include <QWidget>
#include <QTime>

#include <functional>

namespace animatedwidgets {

class ThemeBinding;
class ThemeContext;

/**
 * @brief Time selection widget.
 */
class CalendarTimeSelector : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)
    Q_PROPERTY(QTime time READ currentTime WRITE setCurrentTime NOTIFY timeChanged)
    Q_PROPERTY(QString timeFormat READ displayTimeFormat WRITE setTimeFormat)

    Q_PROPERTY(QString scrollBarHandleNormal READ scrollBarHandleNormal WRITE setScrollBarHandleNormal)
    Q_PROPERTY(QString scrollBarHandleHover READ scrollBarHandleHover WRITE setScrollBarHandleHover)
    Q_PROPERTY(QString scrollBarHandlePressed READ scrollBarHandlePressed WRITE setScrollBarHandlePressed)
    Q_PROPERTY(QString scrollBarHandleDisabled READ scrollBarHandleDisabled WRITE setScrollBarHandleDisabled)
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

    /** @brief Returns the configured time-list scrollbar appearance. */
    ScrollBarAppearance scrollBarStyle() const;
    /** @brief Sets the scrollbar appearance of the hour, minute and second lists. */
    void setScrollBarStyle(const ScrollBarAppearance& style);

    QString scrollBarHandleNormal() const;
    void setScrollBarHandleNormal(const QString& value);
    void setScrollBarHandleNormal(const QColor& value);
    QString scrollBarHandleHover() const;
    void setScrollBarHandleHover(const QString& value);
    void setScrollBarHandleHover(const QColor& value);
    QString scrollBarHandlePressed() const;
    void setScrollBarHandlePressed(const QString& value);
    void setScrollBarHandlePressed(const QColor& value);
    QString scrollBarHandleDisabled() const;
    void setScrollBarHandleDisabled(const QString& value);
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

    explicit CalendarTimeSelector(QWidget* parent = nullptr);
    ~CalendarTimeSelector() override;

    /** @brief Returns the currently selected time. */
    QTime currentTime() const;
    void setCurrentTime(const QTime& time);

    void setTimeFormat(const QString& format);
    /** @brief Sets the formatter used for the selected time title. */
    void setTimeLabelFormatter(const std::function<QString(const QTime&)>& formatter);
    /** @brief Returns the display format used by the time selector. */
    QString displayTimeFormat() const;

signals:
    void timeChanged(const QTime& time);

protected:
    bool event(QEvent* event) override;

private:
    void applyVisualAppearance(const CalendarAppearance& style);
    QWidget* createTitle();
    QWidget* createTimeSelector();

    void updateTimeLabel() const;
    void applyScrollBarStyle();

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CalendarTimeSelector = animatedwidgets::CalendarTimeSelector;
#endif
