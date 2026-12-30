#include "animatedwidgets/buttons/borderedbutton.h"

#include "animatedwidgets/utils/iconspin.h"

namespace animatedwidgets {

struct BorderedButton::Private {
    IconSpin m_iconSpin;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
    IconPlacement m_iconPlacement = IconPlacement::BeforeText;
    Qt::Alignment m_contentAlignment = Qt::AlignCenter;
    int m_contentHorizontalPadding = 0;
    int m_contentVerticalPadding = 0;
};

BorderedButton::BorderedButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    initThemeBinding();
}

BorderedButton::~BorderedButton() = default;

double BorderedButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void BorderedButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool BorderedButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void BorderedButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !icon().isNull());
}

bool BorderedButton::iconVisible() const {
    return d->m_iconVisible;
}

void BorderedButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double BorderedButton::iconRotation() const {
    return d->m_iconRotation;
}

void BorderedButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

ButtonStateStyle BorderedButton::normalStyle() const {
    return {backgroundColor(ButtonState::Normal), buttonBorderColor(ButtonState::Normal),
            buttonContentColor(ButtonState::Normal)};
}

void BorderedButton::setNormalStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Normal, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), buttonBorderColor(ButtonState::Hover),
            buttonContentColor(ButtonState::Hover)};
}

void BorderedButton::setHoverStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Hover, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), buttonBorderColor(ButtonState::Pressed),
            buttonContentColor(ButtonState::Pressed)};
}

void BorderedButton::setPressedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Pressed, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), buttonBorderColor(ButtonState::Disabled),
            buttonContentColor(ButtonState::Disabled)};
}

void BorderedButton::setDisabledStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Disabled, style, ButtonStateStyleMask::all());
}

ButtonStateStyle BorderedButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), buttonBorderColor(ButtonState::Checked),
            buttonContentColor(ButtonState::Checked)};
}

void BorderedButton::setCheckedStyle(const ButtonStateStyle& style) {
    applyButtonStateStyle(ButtonState::Checked, style, ButtonStateStyleMask::all());
}

QColor BorderedButton::borderNormal() const {
    return buttonBorderColor(ButtonState::Normal);
}

void BorderedButton::setBorderNormal(const QColor& color) {
    setButtonBorderColor(ButtonState::Normal, color);
}

QColor BorderedButton::borderHover() const {
    return buttonBorderColor(ButtonState::Hover);
}

void BorderedButton::setBorderHover(const QColor& color) {
    setButtonBorderColor(ButtonState::Hover, color);
}

QColor BorderedButton::borderPressed() const {
    return buttonBorderColor(ButtonState::Pressed);
}

void BorderedButton::setBorderPressed(const QColor& color) {
    setButtonBorderColor(ButtonState::Pressed, color);
}

QColor BorderedButton::borderDisabled() const {
    return buttonBorderColor(ButtonState::Disabled);
}

void BorderedButton::setBorderDisabled(const QColor& color) {
    setButtonBorderColor(ButtonState::Disabled, color);
}

QColor BorderedButton::borderChecked() const {
    return buttonBorderColor(ButtonState::Checked);
}

void BorderedButton::setBorderChecked(const QColor& color) {
    setButtonBorderColor(ButtonState::Checked, color);
}

QColor BorderedButton::contentNormal() const {
    return buttonContentColor(ButtonState::Normal);
}

void BorderedButton::setContentNormal(const QColor& color) {
    setButtonContentColor(ButtonState::Normal, color);
}

QColor BorderedButton::contentHover() const {
    return buttonContentColor(ButtonState::Hover);
}

void BorderedButton::setContentHover(const QColor& color) {
    setButtonContentColor(ButtonState::Hover, color);
}

QColor BorderedButton::contentPressed() const {
    return buttonContentColor(ButtonState::Pressed);
}

void BorderedButton::setContentPressed(const QColor& color) {
    setButtonContentColor(ButtonState::Pressed, color);
}

QColor BorderedButton::contentDisabled() const {
    return buttonContentColor(ButtonState::Disabled);
}

void BorderedButton::setContentDisabled(const QColor& color) {
    setButtonContentColor(ButtonState::Disabled, color);
}

QColor BorderedButton::contentChecked() const {
    return buttonContentColor(ButtonState::Checked);
}

void BorderedButton::setContentChecked(const QColor& color) {
    setButtonContentColor(ButtonState::Checked, color);
}

int BorderedButton::cornerRadius() const {
    return buttonCornerRadius();
}

void BorderedButton::setCornerRadius(int radius) {
    setButtonCornerRadius(radius);
}

qreal BorderedButton::borderWidth() const {
    return buttonBorderWidth();
}

void BorderedButton::setBorderWidth(qreal width) {
    setButtonBorderWidth(width);
}

int BorderedButton::iconSpacing() const {
    return buttonIconSpacing();
}

void BorderedButton::setIconSpacing(int spacing) {
    setButtonIconSpacing(spacing);
}

BorderedButton::IconPlacement BorderedButton::iconPlacement() const {
    return d->m_iconPlacement;
}

void BorderedButton::setIconPlacement(IconPlacement placement) {
    d->m_iconPlacement = placement;
    updateGeometry();
    update();
}

Qt::Alignment BorderedButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void BorderedButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_contentAlignment = alignment;
    updateGeometry();
    update();
}

int BorderedButton::contentHorizontalPadding() const {
    return d->m_contentHorizontalPadding;
}

void BorderedButton::setContentHorizontalPadding(int padding) {
    d->m_contentHorizontalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

int BorderedButton::contentVerticalPadding() const {
    return d->m_contentVerticalPadding;
}

void BorderedButton::setContentVerticalPadding(int padding) {
    d->m_contentVerticalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

void BorderedButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void BorderedButton::initLayoutOption(ButtonLayoutOption& option) const {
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

void BorderedButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

AnimatedButtonBase::ButtonDefaults BorderedButton::buttonDefaults() const {
    ButtonDefaults defaults;
    defaults.variant = themeVariant();
    defaults.drawsBackground = true;
    defaults.drawsBorder = true;
    defaults.normalBackground = SurfaceFill::solid(QColor(QStringLiteral("#ffffff")));
    defaults.disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f2f3f5")));
    defaults.normalBorder = QColor(QStringLiteral("#c8ccd4"));
    defaults.disabledBorder = QColor(QStringLiteral("#e0e2e6"));
    defaults.normalContent = QColor(QStringLiteral("#202124"));
    defaults.disabledContent = QColor(QStringLiteral("#9298a2"));
    return defaults;
}

QString BorderedButton::themeVariant() const {
    return QStringLiteral("bordered");
}

} // namespace animatedwidgets
