#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

namespace animatedwidgets {

struct HoverIconButton::Private {
    IconSpin m_iconSpin;

    QColor m_hoverBackground;
    QColor m_pressedBackground;
    QColor m_disabledBackground = Qt::transparent;
    QColor m_checkedBackground;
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
    return {d->m_hoverBackground, {}, d->m_hoverContent};
}

void HoverIconButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBackground = style.background();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::pressedStyle() const {
    return {d->m_pressedBackground, {}, d->m_pressedContent};
}

void HoverIconButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBackground = style.background();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::disabledStyle() const {
    return {d->m_disabledBackground, {}, d->m_disabledContent};
}

void HoverIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBackground = style.background();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle HoverIconButton::checkedStyle() const {
    return {d->m_checkedBackground, {}, d->m_checkedContent};
}

void HoverIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBackground = style.background();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor HoverIconButton::backgroundHover() const {
    return d->m_hoverBackground;
}

void HoverIconButton::setBackgroundHover(const QColor& color) {
    d->m_hoverBackground = color;
    refreshButtonState();
}

QColor HoverIconButton::backgroundPressed() const {
    return d->m_pressedBackground;
}

void HoverIconButton::setBackgroundPressed(const QColor& color) {
    d->m_pressedBackground = color;
    refreshButtonState();
}

QColor HoverIconButton::backgroundDisabled() const {
    return d->m_disabledBackground;
}

void HoverIconButton::setBackgroundDisabled(const QColor& color) {
    d->m_disabledBackground = color;
    refreshButtonState();
}

QColor HoverIconButton::backgroundChecked() const {
    return d->m_checkedBackground;
}

void HoverIconButton::setBackgroundChecked(const QColor& color) {
    d->m_checkedBackground = color;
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
    return ButtonStateColorUtils::resolveHoverOnly(
            {ButtonStateColorUtils::defaultActiveFill(), d->m_hoverBackground, d->m_pressedBackground, d->m_checkedBackground, d->m_disabledBackground}, state,
            darkerStep());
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
    drawSurface(painter, QRectF(rect()));
    drawContent(painter, ButtonPainter::contentRect(*this));
}

void HoverIconButton::drawSurface(QPainter& painter, const QRectF& rect) {
    ButtonPainter::drawSurface(painter, rect,
                               ButtonSurfaceOptions{animatedBackgroundColor(), {}, 0.0, d->m_cornerRadius, true, false, d->m_shape == Shape::Circle, glassSurface()});
}

void HoverIconButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), {}, font(), animatedContentColor(), 0, true, ButtonContentOptions::Placement::BeforeText,
                                 Qt::AlignCenter, 0, 0, layoutDirection(), iconHint(), isEnabled(), true, d->m_iconSpin.angle(d->m_embeddedIconRotation)});
}

} // namespace animatedwidgets
