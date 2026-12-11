#include "animatedwidgets/popups/fadeslidepopupanimation.h"
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>

#include <QPointer>
#include <QWidget>

namespace animatedwidgets {

struct FadeSlidePopupAnimation::Private {
    QParallelAnimationGroup m_showGroup;
    QParallelAnimationGroup m_hideGroup;
    QPropertyAnimation* m_showOpacity = nullptr;
    QPropertyAnimation* m_showGeometry = nullptr;
    QPropertyAnimation* m_hideOpacity = nullptr;
    QPropertyAnimation* m_hideGeometry = nullptr;

    int m_duration = 300;
    int m_slideDistance = 30;
    std::function<void()> m_showFinished;
    std::function<void()> m_hideFinished;
};

FadeSlidePopupAnimation::FadeSlidePopupAnimation(QObject* parent)
    : PopupAnimation(parent)
    , d(new Private)
{
    d->m_showOpacity = new QPropertyAnimation(&d->m_showGroup);
    d->m_showGeometry = new QPropertyAnimation(&d->m_showGroup);
    d->m_hideOpacity = new QPropertyAnimation(&d->m_hideGroup);
    d->m_hideGeometry = new QPropertyAnimation(&d->m_hideGroup);
    d->m_showOpacity->setPropertyName("windowOpacity");
    d->m_showGeometry->setPropertyName("geometry");
    d->m_hideOpacity->setPropertyName("windowOpacity");
    d->m_hideGeometry->setPropertyName("geometry");

    d->m_showOpacity->setEasingCurve(QEasingCurve::OutCubic);
    d->m_showGeometry->setEasingCurve(QEasingCurve::OutCubic);
    d->m_hideOpacity->setEasingCurve(QEasingCurve::InCubic);
    d->m_hideGeometry->setEasingCurve(QEasingCurve::InCubic);

    d->m_showGroup.addAnimation(d->m_showOpacity);
    d->m_showGroup.addAnimation(d->m_showGeometry);
    d->m_hideGroup.addAnimation(d->m_hideOpacity);
    d->m_hideGroup.addAnimation(d->m_hideGeometry);
    connect(&d->m_showGroup, &QParallelAnimationGroup::finished, this, [this] {
        auto finished = std::move(d->m_showFinished);
        if (finished)
            finished();
    });
    connect(&d->m_hideGroup, &QParallelAnimationGroup::finished, this, [this] {
        auto finished = std::move(d->m_hideFinished);
        if (finished)
            finished();
    });
    setDuration(d->m_duration);
}

FadeSlidePopupAnimation::~FadeSlidePopupAnimation() {
    stop();
}

QPoint FadeSlidePopupAnimation::slideOffset(Qt::Edge edge, int distance) {
    switch (edge) {
    case Qt::TopEdge:
        return QPoint(0, distance);
    case Qt::BottomEdge:
        return QPoint(0, -distance);
    case Qt::LeftEdge:
        return QPoint(distance, 0);
    case Qt::RightEdge:
        return QPoint(-distance, 0);
    }
    return QPoint(0, distance);
}

QRect FadeSlidePopupAnimation::startGeometry(const QWidget*, Qt::Edge edge, const QRect& target) const {
    return target.translated(slideOffset(edge, d->m_slideDistance));
}

void FadeSlidePopupAnimation::prepareShow(QWidget* popup, Qt::Edge edge, const QRect& target) {
    stop();

    popup->setGeometry(startGeometry(popup, edge, target));
    popup->setWindowOpacity(0.0);
}

void FadeSlidePopupAnimation::show(QWidget* popup, Qt::Edge edge, const QRect& target, std::function<void()> finished) {
    prepareShow(popup, edge, target);

    const QRect start = popup->geometry();

    d->m_showOpacity->setTargetObject(popup);
    d->m_showGeometry->setTargetObject(popup);
    d->m_showOpacity->setStartValue(0.0);
    d->m_showOpacity->setEndValue(1.0);
    d->m_showGeometry->setStartValue(start);
    d->m_showGeometry->setEndValue(target);

    QPointer<QWidget> guard(popup);
    d->m_showFinished = [guard, finished] {
        if (guard) {
            guard->setWindowOpacity(1.0);
            finished();
        }
    };
    d->m_showGroup.start();
}

void FadeSlidePopupAnimation::hide(QWidget* popup, Qt::Edge edge, std::function<void()> finished) {
    stop();

    const QRect start = popup->geometry();
    QRect end = start;
    end.translate(slideOffset(edge, d->m_slideDistance * 3 / 5));

    d->m_hideOpacity->setTargetObject(popup);
    d->m_hideGeometry->setTargetObject(popup);
    d->m_hideOpacity->setStartValue(popup->windowOpacity());
    d->m_hideOpacity->setEndValue(0.0);
    d->m_hideGeometry->setStartValue(start);
    d->m_hideGeometry->setEndValue(end);

    QPointer<QWidget> guard(popup);
    d->m_hideFinished = [guard, finished] {
        if (guard)
            finished();
    };
    d->m_hideGroup.start();
}

void FadeSlidePopupAnimation::stop() {
    d->m_showGroup.stop();
    d->m_hideGroup.stop();
    d->m_showFinished = {};
    d->m_hideFinished = {};
}

int FadeSlidePopupAnimation::duration() const {
    return d->m_duration;
}

void FadeSlidePopupAnimation::setDuration(int duration) {
    d->m_duration = qMax(0, duration);
    d->m_showOpacity->setDuration(d->m_duration);
    d->m_showGeometry->setDuration(d->m_duration);
    d->m_hideOpacity->setDuration(d->m_duration * 4 / 5);
    d->m_hideGeometry->setDuration(d->m_duration * 4 / 5);
}

int FadeSlidePopupAnimation::slideDistance() const {
    return d->m_slideDistance;
}

void FadeSlidePopupAnimation::setSlideDistance(int distance) {
    d->m_slideDistance = qMax(0, distance);
}

} // namespace animatedwidgets
