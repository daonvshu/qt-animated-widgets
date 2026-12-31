#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

CardBoxStateProxy::CardBoxStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

CardBoxStateProxy CardBoxStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

CardBoxStateProxy& CardBoxStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(color));
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBorderColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBorderColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBorderWidth(qreal width) & {
    storage().setStateProperty(states(), StylePropertyNames::borderWidth(), width);
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return rebind();
}

CardBoxStateProxy& CardBoxStateProxy::setBorderWidth(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderWidth());
    return self();
}

CardBoxStateProxy CardBoxStateProxy::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return rebind();
}

ShadowWidgetStyle::ShadowWidgetStyle(const QString& role)
    : SurfaceWidgetStyleBase<ShadowWidgetStyle>(staticWidgetType(), role)
{
}

QString ShadowWidgetStyle::staticWidgetType() {
    return QStringLiteral("ShadowWidget");
}

CardBoxStyle::CardBoxStyle(const QString& role)
    : SurfaceWidgetStyleBase<CardBoxStyle>(staticWidgetType(), role)
{
}

QString CardBoxStyle::staticWidgetType() {
    return QStringLiteral("CardBox");
}

CardBoxStateProxy CardBoxStyle::disabled() & {
    return CardBoxStateProxy(storage(), StateSet(StyleState::Disabled));
}

CardBoxStyle& CardBoxStyle::setBackgroundColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBackgroundColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::backgroundColor());
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBorderColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::borderColor(), color);
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBorderColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::borderColor());
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBorderWidth(qreal width) & {
    storage().setProperty(StylePropertyNames::borderWidth(), width);
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setBorderWidth(InheritTag) & {
    storage().clearProperty(StylePropertyNames::borderWidth());
    return *this;
}

CardBoxStyle&& CardBoxStyle::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setCornerRadius(int radius) & {
    storage().setProperty(StylePropertyNames::cornerRadius(), radius);
    return *this;
}

CardBoxStyle&& CardBoxStyle::setCornerRadius(int radius) && {
    setCornerRadius(radius);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setCornerRadius(InheritTag) & {
    storage().clearProperty(StylePropertyNames::cornerRadius());
    return *this;
}

CardBoxStyle&& CardBoxStyle::setCornerRadius(InheritTag) && {
    setCornerRadius(Inherit);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setContentPadding(int padding) & {
    storage().setProperty(StylePropertyNames::contentPadding(), padding);
    return *this;
}

CardBoxStyle&& CardBoxStyle::setContentPadding(int padding) && {
    setContentPadding(padding);
    return std::move(*this);
}

CardBoxStyle& CardBoxStyle::setContentPadding(InheritTag) & {
    storage().clearProperty(StylePropertyNames::contentPadding());
    return *this;
}

CardBoxStyle&& CardBoxStyle::setContentPadding(InheritTag) && {
    setContentPadding(Inherit);
    return std::move(*this);
}

} // namespace animatedwidgets
