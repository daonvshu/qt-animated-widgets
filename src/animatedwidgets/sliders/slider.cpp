#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/core/valuetransition.h"

#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionSlider>

namespace animatedwidgets {

struct Slider::Private {
    explicit Private(Slider* owner)
        : m_position(owner)
    {
    }

    ValueTransition m_position;
    bool m_animationEnabled = true;
    bool m_pointerInput = false;
    int m_lastMinimum = 0;
    int m_lastMaximum = 99;
};

Slider::Slider(QWidget* parent)
    : QSlider(parent)
    , d(new Private(this))
{
    initializeAnimation();
}

Slider::Slider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent)
    , d(new Private(this))
{
    initializeAnimation();
}

Slider::~Slider() = default;

void Slider::initializeAnimation() {
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_position.setDuration(220);
    d->m_position.setEasingCurve(QEasingCurve::OutCubic);
    d->m_position.setTarget(double(value()), true);
    connect(&d->m_position, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(this, &QSlider::valueChanged, this, [this](int currentValue) {
        const bool rangeChanged = d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum();
        d->m_lastMinimum = minimum();
        d->m_lastMaximum = maximum();
        d->m_position.setTarget(double(currentValue), rangeChanged || !d->m_animationEnabled || d->m_pointerInput || isSliderDown());
    });
    connect(this, &QSlider::sliderMoved, this, [this](int position) {
        if (isSliderDown())
            d->m_position.setTarget(double(position), true);
    });
}

bool Slider::animationEnabled() const {
    return d->m_animationEnabled;
}

void Slider::setAnimationEnabled(bool enabled) {
    if (d->m_animationEnabled == enabled)
        return;
    d->m_animationEnabled = enabled;
    if (!enabled)
        d->m_position.setTarget(double(sliderPosition()), true);
}

int Slider::animationDuration() const {
    return d->m_position.duration();
}

void Slider::setAnimationDuration(int duration) {
    d->m_position.setDuration(duration);
    if (duration <= 0)
        d->m_position.setTarget(double(sliderPosition()), true);
}

QEasingCurve::Type Slider::animationEasingCurve() const {
    return d->m_position.easingCurve().type();
}

void Slider::setAnimationEasingCurve(QEasingCurve::Type type) {
    d->m_position.setEasingCurve(QEasingCurve(type));
}

void Slider::paintEvent(QPaintEvent*) {
    if (d->m_lastMinimum != minimum() || d->m_lastMaximum != maximum()) {
        d->m_lastMinimum = minimum();
        d->m_lastMaximum = maximum();
        d->m_position.setTarget(double(sliderPosition()), true);
    }

    QStyleOptionSlider option;
    initStyleOption(&option);
    const QStyleOptionSlider original = option;
    const bool animating = d->m_animationEnabled && !d->m_pointerInput && !isSliderDown() && d->m_position.isRunning() && maximum() != minimum();
    if (animating) {
        const double ratio = (d->m_position.current().toDouble() - minimum()) / (double(maximum()) - minimum());
        option.minimum = 0;
        option.maximum = 10000;
        option.sliderPosition = qRound(qBound(0.0, ratio, 1.0) * option.maximum);
        option.sliderValue = option.sliderPosition;
        option.singleStep = qRound(qBound(1.0, double(singleStep()) * option.maximum / (double(maximum()) - minimum()), double(option.maximum)));
        option.pageStep = qRound(qBound(1.0, double(pageStep()) * option.maximum / (double(maximum()) - minimum()), double(option.maximum)));
    }
    option.tickPosition = QSlider::NoTicks;
    option.subControls = QStyle::SC_SliderGroove | QStyle::SC_SliderHandle;

    QPainter painter(this);
    drawSlider(painter, option);
    if (original.tickPosition != QSlider::NoTicks) {
        QStyleOptionSlider ticks = original;
        ticks.subControls = QStyle::SC_SliderTickmarks;
        drawTicks(painter, ticks);
    }
}

void Slider::drawSlider(QPainter& painter, const QStyleOptionSlider& option) {
    style()->drawComplexControl(QStyle::CC_Slider, &option, &painter, this);
}

void Slider::drawTicks(QPainter& painter, const QStyleOptionSlider& option) {
    style()->drawComplexControl(QStyle::CC_Slider, &option, &painter, this);
}

double Slider::animatedPosition() const {
    return d->m_position.isRunning() ? d->m_position.current().toDouble() : double(sliderPosition());
}

void Slider::mousePressEvent(QMouseEvent* event) {
    d->m_pointerInput = true;
    d->m_position.setTarget(double(sliderPosition()), true);
    QSlider::mousePressEvent(event);
}

void Slider::mouseReleaseEvent(QMouseEvent* event) {
    QSlider::mouseReleaseEvent(event);
    d->m_pointerInput = false;
    d->m_position.setTarget(double(sliderPosition()), true);
}

} // namespace animatedwidgets
