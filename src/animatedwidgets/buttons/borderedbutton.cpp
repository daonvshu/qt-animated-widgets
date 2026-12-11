#include "animatedwidgets/buttons/borderedbutton.h"
#include "animatedwidgets/utils/iconspin.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QPainter>

namespace animatedwidgets {

struct BorderedButton::Private {
    IconSpin m_iconSpin;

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
    refreshButtonState(true);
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
    return {d->m_normalBackground, d->m_normalBorder, d->m_normalContent};
}

void BorderedButton::setNormalStyle(const ButtonStateStyle& style) {
    d->m_normalBackground = style.background();
    d->m_normalBorder = style.border();
    d->m_normalContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::hoverStyle() const {
    return {d->m_hoverBackground, d->m_hoverBorder, d->m_hoverContent};
}

void BorderedButton::setHoverStyle(const ButtonStateStyle& style) {
    d->m_hoverBackground = style.background();
    d->m_hoverBorder = style.border();
    d->m_hoverContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::pressedStyle() const {
    return {d->m_pressedBackground, d->m_pressedBorder, d->m_pressedContent};
}

void BorderedButton::setPressedStyle(const ButtonStateStyle& style) {
    d->m_pressedBackground = style.background();
    d->m_pressedBorder = style.border();
    d->m_pressedContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::disabledStyle() const {
    return {d->m_disabledBackground, d->m_disabledBorder, d->m_disabledContent};
}

void BorderedButton::setDisabledStyle(const ButtonStateStyle& style) {
    d->m_disabledBackground = style.background();
    d->m_disabledBorder = style.border();
    d->m_disabledContent = style.content();
    refreshButtonState();
}

ButtonStateStyle BorderedButton::checkedStyle() const {
    return {d->m_checkedBackground, d->m_checkedBorder, d->m_checkedContent};
}

void BorderedButton::setCheckedStyle(const ButtonStateStyle& style) {
    d->m_checkedBackground = style.background();
    d->m_checkedBorder = style.border();
    d->m_checkedContent = style.content();
    refreshButtonState();
}

QColor BorderedButton::backgroundNormal() const {
    return d->m_normalBackground;
}

void BorderedButton::setBackgroundNormal(const QColor& color) {
    d->m_normalBackground = color;
    refreshButtonState();
}

QColor BorderedButton::backgroundHover() const {
    return d->m_hoverBackground;
}

void BorderedButton::setBackgroundHover(const QColor& color) {
    d->m_hoverBackground = color;
    refreshButtonState();
}

QColor BorderedButton::backgroundPressed() const {
    return d->m_pressedBackground;
}

void BorderedButton::setBackgroundPressed(const QColor& color) {
    d->m_pressedBackground = color;
    refreshButtonState();
}

QColor BorderedButton::backgroundDisabled() const {
    return d->m_disabledBackground;
}

void BorderedButton::setBackgroundDisabled(const QColor& color) {
    d->m_disabledBackground = color;
    refreshButtonState();
}

QColor BorderedButton::backgroundChecked() const {
    return d->m_checkedBackground;
}

void BorderedButton::setBackgroundChecked(const QColor& color) {
    d->m_checkedBackground = color;
    refreshButtonState();
}

QColor BorderedButton::borderNormal() const {
    return d->m_normalBorder;
}

void BorderedButton::setBorderNormal(const QColor& color) {
    d->m_normalBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderHover() const {
    return d->m_hoverBorder;
}

void BorderedButton::setBorderHover(const QColor& color) {
    d->m_hoverBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderPressed() const {
    return d->m_pressedBorder;
}

void BorderedButton::setBorderPressed(const QColor& color) {
    d->m_pressedBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderDisabled() const {
    return d->m_disabledBorder;
}

void BorderedButton::setBorderDisabled(const QColor& color) {
    d->m_disabledBorder = color;
    refreshButtonState();
}

QColor BorderedButton::borderChecked() const {
    return d->m_checkedBorder;
}

void BorderedButton::setBorderChecked(const QColor& color) {
    d->m_checkedBorder = color;
    refreshButtonState();
}

QColor BorderedButton::contentNormal() const {
    return d->m_normalContent;
}

void BorderedButton::setContentNormal(const QColor& color) {
    d->m_normalContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentHover() const {
    return d->m_hoverContent;
}

void BorderedButton::setContentHover(const QColor& color) {
    d->m_hoverContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentPressed() const {
    return d->m_pressedContent;
}

void BorderedButton::setContentPressed(const QColor& color) {
    d->m_pressedContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentDisabled() const {
    return d->m_disabledContent;
}

void BorderedButton::setContentDisabled(const QColor& color) {
    d->m_disabledContent = color;
    refreshButtonState();
}

QColor BorderedButton::contentChecked() const {
    return d->m_checkedContent;
}

void BorderedButton::setContentChecked(const QColor& color) {
    d->m_checkedContent = color;
    refreshButtonState();
}

int BorderedButton::cornerRadius() const {
    return d->m_cornerRadius;
}

void BorderedButton::setCornerRadius(int radius) {
    d->m_cornerRadius = qMax(0, radius);
    update();
}

qreal BorderedButton::borderWidth() const {
    return d->m_borderWidth;
}

void BorderedButton::setBorderWidth(qreal width) {
    d->m_borderWidth = qMax(qreal(0), width);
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
    return ButtonStateColorUtils::resolve({d->m_normalBackground, d->m_hoverBackground, d->m_pressedBackground, d->m_checkedBackground, d->m_disabledBackground}, state,
                                          darkerStep());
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

QSize BorderedButton::sizeHint() const {
    ButtonContentOptions options{icon(), iconSize(), text(), font(), {}, d->m_iconSpacing, false, ButtonPainter::contentPlacement(d->m_iconPlacement)};
    options.iconVisible = d->m_iconVisible;
    const QSize content = ButtonPainter::contentSize(options);
    return ButtonPainter::textSizeHint(*this, content, d->m_contentHorizontalPadding, d->m_contentVerticalPadding);
}

void BorderedButton::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible && !icon().isNull());
    QPainter painter(this);
    drawSurface(painter, QRectF(rect()));
    drawContent(painter, ButtonPainter::contentRect(*this));
}

void BorderedButton::drawSurface(QPainter& painter, const QRectF& rect) {
    ButtonPainter::drawSurface(painter, rect,
                               ButtonSurfaceOptions{animatedBackgroundColor(), animatedBorderColor(), d->m_borderWidth, d->m_cornerRadius, true, true, false, glassSurface()});
}

void BorderedButton::drawContent(QPainter& painter, const QRectF& contentRect) {
    ButtonPainter::drawContent(
            painter, contentRect,
            ButtonContentOptions{icon(), iconSize(), text(), font(), animatedContentColor(), d->m_iconSpacing, false,
                                 ButtonPainter::contentPlacement(d->m_iconPlacement),
                                 d->m_contentAlignment, d->m_contentHorizontalPadding, d->m_contentVerticalPadding, layoutDirection(), iconHint(), isEnabled(),
                                 d->m_iconVisible, d->m_iconSpin.angle(d->m_iconRotation)});
}

} // namespace animatedwidgets
