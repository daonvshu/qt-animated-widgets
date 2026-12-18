#include "animatedwidgets/buttons/radiobutton.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/buttons/internal/checkableiconanimator.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QEvent>
#include <QPainter>

namespace animatedwidgets {

struct RadioButton::Private {
    IconSpin m_iconSpin;

    explicit Private(RadioButton* owner)
        : m_animator(owner)
    {
    }

    CheckableIconAnimator m_animator;
    Qt::Alignment m_contentAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    int m_iconSpacing = 8;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
};

RadioButton::RadioButton(QWidget* parent)
    : QRadioButton(parent)
    , d(new Private(this))
{
    connect(&d->m_animator, &CheckableIconAnimator::changed, this, [this] { update(); });
    connect(this, &QRadioButton::toggled, this,
            [this](bool checked) { d->m_animator.setState(checked ? CheckableIconAnimator::Checked : CheckableIconAnimator::Unchecked); });
}

RadioButton::~RadioButton() = default;

double RadioButton::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void RadioButton::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool RadioButton::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void RadioButton::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible);
}

bool RadioButton::iconVisible() const {
    return d->m_iconVisible;
}

void RadioButton::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double RadioButton::iconRotation() const {
    return d->m_iconRotation;
}

void RadioButton::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

void RadioButton::checkStateSet() {
    QRadioButton::checkStateSet();
    d->m_animator.setState(isChecked() ? CheckableIconAnimator::Checked : CheckableIconAnimator::Unchecked);
}

QPixmap RadioButton::checkedIcon() const {
    return d->m_animator.icon(CheckableIconAnimator::Checked);
}

void RadioButton::setCheckedIcon(const QPixmap& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Checked, icon);
    updateGeometry();
}

void RadioButton::setCheckedIcon(const QIcon& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Checked, icon);
    updateGeometry();
}

QPixmap RadioButton::uncheckedIcon() const {
    return d->m_animator.icon(CheckableIconAnimator::Unchecked);
}

void RadioButton::setUncheckedIcon(const QPixmap& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Unchecked, icon);
    updateGeometry();
}

void RadioButton::setUncheckedIcon(const QIcon& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Unchecked, icon);
    updateGeometry();
}

bool RadioButton::iconHint() const {
    return d->m_animator.iconHint();
}

void RadioButton::setIconHint(bool enabled) {
    d->m_animator.setIconHint(enabled);
}

QColor RadioButton::checkedIconColor() const {
    return d->m_animator.color(CheckableIconAnimator::Checked);
}

void RadioButton::setCheckedIconColor(const QColor& color) {
    d->m_animator.setColor(CheckableIconAnimator::Checked, color);
}

QColor RadioButton::uncheckedIconColor() const {
    return d->m_animator.color(CheckableIconAnimator::Unchecked);
}

void RadioButton::setUncheckedIconColor(const QColor& color) {
    d->m_animator.setColor(CheckableIconAnimator::Unchecked, color);
}

QSize RadioButton::iconSize() const {
    return d->m_animator.iconSize();
}

void RadioButton::setIconSize(const QSize& size) {
    d->m_animator.setIconSize(size);
    updateGeometry();
}

int RadioButton::iconSpacing() const {
    return d->m_iconSpacing;
}

void RadioButton::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

int RadioButton::animationDuration() const {
    return d->m_animator.duration();
}

void RadioButton::setAnimationDuration(int duration) {
    d->m_animator.setDuration(duration);
}

Qt::Alignment RadioButton::contentAlignment() const {
    return d->m_contentAlignment;
}

void RadioButton::setContentAlignment(Qt::Alignment alignment) {
    if (d->m_contentAlignment == alignment)
        return;
    d->m_contentAlignment = alignment;
    update();
}

QSize RadioButton::sizeHint() const {
    const QSize iconSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    const QMargins margins = ButtonPainter::contentMargins(*this);
    return ButtonPainter::checkableSizeHint(iconSize, d->m_iconVisible ? d->m_iconSpacing : 0, QFontMetrics(font()), text())
        + QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
}

bool RadioButton::hitButton(const QPoint& pos) const {
    ButtonPainter::CheckableLayoutOptions options;
    options.indicatorSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    options.spacing = d->m_iconVisible ? d->m_iconSpacing : 0;
    options.font = font();
    options.text = text();
    options.direction = layoutDirection();
    options.alignment = d->m_contentAlignment;
    const QRectF hitArea = ButtonPainter::checkableHitRect(ButtonPainter::contentRect(*this), options);
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void RadioButton::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    ButtonPainter::CheckableLayoutOptions options;
    options.indicatorSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    options.spacing = d->m_iconVisible ? d->m_iconSpacing : 0;
    options.font = font();
    options.text = text();
    options.direction = layoutDirection();
    options.alignment = d->m_contentAlignment;
    const auto layout = ButtonPainter::checkableLayout(ButtonPainter::contentRect(*this), options);
    if (layout.contentRect.isEmpty())
        return;

    if (d->m_iconVisible)
        drawIndicator(painter, layout.indicatorRect);

    if (!text().isEmpty() && !layout.textRect.isEmpty())
        drawText(painter, layout.textRect);
}

void RadioButton::drawIndicator(QPainter& painter, const QRectF& indicatorRect) {
    painter.save();
    IconPainter::rotateAroundCenter(painter, indicatorRect, d->m_iconSpin.angle(d->m_iconRotation));
    d->m_animator.paint(painter, indicatorRect, isEnabled() ? 1.0 : 0.45);
    painter.restore();
}

void RadioButton::drawText(QPainter& painter, const QRectF& textRect) {
    const QPalette::ColorGroup group = isEnabled() ? QPalette::Active : QPalette::Disabled;
    painter.setPen(palette().color(group, QPalette::ButtonText));
    painter.setFont(font());
    const int textAlignment = Qt::AlignVCenter | (layoutDirection() == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    painter.drawText(textRect, textAlignment, text());
}

void RadioButton::changeEvent(QEvent* event) {
    QRadioButton::changeEvent(event);
    switch (event->type()) {
        case QEvent::EnabledChange:
        case QEvent::FontChange:
        case QEvent::PaletteChange:
        case QEvent::StyleChange:
            d->m_animator.reset();
            updateGeometry();
            update();
            break;
        default:
            break;
    }
}

} // namespace animatedwidgets
