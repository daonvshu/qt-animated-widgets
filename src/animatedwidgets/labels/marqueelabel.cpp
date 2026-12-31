#include "animatedwidgets/labels/marqueelabel.h"
#include <QVariantAnimation>
#include <QTimer>
#include <QPixmap>

#include "animatedwidgets/labels/internal/labellayoututils.h"

#include <QEvent>
#include <QFontMetrics>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>

#include <limits>

namespace animatedwidgets {

struct MarqueeLabel::Private {
    QString m_text;
    QString m_singleLineText;
    Qt::Alignment m_alignment = Qt::AlignLeading | Qt::AlignVCenter;
    bool m_scrollEnabled = true;
    ScrollMode m_scrollMode = PauseAtEnds;
    double m_scrollSpeed = 40.0;
    int m_startPause = 1000;
    int m_endPause = 1000;
    int m_loopSpacing = 24;
    int m_edgeFadeWidth = 12;
    double m_edgeScale = 1.0;
    double m_edgeScaleWidth = 32.0;
    Qt::TextElideMode m_elideMode = Qt::ElideRight;
    int m_horizontalPadding = 0;
    int m_verticalPadding = 0;
    QPixmap m_textPixmap;
    QSizeF m_textPixmapSize;
    QColor m_textPixmapColor;
    int m_textPixmapFlags = 0;
    int m_textPixmapLeft = 0;
    QVariantAnimation m_motion;
    QTimer m_pauseTimer;
    qreal m_offset = 0;
    qreal m_textEndOffset = 0;
    qreal m_loopOffset = 0;
    bool m_atEnd = false;
    bool m_restartPending = false;
};

MarqueeLabel::MarqueeLabel(QWidget* parent)
    : LabelBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    d->m_motion.setEasingCurve(QEasingCurve::Linear);
    d->m_pauseTimer.setSingleShot(true);

    connect(&d->m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        d->m_offset = value.toReal();
        update();
    });
    connect(&d->m_motion, &QVariantAnimation::finished, this, [this] {
        if (d->m_atEnd) {
            beginPass();
            return;
        }

        d->m_atEnd = true;
        d->m_pauseTimer.start(d->m_endPause);
    });
    connect(&d->m_pauseTimer, &QTimer::timeout, this, [this] {
        if (!d->m_atEnd)
            scrollToOffset(d->m_textEndOffset);
        else if (d->m_scrollMode == Continuous)
            scrollToOffset(d->m_loopOffset);
        else
            beginPass();
    });
    initializeLabelTheme(QStringLiteral("MarqueeLabel"));
}

MarqueeLabel::~MarqueeLabel() = default;

QString MarqueeLabel::text() const {
    return d->m_text;
}

void MarqueeLabel::setText(const QString& text) {
    if (d->m_text == text)
        return;

    const bool usesTextForAccessibleName = accessibleName().isEmpty() || accessibleName() == d->m_text;
    d->m_text = text;
    d->m_singleLineText = text;
    d->m_singleLineText.replace(QStringLiteral("\r\n"), QStringLiteral(" "));
    d->m_singleLineText.replace(QLatin1Char('\r'), QLatin1Char(' '));
    d->m_singleLineText.replace(QLatin1Char('\n'), QLatin1Char(' '));
    d->m_singleLineText.replace(QChar::LineSeparator, QLatin1Char(' '));
    d->m_singleLineText.replace(QChar::ParagraphSeparator, QLatin1Char(' '));
    if (usesTextForAccessibleName)
        setAccessibleName(text);
    refreshLayout();
}

Qt::Alignment MarqueeLabel::alignment() const {
    return d->m_alignment;
}

void MarqueeLabel::setAlignment(Qt::Alignment alignment) {
    d->m_alignment = alignment;
    update();
}

bool MarqueeLabel::isScrollEnabled() const {
    return d->m_scrollEnabled;
}

void MarqueeLabel::setScrollEnabled(bool enabled) {
    if (d->m_scrollEnabled == enabled)
        return;

    d->m_scrollEnabled = enabled;
    scheduleRestart();
}

MarqueeLabel::ScrollMode MarqueeLabel::scrollMode() const {
    return d->m_scrollMode;
}

void MarqueeLabel::setScrollMode(ScrollMode mode) {
    if (d->m_scrollMode == mode)
        return;

    d->m_scrollMode = mode;
    scheduleRestart();
}

double MarqueeLabel::scrollSpeed() const {
    return d->m_scrollSpeed;
}

void MarqueeLabel::setScrollSpeed(double speed) {
    speed = qIsFinite(speed) ? qMax(0.0, speed) : 0.0;
    if (d->m_scrollSpeed == speed)
        return;

    d->m_scrollSpeed = speed;
    scheduleRestart();
}

