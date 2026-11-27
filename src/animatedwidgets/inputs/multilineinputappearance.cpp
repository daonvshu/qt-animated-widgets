#include "animatedwidgets/inputs/multilineinputappearance.h"

#include "animatedwidgets/utils/paintutils.h"

#include <QAbstractScrollArea>
#include <QPaintEvent>
#include <QPainter>

#include <utility>

namespace animatedwidgets {

MultilineInputAppearance::MultilineInputAppearance(QAbstractScrollArea* owner, std::function<void(int)> applyMargin)
    : m_owner(owner)
    , m_applyMargin(std::move(applyMargin))
{
}

void MultilineInputAppearance::initialize() {
    m_owner->setFrameShape(QFrame::NoFrame);
    m_owner->setAttribute(Qt::WA_Hover, true);
    m_owner->setAutoFillBackground(false);
    m_owner->viewport()->setAutoFillBackground(false);
    m_owner->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);

    updateContentMargins();
    for (auto* transition : {&m_borderTransition, &m_backgroundTransition}) {
        transition->setDuration(m_animationDuration);
        transition->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(transition, &ValueTransition::valueChanged, m_owner, [this] {
            m_owner->update();
            m_owner->viewport()->update();
        });
    }

    updateTextPalette();
    refreshInputState(true);
}

bool MultilineInputAppearance::hasError() const {
    return m_hasError;
}

bool MultilineInputAppearance::setHasError(bool error) {
    if (m_hasError == error)
        return false;

    m_hasError = error;
    refreshInputState();
    return true;
}

QColor MultilineInputAppearance::borderNormal() const {
    return m_normalBorderColor;
}

void MultilineInputAppearance::setBorderNormal(const QColor& color) {
    m_normalBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderHover() const {
    return m_hoverBorderColor;
}

void MultilineInputAppearance::setBorderHover(const QColor& color) {
    m_hoverBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderFocus() const {
    return m_focusBorderColor;
}

void MultilineInputAppearance::setBorderFocus(const QColor& color) {
    m_focusBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderError() const {
    return m_errorBorderColor;
}

void MultilineInputAppearance::setBorderError(const QColor& color) {
    m_errorBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::borderDisabled() const {
    return m_disabledBorderColor;
}

void MultilineInputAppearance::setBorderDisabled(const QColor& color) {
    m_disabledBorderColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::backgroundNormal() const {
    return m_normalBackgroundColor;
}

void MultilineInputAppearance::setBackgroundNormal(const QColor& color) {
    m_normalBackgroundColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::backgroundHover() const {
    return m_hoverBackgroundColor;
}

void MultilineInputAppearance::setBackgroundHover(const QColor& color) {
    m_hoverBackgroundColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::backgroundFocus() const {
    return m_focusBackgroundColor;
}

void MultilineInputAppearance::setBackgroundFocus(const QColor& color) {
    m_focusBackgroundColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::backgroundError() const {
    return m_errorBackgroundColor;
}

void MultilineInputAppearance::setBackgroundError(const QColor& color) {
    m_errorBackgroundColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::backgroundDisabled() const {
    return m_disabledBackgroundColor;
}

void MultilineInputAppearance::setBackgroundDisabled(const QColor& color) {
    m_disabledBackgroundColor = color;
    refreshInputState();
}

QColor MultilineInputAppearance::textColor() const {
    return m_textColor;
}

void MultilineInputAppearance::setTextColor(const QColor& color) {
    m_textColor = color;
    updateTextPalette();
}

QColor MultilineInputAppearance::disabledTextColor() const {
    return m_disabledTextColor;
}

void MultilineInputAppearance::setDisabledTextColor(const QColor& color) {
    m_disabledTextColor = color;
    updateTextPalette();
}

int MultilineInputAppearance::borderWidth() const {
    return m_borderWidth;
}

void MultilineInputAppearance::setBorderWidth(int width) {
    m_borderWidth = qMax(0, width);
    updateContentMargins();
    m_owner->update();
}

bool MultilineInputAppearance::isBorderVisible() const {
    return m_borderVisible;
}

void MultilineInputAppearance::setBorderVisible(bool visible) {
    if (m_borderVisible == visible)
        return;
    m_borderVisible = visible;
    updateContentMargins();
    m_owner->update();
}

int MultilineInputAppearance::cornerRadius() const {
    return m_cornerRadius;
}

void MultilineInputAppearance::setCornerRadius(int radius) {
    m_cornerRadius = qMax(0, radius);
    m_owner->update();
}

int MultilineInputAppearance::contentPadding() const {
    return m_contentPadding;
}

void MultilineInputAppearance::setContentPadding(int padding) {
    m_contentPadding = qMax(0, padding);
    updateContentMargins();
    m_owner->updateGeometry();
}

int MultilineInputAppearance::animationDuration() const {
    return m_animationDuration;
}

void MultilineInputAppearance::setAnimationDuration(int duration) {
    m_animationDuration = qMax(0, duration);
    m_borderTransition.setDuration(m_animationDuration);
    m_backgroundTransition.setDuration(m_animationDuration);
    if (m_animationDuration == 0)
        refreshInputState(true);
}

QColor MultilineInputAppearance::targetBorderColor() const {
    if (!m_owner->isEnabled())
        return m_disabledBorderColor;
    if (m_hasError)
        return m_errorBorderColor;
    if (m_owner->hasFocus())
        return m_focusBorderColor;
    if (m_hovered)
        return m_hoverBorderColor;
    return m_normalBorderColor;
}

QColor MultilineInputAppearance::targetBackgroundColor() const {
    if (!m_owner->isEnabled())
        return m_disabledBackgroundColor;
    if (m_hasError)
        return m_errorBackgroundColor;
    if (m_owner->hasFocus())
        return m_focusBackgroundColor;
    if (m_hovered && m_hoverBackgroundColor.isValid())
        return m_hoverBackgroundColor;
    return m_normalBackgroundColor;
}

void MultilineInputAppearance::refreshInputState(bool immediate) {
    m_borderTransition.setTarget(targetBorderColor(), immediate || !m_owner->isVisible());
    m_backgroundTransition.setTarget(targetBackgroundColor(), immediate || !m_owner->isVisible());
}

void MultilineInputAppearance::updateTextPalette() {
    QPalette colors = m_owner->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, m_disabledTextColor);
    m_owner->setPalette(colors);
    m_owner->viewport()->setPalette(colors);
}

void MultilineInputAppearance::updateContentMargins() {
    const int margin = m_contentPadding + (m_borderVisible ? m_borderWidth : 0);
    m_applyMargin(margin);
}

void MultilineInputAppearance::handleEvent(QEvent* event) {
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
            m_hovered = event->type() == QEvent::Enter;
            refreshInputState();
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshInputState();
            break;
        case QEvent::Paint:
            paintFrame();
            break;
        default:
            break;
    }
}

void MultilineInputAppearance::paintFrame() const {
    QPainter painter(m_owner);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto border = PaintUtils::borderStroke(painter, QRectF(m_owner->rect()), m_borderTransition.current().value<QColor>(),
                                                 m_borderVisible ? m_borderWidth : 0);
    painter.setBrush(m_backgroundTransition.current().value<QColor>());
    painter.setPen(border.pen);
    painter.drawRoundedRect(border.rect, m_cornerRadius, m_cornerRadius);
}

void MultilineInputAppearance::paintViewportBackground(QPaintEvent* event) const {
    QPainter painter(m_owner->viewport());
    painter.fillRect(event->rect(), m_backgroundTransition.current().value<QColor>());
}

} // namespace animatedwidgets
