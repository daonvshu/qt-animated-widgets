#include "animatedwidgets/buttons/hoverbutton.h"

#include "animatedwidgets/utils/iconspin.h"

namespace animatedwidgets {

struct HoverButton::Private {
    IconSpin m_iconSpin;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
    IconPlacement m_iconPlacement = IconPlacement::BeforeText;
    Qt::Alignment m_contentAlignment = Qt::AlignCenter;
    int m_contentHorizontalPadding = 0;
    int m_contentVerticalPadding = 0;
};

HoverButton::HoverButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

HoverButton::~HoverButton() = default;

double HoverButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void HoverButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool HoverButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void HoverButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !icon().isNull());
}

bool HoverButton::iconVisible() const {
    return d->m_iconVisible;
}

void HoverButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double HoverButton::iconRotation() const {
    return d->m_iconRotation;
}

void HoverButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

ButtonStateStyle HoverButton::normalStyle() const {
    return {{}, {}, buttonContentColor(ButtonState::Normal)};
}

void HoverButton::setNormalStyle(const ButtonStateStyle& style) {
    setButtonContentColor(ButtonState::Normal, style.content());
}

ButtonStateStyle HoverButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, buttonContentColor(ButtonState::Hover)};
}

void HoverButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle HoverButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, buttonContentColor(ButtonState::Pressed)};
}

void HoverButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle HoverButton::disabledStyle() const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return {disabled.isValid() ? disabled : QColor(Qt::transparent), {}, buttonContentColor(ButtonState::Disabled)};
}

void HoverButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::hoverDisabled());
}

ButtonStateStyle HoverButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, buttonContentColor(ButtonState::Checked)};
}

void HoverButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::backgroundAndContent());
}

QColor HoverButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void HoverButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor HoverButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void HoverButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor HoverButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void HoverButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor HoverButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void HoverButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor HoverButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void HoverButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

int HoverButton::cornerRadius() const {
    return buttonCornerRadius();
}

void HoverButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

int HoverButton::iconSpacing() const {
    return buttonIconSpacing();
}

void HoverButton::setIconSpacing(int spacing) {
    setButtonIconSpacing(spacing);
}

HoverButton::IconPlacement HoverButton::iconPlacement() const {
    return d->m_iconPlacement;
}

void HoverButton::setIconPlacement(IconPlacement placement) {
    d->m_iconPlacement = placement;
    updateGeometry();
    update();
}

Qt::Alignment HoverButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void HoverButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_contentAlignment = alignment;
    updateGeometry();
    update();
}

int HoverButton::contentHorizontalPadding() const {
    return d->m_contentHorizontalPadding;
}

void HoverButton::setContentHorizontalPadding(int padding) {
    d->m_contentHorizontalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

int HoverButton::contentVerticalPadding() const {
    return d->m_contentVerticalPadding;
}

void HoverButton::setContentVerticalPadding(int padding) {
    d->m_contentVerticalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

void HoverButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void HoverButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);

    auto& content = option.content;
    content.text = text();
    content.spacing = buttonIconSpacing();
    content.placement = contentPlacement(d->m_iconPlacement);
    content.alignment = d->m_contentAlignment;
    content.horizontalPadding = d->m_contentHorizontalPadding;
    content.verticalPadding = d->m_contentVerticalPadding;
    content.iconVisible = d->m_iconVisible;
}

void HoverButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

AnimatedButtonBase::ButtonDefaults HoverButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.normalBackground = SurfaceFill::none();
    defaults.hoverBackground = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    defaults.disabledBackground = SurfaceFill::none();
    defaults.normalContent = QColor(QStringLiteral("#202124"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString HoverButton::themeVariant() const {
    return QStringLiteral("hover");
}

} // namespace animatedwidgets
