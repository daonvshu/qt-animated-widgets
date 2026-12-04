#include "animatedwidgets/buttons/checkbox.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/buttons/internal/checkableiconanimator.h"

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QEvent>
#include <QPainter>

namespace animatedwidgets {

struct CheckBox::Private {
    IconSpin m_iconSpin;

    explicit Private(CheckBox* owner)
        : m_animator(owner)
    {
    }

    CheckableIconAnimator m_animator;
    int m_iconSpacing = 8;
    bool m_iconVisible = true;
    double m_iconRotation = 0.0;
};

CheckBox::CheckBox(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    connect(&d->m_animator, &CheckableIconAnimator::changed, this, [this] { update(); });
    connect(this, QOverload<int>::of(&QCheckBox::stateChanged), this, [this](int state) { d->m_animator.setState(state); });
}

CheckBox::~CheckBox() = default;

double CheckBox::iconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void CheckBox::setIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool CheckBox::iconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void CheckBox::setIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_iconVisible);
}

bool CheckBox::iconVisible() const {
    return d->m_iconVisible;
}

void CheckBox::setIconVisible(bool visible) {
    if (d->m_iconVisible == visible)
        return;
    d->m_iconVisible = visible;
    updateGeometry();
    update();
}

double CheckBox::iconRotation() const {
    return d->m_iconRotation;
}

void CheckBox::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_iconRotation == degrees)
        return;
    d->m_iconRotation = degrees;
    update();
}

void CheckBox::checkStateSet() {
    QCheckBox::checkStateSet();
    d->m_animator.setState(checkState());
}

QPixmap CheckBox::checkedIcon() const {
    return d->m_animator.icon(CheckableIconAnimator::Checked);
}

void CheckBox::setCheckedIcon(const QPixmap& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Checked, icon);
    updateGeometry();
}

void CheckBox::setCheckedIcon(const QIcon& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Checked, icon);
    updateGeometry();
}

QPixmap CheckBox::uncheckedIcon() const {
    return d->m_animator.icon(CheckableIconAnimator::Unchecked);
}

void CheckBox::setUncheckedIcon(const QPixmap& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Unchecked, icon);
    updateGeometry();
}

void CheckBox::setUncheckedIcon(const QIcon& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::Unchecked, icon);
    updateGeometry();
}

QPixmap CheckBox::partiallyCheckedIcon() const {
    return d->m_animator.icon(CheckableIconAnimator::PartiallyChecked);
}

void CheckBox::setPartiallyCheckedIcon(const QPixmap& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::PartiallyChecked, icon);
    updateGeometry();
}

void CheckBox::setPartiallyCheckedIcon(const QIcon& icon) {
    d->m_animator.setIcon(CheckableIconAnimator::PartiallyChecked, icon);
    updateGeometry();
}

bool CheckBox::iconHint() const {
    return d->m_animator.iconHint();
}

void CheckBox::setIconHint(bool enabled) {
    d->m_animator.setIconHint(enabled);
}

QColor CheckBox::checkedIconColor() const {
    return d->m_animator.color(CheckableIconAnimator::Checked);
}

void CheckBox::setCheckedIconColor(const QColor& color) {
    d->m_animator.setColor(CheckableIconAnimator::Checked, color);
}

QColor CheckBox::uncheckedIconColor() const {
    return d->m_animator.color(CheckableIconAnimator::Unchecked);
}

void CheckBox::setUncheckedIconColor(const QColor& color) {
    d->m_animator.setColor(CheckableIconAnimator::Unchecked, color);
}

QColor CheckBox::partiallyCheckedIconColor() const {
    return d->m_animator.color(CheckableIconAnimator::PartiallyChecked);
}

void CheckBox::setPartiallyCheckedIconColor(const QColor& color) {
    d->m_animator.setColor(CheckableIconAnimator::PartiallyChecked, color);
}

QSize CheckBox::iconSize() const {
    return d->m_animator.iconSize();
}

void CheckBox::setIconSize(const QSize& size) {
    d->m_animator.setIconSize(size);
    updateGeometry();
}

int CheckBox::iconSpacing() const {
    return d->m_iconSpacing;
}

void CheckBox::setIconSpacing(int spacing) {
    d->m_iconSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

int CheckBox::animationDuration() const {
    return d->m_animator.duration();
}

void CheckBox::setAnimationDuration(int duration) {
    d->m_animator.setDuration(duration);
}

QSize CheckBox::sizeHint() const {
    const QSize iconSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    const QMargins margins = ButtonPainter::contentMargins(*this);
    return ButtonPainter::checkableSizeHint(iconSize, d->m_iconVisible ? d->m_iconSpacing : 0, QFontMetrics(font()), text())
        + QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
}

bool CheckBox::hitButton(const QPoint& pos) const {
    const QSize iconSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    const int spacing = d->m_iconVisible ? d->m_iconSpacing : 0;
    const QRectF hitArea = ButtonPainter::checkableHitRect(ButtonPainter::contentRect(*this), iconSize, spacing, QFontMetrics(font()), text(), layoutDirection());
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void CheckBox::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_iconVisible);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = ButtonPainter::contentRect(*this);
    const QSize iconSize = d->m_iconVisible ? d->m_animator.iconSize() : QSize(0, 0);
    if (d->m_iconVisible) {
        const QRectF indicator = ButtonPainter::checkableIndicatorRect(bounds, iconSize, layoutDirection());
        painter.save();
        IconPainter::rotateAroundCenter(painter, indicator, d->m_iconSpin.angle(d->m_iconRotation));
        d->m_animator.paint(painter, indicator, isEnabled() ? 1.0 : 0.45);
        painter.restore();
    }

    const QPalette::ColorGroup group = isEnabled() ? QPalette::Active : QPalette::Disabled;
    painter.setPen(palette().color(group, QPalette::ButtonText));
    painter.setFont(font());
    const int spacing = d->m_iconVisible ? d->m_iconSpacing : 0;
    painter.drawText(ButtonPainter::checkableTextRect(bounds, iconSize, spacing, layoutDirection()), Qt::AlignLeft | Qt::AlignVCenter, text());
}

void CheckBox::changeEvent(QEvent* event) {
    QCheckBox::changeEvent(event);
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
