#include "animatedwidgets/calendars/calendartimeselector.h"
#include "animatedwidgets/calendars/internal/calendartimeitemstyledelegate.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QBoxLayout>
#include <QLabel>
#include <QListView>
#include <QStandardItemModel>
#include <QStyle>
#include <QVariant>

#include "animatedwidgets/calendars/internal/calendarstyleutils.h"
#include "animatedwidgets/calendars/internal/calendarthemebridge.h"

#include <QEvent>
#include <QPointer>
#include <memory>

namespace animatedwidgets {

struct CalendarTimeSelector::Private {
    static bool hasExplicitScrollBarSettings(const CalendarAppearance& style) {
        if (style.scrollbarStyle)
            return true;

        const CalendarAppearance defaults;
        return style.scrollbarHandle != defaults.scrollbarHandle
            || style.scrollbarWidth != defaults.scrollbarWidth
            || style.scrollbarCornerRadius != defaults.scrollbarCornerRadius
            || style.scrollbarMinimumHandleHeight != defaults.scrollbarMinimumHandleHeight
            || style.scrollbarHandlePadding != defaults.scrollbarHandlePadding;
    }

    CalendarAppearance m_calendarStyle;
    std::unique_ptr<CalendarSelectorThemeAdapter> m_themeAdapter;

    QTime currentSelectedTime{ 0, 0, 0 };

