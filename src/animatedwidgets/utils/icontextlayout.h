#pragma once

#include "animatedwidgets/buttons/buttoncontentoptions.h"

#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>

namespace animatedwidgets {

struct IconTextMetrics {
    QSizeF iconSize;
    QSizeF textSize;
    qreal spacing = 0.0;
    bool hasIcon = false;
    bool hasText = false;
    bool vertical = false;
    bool iconFirst = true;
};

struct IconTextGeometry {
    QRectF clipRect;
    QRectF contentRect;
    QRectF iconRect;
    QRectF textRect;
    QString displayText;
};

class IconTextLayout final {
public:
    static IconTextMetrics measure(const ButtonContentOptions& options);
    static QSize sizeHint(const ButtonContentOptions& options);
    static IconTextGeometry calculate(const QRectF& bounds, const ButtonContentOptions& options);

private:
    static QRectF availableRect(const QRectF& bounds, const ButtonContentOptions& options);
    static QRectF alignedRect(const QRectF& available, const QSizeF& contentSize,
                              Qt::LayoutDirection direction, Qt::Alignment alignment);
    static void layoutHorizontal(IconTextGeometry& geometry, const IconTextMetrics& metrics, qreal textWidth);
    static void layoutVertical(IconTextGeometry& geometry, const IconTextMetrics& metrics);
};

} // namespace animatedwidgets
