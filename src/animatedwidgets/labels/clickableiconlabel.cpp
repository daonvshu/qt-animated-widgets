#include "animatedwidgets/labels/clickableiconlabel.h"

#include "animatedwidgets/utils/buttonstatecolors.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>

namespace animatedwidgets {

ClickableIconLabel::ClickableIconLabel(QWidget* parent)
    : QAbstractButton(parent)
    , m_contentTransition(this)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setIconSize(QSize(16, 16));

    m_contentTransition.setDuration(300);
    connect(&m_contentTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    connect(this, &QAbstractButton::pressed, this, [this] { refreshContentColor(); });
    connect(this, &QAbstractButton::released, this, [this] { refreshContentColor(); });
    connect(this, &QAbstractButton::toggled, this, [this] { refreshContentColor(); });
    refreshContentColor(true);
}

bool ClickableIconLabel::iconHint() const {
    return m_content.iconHint;
}

void ClickableIconLabel::setIconHint(bool iconHint) {
    if (this->iconHint() == iconHint)
        return;
    m_content.iconHint = iconHint;
    update();
}

int ClickableIconLabel::iconSpacing() const {
    return m_content.spacing;
}

void ClickableIconLabel::setIconSpacing(int iconSpacing) {
    iconSpacing = qMax(0, iconSpacing);
    if (this->iconSpacing() == iconSpacing)
        return;
    m_content.spacing = iconSpacing;
    updateGeometry();
    update();
}

ClickableIconLabel::IconPlacement ClickableIconLabel::iconPlacement() const {
    return static_cast<IconPlacement>(m_content.placement);
}

void ClickableIconLabel::setIconPlacement(IconPlacement iconPlacement) {
    if (this->iconPlacement() == iconPlacement)
        return;
    m_content.placement = static_cast<ButtonContentOptions::Placement>(iconPlacement);
    updateGeometry();
    update();
}

Qt::Alignment ClickableIconLabel::contentAlignment() const {
    return m_content.alignment;
}

void ClickableIconLabel::setContentAlignment(Qt::Alignment contentAlignment) {
    if (this->contentAlignment() == contentAlignment)
        return;
    m_content.alignment = contentAlignment;
    update();
}

int ClickableIconLabel::contentHorizontalPadding() const {
    return m_content.horizontalPadding;
}

void ClickableIconLabel::setContentHorizontalPadding(int contentHorizontalPadding) {
    contentHorizontalPadding = qMax(0, contentHorizontalPadding);
    if (this->contentHorizontalPadding() == contentHorizontalPadding)
        return;
    m_content.horizontalPadding = contentHorizontalPadding;
    updateGeometry();
    update();
}

int ClickableIconLabel::contentVerticalPadding() const {
    return m_content.verticalPadding;
}

void ClickableIconLabel::setContentVerticalPadding(int contentVerticalPadding) {
    contentVerticalPadding = qMax(0, contentVerticalPadding);
    if (this->contentVerticalPadding() == contentVerticalPadding)
        return;
    m_content.verticalPadding = contentVerticalPadding;
    updateGeometry();
    update();
}

QColor ClickableIconLabel::contentNormal() const {
    return m_contentNormal;
}

void ClickableIconLabel::setContentNormal(const QColor& color) {
    if (m_contentNormal == color)
        return;
    m_contentNormal = color;
    refreshContentColor();
}

QColor ClickableIconLabel::contentHover() const {
    return m_contentHover;
}

void ClickableIconLabel::setContentHover(const QColor& color) {
    if (m_contentHover == color)
        return;
    m_contentHover = color;
    refreshContentColor();
}

QColor ClickableIconLabel::contentPressed() const {
    return m_contentPressed;
}

void ClickableIconLabel::setContentPressed(const QColor& color) {
    if (m_contentPressed == color)
        return;
    m_contentPressed = color;
    refreshContentColor();
}

QColor ClickableIconLabel::contentDisabled() const {
    return m_contentDisabled;
}

void ClickableIconLabel::setContentDisabled(const QColor& color) {
    if (m_contentDisabled == color)
        return;
    m_contentDisabled = color;
    refreshContentColor();
}

QColor ClickableIconLabel::contentChecked() const {
    return m_contentChecked;
}

void ClickableIconLabel::setContentChecked(const QColor& color) {
    if (m_contentChecked == color)
        return;
    m_contentChecked = color;
    refreshContentColor();
}

bool ClickableIconLabel::underlineOnFocus() const {
    return m_underlineOnFocus;
}

void ClickableIconLabel::setUnderlineOnFocus(bool enabled) {
    if (m_underlineOnFocus == enabled)
        return;
    m_underlineOnFocus = enabled;
    update();
}

bool ClickableIconLabel::animateContentColor() const {
    return m_animateContentColor;
}

void ClickableIconLabel::setAnimateContentColor(bool enabled) {
    if (m_animateContentColor == enabled)
        return;
    m_animateContentColor = enabled;
    refreshContentColor(!enabled);
}

int ClickableIconLabel::animationDuration() const {
    return m_contentTransition.duration();
}

void ClickableIconLabel::setAnimationDuration(int duration) {
    m_contentTransition.setDuration(duration);
    if (m_contentTransition.duration() == 0)
        refreshContentColor(true);
}

int ClickableIconLabel::darkerStep() const {
    return m_darkerStep;
}

void ClickableIconLabel::setDarkerStep(int step) {
    m_darkerStep = qMax(0, step);
    refreshContentColor();
}

ButtonState ClickableIconLabel::contentState() const {
    if (!isEnabled())
        return ButtonState::Disabled;
    if (isDown())
        return ButtonState::Pressed;
    if (isChecked())
        return ButtonState::Checked;
    return underMouse() ? ButtonState::Hover : ButtonState::Normal;
}

QColor ClickableIconLabel::targetContentColor() const {
    const QColor normal = m_contentNormal.isValid() ? m_contentNormal : palette().color(QPalette::Link);
    const QColor disabled = m_contentDisabled.isValid() ? m_contentDisabled : palette().color(QPalette::Disabled, QPalette::WindowText);
    return ButtonStateColorUtils::resolve({normal, m_contentHover, m_contentPressed, m_contentChecked, disabled}, contentState(), m_darkerStep);
}

void ClickableIconLabel::refreshContentColor(bool immediate) {
    m_contentTransition.setTarget(targetContentColor(), immediate || !m_animateContentColor || !isVisible());
}

QSize ClickableIconLabel::sizeHint() const {
    return m_content.sizeHint(m_content.options(*this, icon(), iconSize(), text(), {}));
}

void ClickableIconLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    auto options = m_content.options(*this, icon(), iconSize(), text(), m_contentTransition.current().value<QColor>());
    if (m_underlineOnFocus && hasFocus())
        options.font.setUnderline(true);
    ButtonPainter::drawContent(painter, QRectF(rect()), options);
}

bool ClickableIconLabel::event(QEvent* event) {
    const QEvent::Type type = event->type();
    const QPointer<ClickableIconLabel> guard(this);
    const bool handled = QAbstractButton::event(event);
    if (!guard)
        return handled;

    switch (type) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::EnabledChange:
        case QEvent::PaletteChange:
        case QEvent::StyleChange:
        case QEvent::MouseButtonDblClick:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
            refreshContentColor();
            break;
        case QEvent::Show:
            refreshContentColor(true);
            break;
        default:
            break;
    }
    return handled;
}

} // namespace animatedwidgets
