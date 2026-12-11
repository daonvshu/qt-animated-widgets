#include "animatedwidgets/buttons/borderediconbutton.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

namespace animatedwidgets {

struct BorderedIconButton::Private {
    QColor m_normalBackground = QColor("#ffffff");
    QColor m_hoverBackground;
    QColor m_pressedBackground;
    QColor m_disabledBackground = QColor("#f2f3f5");
    QColor m_checkedBackground;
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
    Shape m_shape = Shape::Circle;
    int m_cornerRadius = 6;
    qreal m_borderWidth = 1.0;
};

BorderedIconButton::BorderedIconButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    refreshButtonState(true);
}

BorderedIconButton::~BorderedIconButton() = default;

ButtonStateStyle BorderedIconButton::normalStyle() const {
    return {d->m_normalBackground, d->m_normalBorder, d->m_normalContent};
}

void BorderedIconButton::setNormalStyle(const ButtonStateStyle& style) {
    d->m_normalBackground = style.background();
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedIconButton::hoverStyle() const {
    return {d->m_hoverBackground, d->m_hoverBorder, d->m_hoverContent};
}

void BorderedIconButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBackground = style.background();
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedIconButton::pressedStyle() const {
    return {d->m_pressedBackground, d->m_pressedBorder, d->m_pressedContent};
}

void BorderedIconButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBackground = style.background();
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedIconButton::disabledStyle() const {
    return {d->m_disabledBackground, d->m_disabledBorder, d->m_disabledContent};
}

void BorderedIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBackground = style.background();
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedIconButton::checkedStyle() const {
    return {d->m_checkedBackground, d->m_checkedBorder, d->m_checkedContent};
}

void BorderedIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBackground = style.background();
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor BorderedIconButton::backgroundNormal() const {
    return d->m_normalBackground;
}

void BorderedIconButton::setBackgroundNormal(const QColor& color) {
    d->m_normalBackground = color;
    refreshButtonState();
}

QColor BorderedIconButton::backgroundHover() const {
    return d->m_hoverBackground;
}

void BorderedIconButton::setBackgroundHover(const QColor& color) {
    d->m_hoverBackground = color;
    refreshButtonState();
}

QColor BorderedIconButton::backgroundPressed() const {
    return d->m_pressedBackground;
}

void BorderedIconButton::setBackgroundPressed(const QColor& color) {
    d->m_pressedBackground = color;
    refreshButtonState();
}

QColor BorderedIconButton::backgroundDisabled() const {
    return d->m_disabledBackground;
}

void BorderedIconButton::setBackgroundDisabled(const QColor& color) {
    d->m_disabledBackground = color;
    refreshButtonState();
}

QColor BorderedIconButton::backgroundChecked() const {
    return d->m_checkedBackground;
}

void BorderedIconButton::setBackgroundChecked(const QColor& color) {
    d->m_checkedBackground = color;
    refreshButtonState();
}

QColor BorderedIconButton::borderNormal() const {
    return d->m_normalBorder;
}

void BorderedIconButton::setBorderNormal(const QColor& color) {
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor BorderedIconButton::borderHover() const {
    return d->m_hoverBorder;
}

void BorderedIconButton::setBorderHover(const QColor& color) {
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor BorderedIconButton::borderPressed() const {
    return d->m_pressedBorder;
}

void BorderedIconButton::setBorderPressed(const QColor& color) {
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor BorderedIconButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void BorderedIconButton::setBorderDisabled(const QColor& color) {
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor BorderedIconButton::borderChecked() const {
    return d->m_checkedBorder;
}

void BorderedIconButton::setBorderChecked(const QColor& color) {
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor BorderedIconButton::contentNormal() const {
    return d->m_normalContent;
}

void BorderedIconButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor BorderedIconButton::contentHover() const {
    return d->m_hoverContent;
}

void BorderedIconButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor BorderedIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void BorderedIconButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor BorderedIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void BorderedIconButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor BorderedIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void BorderedIconButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

BorderedIconButton::Shape BorderedIconButton::shape() const {
    return d->m_shape;
}

void BorderedIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    update();
}

int BorderedIconButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void BorderedIconButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

qreal BorderedIconButton::borderWidth() const {
    return d->m_borderWidth;
}

void BorderedIconButton::setBorderWidth(qreal width) {
    d->m_borderWidth = qMax(qreal(0), width);
    update();
}

QColor BorderedIconButton::backgroundForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBackground, d->m_hoverBackground, d->m_pressedBackground, d->m_checkedBackground, d->m_disabledBackground}, state,
                                          darkerStep());
}

QColor BorderedIconButton::borderForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBorder, d->m_hoverBorder, d->m_pressedBorder, d->m_checkedBorder, d->m_disabledBorder}, state, darkerStep());
}

QColor BorderedIconButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void BorderedIconButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBackgroundColor(backgroundForState(state), immediate);
    animateBorderColor(borderForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

QSize BorderedIconButton::sizeHint() const {
    return ButtonPainter::iconSizeHint(*this, iconSize());
}

void BorderedIconButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    drawSurface(painter, QRectF(rect()));
    drawContent(painter, ButtonPainter::contentRect(*this));
}

void BorderedIconButton::drawSurface(QPainter& painter, const QRectF& rect) {
    ButtonPainter::drawSurface(
            painter, rect,
            ButtonSurfaceOptions{animatedBackgroundColor(), animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, true, true, d->m_shape == Shape::Circle, glassSurface()});
}

void BorderedIconButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), {}, font(), animatedContentColor(), 0, true, ButtonContentOptions::Placement::BeforeText,
                                 Qt::AlignCenter, 0, 0, layoutDirection(), iconHint(), isEnabled()});
}

} // namespace animatedwidgets
