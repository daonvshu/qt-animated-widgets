#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/internal/calendardateitemdelegate.h"
#include "animatedwidgets/calendars/internal/calendardateutils.h"
#include "animatedwidgets/utils/widgetresources.h"

#include <QBoxLayout>
#include <QFrame>
#include <QPointer>
#include <QStandardItemModel>
#include <QVariant>
#include <QHeaderView>
#include <QTableView>

#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/buttons/hoverbutton.h"

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"

#include <QEvent>
#include <memory>

namespace animatedwidgets {

struct CalendarDateSelector::Private {
    CalendarAppearance m_calendarStyle;
    std::unique_ptr<CalendarSelectorThemeAdapter> m_themeAdapter;

    QSharedPointer<CalendarSectionData> sectionData;
    QDate curDisplayDate = QDate::currentDate();
    QStringList m_weekdayLabels;

    QStandardItemModel* model = nullptr;
    class CalendarDateItemDelegate* dateItemDelegate = nullptr;
    QTableView* dateTable = nullptr;
    HoverButton* dateYearLabel = nullptr;
    HoverButton* dateMonthLabel = nullptr;
    std::function<QString(const QDate&)> m_yearLabelFormatter;
    std::function<QString(const QDate&)> m_monthLabelFormatter;
};

CalendarDateSelector::CalendarDateSelector(QWidget* parent)
    : QWidget(parent)
    , d(new Private)
{
    WidgetResources::initializeCalendars();
    d->sectionData = QSharedPointer<CalendarSectionData>::create();
    d->m_weekdayLabels = QStringList({QStringLiteral("Mon"), QStringLiteral("Tue"), QStringLiteral("Wed"), QStringLiteral("Thu"),
                                   QStringLiteral("Fri"), QStringLiteral("Sat"), QStringLiteral("Sun")});
    d->m_yearLabelFormatter = [](const QDate& date) { return QString::number(date.year()); };
    d->m_monthLabelFormatter = [](const QDate& date) { return QString::number(date.month()); };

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
    //Add the date grid.
    vLayout->addWidget(createDateSelector());
    vLayout->setStretch(2, 1);

    setCurrentDisplayDate(d->curDisplayDate);
    applyVisualAppearance(d->m_calendarStyle);
    d->m_themeAdapter = std::make_unique<CalendarSelectorThemeAdapter>(
        this, &d->m_calendarStyle, [this](const CalendarAppearance& style) { applyVisualAppearance(style); });
}

CalendarDateSelector::~CalendarDateSelector() = default;

void CalendarDateSelector::setSectionData(const QSharedPointer<CalendarSectionData>& data) {
    if (!data)
        return;
    d->sectionData = data;
    d->dateItemDelegate->sectionData = data;
    refreshSelection();
}

void CalendarDateSelector::setWeekdayLabels(const QStringList& labels) {
    if (labels.size() != 7)
        return;
    d->m_weekdayLabels = labels;
    if (d->model)
        d->model->setHorizontalHeaderLabels(d->m_weekdayLabels);
}

QStringList CalendarDateSelector::weekdayLabels() const {
    return d->m_weekdayLabels;
}

void CalendarDateSelector::setYearLabelFormatter(const std::function<QString(const QDate&)>& formatter) {
    d->m_yearLabelFormatter = formatter ? formatter : [](const QDate& date) { return QString::number(date.year()); };
    updateCurrentDate();
}

void CalendarDateSelector::setMonthLabelFormatter(const std::function<QString(const QDate&)>& formatter) {
    d->m_monthLabelFormatter = formatter ? formatter : [](const QDate& date) { return QString::number(date.month()); };
    updateCurrentDate();
}

void CalendarDateSelector::setCurrentDisplayDate(const QDate& date) {
    if (!date.isValid())
        return;
    d->curDisplayDate = QDate(date.year(), date.month(), 1);
    d->dateItemDelegate->curDisplayDate = date;

    while (d->model->rowCount() > 0) {
        d->model->removeRow(0);
    }
    auto days = CalendarDateUtils::monthDays(date.year(), date.month());
    for (int i = 0; i < days.size(); i++) {
        int row = i / 7;
        int col = i % 7;
        auto item = new QStandardItem;
        item->setData(days[i], Qt::UserRole + 1);
        d->model->setItem(row, col, item);
    }
    updateCurrentDate();
    emit currentDisplayDateChanged(d->curDisplayDate);
}

QDate CalendarDateSelector::currentDisplayDate() const {
    return d->curDisplayDate;
}

QPoint CalendarDateSelector::yearGlobalPos() const {
    return d->dateYearLabel->mapToGlobal(QPoint(0, d->dateYearLabel->height()));
}

const QWidget* CalendarDateSelector::yearTarget() const {
    return d->dateYearLabel;
}

QPoint CalendarDateSelector::monthGlobalPos() const {
    return d->dateMonthLabel->mapToGlobal(QPoint(0, d->dateMonthLabel->height()));
}

const QWidget* CalendarDateSelector::monthTarget() const {
    return d->dateMonthLabel;
}

/**
 * @brief Creates the header.
 * @return
 */
QWidget* CalendarDateSelector::createTitle() {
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
        setCurrentDisplayDate(d->curDisplayDate.addYears(-1));
    });

    auto btnPrevMonth = new HoverIconButton(title);
    btnPrevMonth->setIcon(QIcon(QStringLiteral(":/animatedwidgets/calendars/monthleft.svg")));
    hBox->addWidget(btnPrevMonth);
    connect(btnPrevMonth, &QPushButton::clicked, this, [this] {
        setCurrentDisplayDate(d->curDisplayDate.addMonths(-1));
    });

    // date
    auto dateBox = new QWidget(title);
    auto hLayout = new QHBoxLayout(dateBox);
    hLayout->setContentsMargins(0, 0, 0, 0);
    hLayout->setSpacing(8);
    hLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
    d->dateYearLabel = new HoverButton(title);
    d->dateYearLabel->setObjectName(QStringLiteral("calendarDateTitleButton"));
    d->dateYearLabel->setFont(d->m_calendarStyle.titleFont);
    connect(d->dateYearLabel, &HoverButton::clicked, this, &CalendarDateSelector::yearClicked);
    hLayout->addWidget(d->dateYearLabel);
    d->dateMonthLabel = new HoverButton(title);
    d->dateMonthLabel->setObjectName(QStringLiteral("calendarDateTitleButton"));
    d->dateMonthLabel->setFont(d->m_calendarStyle.titleFont);
    connect(d->dateMonthLabel, &HoverButton::clicked, this, [this] {
        emit monthClicked(d->curDisplayDate.year());
    });
    hLayout->addWidget(d->dateMonthLabel);
    hLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));

    hBox->addWidget(dateBox);

    // right buttons
    auto btnNextMonth = new HoverIconButton(title);
    btnNextMonth->setIcon(QIcon(QStringLiteral(":/animatedwidgets/calendars/monthright.svg")));
    hBox->addWidget(btnNextMonth);
    connect(btnNextMonth, &QPushButton::clicked, this, [this] {
        setCurrentDisplayDate(d->curDisplayDate.addMonths(1));
    });

    auto btnNextYear = new HoverIconButton(title);
    btnNextYear->setIcon(QIcon(QStringLiteral(":/animatedwidgets/calendars/yearright.svg")));
    hBox->addWidget(btnNextYear);
    connect(btnNextYear, &QPushButton::clicked, this, [this] {
        setCurrentDisplayDate(d->curDisplayDate.addYears(1));
    });

    hBox->setStretch(2, 1);

    return title;
}

