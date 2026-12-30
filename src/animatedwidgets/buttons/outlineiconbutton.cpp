#include "animatedwidgets/buttons/outlineiconbutton.h"

namespace animatedwidgets {

struct OutlineIconButton::Private {
    Shape m_shape = Shape::Circle;
};

OutlineIconButton::OutlineIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

OutlineIconButton::~OutlineIconButton() = default;

ButtonStateStyle OutlineIconButton::normalStyle() const {
    return {{}, buttonBorderColor(ButtonState::Normal), buttonContentColor(ButtonState::Normal)};
}

void OutlineIconButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineIconButton::hoverStyle() const {
    return {{}, buttonBorderColor(ButtonState::Hover), buttonContentColor(ButtonState::Hover)};
}

void OutlineIconButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineIconButton::pressedStyle() const {
    return {{}, buttonBorderColor(ButtonState::Pressed), buttonContentColor(ButtonState::Pressed)};
}

void OutlineIconButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineIconButton::disabledStyle() const {
    return {{}, buttonBorderColor(ButtonState::Disabled), buttonContentColor(ButtonState::Disabled)};
}

void OutlineIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineIconButton::checkedStyle() const {
    return {{}, buttonBorderColor(ButtonState::Checked), buttonContentColor(ButtonState::Checked)};
}

void OutlineIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::borderAndContent());
}

QColor OutlineIconButton::borderNormal() const {
    return buttonBorderColor(ButtonState::Normal);
}

void OutlineIconButton::setBorderNormal(const QColor& color) {
    setButtonBorderColor(ButtonState::Normal, color);
}

QColor OutlineIconButton::borderHover() const {
    return buttonBorderColor(ButtonState::Hover);
}

void OutlineIconButton::setBorderHover(const QColor& color) {
    setButtonBorderColor(ButtonState::Hover, color);
}

QColor OutlineIconButton::borderPressed() const {
    return buttonBorderColor(ButtonState::Pressed);
}

void OutlineIconButton::setBorderPressed(const QColor& color) {
    setButtonBorderColor(ButtonState::Pressed, color);
}

QColor OutlineIconButton::borderDisabled() const {
    return buttonBorderColor(ButtonState::Disabled);
}

void OutlineIconButton::setBorderDisabled(const QColor& color) {
    setButtonBorderColor(ButtonState::Disabled, color);
}

QColor OutlineIconButton::borderChecked() const {
    return buttonBorderColor(ButtonState::Checked);
}

void OutlineIconButton::setBorderChecked(const QColor& color) {
    setButtonBorderColor(ButtonState::Checked, color);
}

QColor OutlineIconButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void OutlineIconButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor OutlineIconButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void OutlineIconButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor OutlineIconButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void OutlineIconButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor OutlineIconButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void OutlineIconButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor OutlineIconButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void OutlineIconButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

OutlineIconButton::Shape OutlineIconButton::shape() const {
    return d->m_shape;
}

void OutlineIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    updateGeometry();
    update();
}

int OutlineIconButton::cornerRadius() const {
    return buttonCornerRadius();
}

void OutlineIconButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

qreal OutlineIconButton::borderWidth() const {
    return buttonBorderWidth();
}

void OutlineIconButton::setBorderWidth(qreal width) {
    setButtonBorderWidth(width);
}

void OutlineIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.circle = d->m_shape == Shape::Circle;
    option.content.iconOnly = true;
    option.content.spacing = 0;
}

AnimatedButtonBase::ButtonDefaults OutlineIconButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBorder = true;
    defaults.supportsIconSpacing = false;
    defaults.normalBorder = QColor(QStringLiteral("#3478f6"));
    defaults.disabledBorder = QColor(QStringLiteral("#c8ccd4"));
    defaults.normalContent = QColor(QStringLiteral("#3478f6"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString OutlineIconButton::themeVariant() const {
    return QStringLiteral("outline-icon");
}

} // namespace animatedwidgets
