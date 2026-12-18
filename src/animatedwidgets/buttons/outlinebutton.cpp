#include "animatedwidgets/buttons/outlinebutton.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

namespace animatedwidgets {

struct OutlineButton::Private {
    IconSpin m_iconSpin;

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

OutlineButton::OutlineButton(QWidget* parent)
    : AnimatedButtonBase(parent)
    , d(new Private)
{
    refreshButtonState(true);
}

OutlineButton::~OutlineButton() = default;

double OutlineButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void OutlineButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool OutlineButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void OutlineButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible && !icon().isNull());
}

bool OutlineButton::iconVisible() const {
    return d->m_iconVisible;
}

void OutlineButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double OutlineButton::iconRotation() const {
    return d->m_iconRotation;
}

void OutlineButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

ButtonStateStyle OutlineButton::normalStyle() const {
    return {{}, d->m_normalBorder, d->m_normalContent};
}

void OutlineButton::setNormalStyle(const ButtonStateStyle& style) {
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineButton::hoverStyle() const {
    return {{}, d->m_hoverBorder, d->m_hoverContent};
}

void OutlineButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineButton::pressedStyle() const {
    return {{}, d->m_pressedBorder, d->m_pressedContent};
}

void OutlineButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineButton::disabledStyle() const {
    return {{}, d->m_disabledBorder, d->m_disabledContent};
}

void OutlineButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle OutlineButton::checkedStyle() const {
    return {{}, d->m_checkedBorder, d->m_checkedContent};
}

void OutlineButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor OutlineButton::borderNormal() const {
    return d->m_normalBorder;
}

void OutlineButton::setBorderNormal(const QColor& color) {
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor OutlineButton::borderHover() const {
    return d->m_hoverBorder;
}

void OutlineButton::setBorderHover(const QColor& color) {
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor OutlineButton::borderPressed() const {
    return d->m_pressedBorder;
}

void OutlineButton::setBorderPressed(const QColor& color) {
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor OutlineButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void OutlineButton::setBorderDisabled(const QColor& color) {
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor OutlineButton::borderChecked() const {
    return d->m_checkedBorder;
}

void OutlineButton::setBorderChecked(const QColor& color) {
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor OutlineButton::contentNormal() const {
    return d->m_normalContent;
}

void OutlineButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor OutlineButton::contentHover() const {
    return d->m_hoverContent;
}

void OutlineButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor OutlineButton::contentPressed() const {
    return d->m_pressedContent;
}

void OutlineButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor OutlineButton::contentDisabled() const {
    return d->m_disabledContent;
}

void OutlineButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor OutlineButton::contentChecked() const {
    return d->m_checkedContent;
}

void OutlineButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

int OutlineButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void OutlineButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

qreal OutlineButton::borderWidth() const {
    return d->m_borderWidth;
}

void OutlineButton::setBorderWidth(qreal width) {
    d->m_borderWidth = qMax(qreal(0), width);
    update();
}

int OutlineButton::iconSpacing() const {
    return d->m_iconSpacing;
}

void OutlineButton::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

OutlineButton::IconPlacement OutlineButton::iconPlacement() const {
    return d->m_iconPlacement;
}

void OutlineButton::setIconPlacement(IconPlacement placement) {
    d->m_iconPlacement = placement;
    updateGeometry();
    update();
}

Qt::Alignment OutlineButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void OutlineButton::setContentAlignment(Qt::Alignment alignment) {
    d->m_contentAlignment = alignment;
    update();
}

int OutlineButton::contentHorizontalPadding() const {
    return d->m_contentHorizontalPadding;
}

void OutlineButton::setContentHorizontalPadding(int padding) {
    d->m_contentHorizontalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

int OutlineButton::contentVerticalPadding() const {
    return d->m_contentVerticalPadding;
}

void OutlineButton::setContentVerticalPadding(int padding) {
    d->m_contentVerticalPadding = qMax(0, padding);
    updateGeometry();
    update();
}

QColor OutlineButton::borderForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalBorder, d->m_hoverBorder, d->m_pressedBorder, d->m_checkedBorder, d->m_disabledBorder}, state, darkerStep());
}

QColor OutlineButton::contentForState(ButtonState state) const {
    return ButtonStateColorUtils::resolve({d->m_normalContent, d->m_hoverContent, d->m_pressedContent, d->m_checkedContent, d->m_disabledContent}, state, darkerStep());
}

void OutlineButton::updateAnimationTargets(bool immediate) {
    const ButtonState state = buttonState();
    animateBorderColor(borderForState(state), immediate);
    const ButtonState contentState = animateContentColor() ? state : ButtonState::Normal;
    animateContentColor(contentForState(contentState), immediate);
}

QSize OutlineButton::sizeHint() const {
    ButtonContentOptions options{icon(), iconSize(), text(), font(), {}, d->m_iconSpacing, false, ButtonPainter::contentPlacement(d->m_iconPlacement)};
    options.iconVisible = d->m_iconVisible;
    const QSize content = ButtonPainter::contentSize(options);
    return ButtonPainter::textSizeHint(*this, content, d->m_contentHorizontalPadding, d->m_contentVerticalPadding);
}

void OutlineButton::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
    QPainter painter(this);
    const QRectF bounds(rect());
    const SurfaceGeometry geometry = ButtonPainter::surfaceGeometry(
        painter, bounds, ButtonSurfaceOptions{{}, animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, false, true, false});
    paintButtonLayers(
        painter, geometry,
        [this, &painter, &bounds] { drawSurface(painter, bounds); },
        [this, &painter] { drawContent(painter, ButtonPainter::contentRect(*this)); });
}

void OutlineButton::drawSurface(QPainter& painter, const QRectF& rect) {
    const ButtonSurfaceOptions options{{}, animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, false, true, false, backgroundFillTransition(), surfacePipeline()};
    if (const SurfaceGeometry* active = activePaintGeometry(); active && active->outerRect() == rect)
        ButtonPainter::drawSurface(painter, *active, options);
    else
        ButtonPainter::drawSurface(painter, rect, options);
}

void OutlineButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), text(), font(), animatedContentColor(), d->m_iconSpacing, false,
                                 ButtonPainter::contentPlacement(d->m_iconPlacement),
                                 d->m_contentAlignment, d->m_contentHorizontalPadding, d->m_contentVerticalPadding, layoutDirection(), iconHint(), isEnabled(),
                                 d->m_iconVisible, d->m_iconSpin.angle(d->m_iconRotation)});
}

} // namespace animatedwidgets