    QLabel* timeLabel = nullptr;
    QListView* hourSl = nullptr;
    QListView* minuteSl = nullptr;
    QListView* secondSl = nullptr;
    QString timeFormat = "HH:mm:ss";
    std::function<QString(const QTime&)> m_timeLabelFormatter;
    bool m_scrollBarStyleOverridden = false;
    bool m_scrollBarStyleSheetApplied = false;
};

CalendarTimeSelector::CalendarTimeSelector(QWidget* parent)
    : QWidget(parent)
    , d(new Private)
{
    d->m_timeLabelFormatter = [this](const QTime& time) { return time.toString(d->timeFormat); };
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
    vLayout->addWidget(createTimeSelector());
    vLayout->setStretch(2, 1);

    const auto initialScrollBarStyle = d->m_calendarStyle.timeScrollBarStyle();
    for (auto* list : {d->hourSl, d->minuteSl, d->secondSl}) {
        if (auto* scrollBar = qobject_cast<ScrollBar*>(list->verticalScrollBar()))
            scrollBar->setScrollBarStyle(initialScrollBarStyle);
    }

    applyVisualAppearance(d->m_calendarStyle);
    d->m_themeAdapter = std::make_unique<CalendarSelectorThemeAdapter>(
        this, &d->m_calendarStyle, [this](const CalendarAppearance& style) { applyVisualAppearance(style); });
}

CalendarTimeSelector::~CalendarTimeSelector() = default;

/**
 * @brief Sets the selected time.
 * @param time
 */
void CalendarTimeSelector::setCurrentTime(const QTime& time) {
    if (!time.isValid() || d->currentSelectedTime == time)
        return;
    d->currentSelectedTime = time;
    updateTimeLabel();

    d->hourSl->setCurrentIndex(d->hourSl->model()->index(time.hour(), 0));
    d->minuteSl->setCurrentIndex(d->minuteSl->model()->index(time.minute(), 0));
    d->secondSl->setCurrentIndex(d->secondSl->model()->index(time.second(), 0));
    emit timeChanged(time);
}

/**
 * @brief Sets the display format.
 * @param format
 */
void CalendarTimeSelector::setTimeFormat(const QString& format) {
    d->timeFormat = format;
    d->hourSl->setVisible(format.contains("H") || format.contains("h"));
    d->minuteSl->setVisible(format.contains("m"));
    d->secondSl->setVisible(format.contains("s"));
    updateTimeLabel();
}

void CalendarTimeSelector::setTimeLabelFormatter(const std::function<QString(const QTime&)>& formatter) {
    d->m_timeLabelFormatter = formatter ? formatter : [this](const QTime& time) { return time.toString(d->timeFormat); };
    updateTimeLabel();
}

/**
 * @brief Creates the header.
 * @return
 */
QWidget* CalendarTimeSelector::createTitle() {
    d->timeLabel = new QLabel("00:00:00", this);
    d->timeLabel->setFont(d->m_calendarStyle.titleFont);
    d->timeLabel->setAlignment(Qt::AlignCenter);
    d->timeLabel->setMinimumHeight(40);
    return d->timeLabel;
}

/**
 * @brief Creates the time lists.
 * @return
 */
QWidget* CalendarTimeSelector::createTimeSelector() {
    auto timeSelectorBox = new QWidget(this);

    auto hLayout = new QHBoxLayout(timeSelectorBox);
    hLayout->setContentsMargins(0, 2, 0, 0);
    hLayout->setSpacing(0);

    d->hourSl = new QListView(timeSelectorBox);
    d->hourSl->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    d->hourSl->setMouseTracking(true);
    d->hourSl->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ScrollBar::installOn(*d->hourSl, Qt::Vertical);
    SmoothScrolling::install(d->hourSl);
    d->hourSl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    d->hourSl->setItemDelegate(new CalendarTimeItemStyleDelegate(d->hourSl));
    auto model = new QStandardItemModel(this);
    d->hourSl->setModel(model);
    for (int i = 0; i < 24; i++) {
        auto item = new QStandardItem(QString("%1").arg(i, 2, 10, QLatin1Char('0')));
        model->appendRow(item);
    }
    d->hourSl->setCurrentIndex(d->hourSl->model()->index(d->currentSelectedTime.hour(), 0));
    connect(d->hourSl, &QListView::clicked, this, [this](const QModelIndex& index) {
        d->currentSelectedTime.setHMS(index.data().toInt(), d->currentSelectedTime.minute(), d->currentSelectedTime.second());
        updateTimeLabel();
        emit timeChanged(d->currentSelectedTime);
    });
    hLayout->addWidget(d->hourSl);

    d->minuteSl = new QListView(timeSelectorBox);
    d->minuteSl->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    d->minuteSl->setMouseTracking(true);
    d->minuteSl->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ScrollBar::installOn(*d->minuteSl, Qt::Vertical);
    SmoothScrolling::install(d->minuteSl);
    d->minuteSl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    d->minuteSl->setItemDelegate(new CalendarTimeItemStyleDelegate(d->minuteSl));
    model = new QStandardItemModel(this);
    d->minuteSl->setModel(model);
    for (int i = 0; i < 60; i++) {
        auto item = new QStandardItem(QString("%1").arg(i, 2, 10, QLatin1Char('0')));
        model->appendRow(item);
    }
    d->minuteSl->setCurrentIndex(d->minuteSl->model()->index(d->currentSelectedTime.minute(), 0));
    connect(d->minuteSl, &QListView::clicked, this, [this](const QModelIndex& index) {
        d->currentSelectedTime.setHMS(d->currentSelectedTime.hour(), index.data().toInt(), d->currentSelectedTime.second());
        updateTimeLabel();
        emit timeChanged(d->currentSelectedTime);
    });
    hLayout->addWidget(d->minuteSl);

    d->secondSl = new QListView(timeSelectorBox);
    d->secondSl->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    d->secondSl->setMouseTracking(true);
    d->secondSl->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ScrollBar::installOn(*d->secondSl, Qt::Vertical);
    SmoothScrolling::install(d->secondSl);
    d->secondSl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    d->secondSl->setItemDelegate(new CalendarTimeItemStyleDelegate(d->secondSl));
    model = new QStandardItemModel(this);
    d->secondSl->setModel(model);
    for (int i = 0; i < 60; i++) {
        auto item = new QStandardItem(QString("%1").arg(i, 2, 10, QLatin1Char('0')));
        model->appendRow(item);
    }
    d->secondSl->setCurrentIndex(d->secondSl->model()->index(d->currentSelectedTime.second(), 0));
    connect(d->secondSl, &QListView::clicked, this, [this](const QModelIndex& index) {
        d->currentSelectedTime.setHMS(d->currentSelectedTime.hour(), d->currentSelectedTime.minute(), index.data().toInt());
        updateTimeLabel();
        emit timeChanged(d->currentSelectedTime);
    });
    hLayout->addWidget(d->secondSl);

    return timeSelectorBox;
}

void CalendarTimeSelector::updateTimeLabel() const {
    d->timeLabel->setText(d->m_timeLabelFormatter(d->currentSelectedTime));
}

/** @brief Returns the currently selected time. */
QTime CalendarTimeSelector::currentTime() const {
    return d->currentSelectedTime;
}

/** @brief Returns the display format used by the time selector. */
QString CalendarTimeSelector::displayTimeFormat() const {
    return d->timeFormat;
}

/** @brief Returns the current calendar appearance configuration. */
CalendarAppearance CalendarTimeSelector::calendarStyle() const {
    return d->m_calendarStyle;
}

/** @brief Applies an appearance configuration to this control and its calendar children. */
void CalendarTimeSelector::setCalendarStyle(const CalendarAppearance& style) {
    if (d->m_themeAdapter) {
        d->m_themeAdapter->setUserAppearance(style);
        return;
    }
    d->m_calendarStyle = style;
    applyVisualAppearance(style);
}

QString CalendarTimeSelector::styleRole() const {
    return d->m_themeAdapter ? d->m_themeAdapter->styleRole() : QString();
}

void CalendarTimeSelector::setStyleRole(const QString& role) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setStyleRole(role);
}

