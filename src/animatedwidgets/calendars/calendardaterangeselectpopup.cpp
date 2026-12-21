#include "animatedwidgets/calendars/calendardaterangeselectpopup.h"

#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"

#include "animatedwidgets/calendars/calendardateselector.h"

#include <QBoxLayout>
#include <QSharedPointer>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarDateRangeSelectPopup::Private {
    CalendarStyle m_calendarStyle;
    QSharedPointer<struct CalendarSectionData> sectionData;
    class CalendarDateSelector* dateLeftSelector = nullptr;
    class CalendarDateSelector* dateRightSelector = nullptr;
};

CalendarDateRangeSelectPopup::CalendarDateRangeSelectPopup(QWidget* parent)
    : BasePopupDlg(parent)
    , d(new Private)
{
    d->sectionData = QSharedPointer<CalendarSectionData>::create();
    d->sectionData->rangeModeEnabled = true;

    setObjectName("CalendarDateRangeSelectPopup");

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
    setCalendarStyle(d->m_calendarStyle);
}

CalendarDateRangeSelectPopup::~CalendarDateRangeSelectPopup() = default;

void CalendarDateRangeSelectPopup::setCurrentRange(const QDate& start, const QDate& end) const {
    if (!start.isValid() || !end.isValid()) {
        return;
    }
    if (start > end) {
        return;
    }
    d->sectionData->selectFromDate = start;
    d->sectionData->selectToDate = end;
    d->dateLeftSelector->setCurrentDisplayDate(start);
    if (start.year() == end.year() && start.month() == end.month()) {
        d->dateRightSelector->setCurrentDisplayDate(end.addMonths(1)); //Show the next month.
    } else {
        d->dateRightSelector->setCurrentDisplayDate(end);
    }
}

void CalendarDateRangeSelectPopup::selectorRangeChanged(const QDate& start, const QDate& end) {
    d->dateLeftSelector->refreshSelection();
    d->dateRightSelector->refreshSelection();
    if (start.isValid() && end.isValid()) {
        emit dateRangeSelected(start, end);
    }
}

void CalendarDateRangeSelectPopup::selectorDisplayDateChanged(const QDate& date) const {
    if (sender() == d->dateLeftSelector) {
        if (d->dateRightSelector->currentDisplayDate() <= date) {
            d->dateRightSelector->setCurrentDisplayDate(date.addMonths(1));
        }
    } else {
        if (d->dateLeftSelector->currentDisplayDate() >= date) {
            d->dateLeftSelector->setCurrentDisplayDate(date.addMonths(-1));
        }
    }
}

void CalendarDateRangeSelectPopup::showYearSelector() {
    auto dateSelector = qobject_cast<CalendarDateSelector*>(sender());
    if (!dateSelector)
        return;
    auto popup = new CalendarYearSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->setCurrentYear(dateSelector->currentDisplayDate().year());
    popup->moveToTargetBottom(dateSelector->yearTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarYearSelectPopup::yearSelected, this, [dateSelector](int year) {
        dateSelector->setCurrentDisplayDate(QDate(year, dateSelector->currentDisplayDate().month(), 1));
    });
}

void CalendarDateRangeSelectPopup::showMonthSelector() {
    auto dateSelector = qobject_cast<CalendarDateSelector*>(sender());
    if (!dateSelector)
        return;
    auto popup = new CalendarMonthSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->setCurrentDate(dateSelector->currentDisplayDate());
    popup->moveToTargetBottom(dateSelector->monthTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarMonthSelectPopup::monthSelected, this, [dateSelector](int month) {
        dateSelector->setCurrentDisplayDate(QDate(dateSelector->currentDisplayDate().year(), month, 1));
    });
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarDateRangeSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateRangeSelectPopup::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setStyleSheet(style.popupStyleSheet(objectName()));
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    setShadowColor(style.shadowColor);
    arrowFilledColor = style.popupBackground;
    setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    setShadowEdges(style.shadowVisible ? Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge) : Qt::Edges());
    showArrow(style.arrowVisible);
    d->dateLeftSelector->setCalendarStyle(style);
    d->dateRightSelector->setCalendarStyle(style);
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
