#include "animatedwidgets/style/selectionstyles.h"

namespace animatedwidgets {

SelectionStateProxy::SelectionStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

SelectionStateProxy SelectionStateProxy::hover() const {
    return withState(StyleState::Hover);
}

SelectionStateProxy SelectionStateProxy::pressed() const {
    return withState(StyleState::Pressed);
}

SelectionStateProxy SelectionStateProxy::checked() const {
    return withState(StyleState::Checked);
}

SelectionStateProxy SelectionStateProxy::focus() const {
    return withState(StyleState::Focus);
}

SelectionStateProxy SelectionStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

SelectionStateProxy& SelectionStateProxy::setCheckedIconColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::checkedIconColor(), color);
    return self();
}

SelectionStateProxy SelectionStateProxy::setCheckedIconColor(const QColor& color) && {
    setCheckedIconColor(color);
    return rebind();
}

SelectionStateProxy& SelectionStateProxy::setCheckedIconColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::checkedIconColor());
    return self();
}

SelectionStateProxy SelectionStateProxy::setCheckedIconColor(InheritTag) && {
    setCheckedIconColor(Inherit);
    return rebind();
}

SelectionStateProxy& SelectionStateProxy::setUncheckedIconColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::uncheckedIconColor(), color);
    return self();
}

SelectionStateProxy SelectionStateProxy::setUncheckedIconColor(const QColor& color) && {
    setUncheckedIconColor(color);
    return rebind();
}

SelectionStateProxy& SelectionStateProxy::setUncheckedIconColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::uncheckedIconColor());
    return self();
}

SelectionStateProxy SelectionStateProxy::setUncheckedIconColor(InheritTag) && {
    setUncheckedIconColor(Inherit);
    return rebind();
}

SelectionStateProxy& SelectionStateProxy::setTextColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

SelectionStateProxy SelectionStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

SelectionStateProxy& SelectionStateProxy::setTextColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

SelectionStateProxy SelectionStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

CheckBoxStateProxy::CheckBoxStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

CheckBoxStateProxy CheckBoxStateProxy::hover() const {
    return withState(StyleState::Hover);
}

CheckBoxStateProxy CheckBoxStateProxy::pressed() const {
    return withState(StyleState::Pressed);
}

CheckBoxStateProxy CheckBoxStateProxy::checked() const {
    return withState(StyleState::Checked);
}

CheckBoxStateProxy CheckBoxStateProxy::focus() const {
    return withState(StyleState::Focus);
}

CheckBoxStateProxy CheckBoxStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

CheckBoxStateProxy& CheckBoxStateProxy::setCheckedIconColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::checkedIconColor(), color);
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setCheckedIconColor(const QColor& color) && {
    setCheckedIconColor(color);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setCheckedIconColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::checkedIconColor());
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setCheckedIconColor(InheritTag) && {
    setCheckedIconColor(Inherit);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setUncheckedIconColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::uncheckedIconColor(), color);
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setUncheckedIconColor(const QColor& color) && {
    setUncheckedIconColor(color);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setUncheckedIconColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::uncheckedIconColor());
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setUncheckedIconColor(InheritTag) && {
    setUncheckedIconColor(Inherit);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setPartiallyCheckedIconColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::partiallyCheckedIconColor(), color);
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setPartiallyCheckedIconColor(const QColor& color) && {
    setPartiallyCheckedIconColor(color);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setPartiallyCheckedIconColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::partiallyCheckedIconColor());
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setPartiallyCheckedIconColor(InheritTag) && {
    setPartiallyCheckedIconColor(Inherit);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setTextColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

CheckBoxStateProxy& CheckBoxStateProxy::setTextColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

CheckBoxStateProxy CheckBoxStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

QString SelectionStyle::staticWidgetType() {
    return QStringLiteral("Selection");
}

SelectionStyle::SelectionStyle(const QString& role)
    : SelectionStyleBase<SelectionStyle, SelectionStateProxy>(staticWidgetType(), role)
{
}

QString CheckBoxStyle::staticWidgetType() {
    return QStringLiteral("CheckBox");
}

CheckBoxStyle::CheckBoxStyle(const QString& role)
    : SelectionStyleBase<CheckBoxStyle, CheckBoxStateProxy>(staticWidgetType(), role)
{
}

CheckBoxStyle& CheckBoxStyle::setPartiallyCheckedIconColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::partiallyCheckedIconColor(), color);
    return self();
}

CheckBoxStyle&& CheckBoxStyle::setPartiallyCheckedIconColor(const QColor& color) && {
    setPartiallyCheckedIconColor(color);
    return std::move(self());
}

CheckBoxStyle& CheckBoxStyle::setPartiallyCheckedIconColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::partiallyCheckedIconColor());
    return self();
}

CheckBoxStyle&& CheckBoxStyle::setPartiallyCheckedIconColor(InheritTag) && {
    setPartiallyCheckedIconColor(Inherit);
    return std::move(self());
}

QString RadioButtonStyle::staticWidgetType() {
    return QStringLiteral("RadioButton");
}

RadioButtonStyle::RadioButtonStyle(const QString& role)
    : SelectionStyleBase<RadioButtonStyle, SelectionStateProxy>(staticWidgetType(), role)
{
}

} // namespace animatedwidgets
