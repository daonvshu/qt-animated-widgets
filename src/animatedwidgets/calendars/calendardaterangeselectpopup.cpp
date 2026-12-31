#include "animatedwidgets/calendars/calendardaterangeselectpopup.h"

#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"
#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QBoxLayout>
#include <QPointer>
#include <QSharedPointer>

namespace animatedwidgets {

struct CalendarDateRangeSelectPopup::Private {
    CalendarAppearance m_calendarStyle;
    SurfaceFillPainter::Cache m_fillCache;
    QSharedPointer<struct CalendarSectionData> sectionData;
    QPointer<CalendarDateSelector> dateLeftSelector;
    QPointer<CalendarDateSelector> dateRightSelector;
    bool m_hasUserAppearance = false;
};

CalendarDateRangeSelectPopup::CalendarDateRangeSelectPopup(QWidget* parent)
    : BasePopupDlg(parent, true)
    , d(new Private)
{
    d->sectionData = QSharedPointer<CalendarSectionData>::create();
    d->sectionData->rangeModeEnabled = true;

    setObjectName(QStringLiteral("CalendarDateRangeSelectPopup"));

    auto hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(0, 0, 0, 0);
    hLayout->setSpacing(0);

    d->dateLeftSelector = new CalendarDateSelector(this);
    d->dateLeftSelector->setSectionData(d->sectionData);
    d->dateLeftSelector->setCurrentDisplayDate(QDate::currentDate());
    connect(d->dateLeftSelector, &CalendarDateSelector::dateRangeSelected, this, &CalendarDateRangeSelectPopup::selectorRangeChanged);
    connect(d->dateLeftSelector, &CalendarDateSelector::currentDisplayDateChanged, this, &CalendarDateRangeSelectPopup::selectorDisplayDateChanged);
    connect(d->dateLeftSelector, &CalendarDateSelector::yearClicked, this, &CalendarDateRangeSelectPopup::showYearSelector);
    connect(d->dateLeftSelector, &CalendarDateSelector::monthClicked, this, &CalendarDateRangeSelectPopup::showMonthSelector);
    hLayout->addWidget(d->dateLeftSelector);

    d->dateRightSelector = new CalendarDateSelector(this);
    d->dateRightSelector->setSectionData(d->sectionData);
    d->dateRightSelector->setCurrentDisplayDate(QDate::currentDate().addMonths(1));
    connect(d->dateRightSelector, &CalendarDateSelector::dateRangeSelected, this, &CalendarDateRangeSelectPopup::selectorRangeChanged);
    connect(d->dateRightSelector, &CalendarDateSelector::currentDisplayDateChanged, this, &CalendarDateRangeSelectPopup::selectorDisplayDateChanged);
    connect(d->dateRightSelector, &CalendarDateSelector::yearClicked, this, &CalendarDateRangeSelectPopup::showYearSelector);
    connect(d->dateRightSelector, &CalendarDateSelector::monthClicked, this, &CalendarDateRangeSelectPopup::showMonthSelector);
    hLayout->addWidget(d->dateRightSelector);

    resizeContent(280 * 2, 40 + 1 + 226);
    showArrow(true);
    applyPopupAppearance(d->m_calendarStyle);
    initThemeBinding();
}

CalendarDateRangeSelectPopup::~CalendarDateRangeSelectPopup() = default;

void CalendarDateRangeSelectPopup::setCurrentRange(const QDate& start, const QDate& end) const {
    if (!start.isValid() || !end.isValid() || start > end || !d->dateLeftSelector || !d->dateRightSelector)
        return;
    d->sectionData->selectFromDate = start;
    d->sectionData->selectToDate = end;
    d->dateLeftSelector->setCurrentDisplayDate(start);
    if (start.year() == end.year() && start.month() == end.month())
        d->dateRightSelector->setCurrentDisplayDate(end.addMonths(1));
    else
        d->dateRightSelector->setCurrentDisplayDate(end);
}

void CalendarDateRangeSelectPopup::selectorRangeChanged(const QDate& start, const QDate& end) {
    if (d->dateLeftSelector)
        d->dateLeftSelector->refreshSelection();
    if (d->dateRightSelector)
        d->dateRightSelector->refreshSelection();
    if (start.isValid() && end.isValid())
        emit dateRangeSelected(start, end);
}

void CalendarDateRangeSelectPopup::selectorDisplayDateChanged(const QDate& date) const {
    if (!d->dateLeftSelector || !d->dateRightSelector)
        return;
    if (sender() == d->dateLeftSelector) {
        if (d->dateRightSelector->currentDisplayDate() <= date)
            d->dateRightSelector->setCurrentDisplayDate(date.addMonths(1));
    } else {
        if (d->dateLeftSelector->currentDisplayDate() >= date)
            d->dateLeftSelector->setCurrentDisplayDate(date.addMonths(-1));
    }
}

void CalendarDateRangeSelectPopup::showYearSelector() {
    auto* dateSelector = qobject_cast<CalendarDateSelector*>(sender());
    if (!dateSelector)
        return;
    auto* popup = new CalendarYearSelectPopup(this);
    popup->setCurrentYear(dateSelector->currentDisplayDate().year());
    QWidget* anchor = const_cast<QWidget*>(dateSelector->yearTarget());
    popup->moveToTargetBottom(dateSelector->yearTarget(), Qt::AlignLeft, 0);
    CalendarThemeBridge::propagateSubPopup(this, popup, d->m_calendarStyle, d->m_hasUserAppearance, anchor);
    popup->show();
    const QPointer<CalendarDateSelector> selectorGuard(dateSelector);
    connect(popup, &CalendarYearSelectPopup::yearSelected, this, [selectorGuard](int year) {
        if (selectorGuard)
            selectorGuard->setCurrentDisplayDate(QDate(year, selectorGuard->currentDisplayDate().month(), 1));
    });
}

void CalendarDateRangeSelectPopup::showMonthSelector() {
    auto* dateSelector = qobject_cast<CalendarDateSelector*>(sender());
    if (!dateSelector)
        return;
    auto* popup = new CalendarMonthSelectPopup(this);
    popup->setCurrentDate(dateSelector->currentDisplayDate());
    QWidget* anchor = const_cast<QWidget*>(dateSelector->monthTarget());
    popup->moveToTargetBottom(dateSelector->monthTarget(), Qt::AlignLeft, 0);
    CalendarThemeBridge::propagateSubPopup(this, popup, d->m_calendarStyle, d->m_hasUserAppearance, anchor);
    popup->show();
    const QPointer<CalendarDateSelector> selectorGuard(dateSelector);
    connect(popup, &CalendarMonthSelectPopup::monthSelected, this, [selectorGuard](int month) {
        if (selectorGuard)
            selectorGuard->setCurrentDisplayDate(QDate(selectorGuard->currentDisplayDate().year(), month, 1));
    });
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarDateRangeSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateRangeSelectPopup::setCalendarStyle(const CalendarAppearance& style) {
    d->m_calendarStyle = style;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_hasUserAppearance = true;
        CalendarThemeBridge::setPopupOverrides(*binding, style);
        return;
    }
    applyPopupAppearance(d->m_calendarStyle);
}

WidgetThemeSpec CalendarDateRangeSelectPopup::buildSurfaceWidgetSpec() const {
    return CalendarThemeBridge::buildPopupSpec();
}

void CalendarDateRangeSelectPopup::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    CalendarThemeBridge::captureDefaults(d->m_calendarStyle, true, defaults);
}