int MarqueeLabel::startPause() const {
    return d->m_startPause;
}

void MarqueeLabel::setStartPause(int milliseconds) {
    milliseconds = qMax(0, milliseconds);
    if (d->m_startPause == milliseconds)
        return;

    d->m_startPause = milliseconds;
    scheduleRestart();
}

int MarqueeLabel::endPause() const {
    return d->m_endPause;
}

void MarqueeLabel::setEndPause(int milliseconds) {
    milliseconds = qMax(0, milliseconds);
    if (d->m_endPause == milliseconds)
        return;

    d->m_endPause = milliseconds;
    scheduleRestart();
}

int MarqueeLabel::loopSpacing() const {
    return d->m_loopSpacing;
}

void MarqueeLabel::setLoopSpacing(int spacing) {
    spacing = qBound(0, spacing, QWIDGETSIZE_MAX);
    if (d->m_loopSpacing == spacing)
        return;

    d->m_loopSpacing = spacing;
    if (d->m_scrollMode == Continuous)
        scheduleRestart();
}

int MarqueeLabel::edgeFadeWidth() const {
    return d->m_edgeFadeWidth;
}

void MarqueeLabel::setEdgeFadeWidth(int width) {
    width = qMax(0, width);
    if (d->m_edgeFadeWidth == width)
        return;

    d->m_edgeFadeWidth = width;
    update();
}

double MarqueeLabel::edgeScale() const {
    return d->m_edgeScale;
}

void MarqueeLabel::setEdgeScale(double scale) {
    scale = qIsFinite(scale) ? qBound(0.0, scale, 1.0) : 1.0;
    if (d->m_edgeScale == scale)
        return;

    d->m_edgeScale = scale;
    update();
}

double MarqueeLabel::edgeScaleWidth() const {
    return d->m_edgeScaleWidth;
}

void MarqueeLabel::setEdgeScaleWidth(double width) {
    width = qIsFinite(width) ? qMax(0.0, width) : 0.0;
    if (d->m_edgeScaleWidth == width)
        return;

    d->m_edgeScaleWidth = width;
    update();
}

Qt::TextElideMode MarqueeLabel::elideMode() const {
    return d->m_elideMode;
}

void MarqueeLabel::setElideMode(Qt::TextElideMode mode) {
    if (d->m_elideMode == mode)
        return;

    d->m_elideMode = mode;
    update();
}

int MarqueeLabel::contentHorizontalPadding() const {
    return d->m_horizontalPadding;
}

void MarqueeLabel::setContentHorizontalPadding(int padding) {
    padding = qBound(0, padding, QWIDGETSIZE_MAX);
    if (d->m_horizontalPadding == padding)
        return;

    d->m_horizontalPadding = padding;
    refreshLayout();
}

int MarqueeLabel::contentVerticalPadding() const {
    return d->m_verticalPadding;
}

void MarqueeLabel::setContentVerticalPadding(int padding) {
    padding = qBound(0, padding, QWIDGETSIZE_MAX);
    if (d->m_verticalPadding == padding)
        return;

    d->m_verticalPadding = padding;
    refreshLayout();
}

QSize MarqueeLabel::sizeHint() const {
    const auto minimum = minimumSizeHint();
    const qreal textWidth = QFontMetricsF(font(), this).horizontalAdvance(d->m_singleLineText);
    return QSize(qCeil(qMin<qreal>(QWIDGETSIZE_MAX, textWidth + minimum.width())), minimum.height());
}

QSize MarqueeLabel::minimumSizeHint() const {
    const auto margins = LabelLayoutUtils::textMargins(*this, d->m_horizontalPadding, d->m_verticalPadding);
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
            d->m_pauseTimer.stop();
            d->m_motion.stop();
            break;
        default:
            break;
    }
    return LabelBase::event(event);
}

void MarqueeLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (!drawThemeBackground(painter))
        drawBackground(painter);

    const QRect area = rect().marginsRemoved(LabelLayoutUtils::textMargins(*this, d->m_horizontalPadding, d->m_verticalPadding));
    if (area.isEmpty() || d->m_singleLineText.isEmpty())
        return;

    drawText(painter, area);
}

void MarqueeLabel::drawBackground(QPainter& painter) {
    QStyleOption background;
    background.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &background, &painter, this);
}

