#pragma once

#include "animatedwidgets/calendars/calendarappearance.h"

#include "animatedwidgets/popups/basepopupdlg.h"
#include <QScopedPointer>
#include <QDate>

namespace animatedwidgets {

class CalendarDateSelectPopup : public BasePopupDlg {
    Q_OBJECT

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarAppearance calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarAppearance& style);

    explicit CalendarDateSelectPopup(QWidget* parent = nullptr);
    ~CalendarDateSelectPopup() override;

    void setSelectedDate(const QDate& date) const;

signals:
    void dateSelected(const QDate& date);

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
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
