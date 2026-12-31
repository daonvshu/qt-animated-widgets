#include "animatedwidgets/buttons/internal/checkableiconanimator.h"

#include "animatedwidgets/buttons/checkableiconpainter.h"

#include <QPainter>
#include <QSignalBlocker>
#include <QWidget>

namespace animatedwidgets {

std::array<qreal, 3> CheckableIconAnimator::BlendWeights::at(qreal mix, bool running) const {
    if (!running) {
        std::array<qreal, 3> settled = {0.0, 0.0, 0.0};
        settled[target] = 1.0;
        return settled;
    }

    const qreal t = qBound<qreal>(0.0, mix, 1.0);
    const qreal inv = 1.0 - t;
    std::array<qreal, 3> weights = {
        start[0] * inv,
        start[1] * inv,
        start[2] * inv
    };
    weights[target] += t;
    return weights;
}

void CheckableIconAnimator::BlendWeights::beginTransition(int nextState, qreal currentMix, bool running) {
    if (nextState < Unchecked || nextState > Checked || nextState == target)
        return;
    start = at(currentMix, running);
    target = nextState;
}

void CheckableIconAnimator::BlendWeights::snapTo(int state) {
    if (state < Unchecked || state > Checked)
        return;
    start = {0.0, 0.0, 0.0};
    start[state] = 1.0;
    target = state;
}

CheckableIconAnimator::CheckableIconAnimator(QObject* parent)
    : QObject(parent)
{
    m_progress.setDuration(300);
    m_progress.setEasingCurve(QEasingCurve::InOutQuad);
    connect(&m_progress, &ValueTransition::valueChanged, this, &CheckableIconAnimator::changed);
}

void CheckableIconAnimator::setIcon(int state, const QPixmap& icon) {
    if (state < Unchecked || state > Checked)
        return;
    m_icons[state] = QIcon(icon);
    m_iconPixmaps[state] = icon;
    reset();
}

void CheckableIconAnimator::setIcon(int state, const QIcon& icon) {
    if (state < Unchecked || state > Checked)
        return;
    m_icons[state] = icon;
    m_iconPixmaps[state] = {};
    reset();
}

QPixmap CheckableIconAnimator::icon(int state) const {
    if (state < Unchecked || state > Checked)
        return {};
    if (!m_iconPixmaps[state].isNull())
        return m_iconPixmaps[state];
    return m_icons[state].pixmap(m_iconSize);
}

void CheckableIconAnimator::setColor(int state, const QColor& color) {
    if (state < Unchecked || state > Checked)
        return;
    if (setStateAppearance(state, color, m_opacities[state]))
        emit changed();
}

QColor CheckableIconAnimator::color(int state) const {
    if (state < Unchecked || state > Checked)
        return {};
    return m_colors[state];
}

bool CheckableIconAnimator::appearanceChangeAffectsRendering(bool colorChanged,
                                                             bool opacityChanged,
                                                             bool iconHint,
                                                             qreal slotWeight) {
    return (opacityChanged || (colorChanged && iconHint)) && slotWeight > 0.0;
}

bool CheckableIconAnimator::setStateAppearance(int state, const QColor& color, qreal opacity) {
    if (state < Unchecked || state > Checked)
        return false;
    const qreal clampedOpacity = qBound<qreal>(0.0, opacity, 1.0);
    const bool colorChanged = (m_colors[state] != color);
    const bool opacityChanged = !qFuzzyCompare(m_opacities[state] + 1.0, clampedOpacity + 1.0);
    if (!colorChanged && !opacityChanged)
        return false;

    m_colors[state] = color;
    m_opacities[state] = clampedOpacity;

    // Live per-slot blend weights preserve visual continuity without resetting or discarding snapshots.
    return appearanceChangeAffectsRendering(colorChanged, opacityChanged, m_iconHint, stateWeight(state));
}

qreal CheckableIconAnimator::stateOpacity(int state) const {
    if (state < Unchecked || state > Checked)
        return 1.0;
    return m_opacities[state];
}

qreal CheckableIconAnimator::stateWeight(int state) const {
    if (state < Unchecked || state > Checked)
        return 0.0;
    const bool running = m_progress.isRunning();
    const qreal mix = running ? m_progress.current().toReal() : 1.0;
    return m_blend.at(mix, running)[state];
}

bool CheckableIconAnimator::iconHint() const {
    return m_iconHint;
}

void CheckableIconAnimator::setIconHint(bool enabled) {
    if (m_iconHint == enabled)
        return;
    m_iconHint = enabled;
    emit changed();
}

QSize CheckableIconAnimator::iconSize() const {
    return m_iconSize;
}

void CheckableIconAnimator::setIconSize(const QSize& size) {
    const QSize clamped = size.expandedTo(QSize(1, 1));
    if (m_iconSize == clamped)
        return;
    m_iconSize = clamped;
    reset();
}

int CheckableIconAnimator::duration() const {
    return m_progress.duration();
}

void CheckableIconAnimator::setDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (m_progress.duration() == clamped)
        return;
    m_progress.setDuration(clamped);
    if (clamped == 0 && m_progress.isRunning())
        reset();
}

int CheckableIconAnimator::state() const {
    return m_blend.target;
}

void CheckableIconAnimator::setState(int state) {
    if (state < Unchecked || state > Checked)
        return;
    if (state == m_blend.target)
        return;

    const bool wasRunning = m_progress.isRunning();
    const qreal currentMix = wasRunning ? qBound<qreal>(0.0, m_progress.current().toReal(), 1.0) : 1.0;
    m_blend.beginTransition(state, currentMix, wasRunning);

    // 控件显示前或动画时长为 0 时直接定格，避免首帧出现过渡中的图标
    const auto* owner = qobject_cast<const QWidget*>(parent());
    if (m_progress.duration() == 0 || !owner || !owner->isVisible()) {
        reset();
        return;
    }
    {
        QSignalBlocker blocker(m_progress);
        m_progress.setTarget(0.0, true);
    }
    m_progress.setTarget(1.0, false);
}

void CheckableIconAnimator::setStateImmediate(int state) {
    if (state < Unchecked || state > Checked)
        return;
    if (state == m_blend.target && !m_progress.isRunning())
        return;
    m_blend.snapTo(state);
    reset();
}

void CheckableIconAnimator::reset() {
    m_progress.setTarget(1.0, true);
    m_blend.snapTo(m_blend.target);
}

void CheckableIconAnimator::paint(QPainter& painter, const QRectF& rect, qreal opacity) const {
    const bool running = m_progress.isRunning();
    const qreal mix = running ? qBound<qreal>(0.0, m_progress.current().toReal(), 1.0) : 1.0;
    m_blend.forEachActiveLayer(mix, running, [&](int slot, qreal weight) {
        CheckableIconPainter::draw(painter, rect, m_icons[slot],
                                   m_iconHint ? m_colors[slot] : QColor(),
                                   weight * m_opacities[slot] * opacity);
    });
}

} // namespace animatedwidgets
