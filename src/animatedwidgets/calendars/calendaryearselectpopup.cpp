#include "animatedwidgets/calendars/calendaryearselectpopup.h"

#include "animatedwidgets/calendars/calendaryearselector.h"

#include <QBoxLayout>
#include <QDateTime>
#include <QTimer>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarYearSelectPopup::Private {
    CalendarStyle m_calendarStyle;
    class CalendarYearSelector* yearSelector = nullptr;
};

CalendarYearSelectPopup::CalendarYearSelectPopup(QWidget* parent)
    : BasePopupDlg(parent)
    , d(new Private)
{
    setObjectName("CalendarYearSelectPopup");

    auto vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->setSpacing(0);

    d->yearSelector = new CalendarYearSelector(this);
    connect(d->yearSelector, &CalendarYearSelector::selectedYearChanged, this, [this](int year) {
        QTimer::singleShot(1, this, &BasePopupDlg::close);
        emit yearSelected(year);
    });
    vLayout->addWidget(d->yearSelector);

    resizeContent(280, 41 + 272);
    showArrow(true);
    setCalendarStyle(d->m_calendarStyle);
}

CalendarYearSelectPopup::~CalendarYearSelectPopup() = default;

void CalendarYearSelectPopup::setCurrentYear(int year) const {
    d->yearSelector->setCurrentSelectedYear(year);
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarYearSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarYearSelectPopup::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setStyleSheet(style.popupStyleSheet(objectName()));
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    setShadowColor(style.shadowColor);
    arrowFilledColor = style.popupBackground;
    setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    setShadowEdges(style.shadowVisible ? Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge) : Qt::Edges());
    showArrow(style.arrowVisible);
    d->yearSelector->setCalendarStyle(style);
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
