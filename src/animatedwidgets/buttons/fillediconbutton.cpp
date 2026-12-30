#include "animatedwidgets/buttons/fillediconbutton.h"

namespace animatedwidgets {

struct FilledIconButton::Private {
    Shape m_shape = Shape::Circle;
};

FilledIconButton::FilledIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

FilledIconButton::~FilledIconButton() = default;

ButtonStateStyle FilledIconButton::normalStyle() const {
    return {backgroundColor(ButtonState::Normal), {}, buttonContentColor(ButtonState::Normal)};
}

void FilledIconButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, buttonContentColor(ButtonState::Hover)};
}

void FilledIconButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, buttonContentColor(ButtonState::Pressed)};
}

void FilledIconButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledIconButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), {}, buttonContentColor(ButtonState::Disabled)};
}

void FilledIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, buttonContentColor(ButtonState::Checked)};
}

void FilledIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::backgroundAndContent());
}

QColor FilledIconButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void FilledIconButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor FilledIconButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void FilledIconButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor FilledIconButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void FilledIconButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor FilledIconButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void FilledIconButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor FilledIconButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void FilledIconButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

FilledIconButton::Shape FilledIconButton::shape() const {
    return d->m_shape;
}

void FilledIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    updateGeometry();
    update();
}

int FilledIconButton::cornerRadius() const {
    return buttonCornerRadius();
}

void FilledIconButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

void FilledIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.circle = d->m_shape == Shape::Circle;
    option.content.iconOnly = true;
    option.content.spacing = 0;
}

AnimatedButtonBase::ButtonDefaults FilledIconButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.supportsIconSpacing = false;
    defaults.normalBackground = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    defaults.disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#e4e7ed")));
    defaults.normalContent = QColor(QStringLiteral("#ffffff"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString FilledIconButton::themeVariant() const {
    return QStringLiteral("filled-icon");
}

} // namespace animatedwidgets
