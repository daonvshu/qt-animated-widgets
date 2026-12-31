#include "animatedwidgets/labels/labelbase.h"

#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"

namespace animatedwidgets {

struct LabelBase::Private final : IThemeStyleAdapter {
    explicit Private(LabelBase* label)
        : owner(label)
    {
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        if (clickable)
            defaults.style.setProperty(StylePropertyNames::animationDuration(), 300);
        return defaults;
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                          const StyleApplyOptions&, QString*) override {
        style = target;
        cache.clear();
        owner->onLabelStyleChanged();
        return AdapterApplyResult::Applied;
    }

    LabelBase* owner;
    ThemeBinding* binding = nullptr;
    bool clickable = false;
    ResolvedStyleV2 style;
    SurfaceFillPainter::Cache cache;
};

LabelBase::LabelBase(QWidget* parent)
    : QAbstractButton(parent)
    , d(new Private(this))
{
    setFocusPolicy(Qt::NoFocus);
}

LabelBase::~LabelBase() {
    delete d->binding;
}

void LabelBase::initializeLabelTheme(const QString& type) {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{type, QStringLiteral("Label")};
    spec.supportedStates = StateSet(StyleState::Disabled);
    spec.semanticBindings = StyleResolverV2::standardLabelBindings();
    spec.derivableProperties.clear();
    d->clickable = type == QStringLiteral("ClickableIconLabel");
    if (d->clickable) {
        spec.supportedStates |= StateSet(StyleState::Pressed) | StyleState::Hover | StyleState::Checked;
        spec.semanticBindings.append({StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration()});
        spec.derivableProperties << StylePropertyNames::textColor();
        spec.autoDerivation = AutoDerivationConfig::forButton();
    }
    d->binding = new ThemeBinding(this, spec, d.data());
    d->style = d->binding->resolveStyleForCurrentOverrides();
}

QString LabelBase::styleRole() const {
    return d->binding ? d->binding->role() : QString();
}

void LabelBase::setStyleRole(const QString& role) {
    if (d->binding)
        d->binding->setRole(role);
}

ThemeContext* LabelBase::themeContext() const {
    return d->binding ? d->binding->context() : &ThemeContext::defaultContext();
}

void LabelBase::setThemeContext(ThemeContext* context) {
    if (d->binding)
        d->binding->setExplicitContext(context);
}

const ThemeBinding* LabelBase::themeBinding() const {
    return d->binding;
}

const ResolvedStyleV2& LabelBase::resolvedStyle() const {
    return d->style;
}

void LabelBase::resetThemeOverrides() {
    if (d->binding)
        d->binding->resetExplicitOverrides();
}

void LabelBase::clearTextColorOverride(StateSet states) {
    setLabelTextColor(states, QColor());
}

void LabelBase::setLabelTextColor(StateSet states, const QColor& color) {
    if (!d->binding || d->binding->isApplying())
        return;
    d->binding->editExplicitOverrides([states, color](WidgetStyleData& overrides) {
        const QString key = StylePropertyNames::textColor();
        if (states.isEmpty()) {
            if (color.isValid())
                overrides.setProperty(key, color);
            else
                overrides.clearProperty(key);
        } else if (color.isValid()) {
            overrides.setStateProperty(states, key, color);
        } else {
            overrides.clearStateProperty(states, key);
        }
    }, true);
}

void LabelBase::setLabelAnimationDuration(int duration) {
    if (!d->binding || d->binding->isApplying())
        return;
    d->binding->editExplicitOverrides([duration](WidgetStyleData& overrides) {
        overrides.setProperty(StylePropertyNames::animationDuration(), qMax(0, duration));
    }, true);
}

bool LabelBase::drawThemeBackground(QPainter& painter) const {
    const StateSet states = isEnabled() ? StateSet() : StateSet(StyleState::Disabled);
    if (!d->style.hasProperty(StylePropertyNames::backgroundColor(), states))
        return false;
    SurfaceFillPainter::paint(painter, rect(), d->style.backgroundFill(states), 0, false, &d->cache);
    return true;
}

QColor LabelBase::labelTextColor() const {
    const QColor color = d->style.textColor(isEnabled() ? StateSet() : StateSet(StyleState::Disabled));
    return color.isValid() ? color : palette().color(QPalette::WindowText);
}

void LabelBase::onLabelStyleChanged() {
    update();
}

} // namespace animatedwidgets
