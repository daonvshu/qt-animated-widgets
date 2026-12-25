#include "animatedwidgets/calendars/calendardateselectpopup.h"

#include "animatedwidgets/effects/surfaceeffects.h"

#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"

#include "animatedwidgets/calendars/calendardateselector.h"

#include "animatedwidgets/buttons/hoverbutton.h"

#include <QBoxLayout>
#include <QFrame>
#include <QSharedPointer>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarDateSelectPopup::Private {
    CalendarStyle m_calendarStyle;
    QSharedPointer<struct CalendarSectionData> sectionData;
    class CalendarDateSelector* dateSelector = nullptr;
};

CalendarDateSelectPopup::CalendarDateSelectPopup(QWidget* parent)
    : BasePopupDlg(parent)
    , d(new Private)
{
    d->sectionData = QSharedPointer<CalendarSectionData>::create();

    setObjectName("CalendarDateSelectPopup");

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
    setCalendarStyle(d->m_calendarStyle);
}

CalendarDateSelectPopup::~CalendarDateSelectPopup() = default;

void CalendarDateSelectPopup::setSelectedDate(const QDate& date) const {
    if (!date.isValid()) {
        return;
    }
    d->sectionData->selectedDate = date;
    d->dateSelector->setCurrentDisplayDate(date);
}

void CalendarDateSelectPopup::showYearSelector() {
    auto popup = new CalendarYearSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->effects()->setGlassBackdropOwner(
        effects()->glassBackdropOwner() ? effects()->glassBackdropOwner() : parentWidget());
    popup->effects()->setGlass(effects()->glassStyle());
    popup->setCurrentYear(d->dateSelector->currentDisplayDate().year());
    popup->moveToTargetBottom(d->dateSelector->yearTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarYearSelectPopup::yearSelected, this, [this](int year) {
        d->dateSelector->setCurrentDisplayDate(QDate(year, d->dateSelector->currentDisplayDate().month(), 1));
    });
}

void CalendarDateSelectPopup::showMonthSelector() {
    auto popup = new CalendarMonthSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->effects()->setGlassBackdropOwner(
        effects()->glassBackdropOwner() ? effects()->glassBackdropOwner() : parentWidget());
    popup->effects()->setGlass(effects()->glassStyle());
    popup->setCurrentDate(d->dateSelector->currentDisplayDate());
    popup->moveToTargetBottom(d->dateSelector->monthTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarMonthSelectPopup::monthSelected, this, [this](int month) {
        d->dateSelector->setCurrentDisplayDate(QDate(d->dateSelector->currentDisplayDate().year(), month, 1));
    });
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarDateSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateSelectPopup::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setStyleSheet(style.popupStyleSheet(objectName()));
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    setShadowColor(style.shadowColor);
    arrowFilledColor = style.popupBackground;
    setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    setShadowEdges(style.shadowVisible ? Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge) : Qt::Edges());
    showArrow(style.arrowVisible);
    d->dateSelector->setCalendarStyle(style);
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
