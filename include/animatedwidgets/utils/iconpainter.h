#pragma once

#include <QColor>
#include <QIcon>
#include <QRectF>

class QPainter;

namespace animatedwidgets {

struct IconPaintOptions {
    QIcon icon;
    QColor color;
    QIcon::Mode mode = QIcon::Normal;
    QIcon::State state = QIcon::Off;
    double rotation = 0.0;
};

class IconPainter final {
public:
    static void draw(QPainter& painter, const QRectF& rect, const IconPaintOptions& options);
    static void draw(QPainter& painter, const QRectF& rect, const QIcon& icon, const QColor& color = {},
                     QIcon::Mode mode = QIcon::Normal, QIcon::State state = QIcon::Off, double rotation = 0.0);
    static void rotateAroundCenter(QPainter& painter, const QRectF& rect, double rotation);
};

} // namespace animatedwidgets
