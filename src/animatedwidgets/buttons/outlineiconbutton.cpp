#include "animatedwidgets/buttons/outlineiconbutton.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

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
}

OutlineIconButton::~OutlineIconButton() = default;

ButtonStateStyle OutlineIconButton::normalStyle() const {
    return {{}, d->m_normalBorder, d->m_normalContent};
}

void OutlineIconButton::setNormalStyle(const ButtonStateStyle& style) {
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::hoverStyle() const {
    return {{}, d->m_hoverBorder, d->m_hoverContent};
}

void OutlineIconButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::pressedStyle() const {
    return {{}, d->m_pressedBorder, d->m_pressedContent};
}

void OutlineIconButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::disabledStyle() const {
    return {{}, d->m_disabledBorder, d->m_disabledContent};
}

void OutlineIconButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineIconButton::checkedStyle() const {
    return {{}, d->m_checkedBorder, d->m_checkedContent};
}

void OutlineIconButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor OutlineIconButton::borderNormal() const {
    return d->m_normalBorder;
}

void OutlineIconButton::setBorderNormal(const QColor& color) {
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderHover() const {
    return d->m_hoverBorder;
}

void OutlineIconButton::setBorderHover(const QColor& color) {
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderPressed() const {
    return d->m_pressedBorder;
}

void OutlineIconButton::setBorderPressed(const QColor& color) {
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void OutlineIconButton::setBorderDisabled(const QColor& color) {
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::borderChecked() const {
    return d->m_checkedBorder;
}

void OutlineIconButton::setBorderChecked(const QColor& color) {
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentNormal() const {
    return d->m_normalContent;
}

void OutlineIconButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentHover() const {
    return d->m_hoverContent;
}

void OutlineIconButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentPressed() const {
    return d->m_pressedContent;
}

void OutlineIconButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentDisabled() const {
    return d->m_disabledContent;
}

void OutlineIconButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor OutlineIconButton::contentChecked() const {
    return d->m_checkedContent;
}

void OutlineIconButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

OutlineIconButton::Shape OutlineIconButton::shape() const {
    return d->m_shape;
}

void OutlineIconButton::setShape(Shape shape) {
    d->m_shape = shape;
    update();
}

int OutlineIconButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void OutlineIconButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

qreal OutlineIconButton::borderWidth() const {
    return d->m_borderWidth;
}

void OutlineIconButton::setBorderWidth(qreal width) {
    d->m_borderWidth = qMax(qreal(0), width);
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

QSize OutlineIconButton::sizeHint() const {
    return ButtonPainter::iconSizeHint(*this, iconSize());
}

void OutlineIconButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const QRectF bounds(rect());
    const SurfaceGeometry geometry = ButtonPainter::surfaceGeometry(
        painter, bounds, ButtonSurfaceOptions{{}, animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, false, true, d->m_shape == Shape::Circle});
    paintButtonLayers(
        painter, geometry,
        [this, &painter, &bounds] { drawSurface(painter, bounds); },
        [this, &painter] { drawContent(painter, ButtonPainter::contentRect(*this)); });
}

void OutlineIconButton::drawSurface(QPainter& painter, const QRectF& rect) {
    const ButtonSurfaceOptions options{{}, animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, false, true, d->m_shape == Shape::Circle, backgroundFillTransition(), surfacePipeline()};
    if (const SurfaceGeometry* active = activePaintGeometry(); active && active->outerRect() == rect)
        ButtonPainter::drawSurface(painter, *active, options);
    else
        ButtonPainter::drawSurface(painter, rect, options);
}

void OutlineIconButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), {}, font(), animatedContentColor(), 0, true, ButtonContentOptions::Placement::BeforeText,
                                 Qt::AlignCenter, 0, 0, layoutDirection(), iconHint(), isEnabled()});
}

} // namespace animatedwidgets
