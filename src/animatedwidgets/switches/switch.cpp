#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/utils/iconspin.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/iconpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QPainter>
#include <QShowEvent>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QtMath>

namespace animatedwidgets {

struct Switch::Private {
    IconSpin m_iconSpin;

    explicit Private(Switch* owner)
        : m_position(owner)
        , m_trackColor(owner)
        , m_thumbColor(owner)
    {
    }

    QColor m_uncheckedTrackColor = QColor(QStringLiteral("#c8ccd4"));
    QColor m_checkedTrackColor = QColor(QStringLiteral("#3478f6"));
    QColor m_disabledTrackColor = QColor(QStringLiteral("#e5e7eb"));
    QColor m_uncheckedThumbColor = QColor(Qt::white);
    QColor m_checkedThumbColor = QColor(Qt::white);
    QColor m_disabledThumbColor = QColor(QStringLiteral("#a8adb7"));
    QSize m_trackSize = QSize(44, 24);
    int m_thumbMargin = 3;
    int m_handleRadius = 0;
    QIcon m_handleIcon;
    bool m_handleIconVisible = true;
    double m_handleIconRotation = 0.0;
    bool m_iconHint = false;
    int m_textSpacing = 8;
    Qt::Alignment m_contentAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    ValueTransition m_position;
    ValueTransition m_trackColor;
    ValueTransition m_thumbColor;