void CalendarDateRangeSelectPopup::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                                     bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (CalendarThemeBridge::applyResolvedStyle(target, diff, forceFullSync, true, d->m_calendarStyle, geometryChanged)
        || forceFullSync) {
        applyPopupAppearance(d->m_calendarStyle, false);
        visualChanged = true;
    }
}

void CalendarDateRangeSelectPopup::onThemeContextChanged(ThemeContext* context) {
    BasePopupDlg::onThemeContextChanged(context);
    if (d->dateLeftSelector)
        d->dateLeftSelector->setThemeContext(context);
    if (d->dateRightSelector)
        d->dateRightSelector->setThemeContext(context);
}

void CalendarDateRangeSelectPopup::onThemeAnchorChanged(QWidget* anchor) {
    BasePopupDlg::onThemeAnchorChanged(anchor);
    QWidget* effective = anchor ? anchor : this;
    if (d->dateLeftSelector) {
        if (ThemeBinding* binding = ThemeBinding::find(d->dateLeftSelector))
            binding->setAnchorWidget(effective);
    }
    if (d->dateRightSelector) {
        if (ThemeBinding* binding = ThemeBinding::find(d->dateRightSelector))
            binding->setAnchorWidget(effective);
    }
}

void CalendarDateRangeSelectPopup::onThemeOverridesReset() {
    BasePopupDlg::onThemeOverridesReset();
    d->m_hasUserAppearance = false;
}

void CalendarDateRangeSelectPopup::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    BasePopupDlg::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Popup;
    option.borderWidth = qMax(0, d->m_calendarStyle.popupBorderWidth);
    option.borderVisible = d->m_calendarStyle.popupBorderVisible;
    option.cornerRadius = qMax(0, d->m_calendarStyle.popupCornerRadius);
}

void CalendarDateRangeSelectPopup::initPaintOption(ShadowSurfacePaintOption& option) const {
    BasePopupDlg::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_calendarStyle.popupBackground.isValid()
        ? SurfaceFill::solid(d->m_calendarStyle.popupBackground)
        : SurfaceFill::none();
    option.surface.border = d->m_calendarStyle.popupBorder;
    option.surface.drawBorder = d->m_calendarStyle.popupBorderVisible && d->m_calendarStyle.popupBorderWidth > 0;
}

SurfaceFillPainter::Cache* CalendarDateRangeSelectPopup::surfaceFillCache() const {
    return &d->m_fillCache;
}

void CalendarDateRangeSelectPopup::applyPopupAppearance(const CalendarAppearance& style, bool syncShadow) {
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
    CalendarThemeBridge::configureHostedSelector(d->dateLeftSelector, style, effectiveAnchor, explicitCtx);
    CalendarThemeBridge::configureHostedSelector(d->dateRightSelector, style, effectiveAnchor, explicitCtx);
    CalendarStyleUtils::applyChildren(this, style, effectiveAnchor);
    update();
}

} // namespace animatedwidgets
