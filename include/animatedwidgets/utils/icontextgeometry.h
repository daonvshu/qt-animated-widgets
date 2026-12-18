#pragma once

#include <QRectF>
#include <QString>

namespace animatedwidgets {

struct IconTextGeometry {
    // Available area after padding. The aligned icon/text group can extend beyond it in narrow widgets.
    QRectF clipRect;
    QRectF contentRect;
    QRectF iconRect;
    QRectF textRect;
    QString displayText; // Already elided to fit textRect.
};

} // namespace animatedwidgets
