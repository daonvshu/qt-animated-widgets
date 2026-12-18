#include "animatedwidgets/labels/iconlabel.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/utils/icontextpainter.h"
#include "animatedwidgets/labels/internal/iconlabelcontent.h"

#include <QEvent>
#include <QPainter>

namespace animatedwidgets {

struct IconLabel::Private {
    IconSpin m_iconSpin;

    QString m_text;
    QIcon m_icon;
    QSize m_iconSize{16, 16};
    IconLabelContent m_content;
    QColor m_contentNormal;
    QColor m_contentDisabled;
};

IconLabel::IconLabel(QWidget* parent)
    : LabelBase(parent)
    , d(new Private)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

IconLabel::~IconLabel() = default;

double IconLabel::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void IconLabel::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool IconLabel::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void IconLabel::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_content.iconVisible && !icon().isNull());
}

bool IconLabel::iconVisible() const {
    return d->m_content.iconVisible;
}

void IconLabel::setIconVisible(bool visible) {
    if (d->m_content.iconVisible == visible)
        return;
    d->m_content.iconVisible = visible;
    updateGeometry();
    update();
}

double IconLabel::iconRotation() const {
    return d->m_content.iconRotation;
}

void IconLabel::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_content.iconRotation == degrees)
        return;
    d->m_content.iconRotation = degrees;
    update();
}

QString IconLabel::text() const {
    return d->m_text;
}

void IconLabel::setText(const QString& text) {
    if (d->m_text == text)
        return;
    d->m_text = text;
    updateGeometry();
    update();
}

QIcon IconLabel::icon() const {
    return d->m_icon;
}

void IconLabel::setIcon(const QIcon& icon) {
    if (d->m_icon.cacheKey() == icon.cacheKey())
        return;
    d->m_icon = icon;
    updateGeometry();
    update();
}

QSize IconLabel::iconSize() const {
    return d->m_iconSize;
}

void IconLabel::setIconSize(const QSize& iconSize) {
    if (d->m_iconSize == iconSize)
        return;
    d->m_iconSize = iconSize;
    updateGeometry();
    update();
}

bool IconLabel::iconHint() const {
    return d->m_content.iconHint;
}

void IconLabel::setIconHint(bool iconHint) {
    if (this->iconHint() == iconHint)
        return;
    d->m_content.iconHint = iconHint;
    update();
}

int IconLabel::iconSpacing() const {
    return d->m_content.spacing;
}

void IconLabel::setIconSpacing(int iconSpacing) {
    iconSpacing = qMax(0, iconSpacing);
    if (this->iconSpacing() == iconSpacing)
        return;
    d->m_content.spacing = iconSpacing;
    updateGeometry();
    update();
}

IconLabel::IconPlacement IconLabel::iconPlacement() const {
    return static_cast<IconPlacement>(d->m_content.placement);
}

void IconLabel::setIconPlacement(IconPlacement iconPlacement) {
    if (this->iconPlacement() == iconPlacement)
        return;
    d->m_content.placement = static_cast<IconTextOptions::Placement>(iconPlacement);
    updateGeometry();
    update();
}

Qt::Alignment IconLabel::contentAlignment() const {
    return d->m_content.alignment;
}

void IconLabel::setContentAlignment(Qt::Alignment contentAlignment) {
    if (this->contentAlignment() == contentAlignment)
        return;
    d->m_content.alignment = contentAlignment;
    update();
}

int IconLabel::contentHorizontalPadding() const {
    return d->m_content.horizontalPadding;
}

void IconLabel::setContentHorizontalPadding(int contentHorizontalPadding) {
    contentHorizontalPadding = qMax(0, contentHorizontalPadding);
    if (this->contentHorizontalPadding() == contentHorizontalPadding)
        return;
    d->m_content.horizontalPadding = contentHorizontalPadding;
    updateGeometry();
    update();
}

int IconLabel::contentVerticalPadding() const {
    return d->m_content.verticalPadding;
}

void IconLabel::setContentVerticalPadding(int contentVerticalPadding) {
    contentVerticalPadding = qMax(0, contentVerticalPadding);
    if (this->contentVerticalPadding() == contentVerticalPadding)
        return;
    d->m_content.verticalPadding = contentVerticalPadding;
    updateGeometry();
    update();
}

QColor IconLabel::contentNormal() const {
    return d->m_contentNormal;
}

void IconLabel::setContentNormal(const QColor& color) {
    if (d->m_contentNormal == color)
        return;
    d->m_contentNormal = color;
    update();
}

QColor IconLabel::contentDisabled() const {
    return d->m_contentDisabled;
}

void IconLabel::setContentDisabled(const QColor& color) {
    if (d->m_contentDisabled == color)
        return;
    d->m_contentDisabled = color;
    update();
}

QSize IconLabel::sizeHint() const {
    return d->m_content.sizeHint(*this, d->m_content.options(*this, icon(), iconSize(), text(), {}));
}

void IconLabel::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_content.iconVisible && !icon().isNull());
    QPainter painter(this);
    drawContent(painter, WidgetMarginUtils::contentRectF(*this));
}

void IconLabel::drawContent(QPainter& painter, const QRectF& contentRect) {
    const QColor color = isEnabled()
            ? (d->m_contentNormal.isValid() ? d->m_contentNormal : palette().color(QPalette::WindowText))
            : (d->m_contentDisabled.isValid() ? d->m_contentDisabled : palette().color(QPalette::Disabled, QPalette::WindowText));
    auto options = d->m_content.options(*this, d->m_icon, d->m_iconSize, d->m_text, color);
    options.iconRotation = d->m_iconSpin.angle(options.iconRotation);
    IconTextPainter::draw(painter, contentRect, options);
}

void IconLabel::changeEvent(QEvent* event) {
    LabelBase::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange || event->type() == QEvent::LayoutDirectionChange) {
        updateGeometry();
        update();
    }
}

} // namespace animatedwidgets
