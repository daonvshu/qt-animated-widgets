#include "animatedwidgets/style/comboboxstyles.h"

namespace animatedwidgets {

ComboBoxStyle::ComboBoxStyle(const QString& role)
    : ComboBoxStyleBase<ComboBoxStyle>(staticWidgetType(), role)
{
}

QString ComboBoxStyle::staticWidgetType() {
    return QStringLiteral("ComboBox");
}

SearchComboBoxStyle::SearchComboBoxStyle(const QString& role)
    : SearchableComboBoxStyleBase<SearchComboBoxStyle>(staticWidgetType(), role)
{
}

QString SearchComboBoxStyle::staticWidgetType() {
    return QStringLiteral("SearchComboBox");
}

CreatableComboBoxStyle::CreatableComboBoxStyle(const QString& role)
    : SearchableComboBoxStyleBase<CreatableComboBoxStyle>(staticWidgetType(), role)
{
}

QString CreatableComboBoxStyle::staticWidgetType() {
    return QStringLiteral("CreatableComboBox");
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonContentColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::createButtonContentColor(), color);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonContentColor(const QColor& color) && {
    setCreateButtonContentColor(color);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonContentColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonContentColor());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonContentColor(InheritTag) && {
    setCreateButtonContentColor(Inherit);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonHoverContentColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::createButtonHoverContentColor(), color);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonHoverContentColor(const QColor& color) && {
    setCreateButtonHoverContentColor(color);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonHoverContentColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonHoverContentColor());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonHoverContentColor(InheritTag) && {
    setCreateButtonHoverContentColor(Inherit);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonPressedContentColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::createButtonPressedContentColor(), color);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonPressedContentColor(const QColor& color) && {
    setCreateButtonPressedContentColor(color);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonPressedContentColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonPressedContentColor());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonPressedContentColor(InheritTag) && {
    setCreateButtonPressedContentColor(Inherit);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonHoverBackground(const QColor& color) & {
    storage().setProperty(StylePropertyNames::createButtonHoverBackground(), color);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonHoverBackground(const QColor& color) && {
    setCreateButtonHoverBackground(color);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonHoverBackground(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonHoverBackground());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonHoverBackground(InheritTag) && {
    setCreateButtonHoverBackground(Inherit);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonPressedBackground(const QColor& color) & {
    storage().setProperty(StylePropertyNames::createButtonPressedBackground(), color);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonPressedBackground(const QColor& color) && {
    setCreateButtonPressedBackground(color);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonPressedBackground(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonPressedBackground());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonPressedBackground(InheritTag) && {
    setCreateButtonPressedBackground(Inherit);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonCornerRadius(int radius) & {
    storage().setProperty(StylePropertyNames::createButtonCornerRadius(), radius);
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonCornerRadius(int radius) && {
    setCreateButtonCornerRadius(radius);
    return std::move(*this);
}

CreatableComboBoxStyle& CreatableComboBoxStyle::setCreateButtonCornerRadius(InheritTag) & {
    storage().clearProperty(StylePropertyNames::createButtonCornerRadius());
    return *this;
}

CreatableComboBoxStyle&& CreatableComboBoxStyle::setCreateButtonCornerRadius(InheritTag) && {
    setCreateButtonCornerRadius(Inherit);
    return std::move(*this);
}

TreeComboBoxStyle::TreeComboBoxStyle(const QString& role)
    : SearchableComboBoxStyleBase<TreeComboBoxStyle>(staticWidgetType(), role)
{
}

QString TreeComboBoxStyle::staticWidgetType() {
    return QStringLiteral("TreeComboBox");
}

CascaderComboBoxStyle::CascaderComboBoxStyle(const QString& role)
    : ComboBoxStyleBase<CascaderComboBoxStyle>(staticWidgetType(), role)
{
}

QString CascaderComboBoxStyle::staticWidgetType() {
    return QStringLiteral("CascaderComboBox");
}

MultiSelectComboBoxStyle::MultiSelectComboBoxStyle(const QString& role)
    : CompositeInputStyleBase<MultiSelectComboBoxStyle>(staticWidgetType(), role)
{
}

QString MultiSelectComboBoxStyle::staticWidgetType() {
    return QStringLiteral("MultiSelectComboBox");
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBackgroundColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::tagBackgroundColor(), WidgetStyleData::encodeFillColor(color));
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBackgroundColor(const QColor& color) && {
    setTagBackgroundColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBackgroundColor(const SurfaceFill& fill) & {
    storage().setProperty(StylePropertyNames::tagBackgroundColor(), QVariant::fromValue(fill));
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBackgroundColor(const SurfaceFill& fill) && {
    setTagBackgroundColor(fill);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBackgroundColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagBackgroundColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBackgroundColor(InheritTag) && {
    setTagBackgroundColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBorderColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::tagBorderColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBorderColor(const QColor& color) && {
    setTagBorderColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBorderColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagBorderColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBorderColor(InheritTag) && {
    setTagBorderColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagTextColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::tagTextColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagTextColor(const QColor& color) && {
    setTagTextColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagTextColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagTextColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagTextColor(InheritTag) && {
    setTagTextColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagCornerRadius(int radius) & {
    storage().setProperty(StylePropertyNames::tagCornerRadius(), radius);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagCornerRadius(int radius) && {
    setTagCornerRadius(radius);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagCornerRadius(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagCornerRadius());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagCornerRadius(InheritTag) && {
    setTagCornerRadius(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBorderWidth(int width) & {
    storage().setProperty(StylePropertyNames::tagBorderWidth(), width);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBorderWidth(int width) && {
    setTagBorderWidth(width);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagBorderWidth(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagBorderWidth());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagBorderWidth(InheritTag) && {
    setTagBorderWidth(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::clearButtonColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonColor(const QColor& color) && {
    setClearButtonColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearButtonColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonColor(InheritTag) && {
    setClearButtonColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonHoverColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::clearButtonHoverColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonHoverColor(const QColor& color) && {
    setClearButtonHoverColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonHoverColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearButtonHoverColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonHoverColor(InheritTag) && {
    setClearButtonHoverColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonPressedColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::clearButtonPressedColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonPressedColor(const QColor& color) && {
    setClearButtonPressedColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonPressedColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearButtonPressedColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonPressedColor(InheritTag) && {
    setClearButtonPressedColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonHoverBackground(const QColor& color) & {
    storage().setProperty(StylePropertyNames::clearButtonHoverBackground(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonHoverBackground(const QColor& color) && {
    setClearButtonHoverBackground(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonHoverBackground(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearButtonHoverBackground());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonHoverBackground(InheritTag) && {
    setClearButtonHoverBackground(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonPressedBackground(const QColor& color) & {
    storage().setProperty(StylePropertyNames::clearButtonPressedBackground(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonPressedBackground(const QColor& color) && {
    setClearButtonPressedBackground(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearButtonPressedBackground(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearButtonPressedBackground());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearButtonPressedBackground(InheritTag) && {
    setClearButtonPressedBackground(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::arrowColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowColor(const QColor& color) && {
    setArrowColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::arrowColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowColor(InheritTag) && {
    setArrowColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowHoverColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::arrowHoverColor(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowHoverColor(const QColor& color) && {
    setArrowHoverColor(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowHoverColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::arrowHoverColor());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowHoverColor(InheritTag) && {
    setArrowHoverColor(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowHoverBackground(const QColor& color) & {
    storage().setProperty(StylePropertyNames::arrowHoverBackground(), color);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowHoverBackground(const QColor& color) && {
    setArrowHoverBackground(color);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowHoverBackground(InheritTag) & {
    storage().clearProperty(StylePropertyNames::arrowHoverBackground());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowHoverBackground(InheritTag) && {
    setArrowHoverBackground(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::iconHint(), enabled);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setIconHint(bool enabled) && {
    setIconHint(enabled);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::iconHint());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setIconHint(InheritTag) && {
    setIconHint(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::tagIconHint(), enabled);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagIconHint(bool enabled) && {
    setTagIconHint(enabled);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setTagIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::tagIconHint());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setTagIconHint(InheritTag) && {
    setTagIconHint(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::clearIconHint(), enabled);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearIconHint(bool enabled) && {
    setClearIconHint(enabled);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setClearIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::clearIconHint());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setClearIconHint(InheritTag) && {
    setClearIconHint(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::arrowIconHint(), enabled);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowIconHint(bool enabled) && {
    setArrowIconHint(enabled);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setArrowIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::arrowIconHint());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setArrowIconHint(InheritTag) && {
    setArrowIconHint(Inherit);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setPopupIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::popupIconHint(), enabled);
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setPopupIconHint(bool enabled) && {
    setPopupIconHint(enabled);
    return std::move(*this);
}

MultiSelectComboBoxStyle& MultiSelectComboBoxStyle::setPopupIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::popupIconHint());
    return *this;
}

MultiSelectComboBoxStyle&& MultiSelectComboBoxStyle::setPopupIconHint(InheritTag) && {
    setPopupIconHint(Inherit);
    return std::move(*this);
}

CompositeComboBoxStyle::CompositeComboBoxStyle(const QString& role)
    : CompositeInputStyleBase<CompositeComboBoxStyle>(staticWidgetType(), role)
{
}

QString CompositeComboBoxStyle::staticWidgetType() {
    return QStringLiteral("CompositeComboBox");
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::iconHint(), enabled);
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setIconHint(bool enabled) && {
    setIconHint(enabled);
    return std::move(*this);
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::iconHint());
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setIconHint(InheritTag) && {
    setIconHint(Inherit);
    return std::move(*this);
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setItemIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::itemIconHint(), enabled);
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setItemIconHint(bool enabled) && {
    setItemIconHint(enabled);
    return std::move(*this);
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setItemIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::itemIconHint());
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setItemIconHint(InheritTag) && {
    setItemIconHint(Inherit);
    return std::move(*this);
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setArrowIconHint(bool enabled) & {
    storage().setProperty(StylePropertyNames::arrowIconHint(), enabled);
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setArrowIconHint(bool enabled) && {
    setArrowIconHint(enabled);
    return std::move(*this);
}

CompositeComboBoxStyle& CompositeComboBoxStyle::setArrowIconHint(InheritTag) & {
    storage().clearProperty(StylePropertyNames::arrowIconHint());
    return *this;
}

CompositeComboBoxStyle&& CompositeComboBoxStyle::setArrowIconHint(InheritTag) && {
    setArrowIconHint(Inherit);
    return std::move(*this);
}

} // namespace animatedwidgets
