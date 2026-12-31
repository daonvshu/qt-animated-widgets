#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"

#include <QEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionProgressBar>
#include <QTimer>

#include <cmath>

namespace animatedwidgets {

struct ProgressBar::Private : IThemeStyleAdapter {
    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                          const StyleApplyOptions&, QString*) override {
        style = target;
        m_valueTransition.setDuration(target.animationDuration(300));
        if (m_valueTransition.duration() == 0)
            m_valueTransition.setTarget(m_realValue, true);
        syncColors();
        return AdapterApplyResult::Applied;
    }

    void syncColors() {
        const StateSet states = owner->isEnabled() ? StateSet() : StateSet(StyleState::Disabled);
        const auto solid = [](const SurfaceFill& fill) {
            QColor color = fill.solidColor();
            if (color.isValid())
                color.setAlphaF(color.alphaF() * fill.opacity());
            return color;
        };
        m_trackColor = solid(style.backgroundFill(states));
        m_progressColor = solid(style.fill(StylePropertyNames::progressColor(), states));
        m_borderColor = style.borderColor(states);
        m_textColor = style.textColor(states);
        m_borderWidth = qMax(0, qRound(style.borderWidth(states, 1)));
        m_cornerRadius = style.cornerRadius(-1);
        owner->scheduleStyleUpdate();
        owner->update();
    }

    ProgressBar* owner = nullptr;
    ThemeBinding* binding = nullptr;
    ResolvedStyleV2 style;

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::animationDuration(), 300);
        return defaults;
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
    QString m_customStyleSheet;
    QString m_generatedStyleSheet;
    bool m_styleUpdatePending = false;
    bool m_updatingStyleSheet = false;
};

ProgressBar::ProgressBar(QWidget* parent)
    : QProgressBar(parent)
    , d(new Private)
{
    d->owner = this;
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("ProgressBar")};
    spec.supportedStates = StateSet(StyleState::Disabled);
    spec.semanticBindings = StyleResolverV2::standardProgressBarBindings();
    spec.derivableProperties << StylePropertyNames::progressColor();
    spec.stateProperties << StylePropertyNames::progressColor();
    d->binding = new ThemeBinding(this, spec, d.data());
    d->style = d->binding->resolveStyleForCurrentOverrides();
    d->m_valueTransition.setParent(this);
    d->m_lastMinimum = minimum();
    d->m_lastMaximum = maximum();
    d->m_realValue = value();
    d->m_valueTransition.setDuration(d->style.animationDuration(300));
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

ProgressBar::~ProgressBar() {
    delete d->binding;
}

QString ProgressBar::styleRole() const {
    return d->binding->role();
}

void ProgressBar::setStyleRole(const QString& role) {
    d->binding->setRole(role);
}

ThemeContext* ProgressBar::themeContext() const {
    return d->binding->context();
}

void ProgressBar::setThemeContext(ThemeContext* context) {
    d->binding->setExplicitContext(context);
}

const ThemeBinding* ProgressBar::themeBinding() const {
    return d->binding;
}

const ResolvedStyleV2& ProgressBar::resolvedStyle() const {
    return d->style;
}

void ProgressBar::resetThemeOverrides() {
    d->binding->resetExplicitOverrides();
}

void ProgressBar::clearTrackColorOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::backgroundColor());
    }, true);
}

void ProgressBar::clearProgressColorOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::progressColor());
    }, true);
}

void ProgressBar::clearBorderOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::borderColor());
    }, true);
}

void ProgressBar::clearTextColorOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::textColor());
    }, true);
}

void ProgressBar::clearBorderWidthOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::borderWidth());
    }, true);
}

void ProgressBar::clearCornerRadiusOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::cornerRadius());
    }, true);
}

void ProgressBar::clearAnimationDurationOverride() {
    d->binding->editExplicitOverrides([](WidgetStyleData& overrides) {
        overrides.clearProperty(StylePropertyNames::animationDuration());
    }, true);
}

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
    d->binding->editExplicitOverrides([duration](WidgetStyleData& overrides) {
        overrides.setProperty(StylePropertyNames::animationDuration(), qMax(0, duration));
    }, true);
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
    d->binding->editExplicitOverrides([color](WidgetStyleData& overrides) {
        if (color.isValid())
            overrides.setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
        else
            overrides.clearProperty(StylePropertyNames::backgroundColor());
    }, true);
}

QColor ProgressBar::progressColor() const {
    return d->m_progressColor;
}

void ProgressBar::setProgressColor(const QColor& color) {
    d->binding->editExplicitOverrides([color](WidgetStyleData& overrides) {
        if (color.isValid())
            overrides.setProperty(StylePropertyNames::progressColor(), WidgetStyleData::encodeFillColor(color));
        else
            overrides.clearProperty(StylePropertyNames::progressColor());
    }, true);
}

QColor ProgressBar::border() const {
    return d->m_borderColor;
}

void ProgressBar::setBorder(const QColor& color) {
    d->binding->editExplicitOverrides([color](WidgetStyleData& overrides) {
        if (color.isValid())
            overrides.setProperty(StylePropertyNames::borderColor(), color);
        else
            overrides.clearProperty(StylePropertyNames::borderColor());
    }, true);
}

QColor ProgressBar::textColor() const {
    return d->m_textColor;
}

void ProgressBar::setTextColor(const QColor& color) {
    d->binding->editExplicitOverrides([color](WidgetStyleData& overrides) {
        if (color.isValid())
            overrides.setProperty(StylePropertyNames::textColor(), color);
        else
            overrides.clearProperty(StylePropertyNames::textColor());
    }, true);
}

int ProgressBar::borderWidth() const {
    return d->m_borderWidth;
}

void ProgressBar::setBorderWidth(int width) {
    d->binding->editExplicitOverrides([width](WidgetStyleData& overrides) {
        overrides.setProperty(StylePropertyNames::borderWidth(), qreal(qMax(0, width)));
    }, true);
}

int ProgressBar::cornerRadius() const {
    return d->m_cornerRadius;
}

void ProgressBar::setCornerRadius(int radius) {
    d->binding->editExplicitOverrides([radius](WidgetStyleData& overrides) {
        if (radius >= 0)
            overrides.setProperty(StylePropertyNames::cornerRadius(), radius);
        else
            overrides.clearProperty(StylePropertyNames::cornerRadius());
    }, true);
}

bool ProgressBar::event(QEvent* event) {
    const bool handled = QProgressBar::event(event);
    if (d && d->binding && event->type() == QEvent::EnabledChange)
        d->syncColors();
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

    const StateSet states = isEnabled() ? StateSet() : StateSet(StyleState::Disabled);
    if (d->style.hasProperty(StylePropertyNames::backgroundColor(), states))
        option.palette.setBrush(QPalette::Base, SurfaceFillPainter::createBrush(d->style.backgroundFill(states), rect(), devicePixelRatioF()));
    if (d->style.hasProperty(StylePropertyNames::progressColor(), states))
        option.palette.setBrush(QPalette::Highlight, SurfaceFillPainter::createBrush(d->style.fill(StylePropertyNames::progressColor(), states), rect(), devicePixelRatioF()));
    const QColor inside = d->style.property(StylePropertyNames::insideTextColor(), states).value<QColor>();
    if (inside.isValid())
        option.palette.setColor(QPalette::HighlightedText, inside);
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
