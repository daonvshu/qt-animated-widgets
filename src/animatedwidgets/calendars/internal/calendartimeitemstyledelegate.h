#pragma once

#include "animatedwidgets/calendars/calendarappearance.h"

#include <QStyledItemDelegate>

namespace animatedwidgets {

class CalendarTimeItemStyleDelegate : public QStyledItemDelegate {
public:
    /** @brief Sets the appearance used for subsequent painting. */
    void setCalendarStyle(const CalendarAppearance& style);

    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex& index) const override;

private:
    CalendarAppearance m_calendarStyle;
};

} // namespace animatedwidgets
