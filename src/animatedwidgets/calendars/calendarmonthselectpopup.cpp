#include "animatedwidgets/calendars/calendarmonthselectpopup.h"

#include "animatedwidgets/calendars/calendarmonthselector.h"
#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QBoxLayout>
#include <QDateTime>
#include <QPointer>
#include <QTimer>

namespace animatedwidgets {

struct CalendarMonthSelectPopup::Private {
    CalendarAppearance m_calendarStyle;
    SurfaceFillPainter::Cache m_fillCache;
    QPointer<CalendarMonthSelector> monthSelector;
};

CalendarMonthSelectPopup::CalendarMonthSelectPopup(QWidget* parent)
    : BasePopupDlg(parent, true)
    , d(new Private)
{
    setObjectName(QStringLiteral("CalendarMonthSelectPopup"));

    auto vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->setSpacing(0);

    d->monthSelector = new CalendarMonthSelector(this);
    connect(d->monthSelector, &CalendarMonthSelector::selectedMonthChanged, this, [this](int month) {
        QTimer::singleShot(1, this, &BasePopupDlg::close);
        emit monthSelected(month);
    });
    vLayout->addWidget(d->monthSelector);

    resizeContent(280, 41 + 272);
    showArrow(true);
    applyPopupAppearance(d->m_calendarStyle);
    initThemeBinding();
}

CalendarMonthSelectPopup::~CalendarMonthSelectPopup() = default;

void CalendarMonthSelectPopup::setCurrentDate(const QDate& date) const {
    if (d->monthSelector)
        d->monthSelector->setCurrentSelectedMonth(date.year(), date.month());
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarMonthSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarMonthSelectPopup::setCalendarStyle(const CalendarAppearance& style) {
    d->m_calendarStyle = style;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        CalendarThemeBridge::setPopupOverrides(*binding, style);
        return;
    }
    applyPopupAppearance(d->m_calendarStyle);
}

WidgetThemeSpec CalendarMonthSelectPopup::buildSurfaceWidgetSpec() const {
    return CalendarThemeBridge::buildPopupSpec();
}

void CalendarMonthSelectPopup::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    CalendarThemeBridge::captureDefaults(d->m_calendarStyle, true, defaults);
}

void CalendarMonthSelectPopup::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                                 bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (CalendarThemeBridge::applyResolvedStyle(target, diff, forceFullSync, true, d->m_calendarStyle, geometryChanged)
        || forceFullSync) {
        applyPopupAppearance(d->m_calendarStyle, false);
        visualChanged = true;
    }
}

void CalendarMonthSelectPopup::onThemeContextChanged(ThemeContext* context) {
    BasePopupDlg::onThemeContextChanged(context);
    if (d->monthSelector)
        d->monthSelector->setThemeContext(context);
}

void CalendarMonthSelectPopup::onThemeAnchorChanged(QWidget* anchor) {
    BasePopupDlg::onThemeAnchorChanged(anchor);
    if (d->monthSelector) {
        if (ThemeBinding* binding = ThemeBinding::find(d->monthSelector))
            binding->setAnchorWidget(anchor ? anchor : this);
    }
}

void CalendarMonthSelectPopup::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    BasePopupDlg::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Popup;
    option.borderWidth = qMax(0, d->m_calendarStyle.popupBorderWidth);
    option.borderVisible = d->m_calendarStyle.popupBorderVisible;
    option.cornerRadius = qMax(0, d->m_calendarStyle.popupCornerRadius);
}

void CalendarMonthSelectPopup::initPaintOption(ShadowSurfacePaintOption& option) const {
    BasePopupDlg::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_calendarStyle.popupBackground.isValid()
        ? SurfaceFill::solid(d->m_calendarStyle.popupBackground)
        : SurfaceFill::none();
    option.surface.border = d->m_calendarStyle.popupBorder;
    option.surface.drawBorder = d->m_calendarStyle.popupBorderVisible && d->m_calendarStyle.popupBorderWidth > 0;
}

SurfaceFillPainter::Cache* CalendarMonthSelectPopup::surfaceFillCache() const {
    return &d->m_fillCache;
}

void CalendarMonthSelectPopup::applyPopupAppearance(const CalendarAppearance& style, bool syncShadow) {
    setSuppressShadowOverrideRecording(true);
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    arrowFilledColor = style.popupBackground;
    if (syncShadow) {
        setShadowColor(style.shadowColor);
        setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    }
    setSuppressShadowOverrideRecording(false);
    showArrow(style.arrowVisible);
    d->m_fillCache.clear();

    ThemeContext* explicitCtx = themeBinding() ? themeBinding()->explicitContext() : nullptr;
    QWidget* effectiveAnchor = anchorWidget() ? anchorWidget() : this;
    CalendarThemeBridge::configureHostedSelector(d->monthSelector, style, effectiveAnchor, explicitCtx);
    CalendarStyleUtils::applyChildren(this, style, effectiveAnchor);
    update();
}

} // namespace animatedwidgets
