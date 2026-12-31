#include "animatedwidgets/style/inputstyles.h"

namespace animatedwidgets {

InputStateProxy::InputStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

InputStateProxy InputStateProxy::hover() const {
    return withState(StyleState::Hover);
}

InputStateProxy InputStateProxy::focus() const {
    return withState(StyleState::Focus);
}

InputStateProxy InputStateProxy::readOnly() const {
    return withState(StyleState::ReadOnly);
}

InputStateProxy InputStateProxy::error() const {
    return withState(StyleState::Error);
}

InputStateProxy InputStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

InputStateProxy& InputStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return self();
}

InputStateProxy InputStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

InputStateProxy& InputStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

InputStateProxy InputStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

InputStateProxy& InputStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

InputStateProxy InputStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

InputStateProxy& InputStateProxy::setBorderColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

InputStateProxy InputStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

InputStateProxy& InputStateProxy::setBorderColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

InputStateProxy InputStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

InputStateProxy& InputStateProxy::setBorderWidth(qreal width) & {
    storage().setStateProperty(states(), StylePropertyNames::borderWidth(), width);
    return self();
}

InputStateProxy InputStateProxy::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return rebind();
}

InputStateProxy& InputStateProxy::setBorderWidth(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderWidth());
    return self();
}

InputStateProxy InputStateProxy::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return rebind();
}

InputStateProxy& InputStateProxy::setTextColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::textColor(), color);
    return self();
}

InputStateProxy InputStateProxy::setTextColor(const QColor& color) && {
    setTextColor(color);
    return rebind();
}

InputStateProxy& InputStateProxy::setTextColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::textColor());
    return self();
}

InputStateProxy InputStateProxy::setTextColor(InheritTag) && {
    setTextColor(Inherit);
    return rebind();
}

InputStyle::InputStyle(const QString& role)
    : InputStyleBase<InputStyle>(staticWidgetType(), role)
{
}

QString InputStyle::staticWidgetType() {
    return QStringLiteral("Input");
}

LineEditStyle::LineEditStyle(const QString& role)
    : InputStyleBase<LineEditStyle>(staticWidgetType(), role)
{
}

QString LineEditStyle::staticWidgetType() {
    return QStringLiteral("LineEdit");
}

IconLineEditStyle::IconLineEditStyle(const QString& role)
    : IconInputStyleBase<IconLineEditStyle>(staticWidgetType(), role)
{
}

QString IconLineEditStyle::staticWidgetType() {
    return QStringLiteral("IconLineEdit");
}

PasswordLineEditStyle::PasswordLineEditStyle(const QString& role)
    : IconInputStyleBase<PasswordLineEditStyle>(staticWidgetType(), role)
{
}

QString PasswordLineEditStyle::staticWidgetType() {
    return QStringLiteral("PasswordLineEdit");
}

SearchLineEditStyle::SearchLineEditStyle(const QString& role)
    : IconInputStyleBase<SearchLineEditStyle>(staticWidgetType(), role)
{
}

