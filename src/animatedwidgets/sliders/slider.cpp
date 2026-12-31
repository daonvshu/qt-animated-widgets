#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionSlider>

namespace animatedwidgets {

struct Slider::Private : IThemeStyleAdapter {
    explicit Private(Slider* owner)
        : m_owner(owner)
        , m_position(owner)
    {
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                          const StyleApplyOptions&, QString*) override {
        style = target;
        m_position.setDuration(target.animationDuration(300));
        if (m_position.duration() == 0)
            m_position.setTarget(double(m_owner->sliderPosition()), true);
        m_owner->update();
        return AdapterApplyResult::Applied;
    }

    Slider* m_owner;
    ThemeBinding* binding = nullptr;
    ResolvedStyleV2 style;
    StateSet states;
    SurfaceFillPainter::Cache railCache;
    SurfaceFillPainter::Cache trackCache;
    SurfaceFillPainter::Cache handleCache;

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::animationDuration(), 300);
        return defaults;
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

Slider::~Slider() {
    delete d->binding;
}

QString Slider::styleRole() const {
    return d->binding->role();
}

void Slider::setStyleRole(const QString& role) {
    d->binding->setRole(role);
}

ThemeContext* Slider::themeContext() const {
    return d->binding->context();
}

void Slider::setThemeContext(ThemeContext* context) {
    d->binding->setExplicitContext(context);
}

const ThemeBinding* Slider::themeBinding() const {
    return d->binding;
}

const ResolvedStyleV2& Slider::resolvedStyle() const {
    return d->style;
}

void Slider::resetThemeOverrides() {
    d->binding->resetExplicitOverrides();
}

void Slider::clearAnimationDurationOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::animationDuration());
    }, true);
}

void Slider::initializeAnimation() {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("Slider")};
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Focus | StyleState::Disabled;
    spec.semanticBindings = StyleResolverV2::standardSliderBindings();
    spec.derivableProperties << StylePropertyNames::trackColor() << StylePropertyNames::handleColor();
    spec.stateProperties << StylePropertyNames::trackColor() << StylePropertyNames::handleColor();
    d->binding = new ThemeBinding(this, spec, d.data());
    d->style = d->binding->resolveStyleForCurrentOverrides();
    setAttribute(Qt::WA_Hover);
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_position.setDuration(d->style.animationDuration(300));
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
    d->binding->editExplicitOverrides([duration](WidgetStyleData& overrides) {
        overrides.setProperty(StylePropertyNames::animationDuration(), qMax(0, duration));
    }, true);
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
    StateSet states;
    if (!isEnabled())
        states |= StyleState::Disabled;
    if (underMouse())
        states |= StyleState::Hover;
    if (isSliderDown())
        states |= StyleState::Pressed;
    if (hasFocus())
        states |= StyleState::Focus;
    d->states = states;
    const QColor ticks = d->style.property(StylePropertyNames::tickColor(), states).value<QColor>();
    if (ticks.isValid())
        option.palette.setColor(QPalette::Dark, ticks);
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
    const auto& theme = d->style;
    const StateSet states = d->states;
    const bool customRail = theme.hasProperty(StylePropertyNames::backgroundColor(), states);
    const bool customTrack = theme.hasProperty(StylePropertyNames::trackColor(), states);
    const bool customHandle = theme.hasProperty(StylePropertyNames::handleColor(), states);
    const QColor border = theme.borderColor(states);
    const QColor focus = theme.property(StylePropertyNames::focusRingColor(), states).value<QColor>();
    if (!customRail && !customTrack && !customHandle && !border.isValid() && !focus.isValid()) {
        style()->drawComplexControl(QStyle::CC_Slider, &option, &painter, this);
        return;
    }

    const QRectF handle = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, this);
    QRectF groove = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, this);
    const bool horizontal = orientation() == Qt::Horizontal;
    const QPointF center = groove.center();
    if (horizontal)
        groove.setHeight(qMin(4.0, groove.height()));
    else
        groove.setWidth(qMin(4.0, groove.width()));
    groove.moveCenter(center);
    QStyleOptionSlider native = option;
    if (customRail) {
        SurfaceFillPainter::paint(painter, groove, theme.backgroundFill(states), 2, false, &d->railCache);
    } else {
        native.subControls = QStyle::SC_SliderGroove;
        style()->drawComplexControl(QStyle::CC_Slider, &native, &painter, this);
    }
    if (customTrack) {
        QRectF active = groove;
        if (horizontal) {
            if (option.upsideDown)
                active.setLeft(handle.center().x());
            else
                active.setRight(handle.center().x());
        } else if (option.upsideDown) {
            active.setTop(handle.center().y());
        } else {
            active.setBottom(handle.center().y());
        }
        SurfaceFillPainter::paint(painter, active, theme.fill(StylePropertyNames::trackColor(), states), 2, false, &d->trackCache);
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    if (customHandle) {
        SurfaceFillPainter::paint(painter, handle, theme.fill(StylePropertyNames::handleColor(), states), 0, true, &d->handleCache);
    } else {
        native.subControls = QStyle::SC_SliderHandle;
        style()->drawComplexControl(QStyle::CC_Slider, &native, &painter, this);
    }
    painter.setBrush(Qt::NoBrush);
    if (border.isValid()) {
        painter.setPen(QPen(border, 1.0));
        painter.drawEllipse(handle.adjusted(0.5, 0.5, -0.5, -0.5));
    }
    if (hasFocus() && focus.isValid()) {
        painter.setPen(QPen(focus, 2.0));
        painter.drawEllipse(handle.adjusted(-1.0, -1.0, 1.0, 1.0));
    }
    painter.restore();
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
