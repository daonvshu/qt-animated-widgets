#include "animatedwidgets/labels/multilinelabel.h"

#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QPainter>
#include <QStyleOption>
#include <QTextLayout>
#include <QtMath>

namespace animatedwidgets {

MultilineLabel::MultilineLabel(QWidget* parent)
    : QWidget(parent)
{
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred, QSizePolicy::Label);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

QString MultilineLabel::text() const {
    return m_text;
}

void MultilineLabel::setText(const QString& text) {
    if (m_text == text)
        return;

    const bool usesTextForAccessibleName = accessibleName().isEmpty() || accessibleName() == m_text;
    m_text = text;
    if (usesTextForAccessibleName)
        setAccessibleName(text);
    updateGeometry();
    update();
}

int MultilineLabel::maximumLineCount() const {
    return m_maximumLineCount;
}

void MultilineLabel::setMaximumLineCount(int count) {
    count = qMax(0, count);
    if (m_maximumLineCount == count)
        return;

    m_maximumLineCount = count;
    updateGeometry();
    update();
}

Qt::Alignment MultilineLabel::alignment() const {
    return m_alignment;
}

void MultilineLabel::setAlignment(Qt::Alignment alignment) {
    if (m_alignment == alignment)
        return;

    m_alignment = alignment;
    update();
}

Qt::TextElideMode MultilineLabel::elideMode() const {
    return m_elideMode;
}

void MultilineLabel::setElideMode(Qt::TextElideMode mode) {
    if (m_elideMode == mode)
        return;

    m_elideMode = mode;
    update();
}

int MultilineLabel::contentHorizontalPadding() const {
    return m_horizontalPadding;
}

void MultilineLabel::setContentHorizontalPadding(int padding) {
    padding = qMax(0, padding);
    if (m_horizontalPadding == padding)
        return;

    m_horizontalPadding = padding;
    updateGeometry();
    update();
}

int MultilineLabel::contentVerticalPadding() const {
    return m_verticalPadding;
}

void MultilineLabel::setContentVerticalPadding(int padding) {
    padding = qMax(0, padding);
    if (m_verticalPadding == padding)
        return;

    m_verticalPadding = padding;
    updateGeometry();
    update();
}

QSize MultilineLabel::sizeHint() const {
    const auto margins = textMargins();
    const auto preferredTextSize = fontMetrics().size(0, layoutText().replace(QChar::LineSeparator, QLatin1Char('\n')));
    const int width = preferredTextSize.width() + margins.left() + margins.right();
    return QSize(width, heightForWidth(width));
}

QSize MultilineLabel::minimumSizeHint() const {
    const auto margins = textMargins();
    return QSize(margins.left() + margins.right(), fontMetrics().height() + margins.top() + margins.bottom());
}

int MultilineLabel::heightForWidth(int width) const {
    const auto margins = textMargins();
    QTextLayout layout(layoutText(), font(), this);
    const int contentWidth = qMax(1, width - margins.left() - margins.right());
    return qCeil(layoutLines(layout, contentWidth)) + margins.top() + margins.bottom();
}

void MultilineLabel::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange || event->type() == QEvent::StyleChange) {
        updateGeometry();
        update();
    }
}

void MultilineLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    QStyleOption background;
    background.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &background, &painter, this);

    const QRect area = rect().marginsRemoved(textMargins());
    if (area.isEmpty() || m_text.isEmpty())
        return;

    QTextLayout layout(layoutText(), font(), this);
    const qreal height = layoutLines(layout, area.width());
    qreal top = area.top();
    if (m_alignment.testFlag(Qt::AlignBottom))
        top += area.height() - height;
    else if (m_alignment.testFlag(Qt::AlignVCenter))
        top += (area.height() - height) / 2;
    top = qMax<qreal>(area.top(), top);

    painter.setClipRect(area);
    painter.setPen(palette().color(QPalette::WindowText));
    painter.setFont(font());
    for (int index = 0; index < layout.lineCount(); ++index) {
        const auto line = layout.lineAt(index);
        const bool lastLine = index == layout.lineCount() - 1;
        if (lastLine && line.textStart() + line.textLength() < layout.text().size() && m_elideMode != Qt::ElideNone) {
            const auto horizontal = QStyle::visualAlignment(layoutDirection(), m_alignment) & Qt::AlignHorizontal_Mask;
            const int direction = layoutDirection() == Qt::RightToLeft ? Qt::TextForceRightToLeft : Qt::TextForceLeftToRight;
            painter.drawText(QRectF(area.left(), top + line.y(), area.width(), line.height()),
                             int(horizontal) | Qt::AlignTop | Qt::TextSingleLine | direction,
                             elidedLine(layout.text().mid(line.textStart()), area.width()));
        } else {
            line.draw(&painter, QPointF(area.left(), top));
        }
    }
}

QMargins MultilineLabel::textMargins() const {
    ensurePolished();
    QStyleOptionFrame option;
    option.initFrom(this);
    option.frameShape = QFrame::NoFrame;

    // Qt's frame contents include the stylesheet's margin, border and padding.
    const QRect content = style()->subElementRect(QStyle::SE_ShapedFrameContents, &option, this);
    const QMargins styledMargins(content.left() - option.rect.left(), content.top() - option.rect.top(),
                                 option.rect.right() - content.right(), option.rect.bottom() - content.bottom());
    return contentsMargins() + styledMargins + QMargins(m_horizontalPadding, m_verticalPadding, m_horizontalPadding, m_verticalPadding);
}

QString MultilineLabel::layoutText() const {
    QString text = m_text;
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QChar::LineSeparator);
    text.replace(QLatin1Char('\n'), QChar::LineSeparator);
    return text;
}

qreal MultilineLabel::layoutLines(QTextLayout& layout, int width) const {
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setTextDirection(layoutDirection());
    option.setAlignment(QStyle::visualAlignment(layoutDirection(), m_alignment) & Qt::AlignHorizontal_Mask);
    layout.setTextOption(option);

    qreal height = 0;
    layout.beginLayout();
    while (m_maximumLineCount == 0 || layout.lineCount() < m_maximumLineCount) {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;

        line.setLineWidth(width);
        line.setPosition(QPointF(0, height));
        height += line.height();
    }
    layout.endLayout();
    return qMax<qreal>(fontMetrics().height(), height);
}

QString MultilineLabel::elidedLine(const QString& tail, int width) const {
    QString text = tail;
    text.replace(QChar::LineSeparator, QLatin1Char(' '));
    const auto metrics = fontMetrics();
    const int textWidth = metrics.horizontalAdvance(text);
    if (textWidth > width)
        return metrics.elidedText(text, m_elideMode, width);

    // A hard line break can overflow the line limit even if the remaining characters fit.
    const QString ellipsis(QChar(0x2026));
    if (metrics.horizontalAdvance(ellipsis) > width)
        return {};
    if (textWidth <= metrics.horizontalAdvance(ellipsis))
        return ellipsis;
    return metrics.elidedText(text, m_elideMode, textWidth - 1);
}

} // namespace animatedwidgets
