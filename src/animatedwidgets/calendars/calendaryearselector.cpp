#include "animatedwidgets/calendars/calendaryearselector.h"
#include "animatedwidgets/utils/widgetresources.h"

#include <QDateTime>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QVariant>

#include "animatedwidgets/buttons/hovericonbutton.h"

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"

#include <QEvent>
#include <QPointer>
#include <memory>

namespace animatedwidgets {

struct CalendarYearSelector::Private {
    CalendarAppearance m_calendarStyle;
    std::unique_ptr<CalendarSelectorThemeAdapter> m_themeAdapter;

    int currentFirstYear = -1;
    int currentSelectedYear = -1;
    QLabel* yearRangeLabel = nullptr;
    QButtonGroup* yearButtonGroup = nullptr;
    QGridLayout* selectorLayout = nullptr;
};

CalendarYearSelector::CalendarYearSelector(QWidget* parent)
    : QWidget(parent)
    , d(new Private)
{
    WidgetResources::initializeCalendars();
    setCurrentSelectedYear(QDate::currentDate().year());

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
    //Add the year grid.
    vLayout->addWidget(createYearSelector());
    vLayout->setStretch(2, 1);


    reloadYears();
    applyVisualAppearance(d->m_calendarStyle);
    d->m_themeAdapter = std::make_unique<CalendarSelectorThemeAdapter>(
        this, &d->m_calendarStyle, [this](const CalendarAppearance& style) { applyVisualAppearance(style); });
}

CalendarYearSelector::~CalendarYearSelector() = default;

void CalendarYearSelector::setCurrentSelectedYear(int year) {
    if (year < 1 || year > 9999)
        return;
    d->currentSelectedYear = year;
    d->currentFirstYear = qMax(1, year / 10 * 10);
    reloadYears();
}

/** @brief Returns the selected year. */
int CalendarYearSelector::selectedYear() const {
    return d->currentSelectedYear;
}

/**
 * @brief Creates the header.
 * @return
 */
QWidget* CalendarYearSelector::createTitle() {
    auto title = new QWidget(this);
    title->setMinimumHeight(40);
    auto hBox = new QHBoxLayout(title);
    hBox->setContentsMargins(11, 0, 11, 0);
    hBox->setSpacing(0);

    // left buttons
    auto btnPrevYear = new HoverIconButton(title);
    btnPrevYear->setIcon(QIcon(QStringLiteral(":/animatedwidgets/calendars/yearleft.svg")));
    hBox->addWidget(btnPrevYear);
    connect(btnPrevYear, &QPushButton::clicked, this, [this] {
        d->currentFirstYear = qMax(1, d->currentFirstYear - 10);
        reloadYears();
    });

    // date
    d->yearRangeLabel = new QLabel(title);
    d->yearRangeLabel->setFont(d->m_calendarStyle.titleFont);
    d->yearRangeLabel->setText(tr("%1 - %2").arg(d->currentFirstYear).arg(d->currentFirstYear + 9));
    d->yearRangeLabel->setAlignment(Qt::AlignCenter);
    hBox->addWidget(d->yearRangeLabel);

    // right buttons
    auto btnNextYear = new HoverIconButton(title);
    btnNextYear->setIcon(QIcon(QStringLiteral(":/animatedwidgets/calendars/yearright.svg")));
    hBox->addWidget(btnNextYear);
    connect(btnNextYear, &QPushButton::clicked, this, [this] {
        d->currentFirstYear = qMin(9990, d->currentFirstYear + 10);
        reloadYears();
    });

    hBox->setStretch(1, 1);

    return title;
}

/**
 * @brief Creates the year grid.
 * @return
 */
QWidget* CalendarYearSelector::createYearSelector() {
    auto yearSelectorBox = new QWidget(this);
    d->selectorLayout = new QGridLayout(yearSelectorBox);
    d->selectorLayout->setContentsMargins(26, 28, 26, 28);
    d->selectorLayout->setVerticalSpacing(40);
    d->selectorLayout->setHorizontalSpacing(24);

    d->yearButtonGroup = new QButtonGroup(yearSelectorBox);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 3; c++) {
            int year = d->currentFirstYear - 1 + r * 3 + c;
            auto btn = new QPushButton(yearSelectorBox);
            btn->setStyleSheet(d->m_calendarStyle.buttonStyleSheet());
            btn->setCheckable(true);
            btn->setText(QString::number(year));
            btn->setEnabled(year >= d->currentFirstYear && year <= d->currentFirstYear + 9 && year <= 9999);
            btn->setChecked(year == d->currentSelectedYear);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            d->yearButtonGroup->addButton(btn);
            d->selectorLayout->addWidget(btn, r, c);
            connect(btn, &QPushButton::clicked, this, [this, btn] {
                d->currentSelectedYear = btn->text().toInt();
                emit selectedYearChanged(d->currentSelectedYear);
            });
        }
    }

    return yearSelectorBox;
}

