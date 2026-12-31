#include "animatedwidgets/labels/multilinelabel.h"

#include "animatedwidgets/labels/internal/labellayoututils.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QStyleOption>
#include <QTextLayout>
#include <QtMath>

namespace animatedwidgets {

struct MultilineLabel::Private {
    QString m_text;
    int m_maximumLineCount = 2;
    Qt::Alignment m_alignment = Qt::AlignLeading | Qt::AlignVCenter;
    Qt::TextElideMode m_elideMode = Qt::ElideRight;
    int m_horizontalPadding = 0;
    int m_verticalPadding = 0;
};

MultilineLabel::MultilineLabel(QWidget* parent)
    : LabelBase(parent)
    , d(new Private)
{
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred, QSizePolicy::Label);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    initializeLabelTheme(QStringLiteral("MultilineLabel"));
}

MultilineLabel::~MultilineLabel() = default;

QString MultilineLabel::text() const {
    return d->m_text;
}

void MultilineLabel::setText(const QString& text) {
    if (d->m_text == text)
        return;

    const bool usesTextForAccessibleName = accessibleName().isEmpty() || accessibleName() == d->m_text;
    d->m_text = text;
    if (usesTextForAccessibleName)
        setAccessibleName(text);
    updateGeometry();
    update();
}

int MultilineLabel::maximumLineCount() const {
    return d->m_maximumLineCount;
}

void MultilineLabel::setMaximumLineCount(int count) {
    count = qMax(0, count);
    if (d->m_maximumLineCount == count)
        return;

    d->m_maximumLineCount = count;
    updateGeometry();
    update();
}

Qt::Alignment MultilineLabel::alignment() const {
    return d->m_alignment;
}

void MultilineLabel::setAlignment(Qt::Alignment alignment) {
    if (d->m_alignment == alignment)
        return;

    d->m_alignment = alignment;
    update();
}

Qt::TextElideMode MultilineLabel::elideMode() const {
    return d->m_elideMode;
}

void MultilineLabel::setElideMode(Qt::TextElideMode mode) {
    if (d->m_elideMode == mode)
        return;

    d->m_elideMode = mode;
    update();
}

int MultilineLabel::contentHorizontalPadding() const {
    return d->m_horizontalPadding;
}

void MultilineLabel::setContentHorizontalPadding(int padding) {
    padding = qMax(0, padding);
    if (d->m_horizontalPadding == padding)
        return;

    d->m_horizontalPadding = padding;
    updateGeometry();
    update();
}

int MultilineLabel::contentVerticalPadding() const {
    return d->m_verticalPadding;
}

void MultilineLabel::setContentVerticalPadding(int padding) {
    padding = qMax(0, padding);
    if (d->m_verticalPadding == padding)
        return;

    d->m_verticalPadding = padding;
    updateGeometry();
    update();
}

QSize MultilineLabel::sizeHint() const {
    const auto margins = textMargins();
    const auto preferredTextSize = fontMetrics().size(0, layoutText().replace(QChar::LineSeparator, QLatin1Char('\n')));
    const int width = qMin(maximumWidth(), preferredTextSize.width() + margins.left() + margins.right());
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
    LabelBase::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange || event->type() == QEvent::StyleChange) {
        updateGeometry();
        update();
    }
}

void MultilineLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (!drawThemeBackground(painter))
        drawBackground(painter);

    const QRect area = rect().marginsRemoved(textMargins());
    if (area.isEmpty() || d->m_text.isEmpty())
        return;

    drawText(painter, area);
}

void MultilineLabel::drawBackground(QPainter& painter) {
    QStyleOption background;
    background.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &background, &painter, this);
}

void MultilineLabel::drawText(QPainter& painter, const QRect& textRect) {
    QTextLayout layout(layoutText(), font(), this);
    const qreal height = layoutLines(layout, textRect.width());
    qreal top = textRect.top();
    if (d->m_alignment.testFlag(Qt::AlignBottom))
        top += textRect.height() - height;
    else if (d->m_alignment.testFlag(Qt::AlignVCenter))
        top += (textRect.height() - height) / 2;
    top = qMax<qreal>(textRect.top(), top);

    painter.setClipRect(textRect);
    painter.setPen(labelTextColor());
    painter.setFont(font());
    for (int index = 0; index < layout.lineCount(); ++index) {
        const auto line = layout.lineAt(index);
        const bool lastLine = index == layout.lineCount() - 1;
        if (lastLine && line.textStart() + line.textLength() < layout.text().size() && d->m_elideMode != Qt::ElideNone) {
            const auto horizontal = QStyle::visualAlignment(layoutDirection(), d->m_alignment) & Qt::AlignHorizontal_Mask;
            const int direction = layoutDirection() == Qt::RightToLeft ? Qt::TextForceRightToLeft : Qt::TextForceLeftToRight;
            painter.drawText(QRectF(textRect.left(), top + line.y(), textRect.width(), line.height()),
                             int(horizontal) | Qt::AlignTop | Qt::TextSingleLine | direction,
                             elidedLine(layout.text().mid(line.textStart()), textRect.width()));
        } else {
            line.draw(&painter, QPointF(textRect.left(), top));
        }
    }
}

QMargins MultilineLabel::textMargins() const {
    return LabelLayoutUtils::textMargins(*this, d->m_horizontalPadding, d->m_verticalPadding);
}

QString MultilineLabel::layoutText() const {
    QString text = d->m_text;
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QChar::LineSeparator);
    text.replace(QLatin1Char('\n'), QChar::LineSeparator);
    return text;
}

qreal MultilineLabel::layoutLines(QTextLayout& layout, int width) const {
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setTextDirection(layoutDirection());
    option.setAlignment(QStyle::visualAlignment(layoutDirection(), d->m_alignment) & Qt::AlignHorizontal_Mask);
    layout.setTextOption(option);

    qreal height = 0;
    layout.beginLayout();
    while (d->m_maximumLineCount == 0 || layout.lineCount() < d->m_maximumLineCount) {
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
        return metrics.elidedText(text, d->m_elideMode, width);

    // A hard line break can overflow the line limit even if the remaining characters fit.
    const QString ellipsis(QChar(0x2026));
    if (metrics.horizontalAdvance(ellipsis) > width)
        return {};
    if (textWidth <= metrics.horizontalAdvance(ellipsis))
        return ellipsis;
    return metrics.elidedText(text, d->m_elideMode, textWidth - 1);
}

} // namespace animatedwidgets
