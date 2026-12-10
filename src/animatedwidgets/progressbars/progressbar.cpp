#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/core/valuetransition.h"

#include <QPainter>
#include <QStyle>
#include <QStyleOptionProgressBar>

#include <cmath>

namespace animatedwidgets {

struct ProgressBar::Private {
    explicit Private(ProgressBar* owner)
        : m_valueTransition(owner)
    {
    }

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
    QString m_generatedStyleSheet;
};

ProgressBar::ProgressBar(QWidget* parent)
    : QProgressBar(parent)
    , d(new Private(this))
{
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
    d->m_trackColor = color;
    updateStyleSheet();
}

QColor ProgressBar::progressColor() const {
    return d->m_progressColor;
}

void ProgressBar::setProgressColor(const QColor& color) {
    d->m_progressColor = color;
    updateStyleSheet();
}

QColor ProgressBar::border() const {
    return d->m_borderColor;
}

void ProgressBar::setBorder(const QColor& color) {
    d->m_borderColor = color;
    updateStyleSheet();
}

QColor ProgressBar::textColor() const {
    return d->m_textColor;
}

void ProgressBar::setTextColor(const QColor& color) {
    d->m_textColor = color;
    updateStyleSheet();
}

int ProgressBar::borderWidth() const {
    return d->m_borderWidth;
}

void ProgressBar::setBorderWidth(int width) {
    d->m_borderWidth = qMax(0, width);
    updateStyleSheet();
}

int ProgressBar::cornerRadius() const {
    return d->m_cornerRadius;
}

void ProgressBar::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(-1, radius);
    updateStyleSheet();
}

void ProgressBar::updateStyleSheet() {
    QString base = styleSheet();
    if (!d->m_generatedStyleSheet.isEmpty() && base.endsWith(d->m_generatedStyleSheet)) {
        base.chop(d->m_generatedStyleSheet.size());
    }

    QString track;
    if (d->m_trackColor.isValid())
        track += QStringLiteral("background-color: %1;").arg(d->m_trackColor.name(QColor::HexArgb));
    if (d->m_textColor.isValid())
        track += QStringLiteral("color: %1;").arg(d->m_textColor.name(QColor::HexArgb));
    if (d->m_borderColor.isValid()) {
        track += QStringLiteral("border: %1px solid %2;").arg(d->m_borderWidth).arg(d->m_borderColor.name(QColor::HexArgb));
    }
    if (d->m_cornerRadius >= 0)
        track += QStringLiteral("border-radius: %1px;").arg(d->m_cornerRadius);

    QString chunk;
    if (d->m_progressColor.isValid())
        chunk += QStringLiteral("background-color: %1;").arg(d->m_progressColor.name(QColor::HexArgb));
    if (d->m_cornerRadius >= 0)
        chunk += QStringLiteral("border-radius: %1px;").arg(d->m_cornerRadius);

    d->m_generatedStyleSheet.clear();
    if (!track.isEmpty())
        d->m_generatedStyleSheet += QStringLiteral("\nProgressBar {%1}").arg(track);
    if (!chunk.isEmpty())
        d->m_generatedStyleSheet += QStringLiteral("\nProgressBar::chunk {%1}").arg(chunk);
    const QString combined = base + d->m_generatedStyleSheet;
    if (styleSheet() != combined)
        setStyleSheet(combined);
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
