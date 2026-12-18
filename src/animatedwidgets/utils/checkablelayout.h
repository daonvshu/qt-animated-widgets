#pragma once

#include <QFont>
#include <QRectF>
#include <QSize>
#include <QString>

namespace animatedwidgets {

struct CheckableLayoutOptions {
    QSize indicatorSize{0, 0};
    int spacing = 0;
    QFont font;
    QString text;
    Qt::LayoutDirection direction = Qt::LeftToRight;
    Qt::Alignment alignment = Qt::AlignLeading | Qt::AlignVCenter;
};

struct CheckableGeometry {
    // Hit testing uses the same aligned bounds as painting, including the gap between indicator and text.
    QRectF contentRect;
    QRectF indicatorRect;
    QRectF textRect;
};

class CheckableLayout final {
public:
    static QSize sizeHint(const CheckableLayoutOptions& options);
    static CheckableGeometry calculate(const QRectF& bounds, const CheckableLayoutOptions& options);
};

} // namespace animatedwidgets