/**
 * @brief Refreshes the displayed decade.
 */
void CalendarYearSelector::reloadYears() const {
    if (d->selectorLayout == nullptr) {
        return;
    }

    d->yearButtonGroup->setExclusive(false);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 3; c++) {
            int year = d->currentFirstYear - 1 + r * 3 + c;
            auto btn = qobject_cast<QPushButton*>(d->selectorLayout->itemAtPosition(r, c)->widget());
            btn->setText(QString::number(year));
            btn->setChecked(year == d->currentSelectedYear);
            btn->setEnabled(year >= d->currentFirstYear && year <= d->currentFirstYear + 9 && year <= 9999);
        }
    }
    d->yearButtonGroup->setExclusive(true);
    d->yearRangeLabel->setText(tr("%1 - %2").arg(d->currentFirstYear).arg(d->currentFirstYear + 9));
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarYearSelector::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarYearSelector::setCalendarStyle(const CalendarAppearance& style) {
    if (d->m_themeAdapter) {
        d->m_themeAdapter->setUserAppearance(style);
        return;
    }
    d->m_calendarStyle = style;
    applyVisualAppearance(style);
}

QString CalendarYearSelector::styleRole() const {
    return d->m_themeAdapter ? d->m_themeAdapter->styleRole() : QString();
}

void CalendarYearSelector::setStyleRole(const QString& role) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setStyleRole(role);
}

ThemeContext* CalendarYearSelector::themeContext() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeContext() : nullptr;
}

void CalendarYearSelector::setThemeContext(ThemeContext* context) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setThemeContext(context);
}

const ThemeBinding* CalendarYearSelector::themeBinding() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeBinding() : nullptr;
}

const ResolvedStyleV2& CalendarYearSelector::resolvedStyle() const {
    static const ResolvedStyleV2 empty;
    return d->m_themeAdapter ? d->m_themeAdapter->resolvedStyle() : empty;
}

void CalendarYearSelector::resetThemeOverrides() {
    if (d->m_themeAdapter)
        d->m_themeAdapter->resetThemeOverrides();
}

bool CalendarYearSelector::event(QEvent* event) {
    const QEvent::Type type = event->type();
    QPointer<CalendarYearSelector> selfGuard(this);
    const bool handled = QWidget::event(event);
    if (selfGuard && d && type == QEvent::ParentChange && d->m_themeAdapter)
        d->m_themeAdapter->handleParentChange();
    return handled;
}

void CalendarYearSelector::applyVisualAppearance(const CalendarAppearance& style) {
    setAttribute(Qt::WA_StyledBackground);
    setProperty("calendarSelector", true);
    setStyleSheet(style.selectorStyleSheet());
    QWidget* anchor = d->m_themeAdapter && d->m_themeAdapter->themeBinding()
        ? d->m_themeAdapter->themeBinding()->anchorWidget()
        : nullptr;
    CalendarStyleUtils::applyChildren(this, style, anchor);
    update();
}

} // namespace animatedwidgets
