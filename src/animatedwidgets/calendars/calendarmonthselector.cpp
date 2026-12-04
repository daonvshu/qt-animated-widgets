#include "animatedwidgets/calendars/calendarmonthselector.h"

#include <QDateTime>
#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QVariant>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarMonthSelector::Private {
    CalendarStyle m_calendarStyle;

    int currentYear = -1;
    int currentSelectedMonth = -1;
    QLabel* titleYearLabel = nullptr;
    QGridLayout* selectorLayout = nullptr;
};

CalendarMonthSelector::CalendarMonthSelector(QWidget* parent)
    : QWidget(parent)
    , d(new Private)
{
    d->currentYear = QDate::currentDate().year();
    d->currentSelectedMonth = QDate::currentDate().month();

    auto vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->setSpacing(0);
    //Add the header.
    vLayout->addWidget(createTitle());
    //Add a divider.
    auto vLine = new QFrame(this);
    vLine->setFixedHeight(1);
    vLine->setObjectName(QStringLiteral("calendarSeparator"));
    vLayout->addWidget(vLine);
    //Add the selector.
    vLayout->addWidget(createMonthSelector());
    vLayout->setStretch(2, 1);

    setCalendarStyle(d->m_calendarStyle);
}

CalendarMonthSelector::~CalendarMonthSelector() = default;

void CalendarMonthSelector::setCurrentSelectedMonth(int year, int month) {
    if (!QDate(year, month, 1).isValid())
        return;
    d->currentSelectedMonth = month;
    d->currentYear = year;
    //update UI
    d->titleYearLabel->setText(tr("%1").arg(d->currentYear));
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 3; c++) {
            if (month == 1 + r * 3 + c) {
                auto btn = qobject_cast<QPushButton*>(d->selectorLayout->itemAtPosition(r, c)->widget());
                btn->setChecked(true);
                return;
            }
        }
    }
}

/** @brief Returns the displayed year. */
int CalendarMonthSelector::displayedYear() const {
    return d->currentYear;
}

/** @brief Returns the selected month. */
int CalendarMonthSelector::selectedMonth() const {
    return d->currentSelectedMonth;
}

/**
 * @brief Creates the header.
 * @return
 */
QWidget* CalendarMonthSelector::createTitle() {
    d->titleYearLabel = new QLabel(this);
    d->titleYearLabel->setFont(d->m_calendarStyle.titleFont);
    d->titleYearLabel->setText(tr("%1").arg(d->currentYear));
    d->titleYearLabel->setAlignment(Qt::AlignCenter);
    d->titleYearLabel->setMinimumHeight(40);
    return d->titleYearLabel;
}

/**
 * @brief Creates the month grid.
 * @return
 */
QWidget* CalendarMonthSelector::createMonthSelector() {
    auto monthSelectorBox = new QWidget(this);
    d->selectorLayout = new QGridLayout(monthSelectorBox);
    d->selectorLayout->setContentsMargins(26, 28, 26, 28);
    d->selectorLayout->setVerticalSpacing(40);
    d->selectorLayout->setHorizontalSpacing(24);

    auto buttonGroup = new QButtonGroup(monthSelectorBox);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 3; c++) {
            int month = 1 + r * 3 + c;
            auto btn = new QPushButton(monthSelectorBox);
            btn->setStyleSheet(d->m_calendarStyle.buttonStyleSheet());
            btn->setCheckable(true);
            btn->setText(QString::number(month));
            btn->setChecked(month == d->currentSelectedMonth);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            buttonGroup->addButton(btn);
            d->selectorLayout->addWidget(btn, r, c);
            connect(btn, &QPushButton::clicked, this, [this, month] {
                d->currentSelectedMonth = month;
                emit selectedMonthChanged(d->currentSelectedMonth);
            });
        }
    }

    return monthSelectorBox;
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarMonthSelector::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarMonthSelector::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setAttribute(Qt::WA_StyledBackground);
    setProperty("calendarSelector", true);
    setStyleSheet(style.selectorStyleSheet());
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
