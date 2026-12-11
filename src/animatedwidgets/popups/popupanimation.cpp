#include "animatedwidgets/popups/popupanimation.h"

namespace animatedwidgets {

PopupAnimation::PopupAnimation(QObject* parent)
    : QObject(parent)
{
}

QRect PopupAnimation::startGeometry(const QWidget*, Qt::Edge, const QRect& target) const {
    return target;
}

void PopupAnimation::prepareShow(QWidget*, Qt::Edge, const QRect&) {
}

} // namespace animatedwidgets