    ButtonPainter::CheckableLayout contentLayout(const Switch& owner) const {
        const QRectF bounds = WidgetMarginUtils::contentRectF(owner);
        if (bounds.isEmpty())
            return {};
        const qreal insetX = qMin(2.0, qMax(0.0, (bounds.width() - m_trackSize.width()) / 2.0));
        const qreal insetY = qMin(2.0, qMax(0.0, (bounds.height() - m_trackSize.height()) / 2.0));
        const QRectF inner = bounds.adjusted(insetX, insetY, -insetX, -insetY);
        return ButtonPainter::checkableLayout(inner, m_trackSize, m_textSpacing, QFontMetrics(owner.font()), owner.text(),
                                              owner.layoutDirection(), m_contentAlignment);
    }
};

Switch::Switch(QWidget* parent)
    : QCheckBox(parent)
    , d(new Private(this))
{
    setTristate(false);
    ColorTransitionUtils::configure(d->m_trackColor);
    ColorTransitionUtils::configure(d->m_thumbColor);
    for (auto* transition : {&d->m_position, &d->m_trackColor, &d->m_thumbColor}) {
        transition->setDuration(300);
        connect(transition, &ValueTransition::valueChanged, this, [this] { update(); });
    }
    connect(this, &QCheckBox::toggled, this, [this] { updateTargets(); });
    updateTargets(true);
}

Switch::~Switch() = default;

double Switch::handleIconRotationSpeed() const {
    return d->m_iconSpin.speed();
}

void Switch::setHandleIconRotationSpeed(double revolutionsPerSecond) {
    d->m_iconSpin.setSpeed(revolutionsPerSecond);
}

bool Switch::handleIconRotating() const {
    return d->m_iconSpin.isEnabled();
}

void Switch::setHandleIconRotating(bool rotating) {
    d->m_iconSpin.setEnabled(*this, rotating, d->m_handleIconVisible && !d->m_handleIcon.isNull());
}

QColor Switch::uncheckedTrackColor() const {
    return d->m_uncheckedTrackColor;
}

void Switch::setUncheckedTrackColor(const QColor& color) {
    d->m_uncheckedTrackColor = color;
    updateTargets(true);
}

QColor Switch::checkedTrackColor() const {
    return d->m_checkedTrackColor;
}

void Switch::setCheckedTrackColor(const QColor& color) {
    d->m_checkedTrackColor = color;
    updateTargets(true);
}

QColor Switch::disabledTrackColor() const {
    return d->m_disabledTrackColor;
}

void Switch::setDisabledTrackColor(const QColor& color) {
    d->m_disabledTrackColor = color;
    updateTargets(true);
}

QColor Switch::uncheckedThumbColor() const {
    return d->m_uncheckedThumbColor;
}

void Switch::setUncheckedThumbColor(const QColor& color) {
    d->m_uncheckedThumbColor = color;
    updateTargets(true);
}

QColor Switch::checkedThumbColor() const {
    return d->m_checkedThumbColor;
}

void Switch::setCheckedThumbColor(const QColor& color) {
    d->m_checkedThumbColor = color;
    updateTargets(true);
}

QColor Switch::disabledThumbColor() const {
    return d->m_disabledThumbColor;
}

void Switch::setDisabledThumbColor(const QColor& color) {
    d->m_disabledThumbColor = color;
    updateTargets(true);
}

QSize Switch::trackSize() const {
    return d->m_trackSize;
}

void Switch::setTrackSize(const QSize& size) {
    const int height = qMax(2, size.height());
    d->m_trackSize = QSize(qMax(height, size.width()), height);
    updateGeometry();
    update();
}

int Switch::thumbMargin() const {
    return d->m_thumbMargin;
}

void Switch::setThumbMargin(int margin) {
    d->m_thumbMargin = qMax(0, margin);
    update();
}

int Switch::handleRadius() const {
    return d->m_handleRadius > 0 ? d->m_handleRadius : qMax(1, (d->m_trackSize.height() - 2 * d->m_thumbMargin) / 2);
}

void Switch::setHandleRadius(int radius) {
    d->m_handleRadius = qMax(0, radius);
    update();
}

QIcon Switch::handleIcon() const {
    return d->m_handleIcon;
}

void Switch::setHandleIcon(const QIcon& icon) {
    d->m_handleIcon = icon;
    update();
}

bool Switch::handleIconVisible() const {
    return d->m_handleIconVisible;
}

void Switch::setHandleIconVisible(bool visible) {
    if (d->m_handleIconVisible == visible)
        return;
    d->m_handleIconVisible = visible;
    update();
}

double Switch::handleIconRotation() const {
    return d->m_handleIconRotation;
}

void Switch::setHandleIconRotation(double degrees) {
    if (!qIsFinite(degrees) || d->m_handleIconRotation == degrees)
        return;
    d->m_handleIconRotation = degrees;
    update();
}

bool Switch::iconHint() const {
    return d->m_iconHint;
}

void Switch::setIconHint(bool enabled) {
    if (d->m_iconHint == enabled)
        return;
    d->m_iconHint = enabled;
    update();
}

int Switch::textSpacing() const {
    return d->m_textSpacing;
}

void Switch::setTextSpacing(int spacing) {
    d->m_textSpacing = qMax(0, spacing);
    updateGeometry();
    update();
}

int Switch::animationDuration() const {
    return d->m_position.duration();
}

void Switch::setAnimationDuration(int duration) {
    for (auto* transition : {&d->m_position, &d->m_trackColor, &d->m_thumbColor}) {
        transition->setDuration(duration);
    }
    if (duration <= 0)
        updateTargets(true);
}

Qt::Alignment Switch::contentAlignment() const {
    return d->m_contentAlignment;
}

void Switch::setContentAlignment(Qt::Alignment alignment) {
    if (d->m_contentAlignment == alignment)
        return;
    d->m_contentAlignment = alignment;
    update();
}

QSize Switch::sizeHint() const {
    const QSize baseSize = ButtonPainter::checkableSizeHint(d->m_trackSize, d->m_textSpacing, QFontMetrics(font()), text()) + QSize(4, 4);
    return WidgetMarginUtils::expandByMargins(baseSize, WidgetMarginUtils::contentMargins(*this));
}

void Switch::updateTargets(bool immediate) {
    d->m_position.setTarget(isChecked() ? 1.0 : 0.0, immediate);
    ColorTransitionUtils::setTarget(d->m_trackColor, !isEnabled() ? d->m_disabledTrackColor : (isChecked() ? d->m_checkedTrackColor : d->m_uncheckedTrackColor), immediate);
    ColorTransitionUtils::setTarget(d->m_thumbColor, !isEnabled() ? d->m_disabledThumbColor : (isChecked() ? d->m_checkedThumbColor : d->m_uncheckedThumbColor), immediate);
}

bool Switch::hitButton(const QPoint& pos) const {
    const QRectF hitArea = d->contentLayout(*this).contentRect;
    return hitArea.contains(QPointF(pos) + QPointF(0.5, 0.5));
}

void Switch::paintEvent(QPaintEvent*) {
    d->m_iconSpin.setIconVisible(d->m_handleIconVisible && !d->m_handleIcon.isNull());
    const auto layout = d->contentLayout(*this);
    if (layout.contentRect.isEmpty())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF track = layout.indicatorRect;
    drawTrack(painter, track);

    const qreal margin = qMin(qreal(d->m_thumbMargin), (track.height() - 2) / 2);
    const qreal radius = qMin(qreal(handleRadius()), (track.height() - 2 * margin) / 2);
    const qreal diameter = 2 * radius;
    const qreal travel = qMax(qreal(0), track.width() - 2 * (margin + radius));
    const qreal progress = animatedPosition();
    const qreal offset = (layoutDirection() == Qt::RightToLeft ? 1.0 - progress : progress) * travel;
    const QRectF handle(track.left() + margin + offset, track.center().y() - radius, diameter, diameter);
    drawHandle(painter, handle);

    if (!text().isEmpty() && !layout.textRect.isEmpty())
        drawText(painter, layout.textRect);

    if (hasFocus())
        drawFocusFrame(painter, track);
}

void Switch::drawTrack(QPainter& painter, const QRectF& trackRect) {
    painter.setPen(Qt::NoPen);
    painter.setBrush(animatedTrackColor());
    painter.drawRoundedRect(trackRect, trackRect.height() / 2, trackRect.height() / 2);
}

void Switch::drawHandle(QPainter& painter, const QRectF& handleRect) {
    if (!d->m_handleIconVisible || d->m_handleIcon.isNull()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(animatedThumbColor());
        painter.drawEllipse(handleRect);
        return;
    }

    const QIcon::Mode mode = isEnabled() ? QIcon::Normal : QIcon::Disabled;
    const QIcon::State state = isChecked() ? QIcon::On : QIcon::Off;
    IconPainter::draw(painter, handleRect, d->m_handleIcon, d->m_iconHint ? animatedThumbColor() : QColor(), mode, state,
                      d->m_iconSpin.angle(d->m_handleIconRotation));
}

void Switch::drawText(QPainter& painter, const QRectF& textRect) {
    const int alignment = Qt::AlignVCenter | (layoutDirection() == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    style()->drawItemText(&painter, textRect.toAlignedRect(), alignment | Qt::TextShowMnemonic, palette(), isEnabled(), text(), QPalette::WindowText);
}

void Switch::drawFocusFrame(QPainter& painter, const QRectF& trackRect) {
    QStyleOptionFocusRect option;
    option.initFrom(this);
    option.rect = QRect(QPoint(), d->m_trackSize).adjusted(-2, -2, 2, 2);
    option.backgroundColor = palette().color(QPalette::Window);

    painter.save();
    painter.translate(trackRect.topLeft());
    style()->drawPrimitive(QStyle::PE_FrameFocusRect, &option, &painter, this);
    painter.restore();
}

QColor Switch::animatedTrackColor() const {
    return d->m_trackColor.current().value<QColor>();
}

QColor Switch::animatedThumbColor() const {
    return d->m_thumbColor.current().value<QColor>();
}

qreal Switch::animatedPosition() const {
    return qBound(qreal(0), d->m_position.current().toReal(), qreal(1));
}

void Switch::changeEvent(QEvent* event) {
    QCheckBox::changeEvent(event);
    switch (event->type()) {
        case QEvent::EnabledChange:
            updateTargets(true);
            break;
        case QEvent::FontChange:
        case QEvent::StyleChange:
            updateGeometry();
            update();
            break;
        default:
            break;
    }
}

void Switch::showEvent(QShowEvent* event) {
    QCheckBox::showEvent(event);
    updateTargets(true);
}

void Switch::checkStateSet() {
    QCheckBox::checkStateSet();
    updateTargets(!isVisible());
}

void Switch::nextCheckState() {
    setChecked(!isChecked());
}

} // namespace animatedwidgets
