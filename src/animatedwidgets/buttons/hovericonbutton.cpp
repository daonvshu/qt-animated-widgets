#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct HoverIconButton::Private {
    IconSpin m_iconSpin;

    QColor m_normalContent = QColor("#202124");
    QColor m_hoverContent;
    QColor m_pressedContent;
    QColor m_disabledContent = QColor("#9298a2");
    QColor m_checkedContent;
    Shape m_shape = Shape::Circle;
    int m_cornerRadius = 6;
    double m_embeddedIconRotation = 0.0;
};

HoverIconButton::HoverIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    refreshButtonState(true);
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
    return {{}, {}, d->m_normalContent};
}

void HoverIconButton::setNormalStyle(const ButtonStateStyle& style) {
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, d->m_hoverContent};
}

void HoverIconButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, d->m_pressedContent};
}

void HoverIconButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::disabledStyle() const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return {disabled.isValid() ? disabled : QColor(Qt::transparent), {}, d->m_disabledContent};
}

void HoverIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    const QColor bg = style.background();
    if (!bg.isValid() || bg.alpha() == 0)
        clearBackgroundFill(ButtonState::Disabled);
    else
        setSolidBackgroundColor(ButtonState::Disabled, bg);
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, d->m_checkedContent};
}

void HoverIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor HoverIconButton::contentNormal() const {
    return d->m_normalContent;
}

void HoverIconButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentHover() const {
    return d->m_hoverContent;
}

void HoverIconButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void HoverIconButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void HoverIconButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void HoverIconButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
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
    return d->m_cornerRadius;
}

void HoverIconButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

QColor HoverIconButton::backgroundForState(ButtonState state) const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return ButtonStateColorUtils::resolveHoverOnly(
        {ButtonStateColorUtils::defaultActiveFill(), backgroundColor(ButtonState::Hover), backgroundColor(ButtonState::Pressed),
         backgroundColor(ButtonState::Checked), disabled.isValid() ? disabled : QColor(Qt::transparent)},
        state, darkerStep());
}

QColor HoverIconButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void HoverIconButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void HoverIconButton::preparePaint() {
    d->m_iconSpin.setIconVisible(!icon().isNull());
}

void HoverIconButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.cornerRadius = d->m_cornerRadius;
    option.circle = d->m_shape == Shape::Circle;

    option.content.iconOnly = true;
    option.content.spacing = 0;
}

void HoverIconButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.background = animatedBackgroundColor();
    option.surface.drawBackground = true;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_embeddedIconRotation);
}

QString HoverIconButton::themeVariant() const {
    return QStringLiteral("hover-icon");
}

void HoverIconButton::captureButtonThemeDefaults(WidgetStyleData& defaults) const {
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

void HoverIconButton::applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2&,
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