ThemeContext* CalendarTimeSelector::themeContext() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeContext() : nullptr;
}

void CalendarTimeSelector::setThemeContext(ThemeContext* context) {
    if (d->m_themeAdapter)
        d->m_themeAdapter->setThemeContext(context);
}

const ThemeBinding* CalendarTimeSelector::themeBinding() const {
    return d->m_themeAdapter ? d->m_themeAdapter->themeBinding() : nullptr;
}

const ResolvedStyleV2& CalendarTimeSelector::resolvedStyle() const {
    static const ResolvedStyleV2 empty;
    return d->m_themeAdapter ? d->m_themeAdapter->resolvedStyle() : empty;
}

void CalendarTimeSelector::resetThemeOverrides() {
    if (d->m_themeAdapter)
        d->m_themeAdapter->resetThemeOverrides();
}

bool CalendarTimeSelector::event(QEvent* event) {
    const QEvent::Type type = event->type();
    QPointer<CalendarTimeSelector> selfGuard(this);
    const bool handled = QWidget::event(event);
    if (selfGuard && d && type == QEvent::ParentChange && d->m_themeAdapter)
        d->m_themeAdapter->handleParentChange();
    return handled;
}

void CalendarTimeSelector::applyVisualAppearance(const CalendarAppearance& style) {
    setAttribute(Qt::WA_StyledBackground);
    setProperty("calendarSelector", true);
    setStyleSheet(style.selectorStyleSheet());
    for (auto* list : {d->hourSl, d->minuteSl, d->secondSl}) {
        list->setFont(style.itemFont);
        list->setStyleSheet(style.timeListStyleSheet());
        static_cast<CalendarTimeItemStyleDelegate*>(list->itemDelegate())->setCalendarStyle(style);
        list->doItemsLayout();
        list->viewport()->update();
    }
    applyScrollBarStyle();
    QWidget* anchor = d->m_themeAdapter && d->m_themeAdapter->themeBinding()
        ? d->m_themeAdapter->themeBinding()->anchorWidget()
        : nullptr;
    CalendarStyleUtils::applyChildren(this, style, anchor);
    update();
}

ScrollBarAppearance CalendarTimeSelector::scrollBarStyle() const {
    if (Private::hasExplicitScrollBarSettings(d->m_calendarStyle))
        return d->m_calendarStyle.timeScrollBarStyle();

    if (d->hourSl) {
        if (const auto* scrollBar = qobject_cast<ScrollBar*>(d->hourSl->verticalScrollBar()))
            return scrollBar->scrollBarStyle();
    }
    return d->m_calendarStyle.timeScrollBarStyle();
}

void CalendarTimeSelector::setScrollBarStyle(const ScrollBarAppearance& style) {
    d->m_calendarStyle.scrollbarStyle = style;
    applyScrollBarStyle();
}

QString CalendarTimeSelector::scrollBarHandleNormal() const {
    return scrollBarStyle().handleNormalCss();
}

void CalendarTimeSelector::setScrollBarHandleNormal(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalCss(value);
    setScrollBarStyle(style);
}

