#include "animatedwidgets/buttons/hovericonbutton.h"

#include "animatedwidgets/utils/iconspin.h"

namespace animatedwidgets {

struct HoverIconButton::Private {
    IconSpin m_iconSpin;
    Shape m_shape = Shape::Circle;
    double m_embeddedIconRotation = 0.0;
};

HoverIconButton::HoverIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

HoverIconButton::~HoverIconButton() = default;

double HoverIconButton::embeddedIconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void HoverIconButton::setEmbeddedIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool HoverIconButton::embeddedIconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void HoverIconButton::setEmbeddedIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, !icon().isNull());
}

double HoverIconButton::embeddedIconRotation() const {
    return d->m_embeddedIconRotation;
}

void HoverIconButton::setEmbeddedIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_embeddedIconRotation == degrees)
        return;
    d->m_embeddedIconRotation = degrees;
    update();
}

ButtonStateStyle HoverIconButton::normalStyle() const {
    return {{}, {}, buttonContentColor(ButtonState::Normal)};
}

void HoverIconButton::setNormalStyle(const ButtonStateStyle& style) {
    setButtonContentColor(ButtonState::Normal, style.content());
}

ButtonStateStyle HoverIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, buttonContentColor(ButtonState::Hover)};
}

void HoverIconButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle HoverIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, buttonContentColor(ButtonState::Pressed)};
}

void HoverIconButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle HoverIconButton::disabledStyle() const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return {disabled.isValid() ? disabled : QColor(Qt::transparent), {}, buttonContentColor(ButtonState::Disabled)};
}

void HoverIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::hoverDisabled());
}

ButtonStateStyle HoverIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, buttonContentColor(ButtonState::Checked)};
}

void HoverIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::backgroundAndContent());
}

QColor HoverIconButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void HoverIconButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor HoverIconButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void HoverIconButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor HoverIconButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void HoverIconButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor HoverIconButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void HoverIconButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor HoverIconButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void HoverIconButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

HoverIconButton::Shape HoverIconButton::shape() const {
    return d->m_shape;
}

void HoverIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    updateGeometry();
    update();
}

int HoverIconButton::cornerRadius() const {
    return buttonCornerRadius();
}

void HoverIconButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

void HoverIconButton::preparePaint() {
    d->m_iconSpin.setIconVisible(!icon().isNull());
}

void HoverIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.circle = d->m_shape == Shape::Circle;
    option.content.iconOnly = true;
    option.content.spacing = 0;
}

void HoverIconButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.content.iconRotation = d->m_iconSpin.angle(d->m_embeddedIconRotation);
}

AnimatedButtonBase::ButtonDefaults HoverIconButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.supportsIconSpacing = false;
    defaults.normalBackground = SurfaceFill::none();
    defaults.hoverBackground = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    defaults.disabledBackground = SurfaceFill::none();
    defaults.normalContent = QColor(QStringLiteral("#202124"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString HoverIconButton::themeVariant() const {
    return QStringLiteral("hover-icon");
}

} // namespace animatedwidgets
