#pragma once

#include <QColor>
#include "animatedwidgets/buttons/buttoncontentoptions.h"
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QString>

class QPainter;
class QWidget;

namespace animatedwidgets {

struct ButtonSurfaceOptions {
    QColor background;
    QColor border;
    qreal borderWidth = 0.0;
    int cornerRadius = 0;
    bool drawBackground = false;
    bool drawBorder = false;
    bool circle = false;
};

class ButtonPainter final {
public:
    static QSize contentSize(const ButtonContentOptions& options);
    static void drawSurface(QPainter& painter, const QRectF& rect, const ButtonSurfaceOptions& options);
    static void drawContent(QPainter& painter, const QRectF& bounds, const ButtonContentOptions& options);

    static QSize textSizeHint(const QWidget& button, const QSize& contentSize, int horizontalPadding, int verticalPadding);
    static QSize iconSizeHint(const QWidget& button, const QSize& iconSize);

    static QSize checkableSizeHint(const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text);
    static QRectF checkableIndicatorRect(const QRectF& bounds, const QSize& indicatorSize, Qt::LayoutDirection direction);
    static QRectF checkableTextRect(const QRectF& bounds, const QSize& indicatorSize, int spacing, Qt::LayoutDirection direction);
};

} // namespace animatedwidgets
