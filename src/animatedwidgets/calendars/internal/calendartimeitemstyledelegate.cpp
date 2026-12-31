#include "animatedwidgets/calendars/internal/calendartimeitemstyledelegate.h"

#include <QPainter>
#include <QStyleOptionViewItem>

namespace animatedwidgets {

void CalendarTimeItemStyleDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    //draw background
    painter->save();

    painter->setPen(Qt::NoPen);
    if (option.state.testFlag(QStyle::State_Selected)) {
        painter->setBrush(m_calendarStyle.timeSelectedBackground);
    } else if (option.state.testFlag(QStyle::State_MouseOver)) {
        painter->setBrush(m_calendarStyle.timeHoverBackground);
    } else {
        painter->setBrush(m_calendarStyle.timeBackground);
    }
    const QRectF backgroundRect = QRectF(option.rect).marginsRemoved(QMarginsF(m_calendarStyle.timeContentPadding));
    painter->drawRoundedRect(backgroundRect, qMax(0, m_calendarStyle.timeCornerRadius), qMax(0, m_calendarStyle.timeCornerRadius));

    painter->restore();

    painter->save();

    painter->setFont(m_calendarStyle.itemFont);
    QColor content = m_calendarStyle.content;
    if (!option.state.testFlag(QStyle::State_Enabled))
        content = m_calendarStyle.disabledContent;
    else if (option.state.testFlag(QStyle::State_Selected))
        content = m_calendarStyle.timeSelectedContent;
    else if (option.state.testFlag(QStyle::State_MouseOver) && m_calendarStyle.hoverContent.isValid())
        content = m_calendarStyle.hoverContent;
    painter->setPen(content);
    painter->drawText(backgroundRect, Qt::AlignCenter, index.data(Qt::DisplayRole).toString());

    painter->restore();
    painter->restore();
}

QSize CalendarTimeItemStyleDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const {
    return {0, qMax(1, m_calendarStyle.timeItemHeight)};
}

/** @brief Sets the appearance used for subsequent painting. */
void CalendarTimeItemStyleDelegate::setCalendarStyle(const CalendarAppearance& style) {
    m_calendarStyle = style;
}

} // namespace animatedwidgets
