#include "animatedwidgets/labels/iconlabel.h"

#include <QEvent>
#include <QPainter>

namespace animatedwidgets {

IconLabel::IconLabel(QWidget* parent)
    : LabelBase(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

QString IconLabel::text() const {
    return m_text;
}

void IconLabel::setText(const QString& text) {
    if (m_text == text)
        return;
    m_text = text;
    updateGeometry();
    update();
}

QIcon IconLabel::icon() const {
    return m_icon;
}

void IconLabel::setIcon(const QIcon& icon) {
    if (m_icon.cacheKey() == icon.cacheKey())
        return;
    m_icon = icon;
    updateGeometry();
    update();
}

QSize IconLabel::iconSize() const {
    return m_iconSize;
}

void IconLabel::setIconSize(const QSize& iconSize) {
    if (m_iconSize == iconSize)
        return;
    m_iconSize = iconSize;
    updateGeometry();
    update();
}

bool IconLabel::iconHint() const {
    return m_content.iconHint;
}

void IconLabel::setIconHint(bool iconHint) {
    if (this->iconHint() == iconHint)
        return;
    m_content.iconHint = iconHint;
    update();
}

int IconLabel::iconSpacing() const {
    return m_content.spacing;
}

void IconLabel::setIconSpacing(int iconSpacing) {
    iconSpacing = qMax(0, iconSpacing);
    if (this->iconSpacing() == iconSpacing)
        return;
    m_content.spacing = iconSpacing;
    updateGeometry();
    update();
}

IconLabel::IconPlacement IconLabel::iconPlacement() const {
    return static_cast<IconPlacement>(m_content.placement);
}

void IconLabel::setIconPlacement(IconPlacement iconPlacement) {
    if (this->iconPlacement() == iconPlacement)
        return;
    m_content.placement = static_cast<ButtonContentOptions::Placement>(iconPlacement);
    updateGeometry();
    update();
}

Qt::Alignment IconLabel::contentAlignment() const {
    return m_content.alignment;
}

void IconLabel::setContentAlignment(Qt::Alignment contentAlignment) {
    if (this->contentAlignment() == contentAlignment)
        return;
    m_content.alignment = contentAlignment;
    update();
}

int IconLabel::contentHorizontalPadding() const {
    return m_content.horizontalPadding;
}

void IconLabel::setContentHorizontalPadding(int contentHorizontalPadding) {
    contentHorizontalPadding = qMax(0, contentHorizontalPadding);
    if (this->contentHorizontalPadding() == contentHorizontalPadding)
        return;
    m_content.horizontalPadding = contentHorizontalPadding;
    updateGeometry();
    update();
}

int IconLabel::contentVerticalPadding() const {
    return m_content.verticalPadding;
}

void IconLabel::setContentVerticalPadding(int contentVerticalPadding) {
    contentVerticalPadding = qMax(0, contentVerticalPadding);
    if (this->contentVerticalPadding() == contentVerticalPadding)
        return;
    m_content.verticalPadding = contentVerticalPadding;
    updateGeometry();
    update();
}

QColor IconLabel::contentNormal() const {
    return m_contentNormal;
}

void IconLabel::setContentNormal(const QColor& color) {
    if (m_contentNormal == color)
        return;
    m_contentNormal = color;
    update();
}

QColor IconLabel::contentDisabled() const {
    return m_contentDisabled;
}

void IconLabel::setContentDisabled(const QColor& color) {
    if (m_contentDisabled == color)
        return;
    m_contentDisabled = color;
    update();
}

QSize IconLabel::sizeHint() const {
    return m_content.sizeHint(m_content.options(*this, icon(), iconSize(), text(), {}));
}

void IconLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const QColor color = isEnabled()
            ? (m_contentNormal.isValid() ? m_contentNormal : palette().color(QPalette::WindowText))
            : (m_contentDisabled.isValid() ? m_contentDisabled : palette().color(QPalette::Disabled, QPalette::WindowText));
    ButtonPainter::drawContent(painter, QRectF(rect()), m_content.options(*this, m_icon, m_iconSize, m_text, color));
}

void IconLabel::changeEvent(QEvent* event) {
    LabelBase::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        updateGeometry();
}

} // namespace animatedwidgets
