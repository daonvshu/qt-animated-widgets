#include "animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QCursor>
#include <QEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyleOptionSlider>

namespace animatedwidgets {

ScrollBarHandleAnimation::ScrollBarHandleAnimation(QScrollBar& bar)
    : QObject(&bar)
    , m_bar(bar)
{
    ColorTransitionUtils::configure(m_color);
    connect(&m_color, &ValueTransition::valueChanged, &m_bar, qOverload<>(&QWidget::update));
    connect(&m_opacity, &ValueTransition::valueChanged, &m_bar, qOverload<>(&QWidget::update));
    connect(&m_bar, &QScrollBar::valueChanged, this, &ScrollBarHandleAnimation::revealHandle);

    // QScrollBar repaints before setting sliderDown on press.
    connect(&m_bar, &QScrollBar::sliderPressed, this, [this] {
        if (m_enabled)
            m_color.setTarget(targetColor(false));
        revealHandle();
    });
    connect(&m_bar, &QScrollBar::sliderReleased, this, [this] {
        scheduleHandleHide();
        m_bar.update();
    });

    m_hideTimer.setSingleShot(true);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] {
        if (canHideHandle())
            m_opacity.setTarget(m_style.idleOpacity);
    });

    m_bar.installEventFilter(this);
}

void ScrollBarHandleAnimation::apply(QScrollBar& bar, const ScrollBarStyle& style, bool useNativeHandle) {
    const bool enabled = !useNativeHandle && (style.animationDuration > 0 || style.autoHideEnabled);
    auto* animation = bar.findChild<ScrollBarHandleAnimation*>(QString(), Qt::FindDirectChildrenOnly);
    if (!animation) {
        if (!enabled)
            return;

        animation = new ScrollBarHandleAnimation(bar);
    }

    animation->setStyle(style, enabled);
}

void ScrollBarHandleAnimation::setStyle(const ScrollBarStyle& style, bool enabled) {
    const bool wasAutoHideEnabled = m_enabled && m_style.autoHideEnabled;
    const bool autoHideEnabled = enabled && style.autoHideEnabled;
    const bool delayChanged = m_style.autoHideDelay != style.autoHideDelay;
    const double idleOpacity = qBound(0.0, style.idleOpacity, 1.0);
    const bool idleOpacityChanged = m_style.idleOpacity != idleOpacity;

    m_style = style;
    m_style.idleOpacity = idleOpacity;
    m_enabled = enabled;

    const auto updateDuration = [](ValueTransition& transition, int milliseconds) {
        const int duration = qMax(0, milliseconds);
        if (transition.duration() == duration)
            return;

        transition.setDuration(duration);
        if (duration == 0 && transition.isRunning())
            transition.setTarget(transition.target(), true);
    };
    updateDuration(m_color, style.animationDuration);
    updateDuration(m_opacity, style.autoHideAnimationDuration);

    if (enabled)
        m_bar.setAttribute(Qt::WA_Hover);
    else if (m_color.target().isValid())
        m_color.setTarget(QVariant(), true);

    if (autoHideEnabled != wasAutoHideEnabled) {
        m_hideTimer.stop();
        m_opacity.setTarget(canHideHandle() ? idleOpacity : 1.0, true);
    } else if (delayChanged && m_hideTimer.isActive()) {
        scheduleHandleHide();
    } else if (idleOpacityChanged && !m_hideTimer.isActive() && canHideHandle()) {
        m_opacity.setTarget(idleOpacity, !m_bar.isVisible());
    }

    m_bar.update();
}

void ScrollBarHandleAnimation::revealHandle() {
    if (!m_enabled || !m_style.autoHideEnabled || !m_bar.isVisible())
        return;

    m_opacity.setTarget(1.0);
    scheduleHandleHide();
}

void ScrollBarHandleAnimation::scheduleHandleHide() {
    if (!m_bar.isVisible() || !canHideHandle()) {
        m_hideTimer.stop();
        return;
    }

    // A short idle delay must still let the handle become visible.
    const bool fadingIn = m_opacity.isRunning() && m_opacity.target().toDouble() == 1.0;
    const int minimumDelay = fadingIn ? m_opacity.duration() : 0;
    m_hideTimer.start(qMax(minimumDelay, m_style.autoHideDelay));
}

