#include "animatedwidgets/calendars/calendardateselectpopup.h"

#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"
#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QBoxLayout>
#include <QFrame>
#include <QPointer>
#include <QSharedPointer>

namespace animatedwidgets {

struct CalendarDateSelectPopup::Private {
    CalendarAppearance m_calendarStyle;
    SurfaceFillPainter::Cache m_fillCache;
    QSharedPointer<struct CalendarSectionData> sectionData;
    QPointer<CalendarDateSelector> dateSelector;
    bool m_hasUserAppearance = false;
};

CalendarDateSelectPopup::CalendarDateSelectPopup(QWidget* parent)
    : BasePopupDlg(parent, true)
    , d(new Private)
{
    d->sectionData = QSharedPointer<CalendarSectionData>::create();

    setObjectName(QStringLiteral("CalendarDateSelectPopup"));

    auto vLayout = new QVBoxLayout(this);
    vLayout->setSpacing(0);
    vLayout->setContentsMargins(0, 0, 0, 0);

    d->dateSelector = new CalendarDateSelector(this);
    d->dateSelector->setSectionData(d->sectionData);
    d->dateSelector->setCurrentDisplayDate(QDate::currentDate());
    connect(d->dateSelector, &CalendarDateSelector::dateSelected, this, &CalendarDateSelectPopup::dateSelected);
    connect(d->dateSelector, &CalendarDateSelector::yearClicked, this, &CalendarDateSelectPopup::showYearSelector);
    connect(d->dateSelector, &CalendarDateSelector::monthClicked, this, &CalendarDateSelectPopup::showMonthSelector);
    vLayout->addWidget(d->dateSelector);

    auto vLine = new QFrame(this);
    vLine->setFixedHeight(1);
    vLine->setObjectName(QStringLiteral("calendarSeparator"));
    vLayout->addWidget(vLine);

    auto todayBtn = new HoverButton(this);
    todayBtn->setText(tr("Today"));
    todayBtn->setMinimumHeight(42);
    connect(todayBtn, &HoverButton::clicked, this, [this] {
        d->sectionData->selectedDate = QDate::currentDate();
        if (d->dateSelector)
            d->dateSelector->setCurrentDisplayDate(d->sectionData->selectedDate);
        emit dateSelected(d->sectionData->selectedDate);
    });
    vLayout->addWidget(todayBtn);

    vLayout->setStretch(0, 1);

    constexpr int dateSelectorWidth = 280;
    constexpr int dateSelectorHeight = 40 + 1 + 226;
    constexpr int actionHeight = 42;
    resizeContent(dateSelectorWidth, dateSelectorHeight + 1 + actionHeight);
    showArrow(true);
    applyPopupAppearance(d->m_calendarStyle);
    initThemeBinding();
}

CalendarDateSelectPopup::~CalendarDateSelectPopup() = default;

void CalendarDateSelectPopup::setSelectedDate(const QDate& date) const {
    if (!date.isValid() || !d->dateSelector)
        return;
    d->sectionData->selectedDate = date;
    d->dateSelector->setCurrentDisplayDate(date);
}

void CalendarDateSelectPopup::showYearSelector() {
    if (!d->dateSelector)
        return;
    auto* popup = new CalendarYearSelectPopup(this);
    popup->setCurrentYear(d->dateSelector->currentDisplayDate().year());
    QWidget* anchor = const_cast<QWidget*>(d->dateSelector->yearTarget());
    popup->moveToTargetBottom(d->dateSelector->yearTarget(), Qt::AlignLeft, 0);
    CalendarThemeBridge::propagateSubPopup(this, popup, d->m_calendarStyle, d->m_hasUserAppearance, anchor);
    popup->show();
    connect(popup, &CalendarYearSelectPopup::yearSelected, this, [this](int year) {
        if (d->dateSelector)
            d->dateSelector->setCurrentDisplayDate(QDate(year, d->dateSelector->currentDisplayDate().month(), 1));
    });
}

void CalendarDateSelectPopup::showMonthSelector() {
    if (!d->dateSelector)
        return;
    auto* popup = new CalendarMonthSelectPopup(this);
    popup->setCurrentDate(d->dateSelector->currentDisplayDate());
    QWidget* anchor = const_cast<QWidget*>(d->dateSelector->monthTarget());
    popup->moveToTargetBottom(d->dateSelector->monthTarget(), Qt::AlignLeft, 0);
    CalendarThemeBridge::propagateSubPopup(this, popup, d->m_calendarStyle, d->m_hasUserAppearance, anchor);
    popup->show();
    connect(popup, &CalendarMonthSelectPopup::monthSelected, this, [this](int month) {
        if (d->dateSelector)
            d->dateSelector->setCurrentDisplayDate(QDate(d->dateSelector->currentDisplayDate().year(), month, 1));
    });
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarDateSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateSelectPopup::setCalendarStyle(const CalendarAppearance& style) {
    d->m_calendarStyle = style;
    if (ThemeBinding* binding = mutableThemeBinding(); binding && !binding->isApplying()) {
        d->m_hasUserAppearance = true;
        CalendarThemeBridge::setPopupOverrides(*binding, style);
        return;
    }
    applyPopupAppearance(d->m_calendarStyle);
}

WidgetThemeSpec CalendarDateSelectPopup::buildSurfaceWidgetSpec() const {
    return CalendarThemeBridge::buildPopupSpec();
}

void CalendarDateSelectPopup::captureSurfaceThemeDefaults(ThemeWidgetDefaults& defaults) const {
    CalendarThemeBridge::captureDefaults(d->m_calendarStyle, true, defaults);
}

void CalendarDateSelectPopup::applySurfaceTheme(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                                bool forceFullSync, bool& geometryChanged, bool& visualChanged) {
    if (CalendarThemeBridge::applyResolvedStyle(target, diff, forceFullSync, true, d->m_calendarStyle, geometryChanged)
        || forceFullSync) {
        applyPopupAppearance(d->m_calendarStyle, false);
        visualChanged = true;
    }
}

void CalendarDateSelectPopup::onThemeContextChanged(ThemeContext* context) {
    BasePopupDlg::onThemeContextChanged(context);
    if (d->dateSelector)
        d->dateSelector->setThemeContext(context);
}

void CalendarDateSelectPopup::onThemeAnchorChanged(QWidget* anchor) {
    BasePopupDlg::onThemeAnchorChanged(anchor);
    if (d->dateSelector) {
        if (ThemeBinding* binding = ThemeBinding::find(d->dateSelector))
            binding->setAnchorWidget(anchor ? anchor : this);
    }
}

void CalendarDateSelectPopup::onThemeOverridesReset() {
    BasePopupDlg::onThemeOverridesReset();
    d->m_hasUserAppearance = false;
}

void CalendarDateSelectPopup::initLayoutOption(ShadowSurfaceLayoutOption& option) const {
    BasePopupDlg::initLayoutOption(option);
    option.kind = ShadowSurfaceKind::Popup;
    option.borderWidth = qMax(0, d->m_calendarStyle.popupBorderWidth);
    option.borderVisible = d->m_calendarStyle.popupBorderVisible;
    option.cornerRadius = qMax(0, d->m_calendarStyle.popupCornerRadius);
}

void CalendarDateSelectPopup::initPaintOption(ShadowSurfacePaintOption& option) const {
    BasePopupDlg::initPaintOption(option);
    option.surface.useSurfaceFill = true;
    option.surface.backgroundFill = d->m_calendarStyle.popupBackground.isValid()
        ? SurfaceFill::solid(d->m_calendarStyle.popupBackground)
        : SurfaceFill::none();
    option.surface.border = d->m_calendarStyle.popupBorder;
    option.surface.drawBorder = d->m_calendarStyle.popupBorderVisible && d->m_calendarStyle.popupBorderWidth > 0;
}

SurfaceFillPainter::Cache* CalendarDateSelectPopup::surfaceFillCache() const {
    return &d->m_fillCache;
}

void CalendarDateSelectPopup::applyPopupAppearance(const CalendarAppearance& style, bool syncShadow) {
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
    CalendarThemeBridge::configureHostedSelector(d->dateSelector, style, effectiveAnchor, explicitCtx);
    CalendarStyleUtils::applyChildren(this, style, effectiveAnchor);
    update();
}

} // namespace animatedwidgets
