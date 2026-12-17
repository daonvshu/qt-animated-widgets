#include "animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h"

#include <QCursor>
#include <QEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyleOptionSlider>

namespace animatedwidgets {

ScrollBarHandleAnimation::ScrollBarHandleAnimation(QScrollBar& bar)
    : QObject(&bar)
    , m_bar(bar)
    , m_fill(this)
{
    connect(&m_fill, &SurfaceFillTransition::updated, &m_bar, qOverload<>(&QWidget::update));
    connect(&m_opacity, &ValueTransition::valueChanged, &m_bar, qOverload<>(&QWidget::update));
    connect(&m_bar, &QScrollBar::valueChanged, this, &ScrollBarHandleAnimation::revealHandle);

    // QScrollBar repaints before setting sliderDown on press.
    connect(&m_bar, &QScrollBar::sliderPressed, this, [this] {
        if (m_enabled)
            m_fill.setTarget(targetFill(false), m_style.animationDuration <= 0 || !m_bar.isVisible(), m_bar.size(), m_bar.devicePixelRatioF());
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
    const bool enabled = !useNativeHandle && (style.animationDuration > 0 || style.autoHideEnabled || style.usesSurfaceFill());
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

    const int fillDuration = qMax(0, style.animationDuration);
    if (m_fill.duration() != fillDuration) {
        m_fill.setDuration(fillDuration);
        if (fillDuration == 0 && m_fill.isRunning())
            m_fill.setTarget(m_fill.target(), true);
    }

    const int opacityDuration = qMax(0, style.autoHideAnimationDuration);
    if (m_opacity.duration() != opacityDuration) {
        m_opacity.setDuration(opacityDuration);
        if (opacityDuration == 0 && m_opacity.isRunning())
            m_opacity.setTarget(m_opacity.target(), true);
    }

    if (enabled)
        m_bar.setAttribute(Qt::WA_Hover);
    else if (m_fill.isActive())
        m_fill.setTarget(SurfaceFill::none(), true);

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

    const int extent = qMax(1, m_style.extent);
    const int thickness = qBound(1, m_style.handleThickness, extent);
    QRectF handleRect(slider);
    if (vertical)
        handleRect.setWidth(qMin<qreal>(thickness, handleRect.width()));
    else
        handleRect.setHeight(qMin<qreal>(thickness, handleRect.height()));
    handleRect.moveCenter(QRectF(slider).center());

    const SurfaceFill fill = targetFill(option.activeSubControls == QStyle::SC_ScrollBarSlider);
    m_fill.setTarget(fill, m_style.animationDuration <= 0 || !m_bar.isVisible(), handleRect.size(), m_bar.devicePixelRatioF());

    QPainter painter(&m_bar);
    option.subControls &= ~QStyle::SC_ScrollBarSlider;
    style->drawComplexControl(QStyle::CC_ScrollBar, &option, &painter, &m_bar);
    const qreal opacity = m_style.autoHideEnabled ? m_opacity.current().toDouble() : 1.0;
    if (slider.isEmpty() || opacity <= 0 || !m_fill.isActive())
        return;

    const qreal radius = qBound<qreal>(0, m_style.cornerRadius, qMin(handleRect.width(), handleRect.height()) / 2);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(opacity);
    m_fill.paint(painter, handleRect, radius, false);
    painter.restore();
}

SurfaceFill ScrollBarHandleAnimation::targetFill(bool hovered) const {
    const SurfaceFill normal = m_style.resolvedHandleNormalFill();
    const SurfaceFill hover = m_style.resolvedHandleHoverFill();
    const SurfaceFill pressed = m_style.resolvedHandlePressedFill();
    const SurfaceFill disabled = m_style.resolvedHandleDisabledFill();

    if (!m_bar.isEnabled() || m_bar.minimum() == m_bar.maximum()) {
        if (!disabled.isEmpty())
            return disabled;
        return !normal.isEmpty() ? normal.adjusted(100, 0.45) : SurfaceFill::none();
    }
    if (m_bar.isSliderDown()) {
        if (!pressed.isEmpty())
            return pressed;
        if (!hover.isEmpty())
            return hover.adjusted(112);
        return !normal.isEmpty() ? normal.adjusted(124) : SurfaceFill::none();
    }
    if (hovered) {
        if (!hover.isEmpty())
            return hover;
        return !normal.isEmpty() ? normal.adjusted(112) : SurfaceFill::none();
    }
    return normal;
}

} // namespace animatedwidgets
