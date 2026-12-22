#include "animatedwidgets/buttons/outlineiconbutton.h"

#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct OutlineIconButton::Private {
    QColor m_normalBorder = QColor("#3478f6");
    QColor m_hoverBorder;
    QColor m_pressedBorder;
    QColor m_disabledBorder = QColor("#c8ccd4");
    QColor m_checkedBorder;
    QColor m_normalContent = QColor("#3478f6");
    QColor m_hoverContent;
    QColor m_pressedContent;
    QColor m_disabledContent = QColor("#9298a2");
    QColor m_checkedContent;
    Shape m_shape = Shape::Circle;
    int m_cornerRadius = 6;
    qreal m_borderWidth = 1.0;
};

OutlineIconButton::OutlineIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    refreshButtonState(true);
    initThemeBinding();
}

OutlineIconButton::~OutlineIconButton() = default;

ButtonStateStyle OutlineIconButton::normalStyle() const {
    return {{}, d->m_normalBorder, d->m_normalContent};
}

void OutlineIconButton::setNormalStyle(const ButtonStateStyle& style) {
    recordExplicitBorderColor(ButtonState::Normal, style.border());
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::hoverStyle() const {
    return {{}, d->m_hoverBorder, d->m_hoverContent};
}

void OutlineIconButton::setHoverStyle(const ButtonStateStyle& style) {
    recordExplicitBorderColor(ButtonState::Hover, style.border());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::pressedStyle() const {
    return {{}, d->m_pressedBorder, d->m_pressedContent};
}

void OutlineIconButton::setPressedStyle(const ButtonStateStyle& style) {
    recordExplicitBorderColor(ButtonState::Pressed, style.border());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::disabledStyle() const {
    return {{}, d->m_disabledBorder, d->m_disabledContent};
}

void OutlineIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    recordExplicitBorderColor(ButtonState::Disabled, style.border());
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::checkedStyle() const {
    return {{}, d->m_checkedBorder, d->m_checkedContent};
}

void OutlineIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    recordExplicitBorderColor(ButtonState::Checked, style.border());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor OutlineIconButton::borderNormal() const {
    return d->m_normalBorder;
}

void OutlineIconButton::setBorderNormal(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Normal, color);
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderHover() const {
    return d->m_hoverBorder;
}

void OutlineIconButton::setBorderHover(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Hover, color);
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderPressed() const {
    return d->m_pressedBorder;
}

void OutlineIconButton::setBorderPressed(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Pressed, color);
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void OutlineIconButton::setBorderDisabled(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Disabled, color);
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderChecked() const {
    return d->m_checkedBorder;
}

void OutlineIconButton::setBorderChecked(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Checked, color);
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentNormal() const {
    return d->m_normalContent;
}

void OutlineIconButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentHover() const {
    return d->m_hoverContent;
}

void OutlineIconButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void OutlineIconButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void OutlineIconButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void OutlineIconButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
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
    return d->m_cornerRadius;
}

void OutlineIconButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

qreal OutlineIconButton::borderWidth() const {
    return d->m_borderWidth;
}

void OutlineIconButton::setBorderWidth(qreal width) {
    const qreal clamped = qMax(qreal(0), width);
    recordExplicitBorderWidth(clamped);
    d->m_borderWidth = clamped;
    updateGeometry();
    update();
}

QColor OutlineIconButton::borderForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBorder, d->m_hoverBorder, d->m_pressedBorder, d->m_checkedBorder, d->m_disabledBorder}, state, darkerStep());
}

QColor OutlineIconButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void OutlineIconButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBorderColor(borderForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void OutlineIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.borderWidth = d->m_borderWidth;
    option.cornerRadius = d->m_cornerRadius;
    option.circle = d->m_shape == Shape::Circle;

    option.content.iconOnly = true;
    option.content.spacing = 0;
}

void OutlineIconButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.border = animatedBorderColor();
    option.surface.drawBorder = true;
}

QString OutlineIconButton::themeVariant() const {
    return QStringLiteral("outline-icon");
}

void OutlineIconButton::captureButtonThemeDefaults(ResolvedStyle& defaults) const {
    defaults.surface.border.normal = d->m_normalBorder;
    defaults.surface.border.hover = d->m_hoverBorder;
    defaults.surface.border.pressed = d->m_pressedBorder;
    defaults.surface.border.checked = d->m_checkedBorder;
    defaults.surface.border.disabled = d->m_disabledBorder;
    defaults.surface.content.normal = d->m_normalContent;
    defaults.surface.content.hover = d->m_hoverContent;
    defaults.surface.content.pressed = d->m_pressedContent;
    defaults.surface.content.checked = d->m_checkedContent;
    defaults.surface.content.disabled = d->m_disabledContent;
    defaults.surface.cornerRadius = d->m_cornerRadius;
    defaults.surface.borderWidth = d->m_borderWidth;
}

void OutlineIconButton::applyButtonThemeSurface(const ResolvedStyle& target, const StyleDiff&,
                                                bool& geometryChanged, bool& visualChanged) {
    const auto updateColor = [&](QColor& member, const QColor& next) {
        if (member != next) {
            member = next;
            visualChanged = true;
        }
    };
    updateColor(d->m_normalBorder, target.surface.border.normal);
    updateColor(d->m_hoverBorder, target.surface.border.hover);
    updateColor(d->m_pressedBorder, target.surface.border.pressed);
    updateColor(d->m_checkedBorder, target.surface.border.checked);
    updateColor(d->m_disabledBorder, target.surface.border.disabled);
    updateColor(d->m_normalContent, target.surface.content.normal);
    updateColor(d->m_hoverContent, target.surface.content.hover);
    updateColor(d->m_pressedContent, target.surface.content.pressed);
    updateColor(d->m_checkedContent, target.surface.content.checked);
    updateColor(d->m_disabledContent, target.surface.content.disabled);

    const int nextRadius = qMax(0, target.surface.cornerRadius);
    if (d->m_cornerRadius != nextRadius) {
        d->m_cornerRadius = nextRadius;
        geometryChanged = true;
    }
    const qreal nextBorderWidth = qMax(qreal(0), target.surface.borderWidth);
    if (!qFuzzyCompare(d->m_borderWidth + 1.0, nextBorderWidth + 1.0)) {
        d->m_borderWidth = nextBorderWidth;
        geometryChanged = true;
    }
}

} // namespace animatedwidgets