void CalendarTimeSelector::setScrollBarHandleNormal(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleNormalFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarTimeSelector::scrollBarHandleHover() const {
    return scrollBarStyle().handleHoverCss();
}

void CalendarTimeSelector::setScrollBarHandleHover(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverCss(value);
    setScrollBarStyle(style);
}

void CalendarTimeSelector::setScrollBarHandleHover(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleHoverFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarTimeSelector::scrollBarHandlePressed() const {
    return scrollBarStyle().handlePressedCss();
}

void CalendarTimeSelector::setScrollBarHandlePressed(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedCss(value);
    setScrollBarStyle(style);
}

void CalendarTimeSelector::setScrollBarHandlePressed(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandlePressedFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

QString CalendarTimeSelector::scrollBarHandleDisabled() const {
    return scrollBarStyle().handleDisabledCss();
}

void CalendarTimeSelector::setScrollBarHandleDisabled(const QString& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledCss(value);
    setScrollBarStyle(style);
}

void CalendarTimeSelector::setScrollBarHandleDisabled(const QColor& value) {
    auto style = scrollBarStyle();
    style.setHandleDisabledFillValue(value.isValid() ? SurfaceFill::solid(value) : SurfaceFill::none());
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarExtent() const {
    return scrollBarStyle().extent;
}

void CalendarTimeSelector::setScrollBarExtent(int value) {
    auto style = scrollBarStyle();
    style.extent = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarHandleThickness() const {
    return scrollBarStyle().handleThickness;
}

void CalendarTimeSelector::setScrollBarHandleThickness(int value) {
    auto style = scrollBarStyle();
    style.handleThickness = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarMinimumHandleLength() const {
    return scrollBarStyle().minimumHandleLength;
}

void CalendarTimeSelector::setScrollBarMinimumHandleLength(int value) {
    auto style = scrollBarStyle();
    style.minimumHandleLength = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarCornerRadius() const {
    return scrollBarStyle().cornerRadius;
}

void CalendarTimeSelector::setScrollBarCornerRadius(int value) {
    auto style = scrollBarStyle();
    style.cornerRadius = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarEndInset() const {
    return scrollBarStyle().endInset;
}

void CalendarTimeSelector::setScrollBarEndInset(int value) {
    auto style = scrollBarStyle();
    style.endInset = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarAnimationDuration() const {
    return scrollBarStyle().animationDuration;
}

void CalendarTimeSelector::setScrollBarAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.animationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

bool CalendarTimeSelector::scrollBarAutoHideEnabled() const {
    return scrollBarStyle().autoHideEnabled;
}

void CalendarTimeSelector::setScrollBarAutoHideEnabled(bool value) {
    auto style = scrollBarStyle();
    style.autoHideEnabled = value;
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarAutoHideDelay() const {
    return scrollBarStyle().autoHideDelay;
}

void CalendarTimeSelector::setScrollBarAutoHideDelay(int value) {
    auto style = scrollBarStyle();
    style.autoHideDelay = qMax(0, value);
    setScrollBarStyle(style);
}

int CalendarTimeSelector::scrollBarAutoHideAnimationDuration() const {
    return scrollBarStyle().autoHideAnimationDuration;
}

void CalendarTimeSelector::setScrollBarAutoHideAnimationDuration(int value) {
    auto style = scrollBarStyle();
    style.autoHideAnimationDuration = qMax(0, value);
    setScrollBarStyle(style);
}

double CalendarTimeSelector::scrollBarIdleOpacity() const {
    return scrollBarStyle().idleOpacity;
}

void CalendarTimeSelector::setScrollBarIdleOpacity(double value) {
    auto style = scrollBarStyle();
    style.idleOpacity = qBound(0.0, value, 1.0);
    setScrollBarStyle(style);
}

void CalendarTimeSelector::applyScrollBarStyle() {
    const bool hasExplicitStyle = Private::hasExplicitScrollBarSettings(d->m_calendarStyle);
    const bool hasCustomStyleSheet = !d->m_calendarStyle.scrollbarStyleSheet.isEmpty();

    if (hasExplicitStyle) {
        d->m_scrollBarStyleOverridden = true;
        const auto style = d->m_calendarStyle.timeScrollBarStyle();
        for (auto* list : {d->hourSl, d->minuteSl, d->secondSl}) {
            if (auto* scrollBar = qobject_cast<ScrollBar*>(list->verticalScrollBar()))
                scrollBar->setScrollBarStyle(style);
        }
    } else if (d->m_scrollBarStyleOverridden) {
        d->m_scrollBarStyleOverridden = false;
        const auto defaultStyle = d->m_calendarStyle.timeScrollBarStyle();
        for (auto* list : {d->hourSl, d->minuteSl, d->secondSl}) {
            if (auto* scrollBar = qobject_cast<ScrollBar*>(list->verticalScrollBar())) {
                scrollBar->setScrollBarStyle(defaultStyle);
                if (scrollBar->testAttribute(Qt::WA_WState_Polished)) {
                    if (auto* widgetStyle = scrollBar->style()) {
                        widgetStyle->unpolish(scrollBar);
                        widgetStyle->polish(scrollBar);
                    }
                }
            }
        }
    }

    if (hasCustomStyleSheet || d->m_scrollBarStyleSheetApplied) {
        d->m_scrollBarStyleSheetApplied = hasCustomStyleSheet;
        for (auto* list : {d->hourSl, d->minuteSl, d->secondSl}) {
            if (auto* scrollBar = qobject_cast<ScrollBar*>(list->verticalScrollBar()))
                scrollBar->setCustomStyleSheet(d->m_calendarStyle.scrollbarStyleSheet);
        }
    }
}

} // namespace animatedwidgets
