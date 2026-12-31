#pragma once

#include "animatedwidgets/calendars/calendarappearance.h"

#include "animatedwidgets/popups/basepopupdlg.h"
#include <QScopedPointer>

namespace animatedwidgets {

class CalendarYearSelectPopup : public BasePopupDlg {
    Q_OBJECT

public:
    /** @brief Returns the current calendar appearance configuration. */
    CalendarAppearance calendarStyle() const;
    /** @brief Applies an appearance configuration to this control and its calendar children. */
    void setCalendarStyle(const CalendarAppearance& style);

    explicit CalendarYearSelectPopup(QWidget* parent = nullptr);
    ~CalendarYearSelectPopup() override;

    void setCurrentYear(int year) const;

signals:
    void yearSelected(int year);

protected:
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const override;
    void applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                           bool forceFullSync, bool& geometryChanged, bool& visualChanged) override;
    void onThemeContextChanged(ThemeContext* context) override;
    void onThemeAnchorChanged(QWidget* anchor) override;
    void initLayoutOption(ShadowSurfaceLayoutOption& option) const override;
    void initPaintOption(ShadowSurfacePaintOption& option) const override;
    SurfaceFillPainter::Cache* surfaceFillCache() const override;

private:
    void applyPopupAppearance(const CalendarAppearance& style, bool syncShadow = true);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
