#include "animatedwidgets/buttons/fillediconbutton.h"

#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct FilledIconButton::Private {
    QColor m_normalContent = QColor("#ffffff");
    QColor m_hoverContent;
    QColor m_pressedContent;
    QColor m_disabledContent = QColor("#9298a2");
    QColor m_checkedContent;
    Shape m_shape = Shape::Circle;
    int m_cornerRadius = 6;
};

FilledIconButton::FilledIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    setSolidBackgroundColor(ButtonState::Normal, QColor("#3478f6"));
    setSolidBackgroundColor(ButtonState::Disabled, QColor("#e4e7ed"));
    refreshButtonState(true);
    initThemeBinding();
}

FilledIconButton::~FilledIconButton() = default;

ButtonStateStyle FilledIconButton::normalStyle() const {
    return {backgroundColor(ButtonState::Normal), {}, d->m_normalContent};
}

void FilledIconButton::setNormalStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Normal, style.background());
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, d->m_hoverContent};
}

void FilledIconButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, d->m_pressedContent};
}

void FilledIconButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), {}, d->m_disabledContent};
}

void FilledIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Disabled, style.background());
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, d->m_checkedContent};
}

void FilledIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor FilledIconButton::contentNormal() const {
    return d->m_normalContent;
}

void FilledIconButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentHover() const {
    return d->m_hoverContent;
}

void FilledIconButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void FilledIconButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void FilledIconButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void FilledIconButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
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
    return d->m_cornerRadius;
}

void FilledIconButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

QColor FilledIconButton::backgroundForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve(
        {backgroundColor(ButtonState::Normal), backgroundColor(ButtonState::Hover), backgroundColor(ButtonState::Pressed),
         backgroundColor(ButtonState::Checked), backgroundColor(ButtonState::Disabled)},
        state, darkerStep());
}

QColor FilledIconButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void FilledIconButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void FilledIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.cornerRadius = d->m_cornerRadius;
    option.circle = d->m_shape == Shape::Circle;

    option.content.iconOnly = true;
    option.content.spacing = 0;
}

void FilledIconButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.background = animatedBackgroundColor();
    option.surface.drawBackground = true;
}

QString FilledIconButton::themeVariant() const {
    return QStringLiteral("filled-icon");
}

void FilledIconButton::captureButtonThemeDefaults(WidgetStyleData& defaults) const {
    auto captureColor = [&](StateSet state, const QColor& c) {
        if (!c.isValid())
            return;
        if (state.isEmpty())
            defaults.setProperty(StylePropertyNames::textColor(), c);
        else
            defaults.setStateProperty(state, StylePropertyNames::textColor(), c);
    };
    captureColor({}, d->m_normalContent);
    captureColor(StateSet(StyleState::Hover), d->m_hoverContent);
    captureColor(StateSet(StyleState::Pressed), d->m_pressedContent);
    captureColor(StateSet(StyleState::Checked), d->m_checkedContent);
    captureColor(StateSet(StyleState::Disabled), d->m_disabledContent);
    defaults.setProperty(StylePropertyNames::cornerRadius(), d->m_cornerRadius);
}

void FilledIconButton::applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2&,
                                               bool& geometryChanged, bool& visualChanged) {
    const auto updateColor = [&](QColor& member, const QColor& next) {
        if (member != next) {
            member = next;
            visualChanged = true;
        }
    };
    updateColor(d->m_normalContent, target.textColor());
    updateColor(d->m_hoverContent, target.textColor(StateSet(StyleState::Hover)));
    updateColor(d->m_pressedContent, target.textColor(StateSet(StyleState::Pressed)));
    updateColor(d->m_checkedContent, target.textColor(StateSet(StyleState::Checked)));
    updateColor(d->m_disabledContent, target.textColor(StateSet(StyleState::Disabled)));

    const int nextRadius = qMax(0, target.cornerRadius(d->m_cornerRadius));
    if (d->m_cornerRadius != nextRadius) {
        d->m_cornerRadius = nextRadius;
        geometryChanged = true;
    }
}

} // namespace animatedwidgets
