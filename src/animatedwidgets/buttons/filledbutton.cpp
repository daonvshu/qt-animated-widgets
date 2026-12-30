#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct FilledButton::Private {
    IconSpin m_iconSpin;

    QColor m_normalContent = QColor("#ffffff");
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

FilledButton::FilledButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    setSolidBackgroundColor(ButtonState::Normal, QColor("#3478f6"));
    setSolidBackgroundColor(ButtonState::Disabled, QColor("#e4e7ed"));
    refreshButtonState(true);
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
    return {backgroundColor(ButtonState::Normal), {}, d->m_normalContent};
}

void FilledButton::setNormalStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Normal, style.background());
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, d->m_hoverContent};
}

void FilledButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, d->m_pressedContent};
}

void FilledButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), {}, d->m_disabledContent};
}

void FilledButton::setDisabledStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Disabled, style.background());
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, d->m_checkedContent};
}

void FilledButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor FilledButton::contentNormal() const {
    return d->m_normalContent;
}

void FilledButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor FilledButton::contentHover() const {
    return d->m_hoverContent;
}

void FilledButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor FilledButton::contentPressed() const {
    return d->m_pressedContent;
}

void FilledButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor FilledButton::contentDisabled() const {
    return d->m_disabledContent;
}

void FilledButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor FilledButton::contentChecked() const {
    return d->m_checkedContent;
}

void FilledButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
}

int FilledButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void FilledButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

int FilledButton::iconSpacing() const {
    return d->m_iconSpacing;
}

void FilledButton::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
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

QColor FilledButton::backgroundForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve(
        {backgroundColor(ButtonState::Normal), backgroundColor(ButtonState::Hover), backgroundColor(ButtonState::Pressed),
         backgroundColor(ButtonState::Checked), backgroundColor(ButtonState::Disabled)},
        state, darkerStep());
}

QColor FilledButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void FilledButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void FilledButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void FilledButton::initLayoutOption(ButtonLayoutOption& option) const {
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

void FilledButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.background = animatedBackgroundColor();
    option.surface.drawBackground = true;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

QString FilledButton::themeVariant() const {
    return QStringLiteral("filled");
}

void FilledButton::captureButtonThemeDefaults(WidgetStyleData& defaults) const {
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

void FilledButton::applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2&,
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