bool ScrollBarHandleAnimation::canHideHandle() const {
    return m_enabled && m_style.autoHideEnabled && !m_bar.underMouse() && !m_bar.isSliderDown();
}

bool ScrollBarHandleAnimation::eventFilter(QObject* watched, QEvent* event) {
    if (watched != &m_bar || !m_enabled)
        return false;

    switch (event->type()) {
        case QEvent::Paint:
            paintScrollBar();
            return true;
        case QEvent::Enter:
            revealHandle();
            m_bar.update();
            break;
        case QEvent::Leave:
            scheduleHandleHide();
            m_bar.update();
            break;
        case QEvent::Show:
            if (m_bar.underMouse())
                revealHandle();
            break;
        case QEvent::Hide:
            m_hideTimer.stop();
            if (m_style.autoHideEnabled)
                m_opacity.setTarget(m_style.idleOpacity, true);
            break;
        case QEvent::EnabledChange:
            m_bar.update();
            break;
        default:
            break;
    }
    return false;
}

void ScrollBarHandleAnimation::paintScrollBar() {
    // Match the option used by QScrollBar for hit testing and slider positioning.
    QStyleOptionSlider option;
    option.initFrom(&m_bar);
    option.orientation = m_bar.orientation();
    option.minimum = m_bar.minimum();
    option.maximum = m_bar.maximum();
    option.sliderPosition = m_bar.sliderPosition();
    option.sliderValue = m_bar.value();
    option.singleStep = m_bar.singleStep();
    option.pageStep = m_bar.pageStep();
    option.upsideDown = m_bar.invertedAppearance();
    const bool vertical = option.orientation == Qt::Vertical;
    if (!vertical)
        option.state |= QStyle::State_Horizontal;

    const auto* style = m_bar.style();
    option.subControls = QStyle::SC_All;
    option.activeSubControls = QStyle::SC_None;
    const QRect slider = style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, &m_bar);
    if (m_bar.underMouse())
        option.activeSubControls = style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, m_bar.mapFromGlobal(QCursor::pos()), &m_bar);
    if (m_bar.isSliderDown()) {
        option.activeSubControls = QStyle::SC_ScrollBarSlider;
        option.state |= QStyle::State_Sunken;
    }

    const QColor color = targetColor(option.activeSubControls == QStyle::SC_ScrollBarSlider);
    m_color.setTarget(color);

    QPainter painter(&m_bar);
    option.subControls &= ~QStyle::SC_ScrollBarSlider;
    style->drawComplexControl(QStyle::CC_ScrollBar, &option, &painter, &m_bar);
    const qreal opacity = m_style.autoHideEnabled ? m_opacity.current().toDouble() : 1.0;
    if (slider.isEmpty() || opacity <= 0)
        return;

    const int extent = qMax(1, m_style.extent);
    const int thickness = qBound(1, m_style.handleThickness, extent);
    QRectF handleRect(slider);
    if (vertical)
        handleRect.setWidth(qMin<qreal>(thickness, handleRect.width()));
    else
        handleRect.setHeight(qMin<qreal>(thickness, handleRect.height()));
    handleRect.moveCenter(QRectF(slider).center());

    const qreal radius = qBound<qreal>(0, m_style.cornerRadius, qMin(handleRect.width(), handleRect.height()) / 2);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(opacity);
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_color.current().value<QColor>());
    painter.drawRoundedRect(handleRect, radius, radius);
}

QColor ScrollBarHandleAnimation::targetColor(bool hovered) const {
    if (!m_bar.isEnabled() || m_bar.minimum() == m_bar.maximum())
        return m_style.handleDisabled;
    if (m_bar.isSliderDown())
        return m_style.handlePressed;
    if (hovered)
        return m_style.handleHover;
    return m_style.handleNormal;
}

} // namespace animatedwidgets
