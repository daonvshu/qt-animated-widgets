#include "animatedwidgets/buttons/radiobutton.h"
#include "animatedwidgets/buttons/internal/checkableiconanimator.h"

#include "animatedwidgets/utils/buttonpainter.h"

#include <QEvent>
#include <QPainter>

namespace animatedwidgets {

struct RadioButton::Private {
    explicit Private(RadioButton* owner)
        : m_animator(owner)
    {
    }

    CheckableIconAnimator m_animator;
    int m_iconSpacing = 8;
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

QSize RadioButton::sizeHint() const {
    return ButtonPainter::checkableSizeHint(d->m_animator.iconSize(), d->m_iconSpacing, QFontMetrics(font()), text());
}

void RadioButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds(rect());
    const QSize iconSize = d->m_animator.iconSize();
    d->m_animator.paint(painter, ButtonPainter::checkableIndicatorRect(bounds, iconSize, layoutDirection()), isEnabled() ? 1.0 : 0.45);

    const QPalette::ColorGroup group = isEnabled() ? QPalette::Active : QPalette::Disabled;
    painter.setPen(palette().color(group, QPalette::ButtonText));
    painter.setFont(font());
    painter.drawText(ButtonPainter::checkableTextRect(bounds, iconSize, d->m_iconSpacing, layoutDirection()), Qt::AlignLeft | Qt::AlignVCenter, text());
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
