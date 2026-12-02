#include "animatedwidgets/labels/marqueelabel.h"

#include "animatedwidgets/utils/labellayoututils.h"

#include <QEvent>
#include <QFontMetrics>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>

#include <limits>

namespace animatedwidgets {

MarqueeLabel::MarqueeLabel(QWidget* parent)
    : LabelBase(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    m_motion.setEasingCurve(QEasingCurve::Linear);
    m_pauseTimer.setSingleShot(true);

    connect(&m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_offset = value.toReal();
        update();
    });
    connect(&m_motion, &QVariantAnimation::finished, this, [this] {
        if (m_atEnd) {
            beginPass();
            return;
        }

        m_atEnd = true;
        m_pauseTimer.start(m_endPause);
    });
    connect(&m_pauseTimer, &QTimer::timeout, this, [this] {
        if (!m_atEnd)
            scrollToOffset(m_textEndOffset);
        else if (m_scrollMode == Continuous)
            scrollToOffset(m_loopOffset);
        else
            beginPass();
    });
}

QString MarqueeLabel::text() const {
    return m_text;
}

void MarqueeLabel::setText(const QString& text) {
    if (m_text == text)
        return;

    const bool usesTextForAccessibleName = accessibleName().isEmpty() || accessibleName() == m_text;
    m_text = text;
    m_singleLineText = text;
    m_singleLineText.replace(QStringLiteral("\r\n"), QStringLiteral(" "));
    m_singleLineText.replace(QLatin1Char('\r'), QLatin1Char(' '));
    m_singleLineText.replace(QLatin1Char('\n'), QLatin1Char(' '));
    m_singleLineText.replace(QChar::LineSeparator, QLatin1Char(' '));
    m_singleLineText.replace(QChar::ParagraphSeparator, QLatin1Char(' '));
    if (usesTextForAccessibleName)
        setAccessibleName(text);
    refreshLayout();
}

Qt::Alignment MarqueeLabel::alignment() const {
    return m_alignment;
}

void MarqueeLabel::setAlignment(Qt::Alignment alignment) {
    m_alignment = alignment;
    update();
}

bool MarqueeLabel::isScrollEnabled() const {
    return m_scrollEnabled;
}

void MarqueeLabel::setScrollEnabled(bool enabled) {
    if (m_scrollEnabled == enabled)
        return;

    m_scrollEnabled = enabled;
    scheduleRestart();
}

MarqueeLabel::ScrollMode MarqueeLabel::scrollMode() const {
    return m_scrollMode;
}

void MarqueeLabel::setScrollMode(ScrollMode mode) {
    if (m_scrollMode == mode)
        return;

    m_scrollMode = mode;
    scheduleRestart();
}

double MarqueeLabel::scrollSpeed() const {
    return m_scrollSpeed;
}

void MarqueeLabel::setScrollSpeed(double speed) {
    speed = qIsFinite(speed) ? qMax(0.0, speed) : 0.0;
    if (m_scrollSpeed == speed)
        return;

    m_scrollSpeed = speed;
    scheduleRestart();
}

int MarqueeLabel::startPause() const {
    return m_startPause;
}

void MarqueeLabel::setStartPause(int milliseconds) {
    milliseconds = qMax(0, milliseconds);
    if (m_startPause == milliseconds)
        return;

    m_startPause = milliseconds;
    scheduleRestart();
}

int MarqueeLabel::endPause() const {
    return m_endPause;
}

void MarqueeLabel::setEndPause(int milliseconds) {
    milliseconds = qMax(0, milliseconds);
    if (m_endPause == milliseconds)
        return;

    m_endPause = milliseconds;
    scheduleRestart();
}

int MarqueeLabel::loopSpacing() const {
    return m_loopSpacing;
}

void MarqueeLabel::setLoopSpacing(int spacing) {
    spacing = qBound(0, spacing, QWIDGETSIZE_MAX);
    if (m_loopSpacing == spacing)
        return;

    m_loopSpacing = spacing;
    if (m_scrollMode == Continuous)
        scheduleRestart();
}

int MarqueeLabel::edgeFadeWidth() const {
    return m_edgeFadeWidth;
}

void MarqueeLabel::setEdgeFadeWidth(int width) {
    width = qMax(0, width);
    if (m_edgeFadeWidth == width)
        return;

    m_edgeFadeWidth = width;
    update();
}

Qt::TextElideMode MarqueeLabel::elideMode() const {
    return m_elideMode;
}

void MarqueeLabel::setElideMode(Qt::TextElideMode mode) {
    if (m_elideMode == mode)
        return;

    m_elideMode = mode;
    update();
}