QString SearchLineEditStyle::staticWidgetType() {
    return QStringLiteral("SearchLineEdit");
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightEnabled(bool enabled) & {
    storage().setProperty(StylePropertyNames::highlightEnabled(), enabled);
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightEnabled(bool enabled) && {
    setHighlightEnabled(enabled);
    return std::move(self());
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightEnabled(InheritTag) & {
    storage().clearProperty(StylePropertyNames::highlightEnabled());
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightEnabled(InheritTag) && {
    setHighlightEnabled(Inherit);
    return std::move(self());
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightColor(const QColor& color) & {
    storage().setProperty(StylePropertyNames::highlightColor(), color);
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightColor(const QColor& color) && {
    setHighlightColor(color);
    return std::move(self());
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightColor(InheritTag) & {
    storage().clearProperty(StylePropertyNames::highlightColor());
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightColor(InheritTag) && {
    setHighlightColor(Inherit);
    return std::move(self());
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightBold(bool bold) & {
    storage().setProperty(StylePropertyNames::highlightBold(), bold);
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightBold(bool bold) && {
    setHighlightBold(bold);
    return std::move(self());
}

SearchLineEditStyle& SearchLineEditStyle::setHighlightBold(InheritTag) & {
    storage().clearProperty(StylePropertyNames::highlightBold());
    return self();
}

SearchLineEditStyle&& SearchLineEditStyle::setHighlightBold(InheritTag) && {
    setHighlightBold(Inherit);
    return std::move(self());
}

PlainTextEditStyle::PlainTextEditStyle(const QString& role)
    : InputStyleBase<PlainTextEditStyle>(staticWidgetType(), role)
{
}

QString PlainTextEditStyle::staticWidgetType() {
    return QStringLiteral("PlainTextEdit");
}

TextEditStyle::TextEditStyle(const QString& role)
    : InputStyleBase<TextEditStyle>(staticWidgetType(), role)
{
}

QString TextEditStyle::staticWidgetType() {
    return QStringLiteral("TextEdit");
}

TextBrowserStyle::TextBrowserStyle(const QString& role)
    : InputStyleBase<TextBrowserStyle>(staticWidgetType(), role)
{
}

QString TextBrowserStyle::staticWidgetType() {
    return QStringLiteral("TextBrowser");
}

SpinBoxStyle::SpinBoxStyle(const QString& role)
    : SpinBoxStyleBase<SpinBoxStyle>(staticWidgetType(), role)
{
}

QString SpinBoxStyle::staticWidgetType() {
    return QStringLiteral("SpinBox");
}

DoubleSpinBoxStyle::DoubleSpinBoxStyle(const QString& role)
    : SpinBoxStyleBase<DoubleSpinBoxStyle>(staticWidgetType(), role)
{
}

QString DoubleSpinBoxStyle::staticWidgetType() {
    return QStringLiteral("DoubleSpinBox");
}

CompositeInputStateProxy::CompositeInputStateProxy(WidgetStyleData& storage, StateSet states)
    : Base(storage, states)
{
}

CompositeInputStateProxy CompositeInputStateProxy::hover() const {
    return withState(StyleState::Hover);
}

CompositeInputStateProxy CompositeInputStateProxy::focus() const {
    return withState(StyleState::Focus);
}

CompositeInputStateProxy CompositeInputStateProxy::readOnly() const {
    return withState(StyleState::ReadOnly);
}

CompositeInputStateProxy CompositeInputStateProxy::error() const {
    return withState(StyleState::Error);
}

CompositeInputStateProxy CompositeInputStateProxy::disabled() const {
    return withState(StyleState::Disabled);
}

CompositeInputStateProxy& CompositeInputStateProxy::setBackgroundColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBackgroundColor(const QColor& color) && {
    setBackgroundColor(color);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBackgroundColor(const SurfaceFill& fill) & {
    storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBackgroundColor(const SurfaceFill& fill) && {
    setBackgroundColor(fill);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBackgroundColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBackgroundColor(InheritTag) && {
    setBackgroundColor(Inherit);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBorderColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::borderColor(), color);
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBorderColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderColor());
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBorderWidth(qreal width) & {
    storage().setStateProperty(states(), StylePropertyNames::borderWidth(), width);
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBorderWidth(qreal width) && {
    setBorderWidth(width);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setBorderWidth(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::borderWidth());
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setBorderWidth(InheritTag) && {
    setBorderWidth(Inherit);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setDividerColor(const QColor& color) & {
    storage().setStateProperty(states(), StylePropertyNames::dividerColor(), color);
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setDividerColor(const QColor& color) && {
    setDividerColor(color);
    return rebind();
}

CompositeInputStateProxy& CompositeInputStateProxy::setDividerColor(InheritTag) & {
    storage().clearStateProperty(states(), StylePropertyNames::dividerColor());
    return self();
}

CompositeInputStateProxy CompositeInputStateProxy::setDividerColor(InheritTag) && {
    setDividerColor(Inherit);
    return rebind();
}

CompositeInputStyle::CompositeInputStyle(const QString& role)
    : CompositeInputStyleBase<CompositeInputStyle>(staticWidgetType(), role)
{
}

QString CompositeInputStyle::staticWidgetType() {
    return QStringLiteral("CompositeInput");
}

CompositeLineEditStyle::CompositeLineEditStyle(const QString& role)
    : CompositeInputStyleBase<CompositeLineEditStyle>(staticWidgetType(), role)
{
}

QString CompositeLineEditStyle::staticWidgetType() {
    return QStringLiteral("CompositeLineEdit");
}

CompositePlainTextEditStyle::CompositePlainTextEditStyle(const QString& role)
    : CompositeInputStyleBase<CompositePlainTextEditStyle>(staticWidgetType(), role)
{
}

QString CompositePlainTextEditStyle::staticWidgetType() {
    return QStringLiteral("CompositePlainTextEdit");
}

CompositeSpinBoxStyle::CompositeSpinBoxStyle(const QString& role)
    : CompositeInputStyleBase<CompositeSpinBoxStyle>(staticWidgetType(), role)
{
}

QString CompositeSpinBoxStyle::staticWidgetType() {
    return QStringLiteral("CompositeSpinBox");
}

CompositeDoubleSpinBoxStyle::CompositeDoubleSpinBoxStyle(const QString& role)
    : CompositeInputStyleBase<CompositeDoubleSpinBoxStyle>(staticWidgetType(), role)
{
}

QString CompositeDoubleSpinBoxStyle::staticWidgetType() {
    return QStringLiteral("CompositeDoubleSpinBox");
}

} // namespace animatedwidgets
