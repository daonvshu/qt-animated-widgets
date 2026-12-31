#pragma once

#include "animatedwidgets/calendars/calendarappearance.h"

#include "animatedwidgets/popups/basepopupdlg.h"
#include <QScopedPointer>
#include <QDateTime>

#include <functional>

namespace animatedwidgets {

class CalendarDateTimeSelectPopup : public BasePopupDlg {
    Q_OBJECT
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

    /** @brief Returns the configured time-list scrollbar appearance. */
    ScrollBarAppearance scrollBarStyle() const;
    /** @brief Sets the scrollbar appearance of the time selector. */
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

    explicit CalendarDateTimeSelectPopup(QWidget* parent = nullptr);
    ~CalendarDateTimeSelectPopup() override;

    void setSelectedDatetime(const QDateTime& datetime) const;

    void setDateFormat(const QString& format);

    void setTimeFormat(const QString& format);
    /** @brief Sets a formatter for the selected date/time summary label. */
    void setDateTimeLabelFormatter(const std::function<QString(const QDateTime&)>& formatter);

signals:
    void datetimeSelected(const QDateTime& datetime);

protected:
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void onThemeContextChanged(ThemeContext* context) override;
    void onThemeAnchorChanged(QWidget* anchor) override;
    void onThemeOverridesReset() override;
    void initLayoutOption(ShadowSurfaceLayoutOption& option) const override;
    void initPaintOption(ShadowSurfacePaintOption& option) const override;
    SurfaceFillPainter::Cache* surfaceFillCache() const override;

private:
    void applyPopupAppearance(const CalendarAppearance& style, bool syncShadow = true);
    void showYearSelector();
    void showMonthSelector();
    void updateDateTimeLabel() const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
