#include "animatedwidgets/buttons/filledbutton.h"

#include "animatedwidgets/utils/iconspin.h"

namespace animatedwidgets {

struct FilledButton::Private {
    IconSpin m_iconSpin;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
    IconPlacement m_iconPlacement = IconPlacement::BeforeText;
    Qt::Alignment m_contentAlignment = Qt::AlignCenter;
    int m_contentHorizontalPadding = 0;
    int m_contentVerticalPadding = 0;
};

FilledButton::FilledButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

FilledButton::~FilledButton() = default;

double FilledButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void FilledButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool FilledButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void FilledButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !icon().isNull());
}

bool FilledButton::iconVisible() const {
    return d->m_iconVisible;
}

void FilledButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double FilledButton::iconRotation() const {
    return d->m_iconRotation;
}

void FilledButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

ButtonStateStyle FilledButton::normalStyle() const {
    return {backgroundColor(ButtonState::Normal), {}, buttonContentColor(ButtonState::Normal)};
}

void FilledButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, buttonContentColor(ButtonState::Hover)};
}

void FilledButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, buttonContentColor(ButtonState::Pressed)};
}

void FilledButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), {}, buttonContentColor(ButtonState::Disabled)};
}

void FilledButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::backgroundAndContent());
}

ButtonStateStyle FilledButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, buttonContentColor(ButtonState::Checked)};
}

void FilledButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::backgroundAndContent());
}

QColor FilledButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void FilledButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor FilledButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void FilledButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor FilledButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void FilledButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor FilledButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void FilledButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor FilledButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void FilledButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

int FilledButton::cornerRadius() const {
    return buttonCornerRadius();
}

void FilledButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

int FilledButton::iconSpacing() const {
    return buttonIconSpacing();
}

void FilledButton::setIconSpacing(int spacing) {
    setButtonIconSpacing(spacing);
}

FilledButton::IconPlacement FilledButton::iconPlacement() const {
    return d->m_iconPlacement;
}

void FilledButton::setIconPlacement(IconPlacement placement) {
    d->m_iconPlacement = placement;
    updateGeometry();
    update();
}

Qt::Alignment FilledButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void FilledButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_contentAlignment = alignment;
    updateGeometry();
    update();
}

int FilledButton::contentHorizontalPadding() const {
    return d->m_contentHorizontalPadding;
}

void FilledButton::setContentHorizontalPadding(int padding) {
    d->m_contentHorizontalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

int FilledButton::contentVerticalPadding() const {
    return d->m_contentVerticalPadding;
}

void FilledButton::setContentVerticalPadding(int padding) {
    d->m_contentVerticalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

void FilledButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void FilledButton::initLayoutOption(ButtonLayoutOption& option) const {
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

void FilledButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

AnimatedButtonBase::ButtonDefaults FilledButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.normalBackground = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
    defaults.disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#e4e7ed")));
    defaults.normalContent = QColor(QStringLiteral("#ffffff"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString FilledButton::themeVariant() const {
    return QStringLiteral("filled");
}

} // namespace animatedwidgets
