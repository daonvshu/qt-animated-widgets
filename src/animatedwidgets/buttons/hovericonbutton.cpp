#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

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
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::hoverStyle() const {
    return {backgroundColor(ButtonState::Hover), {}, d->m_hoverContent};
}

void HoverIconButton::setHoverStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Hover, style.background());
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::pressedStyle() const {
    return {backgroundColor(ButtonState::Pressed), {}, d->m_pressedContent};
}

void HoverIconButton::setPressedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Pressed, style.background());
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
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::checkedStyle() const {
    return {backgroundColor(ButtonState::Checked), {}, d->m_checkedContent};
}

void HoverIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    setSolidBackgroundColor(ButtonState::Checked, style.background());
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor HoverIconButton::contentNormal() const {
    return d->m_normalContent;
}

void HoverIconButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentHover() const {
    return d->m_hoverContent;
}

void HoverIconButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void HoverIconButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void HoverIconButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor HoverIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void HoverIconButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

HoverIconButton::Shape HoverIconButton::shape() const {
    return d->m_shape;
}

void HoverIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    update();
}

int HoverIconButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void HoverIconButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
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

QSize HoverIconButton::sizeHint() const {
    return ButtonPainter::iconSizeHint(*this, iconSize());
}

void HoverIconButton::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(!icon().isNull());
    QPainter painter(this);
    const QRectF bounds(rect());
    const SurfaceGeometry geometry = ButtonPainter::surfaceGeometry(
        painter, bounds, ButtonSurfaceOptions{animatedBackgroundColor(), {}, 0.0, d->m_cornerRadius, true, false, d->m_shape == Shape::Circle});
    paintButtonLayers(
        painter, geometry,
        [this, &painter, &bounds] { drawSurface(painter, bounds); },
        [this, &painter] { drawContent(painter, ButtonPainter::contentRect(*this)); });
}

void HoverIconButton::drawSurface(QPainter& painter, const QRectF& rect) {
    const ButtonSurfaceOptions options{animatedBackgroundColor(), {}, 0.0, d->m_cornerRadius, true, false, d->m_shape == Shape::Circle, backgroundFillTransition(), surfacePipeline()};
    if (const SurfaceGeometry* active = activePaintGeometry(); active && active->outerRect() == rect)
        ButtonPainter::drawSurface(painter, *active, options);
    else
        ButtonPainter::drawSurface(painter, rect, options);
}

void HoverIconButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), {}, font(), animatedContentColor(), 0, true, ButtonContentOptions::Placement::BeforeText,
                                 Qt::AlignCenter, 0, 0, layoutDirection(), iconHint(), isEnabled(), true, d->m_iconSpin.angle(d->m_embeddedIconRotation)});
}

} // namespace animatedwidgets
