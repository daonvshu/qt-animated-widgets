#include "animatedwidgets/effects/visualeffect.h"

#include <QPointer>
#include <QWidget>

namespace animatedwidgets {

struct VisualEffect::Private {
    QPointer<QWidget> m_host;
    bool m_enabled = false;
    int m_zOrder = 0;
};

VisualEffect::VisualEffect(QObject* parent)
    : QObject(parent)
    , d(new Private)
{
}

VisualEffect::~VisualEffect() = default;

bool VisualEffect::wantsHoverEvents() const {
    return false;
}

bool VisualEffect::isEnabled() const {
    return d->m_enabled;
}

void VisualEffect::setEnabled(bool enabled) {
    if (d->m_enabled == enabled)
        return;

    d->m_enabled = enabled;
    onEnabledChanged(enabled);
    notifyPropertyChanged();
}

bool VisualEffect::isActive() const {
    return d->m_enabled;
}

int VisualEffect::zOrder() const {
    return d->m_zOrder;
}

void VisualEffect::setZOrder(int order) {
    if (d->m_zOrder == order)
        return;

    d->m_zOrder = order;
    notifyPropertyChanged();
}

QWidget* VisualEffect::hostWidget() const {
    return d->m_host;
}

void VisualEffect::attachHost(QWidget* host) {
    d->m_host = host;
}

void VisualEffect::detachHost(QWidget* host) {
    if (d->m_host == host)
        d->m_host.clear();
}

void VisualEffect::handleHostEvent(QWidget*, QEvent*) {
}

void VisualEffect::onEnabledChanged(bool) {
}

void VisualEffect::notifyPropertyChanged() {
    const bool hadHost = !d->m_host.isNull();
    QPointer<VisualEffect> self(this);
    emit changed();
    if (self && (!hadHost || self->hostWidget() != nullptr))
        self->requestRepaint();
}

void VisualEffect::requestRepaint() {
    if (d->m_host)
        d->m_host->update();
    emit updated();
}

} // namespace animatedwidgets
