#include "animatedwidgets/calendars/calendarmonthselectpopup.h"

#include "animatedwidgets/calendars/calendarmonthselector.h"

#include <QBoxLayout>
#include <QDateTime>
#include <QTimer>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarMonthSelectPopup::Private {
    CalendarStyle m_calendarStyle;
    class CalendarMonthSelector* monthSelector = nullptr;
};

CalendarMonthSelectPopup::CalendarMonthSelectPopup(QWidget* parent)
    : BasePopupDlg(parent)
    , d(new Private)
{
    setObjectName("CalendarMonthSelectPopup");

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
    setCalendarStyle(d->m_calendarStyle);
}

CalendarMonthSelectPopup::~CalendarMonthSelectPopup() = default;

void CalendarMonthSelectPopup::setCurrentDate(const QDate& date) const {
    d->monthSelector->setCurrentSelectedMonth(date.year(), date.month());
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarMonthSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarMonthSelectPopup::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setStyleSheet(style.popupStyleSheet(objectName()));
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    setShadowColor(style.shadowColor);
    arrowFilledColor = style.popupBackground;
    setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    setShadowEdges(style.shadowVisible ? Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge) : Qt::Edges());
    showArrow(style.arrowVisible);
    d->monthSelector->setCalendarStyle(style);
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
