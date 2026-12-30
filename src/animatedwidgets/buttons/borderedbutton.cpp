#include "animatedwidgets/buttons/borderedbutton.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/widgetstyledata.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

namespace animatedwidgets {

struct BorderedButton::Private {
    IconSpin m_iconSpin;

    QColor m_normalBorder = QColor("#c8ccd4");
    QColor m_hoverBorder;
    QColor m_pressedBorder;
    QColor m_disabledBorder = QColor("#e0e2e6");
    QColor m_checkedBorder;
    QColor m_normalContent = QColor("#202124");
    QColor m_hoverContent;
    QColor m_pressedContent;
    QColor m_disabledContent = QColor("#9298a2");
    QColor m_checkedContent;
    int m_cornerRadius = 6;
    qreal m_borderWidth = 1.0;
    int m_iconSpacing = 6;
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
    setSolidBackgroundColor(ButtonState::Normal, QColor("#ffffff"));
    setSolidBackgroundColor(ButtonState::Disabled, QColor("#f2f3f5"));
    refreshButtonState(true);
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
    return {backgroundColor(ButtonState::Normal), d->m_normalBorder, d->m_normalContent};
}

void BorderedButton::setNormalStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Normal, style.background());
    recordExplicitBorderColor(ButtonState::Normal, style.border());
    recordExplicitContentColor(ButtonState::Normal, style.content());
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), d->m_hoverBorder, d->m_hoverContent};
}

void BorderedButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    recordExplicitBorderColor(ButtonState::Hover, style.border());
    recordExplicitContentColor(ButtonState::Hover, style.content());
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), d->m_pressedBorder, d->m_pressedContent};
}

void BorderedButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
    recordExplicitBorderColor(ButtonState::Pressed, style.border());
    recordExplicitContentColor(ButtonState::Pressed, style.content());
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::disabledStyle() const {
    return {backgroundColor(ButtonState::Disabled), d->m_disabledBorder, d->m_disabledContent};
}

void BorderedButton::setDisabledStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Disabled, style.background());
    recordExplicitBorderColor(ButtonState::Disabled, style.border());
    recordExplicitContentColor(ButtonState::Disabled, style.content());
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), d->m_checkedBorder, d->m_checkedContent};
}

void BorderedButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    recordExplicitBorderColor(ButtonState::Checked, style.border());
    recordExplicitContentColor(ButtonState::Checked, style.content());
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor BorderedButton::borderNormal() const {
    return d->m_normalBorder;
}

void BorderedButton::setBorderNormal(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Normal, color);
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderHover() const {
    return d->m_hoverBorder;
}

void BorderedButton::setBorderHover(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Hover, color);
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderPressed() const {
    return d->m_pressedBorder;
}

void BorderedButton::setBorderPressed(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Pressed, color);
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void BorderedButton::setBorderDisabled(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Disabled, color);
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderChecked() const {
    return d->m_checkedBorder;
}

void BorderedButton::setBorderChecked(const QColor& color) {
    recordExplicitBorderColor(ButtonState::Checked, color);
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor BorderedButton::contentNormal() const {
    return d->m_normalContent;
}

void BorderedButton::setContentNormal(const QColor& color) {
    recordExplicitContentColor(ButtonState::Normal, color);
    d->m_normalContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentHover() const {
    return d->m_hoverContent;
}

void BorderedButton::setContentHover(const QColor& color) {
    recordExplicitContentColor(ButtonState::Hover, color);
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentPressed() const {
    return d->m_pressedContent;
}

void BorderedButton::setContentPressed(const QColor& color) {
    recordExplicitContentColor(ButtonState::Pressed, color);
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentDisabled() const {
    return d->m_disabledContent;
}

void BorderedButton::setContentDisabled(const QColor& color) {
    recordExplicitContentColor(ButtonState::Disabled, color);
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentChecked() const {
    return d->m_checkedContent;
}

void BorderedButton::setContentChecked(const QColor& color) {
    recordExplicitContentColor(ButtonState::Checked, color);
    d->m_checkedContent = color;
    refreshButtonState();
}

int BorderedButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void BorderedButton::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    recordExplicitCornerRadius(clamped);
    d->m_cornerRadius = clamped;
    updateGeometry();
    update();
}

qreal BorderedButton::borderWidth() const {
    return d->m_borderWidth;
}

void BorderedButton::setBorderWidth(qreal width) {
    const qreal clamped = qMax(qreal(0), width);
    recordExplicitBorderWidth(clamped);
    d->m_borderWidth = clamped;
    updateGeometry();
    update();
}

int BorderedButton::iconSpacing() const {
    return d->m_iconSpacing;
}

void BorderedButton::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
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

QColor BorderedButton::backgroundForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve(
        {backgroundColor(ButtonState::Normal), backgroundColor(ButtonState::Hover), backgroundColor(ButtonState::Pressed),
         backgroundColor(ButtonState::Checked), backgroundColor(ButtonState::Disabled)},
        state, darkerStep());
}

QColor BorderedButton::borderForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBorder, d->m_hoverBorder, d->m_pressedBorder, d->m_checkedBorder, d->m_disabledBorder}, state, darkerStep());
}

