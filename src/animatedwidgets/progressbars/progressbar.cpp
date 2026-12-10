#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/core/valuetransition.h"

#include <QEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionProgressBar>
#include <QTimer>

#include <cmath>

namespace animatedwidgets {

struct ProgressBar::Private {
    ValueTransition m_valueTransition;
    bool m_animationEnabled = true;
    bool m_settingRealValue = false;
    double m_realValue = -1.0;
    int m_valueDecimals = 1;
    int m_lastMinimum = 0;
    int m_lastMaximum = 100;
    QColor m_trackColor;
    QColor m_progressColor;
    QColor m_borderColor;
    QColor m_textColor;
    int m_borderWidth = 1;
    int m_cornerRadius = -1;
    QString m_customStyleSheet;
    QString m_generatedStyleSheet;
    bool m_styleUpdatePending = false;
    bool m_updatingStyleSheet = false;
};

ProgressBar::ProgressBar(QWidget* parent)
    : QProgressBar(parent)
    , d(new Private)
{
    d->m_valueTransition.setParent(this);
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = value();
    d->m_valueTransition.setDuration(300);
    d->m_valueTransition.setEasingCurve(QEasingCurve::OutCubic);
    d->m_valueTransition.setTarget(d->m_realValue, true);
    connect(&d->m_valueTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(this, &QProgressBar::valueChanged, this, [this](int newValue) {
        if (d->m_settingRealValue)
            return;
        if (d->m_realValue != newValue) {
            d->m_realValue = newValue;
            emit realValueChanged(d->m_realValue);
        }
        if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum()) {
            synchronizeRange();
        } else {
            d->m_valueTransition.setTarget(d->m_realValue, !d->m_animationEnabled || minimum() == maximum());
        }
    });
}

ProgressBar::~ProgressBar() = default;

bool ProgressBar::animationEnabled() const {
    return d->m_animationEnabled;
}

void ProgressBar::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled)
        d->m_valueTransition.setTarget(d->m_realValue, true);
}

int ProgressBar::animationDuration() const {
    return d->m_valueTransition.duration();
}

void ProgressBar::setAnimationDuration(int duration) {
    d->m_valueTransition.setDuration(duration);
    if (duration <= 0)
        d->m_valueTransition.setTarget(d->m_realValue, true);
}

QEasingCurve::Type ProgressBar::animationEasingCurve() const {
    return d->m_valueTransition.easingCurve().type();
}

void ProgressBar::setAnimationEasingCurve(QEasingCurve::Type type) {
    d->m_valueTransition.setEasingCurve(QEasingCurve(type));
}

double ProgressBar::realValue() const {
    return d->m_realValue;
}

void ProgressBar::setRealValue(double value) {
    if (!std::isfinite(value) || minimum() == maximum())
        return;
    const double bounded = qBound(double(minimum()), value, double(maximum()));
    if (d->m_realValue == bounded)
        return;
    d->m_realValue = bounded;
    d->m_settingRealValue = true;
    QProgressBar::setValue(int(qRound64(bounded)));
    d->m_settingRealValue = false;
    d->m_valueTransition.setTarget(bounded, !d->m_animationEnabled || !isVisible());
    emit realValueChanged(bounded);
}

int ProgressBar::valueDecimals() const {
    return d->m_valueDecimals;
}

void ProgressBar::setValueDecimals(int decimals) {
    d->m_valueDecimals = qBound(0, decimals, 6);
    update();
}

QColor ProgressBar::trackColor() const {
    return d->m_trackColor;
}

void ProgressBar::setTrackColor(const QColor& color) {
    if (d->m_trackColor == color)
        return;
    d->m_trackColor = color;
    scheduleStyleUpdate();
}

QColor ProgressBar::progressColor() const {
    return d->m_progressColor;
}

void ProgressBar::setProgressColor(const QColor& color) {
    if (d->m_progressColor == color)
        return;
    d->m_progressColor = color;
    scheduleStyleUpdate();
}

QColor ProgressBar::border() const {
    return d->m_borderColor;
}

void ProgressBar::setBorder(const QColor& color) {
    if (d->m_borderColor == color)
        return;
    d->m_borderColor = color;
    scheduleStyleUpdate();
}

QColor ProgressBar::textColor() const {
    return d->m_textColor;
}

void ProgressBar::setTextColor(const QColor& color) {
    if (d->m_textColor == color)
        return;
    d->m_textColor = color;
    scheduleStyleUpdate();
}

int ProgressBar::borderWidth() const {
    return d->m_borderWidth;
}

void ProgressBar::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (d->m_borderWidth == clamped)
        return;
    d->m_borderWidth = clamped;
    scheduleStyleUpdate();
}

