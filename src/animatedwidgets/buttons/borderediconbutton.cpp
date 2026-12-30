#include "animatedwidgets/buttons/borderediconbutton.h"

namespace animatedwidgets {

struct BorderedIconButton::Private {
    Shape m_shape = Shape::Circle;
};

BorderedIconButton::BorderedIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

BorderedIconButton::~BorderedIconButton() = default;

ButtonStateStyle BorderedIconButton::normalStyle() const {
    return {backgroundColor(ButtonState::Normal), buttonBorderColor(ButtonState::Normal),
            buttonContentColor(ButtonState::Normal)};
}

void BorderedIconButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), buttonBorderColor(ButtonState::Hover),
            buttonContentColor(ButtonState::Hover)};
}

void BorderedIconButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), buttonBorderColor(ButtonState::Pressed),
            buttonContentColor(ButtonState::Pressed)};
}

void BorderedIconButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedIconButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), buttonBorderColor(ButtonState::Disabled),
            buttonContentColor(ButtonState::Disabled)};
}

void BorderedIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), buttonBorderColor(ButtonState::Checked),
            buttonContentColor(ButtonState::Checked)};
}

void BorderedIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::all());
}

QColor BorderedIconButton::borderNormal() const {
    return buttonBorderColor(ButtonState::Normal);
}

void BorderedIconButton::setBorderNormal(const QColor& color) {
    setButtonBorderColor(ButtonState::Normal, color);
}

QColor BorderedIconButton::borderHover() const {
    return buttonBorderColor(ButtonState::Hover);
}

void BorderedIconButton::setBorderHover(const QColor& color) {
    setButtonBorderColor(ButtonState::Hover, color);
}

QColor BorderedIconButton::borderPressed() const {
    return buttonBorderColor(ButtonState::Pressed);
}

void BorderedIconButton::setBorderPressed(const QColor& color) {
    setButtonBorderColor(ButtonState::Pressed, color);
}

QColor BorderedIconButton::borderDisabled() const {
    return buttonBorderColor(ButtonState::Disabled);
}

void BorderedIconButton::setBorderDisabled(const QColor& color) {
    setButtonBorderColor(ButtonState::Disabled, color);
}

QColor BorderedIconButton::borderChecked() const {
    return buttonBorderColor(ButtonState::Checked);
}

void BorderedIconButton::setBorderChecked(const QColor& color) {
    setButtonBorderColor(ButtonState::Checked, color);
}

QColor BorderedIconButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void BorderedIconButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor BorderedIconButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void BorderedIconButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor BorderedIconButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void BorderedIconButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor BorderedIconButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void BorderedIconButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor BorderedIconButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void BorderedIconButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

BorderedIconButton::Shape BorderedIconButton::shape() const {
    return d->m_shape;
}

void BorderedIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    updateGeometry();
    update();
}

int BorderedIconButton::cornerRadius() const {
    return buttonCornerRadius();
}

void BorderedIconButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

qreal BorderedIconButton::borderWidth() const {
    return buttonBorderWidth();
}

void BorderedIconButton::setBorderWidth(qreal width) {
    setButtonBorderWidth(width);
}

void BorderedIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.circle = d->m_shape == Shape::Circle;
    option.content.iconOnly = true;
    option.content.spacing = 0;
}

AnimatedButtonBase::ButtonDefaults BorderedIconButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.drawsBorder = true;
    defaults.supportsIconSpacing = false;
    defaults.normalBackground = SurfaceFill::solid(QColor(QStringLiteral("#ffffff")));
    defaults.disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f2f3f5")));
    defaults.normalBorder = QColor(QStringLiteral("#c8ccd4"));
    defaults.disabledBorder = QColor(QStringLiteral("#e0e2e6"));
    defaults.normalContent = QColor(QStringLiteral("#202124"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString BorderedIconButton::themeVariant() const {
    return QStringLiteral("bordered-icon");
}

} // namespace animatedwidgets
