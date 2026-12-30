#include "animatedwidgets/buttons/outlinebutton.h"

#include "animatedwidgets/utils/iconspin.h"

namespace animatedwidgets {

struct OutlineButton::Private {
    IconSpin m_iconSpin;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
    IconPlacement m_iconPlacement = IconPlacement::BeforeText;
    Qt::Alignment m_contentAlignment = Qt::AlignCenter;
    int m_contentHorizontalPadding = 0;
    int m_contentVerticalPadding = 0;
};

OutlineButton::OutlineButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

OutlineButton::~OutlineButton() = default;

double OutlineButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void OutlineButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool OutlineButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void OutlineButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !icon().isNull());
}

bool OutlineButton::iconVisible() const {
    return d->m_iconVisible;
}

void OutlineButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double OutlineButton::iconRotation() const {
    return d->m_iconRotation;
}

void OutlineButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

ButtonStateStyle OutlineButton::normalStyle() const {
    return {{}, buttonBorderColor(ButtonState::Normal), buttonContentColor(ButtonState::Normal)};
}

void OutlineButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineButton::hoverStyle() const {
    return {{}, buttonBorderColor(ButtonState::Hover), buttonContentColor(ButtonState::Hover)};
}

void OutlineButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineButton::pressedStyle() const {
    return {{}, buttonBorderColor(ButtonState::Pressed), buttonContentColor(ButtonState::Pressed)};
}

void OutlineButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineButton::disabledStyle() const {
    return {{}, buttonBorderColor(ButtonState::Disabled), buttonContentColor(ButtonState::Disabled)};
}

void OutlineButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::borderAndContent());
}

ButtonStateStyle OutlineButton::checkedStyle() const {
    return {{}, buttonBorderColor(ButtonState::Checked), buttonContentColor(ButtonState::Checked)};
}

void OutlineButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::borderAndContent());
}

QColor OutlineButton::borderNormal() const {
    return buttonBorderColor(ButtonState::Normal);
}

void OutlineButton::setBorderNormal(const QColor& color) {
    setButtonBorderColor(ButtonState::Normal, color);
}

QColor OutlineButton::borderHover() const {
    return buttonBorderColor(ButtonState::Hover);
}

void OutlineButton::setBorderHover(const QColor& color) {
    setButtonBorderColor(ButtonState::Hover, color);
}

QColor OutlineButton::borderPressed() const {
    return buttonBorderColor(ButtonState::Pressed);
}

void OutlineButton::setBorderPressed(const QColor& color) {
    setButtonBorderColor(ButtonState::Pressed, color);
}

QColor OutlineButton::borderDisabled() const {
    return buttonBorderColor(ButtonState::Disabled);
}

void OutlineButton::setBorderDisabled(const QColor& color) {
    setButtonBorderColor(ButtonState::Disabled, color);
}

QColor OutlineButton::borderChecked() const {
    return buttonBorderColor(ButtonState::Checked);
}

void OutlineButton::setBorderChecked(const QColor& color) {
    setButtonBorderColor(ButtonState::Checked, color);
}

QColor OutlineButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void OutlineButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor OutlineButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void OutlineButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor OutlineButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void OutlineButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor OutlineButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void OutlineButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor OutlineButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void OutlineButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

int OutlineButton::cornerRadius() const {
    return buttonCornerRadius();
}

void OutlineButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

qreal OutlineButton::borderWidth() const {
    return buttonBorderWidth();
}

void OutlineButton::setBorderWidth(qreal width) {
    setButtonBorderWidth(width);
}

int OutlineButton::iconSpacing() const {
    return buttonIconSpacing();
}

void OutlineButton::setIconSpacing(int spacing) {
    setButtonIconSpacing(spacing);
}

OutlineButton::IconPlacement OutlineButton::iconPlacement() const {
    return d->m_iconPlacement;
}

void OutlineButton::setIconPlacement(IconPlacement placement) {
    d->m_iconPlacement = placement;
    updateGeometry();
    update();
}

Qt::Alignment OutlineButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void OutlineButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_contentAlignment = alignment;
    updateGeometry();
    update();
}

int OutlineButton::contentHorizontalPadding() const {
    return d->m_contentHorizontalPadding;
}

void OutlineButton::setContentHorizontalPadding(int padding) {
    d->m_contentHorizontalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

int OutlineButton::contentVerticalPadding() const {
    return d->m_contentVerticalPadding;
}

void OutlineButton::setContentVerticalPadding(int padding) {
    d->m_contentVerticalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

void OutlineButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void OutlineButton::initLayoutOption(ButtonLayoutOption& option) const {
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

void OutlineButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

AnimatedButtonBase::ButtonDefaults OutlineButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBorder = true;
    defaults.normalBorder = QColor(QStringLiteral("#3478f6"));
    defaults.disabledBorder = QColor(QStringLiteral("#c8ccd4"));
    defaults.normalContent = QColor(QStringLiteral("#3478f6"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString OutlineButton::themeVariant() const {
    return QStringLiteral("outline");
}

} // namespace animatedwidgets