void MarqueeLabel::drawText(QPainter& painter, const QRect& textRect) {
    painter.setClipRect(textRect);
    painter.setPen(labelTextColor());
    painter.setFont(font());

    const bool rightToLeft = layoutDirection() == Qt::RightToLeft;
    const int direction = rightToLeft ? Qt::TextForceRightToLeft : Qt::TextForceLeftToRight;
    const int alignment = int(QStyle::visualAlignment(layoutDirection(), d->m_alignment));
    const QFontMetricsF metrics(font(), this);
    const qreal textWidth = metrics.horizontalAdvance(d->m_singleLineText);
    const qreal overflow = textWidth - textRect.width();
    if (overflow <= 0 || !canScroll()) {
        const QString text = overflow > 0 ? metrics.elidedText(d->m_singleLineText, d->m_elideMode, textRect.width(), direction) : d->m_singleLineText;
        painter.drawText(textRect, alignment | Qt::TextSingleLine | direction, text);
        return;
    }

    const bool continuous = d->m_scrollMode == Continuous;
    const qreal period = textWidth + d->m_loopSpacing;
    const qreal offset = qMin(continuous ? period : overflow, d->m_offset);
    const qreal x = textRect.left() + (rightToLeft ? offset - overflow : -offset);
    const int flags = (alignment & Qt::AlignVertical_Mask) | Qt::AlignLeft | Qt::AlignAbsolute | Qt::TextSingleLine | Qt::TextDontClip | direction;
    const qreal repeatOffset = continuous ? (rightToLeft ? -period : period) : 0;
    drawScrollingText(painter, textRect, QRectF(x, textRect.top(), textWidth, textRect.height()), repeatOffset, flags);
}