int ProgressBar::cornerRadius() const {
    return d->m_cornerRadius;
}

void ProgressBar::setCornerRadius(int radius) {
    const int clamped = qMax(-1, radius);
    if (d->m_cornerRadius == clamped)
        return;
    d->m_cornerRadius = clamped;
    scheduleStyleUpdate();
}

bool ProgressBar::event(QEvent* event) {
    const bool handled = QProgressBar::event(event);
    if ((event->type() == QEvent::StyleChange || event->type() == QEvent::Polish) && d && !d->m_updatingStyleSheet) {
        QString incoming = styleSheet();
        if (!d->m_generatedStyleSheet.isEmpty() && incoming.endsWith(d->m_generatedStyleSheet))
            incoming.chop(d->m_generatedStyleSheet.size());
        if (incoming != d->m_customStyleSheet) {
            d->m_customStyleSheet = incoming;
            scheduleStyleUpdate();
        }
    }
    return handled;
}

void ProgressBar::scheduleStyleUpdate() {
    if (d->m_styleUpdatePending)
        return;
    // Qt writes qproperties during polish. Defer rebuilding the generated stylesheet until polish finishes.
    d->m_styleUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_styleUpdatePending = false;
        updateStyleSheet();
    });
}

void ProgressBar::updateStyleSheet() {
    const auto cssColor = [](const QColor& color) {
        if (color.alpha() == 255)
            return color.name();
        return QStringLiteral("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    };

    QString track;
    if (d->m_trackColor.isValid())
        track += QStringLiteral("background-color: %1;").arg(cssColor(d->m_trackColor));
    if (d->m_textColor.isValid())
        track += QStringLiteral("color: %1;").arg(cssColor(d->m_textColor));
    if (d->m_borderColor.isValid())
        track += QStringLiteral("border: %1px solid %2;").arg(d->m_borderWidth).arg(cssColor(d->m_borderColor));
    if (d->m_cornerRadius >= 0)
        track += QStringLiteral("border-radius: %1px;").arg(d->m_cornerRadius);

    QString chunk;
    if (d->m_progressColor.isValid())
        chunk += QStringLiteral("background-color: %1;").arg(cssColor(d->m_progressColor));
    if (d->m_cornerRadius >= 0) {
        const int innerRadius = d->m_borderColor.isValid() ? qMax(0, d->m_cornerRadius - d->m_borderWidth) : d->m_cornerRadius;
        chunk += QStringLiteral("border-radius: %1px;").arg(innerRadius);
    }

    d->m_generatedStyleSheet.clear();
    if (!track.isEmpty())
        d->m_generatedStyleSheet += QStringLiteral("\nanimatedwidgets--ProgressBar {%1}").arg(track);
    if (!chunk.isEmpty())
        d->m_generatedStyleSheet += QStringLiteral("\nanimatedwidgets--ProgressBar::chunk {%1}").arg(chunk);
    const QString combined = d->m_customStyleSheet + d->m_generatedStyleSheet;
    if (styleSheet() != combined) {
        d->m_updatingStyleSheet = true;
        setStyleSheet(combined);
        d->m_updatingStyleSheet = false;
    }
}

void ProgressBar::synchronizeRange() {
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = value();
    d->m_valueTransition.setTarget(d->m_realValue, true);
}

QString ProgressBar::displayText(double displayedValue) const {
    const qint64 span = qint64(maximum()) - minimum();
    const double percent = span > 0 ? (displayedValue - minimum()) * 100.0 / double(span) : 0.0;
    QString result = format();
    result.replace(QStringLiteral("%p"), locale().toString(percent, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%v"), locale().toString(displayedValue, 'f', d->m_valueDecimals));
    result.replace(QStringLiteral("%m"), locale().toString(span));
    return result;
}

void ProgressBar::paintEvent(QPaintEvent*) {
    if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum())
        synchronizeRange();

    QStyleOptionProgressBar option;
    initStyleOption(&option);
    if (minimum() != maximum() && value() >= minimum()) {
        const double displayed = qBound(double(minimum()), d->m_valueTransition.current().toDouble(), double(maximum()));
        const double ratio = (displayed - minimum()) / (double(maximum()) - minimum());
        option.minimum = 0;
        option.maximum = 10000;
        option.progress = qRound(ratio * option.maximum);
        if (isTextVisible())
            option.text = displayText(displayed);
    }

    QPainter painter(this);
    drawProgressBar(painter, option);
}

void ProgressBar::drawProgressBar(QPainter& painter, const QStyleOptionProgressBar& option) {
    style()->drawControl(QStyle::CE_ProgressBar, &option, &painter, this);
}

double ProgressBar::animatedValue() const {
    return d->m_valueTransition.current().toDouble();
}

} // namespace animatedwidgets