QColor BorderedButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void BorderedButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    animateBorderColor(borderForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

void BorderedButton::preparePaint() {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
}

void BorderedButton::initLayoutOption(ButtonLayoutOption& option) const {
    AnimatedButtonBase::initLayoutOption(option);
    option.borderWidth = d->m_borderWidth;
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

void BorderedButton::initPaintOption(ButtonPaintOption& option) const {
    AnimatedButtonBase::initPaintOption(option);
    option.surface.background = animatedBackgroundColor();
    option.surface.border = animatedBorderColor();
    option.surface.drawBackground = true;
    option.surface.drawBorder = true;
    option.content.iconRotation = d->m_iconSpin.angle(d->m_iconRotation);
}

QString BorderedButton::themeVariant() const {
    return QStringLiteral("bordered");
}

void BorderedButton::captureButtonThemeDefaults(WidgetStyleData& defaults) const {
    auto captureColor = [&](StateSet state, const QString& prop, const QColor& c) {
        if (!c.isValid())
            return;
        if (state.isEmpty())
            defaults.setProperty(prop, c);
        else
            defaults.setStateProperty(state, prop, c);
    };
    captureColor({}, StylePropertyNames::borderColor(), d->m_normalBorder);
    captureColor(StateSet(StyleState::Hover), StylePropertyNames::borderColor(), d->m_hoverBorder);
    captureColor(StateSet(StyleState::Pressed), StylePropertyNames::borderColor(), d->m_pressedBorder);
    captureColor(StateSet(StyleState::Checked), StylePropertyNames::borderColor(), d->m_checkedBorder);
    captureColor(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(), d->m_disabledBorder);
    captureColor({}, StylePropertyNames::textColor(), d->m_normalContent);
    captureColor(StateSet(StyleState::Hover), StylePropertyNames::textColor(), d->m_hoverContent);
    captureColor(StateSet(StyleState::Pressed), StylePropertyNames::textColor(), d->m_pressedContent);
    captureColor(StateSet(StyleState::Checked), StylePropertyNames::textColor(), d->m_checkedContent);
    captureColor(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), d->m_disabledContent);
    defaults.setProperty(StylePropertyNames::cornerRadius(), d->m_cornerRadius);
    defaults.setProperty(StylePropertyNames::borderWidth(), d->m_borderWidth);
}

void BorderedButton::applyButtonThemeSurface(const ResolvedStyleV2& target, const StyleDiffV2&,
                                             bool& geometryChanged, bool& visualChanged) {
    const auto updateColor = [&](QColor& member, const QColor& next) {
        if (member != next) {
            member = next;
            visualChanged = true;
        }
    };
    updateColor(d->m_normalBorder, target.borderColor());
    updateColor(d->m_hoverBorder, target.borderColor(StateSet(StyleState::Hover)));
    updateColor(d->m_pressedBorder, target.borderColor(StateSet(StyleState::Pressed)));
    updateColor(d->m_checkedBorder, target.borderColor(StateSet(StyleState::Checked)));
    updateColor(d->m_disabledBorder, target.borderColor(StateSet(StyleState::Disabled)));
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
    const qreal nextBorderWidth = qMax(qreal(0), target.borderWidth({}, d->m_borderWidth));
    if (!qFuzzyCompare(d->m_borderWidth + 1.0, nextBorderWidth + 1.0)) {
        d->m_borderWidth = nextBorderWidth;
        geometryChanged = true;
    }
}

} // namespace animatedwidgets