/**
 * @brief Creates the date grid.
 * @return
 */
QWidget* CalendarDateSelector::createDateSelector() {
    auto table = d->dateTable = new QTableView(this);
    table->setMouseTracking(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setMinimumHeight(226);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setMinimumSectionSize(24);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setHighlightSections(false);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setShowGrid(false);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setStyleSheet(d->m_calendarStyle.dateStyleSheet());

    table->setModel(d->model = new QStandardItemModel(this));
    table->setItemDelegate(d->dateItemDelegate = new CalendarDateItemDelegate(this));
    d->dateItemDelegate->sectionData = d->sectionData;

    d->model->setHorizontalHeaderLabels(d->m_weekdayLabels);
    for (int i = 0; i < 7; ++i) {
        table->horizontalHeader()->setSectionResizeMode(i, QHeaderView::Stretch);
    }

    connect(table, &QTableView::clicked, this, [this, table](const QModelIndex& index) {
        auto dateFromItem = index.data(Qt::UserRole + 1).toDate();
        QPointer<CalendarDateSelector> guard(this);
        testCurrentSelected(dateFromItem);
        if (guard)
            table->viewport()->update();
    });
    return table;
}

/**
 * @brief Applies a date click to the selection.
 * @param dateFromItem
 */
void CalendarDateSelector::testCurrentSelected(QDate dateFromItem) {
    if (!dateFromItem.isValid())
        return;
    if (dateFromItem.year() == d->curDisplayDate.year() && dateFromItem.month() == d->curDisplayDate.month()) {
        if (d->sectionData->rangeModeEnabled) {
            // Handle range selection.
            if (d->sectionData->selectFromDate.isNull() && d->sectionData->selectToDate.isNull()) {
                // First click starts a range.
                d->sectionData->selectFromDate = dateFromItem;
                emit dateRangeSelected(d->sectionData->selectFromDate, d->sectionData->selectToDate);
            } else if (!d->sectionData->selectFromDate.isNull() && d->sectionData->selectToDate.isNull()) {
                // Second click completes and orders the range.
                if (dateFromItem < d->sectionData->selectFromDate) {
                    qSwap(d->sectionData->selectFromDate, dateFromItem);
                }
                d->sectionData->selectToDate = dateFromItem;
                emit dateRangeSelected(d->sectionData->selectFromDate, d->sectionData->selectToDate);
            } else {
                // A new click restarts the range.
                d->sectionData->selectFromDate = dateFromItem;
                d->sectionData->selectToDate = QDate(); // Clear the end date.
                emit dateRangeSelected(d->sectionData->selectFromDate, d->sectionData->selectToDate);
            }
        } else {
            d->sectionData->selectedDate = dateFromItem;
            emit dateSelected(dateFromItem);
        }
    }
}

/**
 * @brief Updates the displayed month labels.
 */
void CalendarDateSelector::updateCurrentDate() const {
    d->dateYearLabel->setText(d->m_yearLabelFormatter(d->curDisplayDate));
    d->dateMonthLabel->setText(d->m_monthLabelFormatter(d->curDisplayDate));
}

/** @brief Returns the selected date. */
QDate CalendarDateSelector::selectedDate() const {
    return d->sectionData->selectedDate;
}

/** @brief Sets the selected date without activating it. */
void CalendarDateSelector::setSelectedDate(const QDate& date) {
    d->sectionData->selectedDate = date;
    if (date.isValid())
        setCurrentDisplayDate(date);
    refreshSelection();
}

/** @brief Returns whether range selection is enabled. */
bool CalendarDateSelector::rangeMode() const {
    return d->sectionData->rangeModeEnabled;
}

/** @brief Enables single-date or range selection. */
void CalendarDateSelector::setRangeMode(bool enabled) {
    d->sectionData->rangeModeEnabled = enabled;
    refreshSelection();
}

/** @brief Sets an ordered date range, or clears it when both dates are invalid. */
void CalendarDateSelector::setSelectedRange(const QDate& from, const QDate& to) {
    if (from.isValid() != to.isValid() || (from.isValid() && from > to))
        return;
    d->sectionData->selectFromDate = from;
    d->sectionData->selectToDate = to;
    if (from.isValid())
        setCurrentDisplayDate(from);
    refreshSelection();
}

/** @brief Repaints shared selection changes without rebuilding the month. */
void CalendarDateSelector::refreshSelection() {
    d->dateTable->viewport()->update();
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarDateSelector::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateSelector::setCalendarStyle(const CalendarAppearance& style) {
    if (d->m_themeAdapter) {
        d->m_themeAdapter->setUserAppearance(style);
        return;
    }
    d->m_calendarStyle = style;
    applyVisualAppearance(style);
}

QString CalendarDateSelector::styleRole() const {
    return d->m_themeAdapter ? d->m_themeAdapter->styleRole() : QString();
}

void CalendarDateSelector::setStyleRole(const QString& role) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setStyleRole(role);
}

ThemeContext* CalendarDateSelector::themeContext() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeContext() : nullptr;
}