int MarqueeLabel::contentHorizontalPadding() const {
    return m_horizontalPadding;
}

void MarqueeLabel::setContentHorizontalPadding(int padding) {
    padding = qBound(0, padding, QWIDGETSIZE_MAX);
    if (m_horizontalPadding == padding)
        return;

    m_horizontalPadding = padding;
    refreshLayout();
}

int MarqueeLabel::contentVerticalPadding() const {
    return m_verticalPadding;
}

void MarqueeLabel::setContentVerticalPadding(int padding) {
    padding = qBound(0, padding, QWIDGETSIZE_MAX);
    if (m_verticalPadding == padding)
        return;

    m_verticalPadding = padding;
    refreshLayout();
}

QSize MarqueeLabel::sizeHint() const {
    const auto minimum = minimumSizeHint();
    const qreal textWidth = QFontMetricsF(font(), this).horizontalAdvance(m_singleLineText);
    return QSize(qCeil(qMin<qreal>(QWIDGETSIZE_MAX, textWidth + minimum.width())), minimum.height());
}

QSize MarqueeLabel::minimumSizeHint() const {
    const auto margins = LabelLayoutUtils::textMargins(*this, m_horizontalPadding, m_verticalPadding);
    return QSize(margins.left() + margins.right(), fontMetrics().height() + margins.top() + margins.bottom());
}

bool MarqueeLabel::event(QEvent* event) {
    // A clicked handler may delete the label while QWidget dispatches mouse events.
    switch (event->type()) {
        case QEvent::FontChange:
        case QEvent::StyleChange:
            refreshLayout();
            break;
        case QEvent::EnabledChange:
        case QEvent::ContentsRectChange:
        case QEvent::LayoutDirectionChange:
        case QEvent::Resize:
        case QEvent::Show:
            scheduleRestart();
            break;
        case QEvent::Hide:
            m_pauseTimer.stop();
            m_motion.stop();
            break;
        default:
            break;
    }
    return LabelBase::event(event);
}

void MarqueeLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    QStyleOption background;
    background.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &background, &painter, this);

    const QRect area = rect().marginsRemoved(LabelLayoutUtils::textMargins(*this, m_horizontalPadding, m_verticalPadding));
    if (area.isEmpty() || m_singleLineText.isEmpty())
        return;

    painter.setClipRect(area);
    painter.setPen(palette().color(QPalette::WindowText));
    painter.setFont(font());

    const bool rightToLeft = layoutDirection() == Qt::RightToLeft;
    const int direction = rightToLeft ? Qt::TextForceRightToLeft : Qt::TextForceLeftToRight;
    const int alignment = int(QStyle::visualAlignment(layoutDirection(), m_alignment));
    const QFontMetricsF metrics(font(), this);
    const qreal textWidth = metrics.horizontalAdvance(m_singleLineText);
    const qreal overflow = textWidth - area.width();
    if (overflow <= 0 || !canScroll()) {
        const QString text = overflow > 0 ? metrics.elidedText(m_singleLineText, m_elideMode, area.width(), direction) : m_singleLineText;
        painter.drawText(area, alignment | Qt::TextSingleLine | direction, text);
        return;
    }

    const bool continuous = m_scrollMode == Continuous;
    const qreal period = textWidth + m_loopSpacing;
    const qreal offset = qMin(continuous ? period : overflow, m_offset);
    const qreal x = area.left() + (rightToLeft ? offset - overflow : -offset);
    const int flags = (alignment & Qt::AlignVertical_Mask) | Qt::AlignLeft | Qt::AlignAbsolute | Qt::TextSingleLine | Qt::TextDontClip | direction;
    const qreal repeatOffset = continuous ? (rightToLeft ? -period : period) : 0;
    drawScrollingText(painter, area, QRectF(x, area.top(), textWidth, area.height()), repeatOffset, flags);
}

