#include "animatedwidgets/style/popupstyles.h"

namespace animatedwidgets {

PopupStateProxy::PopupStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

PopupStateProxy PopupStateProxy::hover() const {
    return withState(StyleState::Hover);
}

PopupStateProxy PopupStateProxy::selected() const {
    return withState(StyleState::Selected);
}

PopupStateProxy PopupStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

PopupStateProxy& PopupStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(color));
    return self();
}

PopupStateProxy PopupStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

PopupStateProxy PopupStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

PopupStateProxy PopupStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBorderColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

PopupStateProxy PopupStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBorderColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

PopupStateProxy PopupStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBorderWidth(qreal width) & {
    storage().setStateProperty(states(), StylePropertyNames::borderWidth(), width);
    return self();
}

PopupStateProxy PopupStateProxy::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setBorderWidth(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderWidth());
    return self();
}

PopupStateProxy PopupStateProxy::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setTextColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

PopupStateProxy PopupStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

PopupStateProxy& PopupStateProxy::setTextColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

PopupStateProxy PopupStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

PopupStyle::PopupStyle(const QString& role)
    : PopupStyleBase<PopupStyle>(staticWidgetType(), role)
{
}

QString PopupStyle::staticWidgetType() {
    return QStringLiteral("Popup");
}

PopupMenuStyle::PopupMenuStyle(const QString& role)
    : PopupMenuStyleBase<PopupMenuStyle>(staticWidgetType(), role)
{
}

QString PopupMenuStyle::staticWidgetType() {
    return QStringLiteral("PopupMenu");
}

SearchPopupMenuStyle::SearchPopupMenuStyle(const QString& role)
    : SearchablePopupMenuStyleBase<SearchPopupMenuStyle>(staticWidgetType(), role)
{
}

QString SearchPopupMenuStyle::staticWidgetType() {
    return QStringLiteral("SearchPopupMenu");
}

TreePopupMenuStyle::TreePopupMenuStyle(const QString& role)
    : SearchablePopupMenuStyleBase<TreePopupMenuStyle>(staticWidgetType(), role)
{
}

QString TreePopupMenuStyle::staticWidgetType() {
    return QStringLiteral("TreePopupMenu");
}

CascaderPopupMenuStyle::CascaderPopupMenuStyle(const QString& role)
    : PopupMenuStyleBase<CascaderPopupMenuStyle>(staticWidgetType(), role)
{
}

QString CascaderPopupMenuStyle::staticWidgetType() {
    return QStringLiteral("CascaderPopupMenu");
}

} // namespace animatedwidgets
