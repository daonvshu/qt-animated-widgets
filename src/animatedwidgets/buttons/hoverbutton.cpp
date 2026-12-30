#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct HoverButton::Private {
    IconSpin m_iconSpin;

    QColor m_normalContent = QColor("#202124");
    QColor m_hoverContent;
    QColor m_pressedContent;
    QColor m_disabledContent = QColor("#9298a2");
    QColor m_checkedContent;
    int m_cornerRadius = 6;
    int m_iconSpacing = 6;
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
    refreshButtonState(true);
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
    return {{}, {}, d->m_normalContent};
}

void HoverButton::setNormalStyle(const ButtonStateStyle& style) {
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, d->m_hoverContent};
}

void HoverButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, d->m_pressedContent};
}

void HoverButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverButton::disabledStyle() const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return {disabled.isValid() ? disabled : QColor(Qt::transparent), {}, d->m_disabledContent};
}

void HoverButton::setDisabledStyle(const ButtonStateStyle& style) {
    const QColor bg = style.background();
    if (!bg.isValid() || bg.alpha() == 0)
        clearBackgroundFill(ButtonState::Disabled);
    else
        setSolidBackgroundColor(ButtonState::Disabled, bg);
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, d->m_checkedContent};
}

void HoverButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor HoverButton::contentNormal() const {
    return d->m_normalContent;
}

void HoverButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor HoverButton::contentHover() const {
    return d->m_hoverContent;
}

void HoverButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor HoverButton::contentPressed() const {
    return d->m_pressedContent;
}

void HoverButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor HoverButton::contentDisabled() const {
    return d->m_disabledContent;
}

void HoverButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor HoverButton::contentChecked() const {
    return d->m_checkedContent;
}

void HoverButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
}

int HoverButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void HoverButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

int HoverButton::iconSpacing() const {
    return d->m_iconSpacing;
}

void HoverButton::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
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

QColor HoverButton::backgroundForState(ButtonState state) const {
    const QColor disabled = backgroundColor(ButtonState::Disabled);
    return ButtonStateColorUtils::resolveHoverOnly(
        {ButtonStateColorUtils::defaultActiveFill(), backgroundColor(ButtonState::Hover), backgroundColor(ButtonState::Pressed),
         backgroundColor(ButtonState::Checked), disabled.isValid() ? disabled : QColor(Qt::transparent)},
        state, darkerStep());
}

QColor HoverButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void HoverButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void HoverButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void HoverButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.cornerRadius = d->m_cornerRadius;

    auto& content = option.content;
    content.text = text();
    content.spacing = d->m_iconSpacing;
    content.placement = contentPlacement(d->m_iconPlacement);
    content.alignment = d->m_contentAlignment;
    content.horizontalPadding = d->m_contentHorizontalPadding;
    content.verticalPadding = d->m_contentVerticalPadding;
    content.iconVisible = d->m_iconVisible;
}

void HoverButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.background = animatedBackgroundColor();
    option.surface.drawBackground = true;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

QString HoverButton::themeVariant() const {
    return QStringLiteral("hover");
}

void HoverButton::captureButtonThemeDefaults(WidgetStyleData& defaults) const {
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

void HoverButton::applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2&,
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