void MarqueeLabel::drawScrollingText(QPainter& painter, const QRectF& area, const QRectF& textRect, qreal repeatOffset, int flags) const {
    const QRectF repeatedText = textRect.translated(repeatOffset, 0);
    const auto drawCopies = [&](QPainter& target) {
        target.drawText(textRect, flags, m_singleLineText);
        if (repeatOffset != 0 && repeatedText.intersects(area))
            target.drawText(repeatedText, flags, m_singleLineText);
    };

    if (m_edgeFadeWidth == 0) {
        drawCopies(painter);
        return;
    }

    // Select the copy crossing each edge. A copy ending or starting at the edge retains its opacity.
    const qreal left = area.left();
    const qreal right = area.right();
    const auto crossesEdge = [](const QRectF& copy, qreal edge) {
        return copy.left() < edge && copy.right() > edge;
    };
    const QRectF leftCopy = crossesEdge(textRect, left) ? textRect : repeatedText;
    const QRectF rightCopy = crossesEdge(textRect, right) ? textRect : repeatedText;
    const bool fadeLeft = crossesEdge(leftCopy, left);
    const bool fadeRight = crossesEdge(rightCopy, right);
    if (!fadeLeft && !fadeRight) {
        drawCopies(painter);
        return;
    }

    // Mask only the text layer so the widget background and its stylesheet stay visible.
    const qreal dpr = devicePixelRatioF();
    QImage layer(QSize(qCeil(area.width() * dpr), qCeil(area.height() * dpr)), QImage::Format_ARGB32_Premultiplied);
    if (layer.isNull()) {
        drawCopies(painter);
        return;
    }
    layer.setDevicePixelRatio(dpr);
    layer.fill(Qt::transparent);
    QPainter textPainter(&layer);
    textPainter.setFont(painter.font());
    textPainter.setPen(painter.pen());
    textPainter.translate(-area.topLeft());
    textPainter.setClipRect(area);
    drawCopies(textPainter);
    textPainter.setCompositionMode(QPainter::CompositionMode_DestinationIn);

    const qreal fadeWidth = qMin<qreal>(m_edgeFadeWidth, area.width() / 2);
    const auto fadeEdge = [&](qreal edge, qreal inside, qreal clippedWidth) {
        QColor edgeColor(Qt::black);
        edgeColor.setAlphaF(1 - qMin<qreal>(clippedWidth / fadeWidth, 1));
        QLinearGradient gradient(edge, 0, inside, 0);
        gradient.setColorAt(0, edgeColor);
        gradient.setColorAt(1, Qt::black);
        textPainter.fillRect(QRectF(qMin(edge, inside), area.top(), qAbs(inside - edge), area.height()), gradient);
    };
    if (fadeLeft)
        fadeEdge(left, qMin(left + fadeWidth, leftCopy.right()), left - leftCopy.left());
    if (fadeRight)
        fadeEdge(right, qMax(right - fadeWidth, rightCopy.left()), rightCopy.right() - right);

    textPainter.end();
    painter.drawImage(area.topLeft(), layer);
}

void MarqueeLabel::refreshLayout() {
    updateGeometry();
    update();
    scheduleRestart();
}

void MarqueeLabel::scheduleRestart() {
    if (m_restartPending)
        return;

    // Apply geometry and stylesheet property changes together after polish or layout.
    m_restartPending = true;
    QTimer::singleShot(0, this, &MarqueeLabel::restartScrolling);
}

void MarqueeLabel::restartScrolling() {
    m_restartPending = false;
    m_pauseTimer.stop();
    m_motion.stop();
    m_offset = 0;
    update();

    if (!isVisible() || !canScroll() || m_singleLineText.isEmpty())
        return;

    const QRect area = rect().marginsRemoved(LabelLayoutUtils::textMargins(*this, m_horizontalPadding, m_verticalPadding));
    const qreal textWidth = QFontMetricsF(font(), this).horizontalAdvance(m_singleLineText);
    const qreal overflow = textWidth - area.width();
    if (area.isEmpty() || overflow <= 0)
        return;

    m_textEndOffset = overflow;
    m_loopOffset = textWidth + m_loopSpacing;

    const bool uninterrupted = m_scrollMode == Continuous && m_startPause == 0 && m_endPause == 0;
    m_motion.setLoopCount(uninterrupted ? -1 : 1);
    if (uninterrupted)
        scrollToOffset(m_loopOffset);
    else
        beginPass();
}

void MarqueeLabel::beginPass() {
    m_atEnd = false;
    // At the loop boundary, the next copy occupies the same position as the first.
    m_offset = 0;
    update();
    m_pauseTimer.start(m_startPause);
}

void MarqueeLabel::scrollToOffset(qreal target) {
    const double start = m_offset;
    const double milliseconds = 1000.0 * (target - start) / m_scrollSpeed;
    m_motion.setDuration(qRound(qBound(1.0, milliseconds, double(std::numeric_limits<int>::max()))));
    m_motion.setStartValue(start);
    m_motion.setEndValue(double(target));
    m_motion.start();
}

bool MarqueeLabel::canScroll() const {
    return isEnabled() && m_scrollEnabled && m_scrollSpeed > 0;
}

} // namespace animatedwidgets
