#include "animatedwidgets/buttons/fillediconbutton.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

namespace animatedwidgets {

struct FilledIconButton::Private {
    QColor m_normalBackground = QColor("#3478f6");
    QColor m_hoverBackground;
    QColor m_pressedBackground;
    QColor m_disabledBackground = QColor("#e4e7ed");
    QColor m_checkedBackground;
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
    refreshButtonState(true);
}

FilledIconButton::~FilledIconButton() = default;

ButtonStateStyle FilledIconButton::normalStyle() const {
    return {d->m_normalBackground, {}, d->m_normalContent};
}

void FilledIconButton::setNormalStyle(const ButtonStateStyle& style) {
    d->m_normalBackground = style.background();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::hoverStyle() const {
    return {d->m_hoverBackground, {}, d->m_hoverContent};
}

void FilledIconButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBackground = style.background();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::pressedStyle() const {
    return {d->m_pressedBackground, {}, d->m_pressedContent};
}

void FilledIconButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBackground = style.background();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::disabledStyle() const {
    return {d->m_disabledBackground, {}, d->m_disabledContent};
}

void FilledIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBackground = style.background();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle FilledIconButton::checkedStyle() const {
    return {d->m_checkedBackground, {}, d->m_checkedContent};
}

void FilledIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBackground = style.background();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor FilledIconButton::backgroundNormal() const {
    return d->m_normalBackground;
}

void FilledIconButton::setBackgroundNormal(const QColor& color) {
    d->m_normalBackground = color;
    refreshButtonState();
}

QColor FilledIconButton::backgroundHover() const {
    return d->m_hoverBackground;
}

void FilledIconButton::setBackgroundHover(const QColor& color) {
    d->m_hoverBackground = color;
    refreshButtonState();
}

QColor FilledIconButton::backgroundPressed() const {
    return d->m_pressedBackground;
}

void FilledIconButton::setBackgroundPressed(const QColor& color) {
    d->m_pressedBackground = color;
    refreshButtonState();
}

QColor FilledIconButton::backgroundDisabled() const {
    return d->m_disabledBackground;
}

void FilledIconButton::setBackgroundDisabled(const QColor& color) {
    d->m_disabledBackground = color;
    refreshButtonState();
}

QColor FilledIconButton::backgroundChecked() const {
    return d->m_checkedBackground;
}

void FilledIconButton::setBackgroundChecked(const QColor& color) {
    d->m_checkedBackground = color;
    refreshButtonState();
}

QColor FilledIconButton::contentNormal() const {
    return d->m_normalContent;
}

void FilledIconButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentHover() const {
    return d->m_hoverContent;
}

void FilledIconButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void FilledIconButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void FilledIconButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor FilledIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void FilledIconButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

FilledIconButton::Shape FilledIconButton::shape() const {
    return d->m_shape;
}

void FilledIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    update();
}

int FilledIconButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void FilledIconButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

QColor FilledIconButton::backgroundForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBackground, d->m_hoverBackground, d->m_pressedBackground, d->m_checkedBackground, d->m_disabledBackground}, state,
                                          darkerStep());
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

QSize FilledIconButton::sizeHint() const {
    return ButtonPainter::iconSizeHint(*this, iconSize());
}

void FilledIconButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    drawSurface(painter, QRectF(rect()));
    drawContent(painter, ButtonPainter::contentRect(*this));
}

void FilledIconButton::drawSurface(QPainter& painter, const QRectF& rect) {
    ButtonPainter::drawSurface(painter, rect,
                               ButtonSurfaceOptions{animatedBackgroundColor(), {}, 0.0, d->m_cornerRadius, true, false, d->m_shape == Shape::Circle, glassSurface()});
}

void FilledIconButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), {}, font(), animatedContentColor(), 0, true, ButtonContentOptions::Placement::BeforeText,
                                 Qt::AlignCenter, 0, 0, layoutDirection(), iconHint(), isEnabled()});
}

} // namespace animatedwidgets