void CalendarDateSelector::setThemeContext(ThemeContext* context) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setThemeContext(context);
}

const ThemeBinding* CalendarDateSelector::themeBinding() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeBinding() : nullptr;
}

const ResolvedStyleV2& CalendarDateSelector::resolvedStyle() const {
    static const ResolvedStyleV2 empty;
    return d->m_themeAdapter ? d->m_themeAdapter->resolvedStyle() : empty;
}

void CalendarDateSelector::resetThemeOverrides() {
    if (d->m_themeAdapter)
        d->m_themeAdapter->resetThemeOverrides();
}

bool CalendarDateSelector::event(QEvent* event) {
    const QEvent::Type type = event->type();
    QPointer<CalendarDateSelector> selfGuard(this);
    const bool handled = QWidget::event(event);
    if (selfGuard && d && type == QEvent::ParentChange && d->m_themeAdapter)
        d->m_themeAdapter->handleParentChange();
    return handled;
}

void CalendarDateSelector::applyVisualAppearance(const CalendarAppearance& style) {
    setAttribute(Qt::WA_StyledBackground);
    setProperty("calendarSelector", true);
    setStyleSheet(style.selectorStyleSheet());
    d->dateItemDelegate->setCalendarStyle(style);
    d->dateTable->setFont(style.itemFont);
    d->dateTable->horizontalHeader()->setFont(style.titleFont);
    d->dateTable->setStyleSheet(style.dateStyleSheet());
    d->dateTable->viewport()->update();
    QWidget* anchor = d->m_themeAdapter && d->m_themeAdapter->themeBinding()
        ? d->m_themeAdapter->themeBinding()->anchorWidget()
        : nullptr;
    CalendarStyleUtils::applyChildren(this, style, anchor);
    update();
}

} // namespace animatedwidgets