void MarqueeLabel::drawScrollingText(QPainter& painter, const QRectF& area, const QRectF& textRect, qreal repeatOffset, int flags) {
    const QRectF repeatedText = textRect.translated(repeatOffset, 0);
    const auto drawCopies = [&](QPainter& target) {
        if (d->m_edgeScale < 1.0 && d->m_edgeScaleWidth > 0 && drawWarpedText(target, area, textRect, repeatOffset, flags))
            return;

        target.drawText(textRect, flags, d->m_singleLineText);
        if (repeatOffset != 0 && repeatedText.intersects(area))
            target.drawText(repeatedText, flags, d->m_singleLineText);
    };

    if (d->m_edgeFadeWidth == 0) {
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

    const qreal fadeWidth = qMin<qreal>(d->m_edgeFadeWidth, area.width() / 2);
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

void MarqueeLabel::updateTextPixmap(const QSizeF& textSize, const QColor& color, int flags) {
    const qreal dpr = devicePixelRatioF();
    if (!d->m_textPixmap.isNull() && d->m_textPixmap.devicePixelRatio() == dpr && d->m_textPixmapSize == textSize
        && d->m_textPixmapColor == color && d->m_textPixmapFlags == flags)
        return;

    d->m_textPixmap = QPixmap();
    const QRectF ink = QFontMetricsF(font(), this).boundingRect(d->m_singleLineText);
    d->m_textPixmapLeft = qCeil(qMax<qreal>(0, -ink.left())) + 1;
    const qreal width = d->m_textPixmapLeft + qMax(textSize.width(), ink.right()) + 1;
    const qreal pixelWidth = width * dpr;
    const qreal pixelHeight = textSize.height() * dpr;
    constexpr int maximumRasterExtent = 32767;
    constexpr int pixelBudget = 16 * 1024 * 1024;
    if (pixelWidth > maximumRasterExtent || pixelHeight > maximumRasterExtent || pixelWidth * pixelHeight > pixelBudget)
        return;

    d->m_textPixmap = QPixmap(qCeil(pixelWidth), qCeil(pixelHeight));
    if (d->m_textPixmap.isNull())
        return;

    d->m_textPixmap.setDevicePixelRatio(dpr);
    d->m_textPixmap.fill(Qt::transparent);
    d->m_textPixmapSize = textSize;
    d->m_textPixmapColor = color;
    d->m_textPixmapFlags = flags;

    QPainter textPainter(&d->m_textPixmap);
    textPainter.setFont(font());
    textPainter.setPen(color);
    textPainter.drawText(QRectF(QPointF(d->m_textPixmapLeft, 0), textSize), flags, d->m_singleLineText);
}

bool MarqueeLabel::drawWarpedText(QPainter& painter, const QRectF& area, const QRectF& textRect, qreal repeatOffset, int flags) {
    updateTextPixmap(textRect.size(), painter.pen().color(), flags);
    if (d->m_textPixmap.isNull())
        return false;

    const qreal dpr = d->m_textPixmap.devicePixelRatio();
    const qreal halfWidth = area.width() / 2;
    const qreal scaleWidth = d->m_edgeScaleWidth < 1.0 ? d->m_edgeScaleWidth * halfWidth : qMin<qreal>(d->m_edgeScaleWidth, halfWidth);
    const qreal centerY = area.center().y();
    const qreal strength = 1 - d->m_edgeScale;
    const qreal filterInset = 1 / dpr;
    const qreal originX = painter.deviceTransform().dx();
    const int firstColumn = qFloor(area.left() * dpr + originX);
    const int lastColumn = qCeil(area.right() * dpr + originX);
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    for (int column = firstColumn; column < lastColumn; ++column) {
        const qreal left = qMax(area.left(), (column - originX) / dpr);
        const qreal right = qMin(area.right(), (column + 1 - originX) / dpr);
        if (right <= left)
            continue;

        const qreal columnCenter = (left + right) / 2;
        const qreal distanceToEdge = qMin(columnCenter - area.left(), area.right() - columnCenter);
        const qreal ratio = qMax<qreal>(0, 1 - distanceToEdge / scaleWidth);
        const qreal scale = 1 - strength * ratio * ratio;
        const qreal top = centerY + (textRect.top() - centerY) * scale;
        const qreal height = d->m_textPixmap.height() / dpr * scale;
        const qreal columnWidth = right - left;
        const qreal sampleWidth = columnWidth * dpr;

        painter.save();
        painter.setClipRect(QRectF(left, area.top(), columnWidth, area.height()), Qt::IntersectClip);

        const auto drawColumn = [&](qreal textX) {
            const qreal sampleLeft = (left - textX + d->m_textPixmapLeft) * dpr;
            if (sampleLeft + sampleWidth <= 0 || sampleLeft >= d->m_textPixmap.width())
                return;

            // Preserve horizontal sampling at 1:1 and include neighbors for fractional offsets.
            painter.drawPixmap(QRectF(left - filterInset, top, columnWidth + 2 * filterInset, height), d->m_textPixmap,
                               QRectF(sampleLeft - 1, 0, sampleWidth + 2, d->m_textPixmap.height()));
        };
        drawColumn(textRect.left());
        if (repeatOffset != 0)
            drawColumn(textRect.left() + repeatOffset);

        painter.restore();
    }
    painter.restore();
    return true;
}

void MarqueeLabel::refreshLayout() {
    d->m_textPixmap = QPixmap();
    updateGeometry();
    update();
    scheduleRestart();
}

void MarqueeLabel::scheduleRestart() {
    if (d->m_restartPending)
        return;

    // Apply geometry and stylesheet property changes together after polish or layout.
    d->m_restartPending = true;
    QTimer::singleShot(0, this, &MarqueeLabel::restartScrolling);
}

void MarqueeLabel::restartScrolling() {
    d->m_restartPending = false;
    d->m_pauseTimer.stop();
    d->m_motion.stop();
    d->m_offset = 0;
    update();

    if (!isVisible() || !canScroll() || d->m_singleLineText.isEmpty())
        return;

    const QRect area = rect().marginsRemoved(LabelLayoutUtils::textMargins(*this, d->m_horizontalPadding, d->m_verticalPadding));
    const qreal textWidth = QFontMetricsF(font(), this).horizontalAdvance(d->m_singleLineText);
    const qreal overflow = textWidth - area.width();
    if (area.isEmpty() || overflow <= 0)
        return;

    d->m_textEndOffset = overflow;
    d->m_loopOffset = textWidth + d->m_loopSpacing;

    const bool uninterrupted = d->m_scrollMode == Continuous && d->m_startPause == 0 && d->m_endPause == 0;
    d->m_motion.setLoopCount(uninterrupted ? -1 : 1);
    if (uninterrupted)
        scrollToOffset(d->m_loopOffset);
    else
        beginPass();
}

void MarqueeLabel::beginPass() {
    d->m_atEnd = false;
    // At the loop boundary, the next copy occupies the same position as the first.
    d->m_offset = 0;
    update();
    d->m_pauseTimer.start(d->m_startPause);
}

void MarqueeLabel::scrollToOffset(qreal target) {
    const double start = d->m_offset;
    const double milliseconds = 1000.0 * (target - start) / d->m_scrollSpeed;
    d->m_motion.setDuration(qRound(qBound(1.0, milliseconds, double(std::numeric_limits<int>::max()))));
    d->m_motion.setStartValue(start);
    d->m_motion.setEndValue(double(target));
    d->m_motion.start();
}

bool MarqueeLabel::canScroll() const {
    return isEnabled() && d->m_scrollEnabled && d->m_scrollSpeed > 0;
}

} // namespace animatedwidgets
