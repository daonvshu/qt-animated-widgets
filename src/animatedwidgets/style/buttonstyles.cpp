#include "animatedwidgets/style/buttonstyles.h"

namespace animatedwidgets {

ButtonStateProxy::ButtonStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

ButtonStateProxy ButtonStateProxy::hover() const {
    return withState(StyleState::Hover);
}

ButtonStateProxy ButtonStateProxy::pressed() const {
    return withState(StyleState::Pressed);
}

ButtonStateProxy ButtonStateProxy::focus() const {
    return withState(StyleState::Focus);
}

ButtonStateProxy ButtonStateProxy::checked() const {
    return withState(StyleState::Checked);
}

ButtonStateProxy ButtonStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

ButtonStateProxy& ButtonStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return self();
}

ButtonStateProxy ButtonStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

ButtonStateProxy ButtonStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

ButtonStateProxy ButtonStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBorderColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

ButtonStateProxy ButtonStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBorderColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

ButtonStateProxy ButtonStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBorderWidth(qreal width) & {
    storage().setStateProperty(states(), StylePropertyNames::borderWidth(), width);
    return self();
}

ButtonStateProxy ButtonStateProxy::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setBorderWidth(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderWidth());
    return self();
}

ButtonStateProxy ButtonStateProxy::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setTextColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

ButtonStateProxy ButtonStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

ButtonStateProxy& ButtonStateProxy::setTextColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

ButtonStateProxy ButtonStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

ButtonStyle::ButtonStyle(const QString& role)
    : ButtonStyleBase<ButtonStyle>(staticWidgetType(), role)
{
}

QString ButtonStyle::staticWidgetType() {
    return QStringLiteral("Button");
}

FilledButtonStyle::FilledButtonStyle(const QString& role)
    : ButtonStyleBase<FilledButtonStyle>(staticWidgetType(), role)
{
}

QString FilledButtonStyle::staticWidgetType() {
    return QStringLiteral("FilledButton");
}

OutlineButtonStyle::OutlineButtonStyle(const QString& role)
    : ButtonStyleBase<OutlineButtonStyle>(staticWidgetType(), role)
{
}

QString OutlineButtonStyle::staticWidgetType() {
    return QStringLiteral("OutlineButton");
}

BorderedButtonStyle::BorderedButtonStyle(const QString& role)
    : ButtonStyleBase<BorderedButtonStyle>(staticWidgetType(), role)
{
}

QString BorderedButtonStyle::staticWidgetType() {
    return QStringLiteral("BorderedButton");
}

HoverButtonStyle::HoverButtonStyle(const QString& role)
    : ButtonStyleBase<HoverButtonStyle>(staticWidgetType(), role)
{
}

QString HoverButtonStyle::staticWidgetType() {
    return QStringLiteral("HoverButton");
}

FilledIconButtonStyle::FilledIconButtonStyle(const QString& role)
    : ButtonStyleBase<FilledIconButtonStyle>(staticWidgetType(), role)
{
}

QString FilledIconButtonStyle::staticWidgetType() {
    return QStringLiteral("FilledIconButton");
}

OutlineIconButtonStyle::OutlineIconButtonStyle(const QString& role)
    : ButtonStyleBase<OutlineIconButtonStyle>(staticWidgetType(), role)
{
}

QString OutlineIconButtonStyle::staticWidgetType() {
    return QStringLiteral("OutlineIconButton");
}

BorderedIconButtonStyle::BorderedIconButtonStyle(const QString& role)
    : ButtonStyleBase<BorderedIconButtonStyle>(staticWidgetType(), role)
{
}

QString BorderedIconButtonStyle::staticWidgetType() {
    return QStringLiteral("BorderedIconButton");
}

HoverIconButtonStyle::HoverIconButtonStyle(const QString& role)
    : ButtonStyleBase<HoverIconButtonStyle>(staticWidgetType(), role)
{
}

QString HoverIconButtonStyle::staticWidgetType() {
    return QStringLiteral("HoverIconButton");
}

} // namespace animatedwidgets
