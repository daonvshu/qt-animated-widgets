#include "animatedwidgets/calendars/calendardatetimeselectpopup.h"

#include "animatedwidgets/calendars/calendarmonthselectpopup.h"
#include "animatedwidgets/calendars/calendaryearselectpopup.h"

#include "animatedwidgets/calendars/calendardateselector.h"
#include "animatedwidgets/calendars/calendartimeselector.h"

#include "animatedwidgets/buttons/filledbutton.h"

#include <QBoxLayout>
#include <QLabel>
#include <QPointer>
#include <QSharedPointer>
#include <QVariant>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"

namespace animatedwidgets {

struct CalendarDateTimeSelectPopup::Private {
    CalendarStyle m_calendarStyle;
    QSharedPointer<struct CalendarSectionData> sectionData;
    class CalendarDateSelector* dateSelector = nullptr;
    class CalendarTimeSelector* timeSelector = nullptr;
    QLabel* dateTimeLabel = nullptr;
    QString dateFormat = QStringLiteral("yyyy-MM-dd");
    QString timeFormat = QStringLiteral("HH:mm:ss");
    std::function<QString(const QDateTime&)> m_dateTimeLabelFormatter;
};

CalendarDateTimeSelectPopup::CalendarDateTimeSelectPopup(QWidget* parent)
    : BasePopupDlg(parent)
    , d(new Private)
{
    d->m_dateTimeLabelFormatter = [this](const QDateTime& value) {
        QString text;
        if (!d->dateFormat.isEmpty())
            text += value.date().toString(d->dateFormat) + QStringLiteral(" ");
        if (!d->timeFormat.isEmpty())
            text += value.time().toString(d->timeFormat);
        return text;
    };
    d->sectionData = QSharedPointer<CalendarSectionData>::create();

    setObjectName("CalendarDateTimeSelectPopup");

    auto vLayout = new QVBoxLayout(this);
    vLayout->setSpacing(0);
    vLayout->setContentsMargins(0, 0, 0, 0);

    {
        auto hLayout = new QHBoxLayout;
        hLayout->setSpacing(0);
        hLayout->setContentsMargins(0, 0, 0, 0);

        d->dateSelector = new CalendarDateSelector(this);
        d->dateSelector->setSectionData(d->sectionData);
        d->dateSelector->setCurrentDisplayDate(QDate::currentDate());
        d->dateSelector->setMinimumWidth(280);
        connect(d->dateSelector, &CalendarDateSelector::dateSelected, this, [this](const QDate&) {
            updateDateTimeLabel();
        });
        connect(d->dateSelector, &CalendarDateSelector::yearClicked, this, &CalendarDateTimeSelectPopup::showYearSelector);
        connect(d->dateSelector, &CalendarDateSelector::monthClicked, this, &CalendarDateTimeSelectPopup::showMonthSelector);
        hLayout->addWidget(d->dateSelector);

        auto hLine = new QFrame(this);
        hLine->setFixedWidth(1);
        hLine->setObjectName(QStringLiteral("calendarSeparator"));
        hLine->setProperty("calendarVerticalSeparator", true);
        hLayout->addWidget(hLine);

        d->timeSelector = new CalendarTimeSelector(this);
        d->timeSelector->setCurrentTime(d->sectionData->selectedTime);
        connect(d->timeSelector, &CalendarTimeSelector::timeChanged, this, [this](const QTime& time) {
            d->sectionData->selectedTime = time;
            updateDateTimeLabel();
        });
        hLayout->addWidget(d->timeSelector);

        vLayout->addLayout(hLayout);
    }

    auto vLine = new QFrame(this);
    vLine->setFixedHeight(1);
    vLine->setObjectName(QStringLiteral("calendarSeparator"));
    vLayout->addWidget(vLine);

    {
        auto buttonBox = new QWidget(this);
        buttonBox->setStyleSheet("background: transparent;");
        buttonBox->setMinimumHeight(42);
        auto layout = new QHBoxLayout(buttonBox);
        layout->setSpacing(0);
        layout->setContentsMargins(12, 0, 12, 0);

        d->dateTimeLabel = new QLabel(this);
        d->dateTimeLabel->setObjectName(QStringLiteral("calendarValueLabel"));
        d->dateTimeLabel->setFont(d->m_calendarStyle.itemFont);
        layout->addWidget(d->dateTimeLabel);

        layout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
        auto confirmBtn = new FilledButton(this);
        connect(confirmBtn, &FilledButton::clicked, this, [this] {
            QPointer<CalendarDateTimeSelectPopup> guard(this);
            emit datetimeSelected(QDateTime(d->sectionData->selectedDate, d->sectionData->selectedTime));
            if (guard)
                close();
        });
        confirmBtn->setText(tr("Apply"));
        confirmBtn->setMinimumSize(46, 24);
        layout->addWidget(confirmBtn);

        vLayout->addWidget(buttonBox);
    }

    vLayout->setStretch(0, 1);

    constexpr int dateSelectorWidth = 280;
    constexpr int dateSelectorHeight = 40 + 1 + 226;
    constexpr int timeSelectorWidth = 192;
    constexpr int actionHeight = 42;
    resizeContent(dateSelectorWidth + 1 + timeSelectorWidth, dateSelectorHeight + 1 + actionHeight);
    showArrow(true);
    updateDateTimeLabel();
    setCalendarStyle(d->m_calendarStyle);
}

CalendarDateTimeSelectPopup::~CalendarDateTimeSelectPopup() = default;

void CalendarDateTimeSelectPopup::setSelectedDatetime(const QDateTime& datetime) const {
    if (!datetime.isValid())
        return;
    d->sectionData->selectedDate = datetime.date();
    d->sectionData->selectedTime = datetime.time();
    d->dateSelector->setCurrentDisplayDate(datetime.date());
    d->timeSelector->setCurrentTime(datetime.time());
    updateDateTimeLabel();
}

void CalendarDateTimeSelectPopup::setDateFormat(const QString& format) {
    d->dateFormat = format;
    updateDateTimeLabel();
}

void CalendarDateTimeSelectPopup::setTimeFormat(const QString& format) {
    d->timeFormat = format;
    d->timeSelector->setTimeFormat(format);
    int col = 3;
    if (!format.contains("H") && !format.contains("h")) {
        col--;
    }
    if (!format.contains("m")) {
        col--;
    }
    if (!format.contains("s")) {
        col--;
    }
    resizeContent(280 + 1 + 64 * col, 40 + 2 + 226 + 42);
    updateDateTimeLabel();
}

void CalendarDateTimeSelectPopup::setDateTimeLabelFormatter(const std::function<QString(const QDateTime&)>& formatter) {
    d->m_dateTimeLabelFormatter = formatter ? formatter : [this](const QDateTime& value) {
        QString text;
        if (!d->dateFormat.isEmpty())
            text += value.date().toString(d->dateFormat) + QStringLiteral(" ");
        if (!d->timeFormat.isEmpty())
            text += value.time().toString(d->timeFormat);
        return text;
    };
    updateDateTimeLabel();
}

void CalendarDateTimeSelectPopup::showYearSelector() {
    auto popup = new CalendarYearSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->setCurrentYear(d->dateSelector->currentDisplayDate().year());
    popup->moveToTargetBottom(d->dateSelector->yearTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarYearSelectPopup::yearSelected, this, [this](int year) {
        d->dateSelector->setCurrentDisplayDate(QDate(year, d->dateSelector->currentDisplayDate().month(), 1));
    });
}

void CalendarDateTimeSelectPopup::showMonthSelector() {
    auto popup = new CalendarMonthSelectPopup(this);
    popup->setCalendarStyle(d->m_calendarStyle);
    popup->setCurrentDate(d->dateSelector->currentDisplayDate());
    popup->moveToTargetBottom(d->dateSelector->monthTarget(), Qt::AlignLeft, 0);
    popup->show();
    connect(popup, &CalendarMonthSelectPopup::monthSelected, this, [this](int month) {
        d->dateSelector->setCurrentDisplayDate(QDate(d->dateSelector->currentDisplayDate().year(), month, 1));
    });
}

void CalendarDateTimeSelectPopup::updateDateTimeLabel() const {
    d->dateTimeLabel->setText(d->m_dateTimeLabelFormatter(QDateTime(d->sectionData->selectedDate, d->sectionData->selectedTime)));
}

/** @brief Returns the current calendar appearance configuration. */
CalendarStyle CalendarDateTimeSelectPopup::calendarStyle() const {
    return d->m_calendarStyle;
}

ScrollBarStyle CalendarDateTimeSelectPopup::scrollBarStyle() const {
    return d->timeSelector->scrollBarStyle();
}

void CalendarDateTimeSelectPopup::setScrollBarStyle(const ScrollBarStyle& style) {
    d->m_calendarStyle.scrollbarStyle = style;
    d->timeSelector->setScrollBarStyle(style);
}

QString CalendarDateTimeSelectPopup::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void CalendarDateTimeSelectPopup::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void CalendarDateTimeSelectPopup::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarDateTimeSelectPopup::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void CalendarDateTimeSelectPopup::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void CalendarDateTimeSelectPopup::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarDateTimeSelectPopup::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void CalendarDateTimeSelectPopup::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void CalendarDateTimeSelectPopup::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarDateTimeSelectPopup::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void CalendarDateTimeSelectPopup::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void CalendarDateTimeSelectPopup::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void CalendarDateTimeSelectPopup::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void CalendarDateTimeSelectPopup::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void CalendarDateTimeSelectPopup::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void CalendarDateTimeSelectPopup::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void CalendarDateTimeSelectPopup::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void CalendarDateTimeSelectPopup::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool CalendarDateTimeSelectPopup::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void CalendarDateTimeSelectPopup::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void CalendarDateTimeSelectPopup::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int CalendarDateTimeSelectPopup::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void CalendarDateTimeSelectPopup::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double CalendarDateTimeSelectPopup::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void CalendarDateTimeSelectPopup::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarDateTimeSelectPopup::setCalendarStyle(const CalendarStyle& style) {
    d->m_calendarStyle = style;
    setStyleSheet(style.popupStyleSheet(objectName()));
    setShadowCornerRadius(qMax(0, style.popupCornerRadius));
    setShadowColor(style.shadowColor);
    arrowFilledColor = style.popupBackground;
    setShadowRadius(style.shadowVisible ? qMax(0, style.shadowRadius) : 0);
    setShadowEdges(style.shadowVisible ? Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge) : Qt::Edges());
    showArrow(style.arrowVisible);
    d->dateSelector->setCalendarStyle(style);
    d->timeSelector->setCalendarStyle(style);
    d->dateTimeLabel->setFont(style.itemFont);
    CalendarStyleUtils::applyChildren(this, style);
    update();
}

} // namespace animatedwidgets
