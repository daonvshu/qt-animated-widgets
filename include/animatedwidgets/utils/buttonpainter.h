#pragma once

#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/buttoncontentoptions.h"
#include "animatedwidgets/buttons/buttonsurfaceoptions.h"
#include "animatedwidgets/effects/surfacegeometry.h"

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QMargins>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QString>

class QPainter;
class QWidget;

namespace animatedwidgets {

class ButtonPainter final {
public:
    struct CheckableLayoutOptions {
        QSize indicatorSize;
        int spacing = 0;
        QFont font;
        QString text;
        Qt::LayoutDirection direction = Qt::LeftToRight;
        Qt::Alignment alignment = Qt::AlignLeading | Qt::AlignVCenter;
    };

    struct CheckableLayout {
        QRectF contentRect;
        QRectF indicatorRect;
        QRectF textRect;
    };

    static ButtonContentOptions::Placement contentPlacement(AnimatedButtonBase::IconPlacement placement);
    static QSize contentSize(const ButtonContentOptions& options);
    static SurfaceGeometry surfaceGeometry(const QPainter& painter, const QRectF& rect, const ButtonSurfaceOptions& options);
    static void drawSurface(QPainter& painter, const QRectF& rect, const ButtonSurfaceOptions& options);
    static void drawSurface(QPainter& painter, const SurfaceGeometry& geometry, const ButtonSurfaceOptions& options);
    static void drawContent(QPainter& painter, const QRectF& bounds, const ButtonContentOptions& options);

    static QMargins contentMargins(const QWidget& button);
    static QRectF contentRect(const QWidget& button);
    static QSize textSizeHint(const QWidget& button, const QSize& contentSize, int horizontalPadding, int verticalPadding);
    static QSize iconSizeHint(const QWidget& button, const QSize& iconSize);

    static QSize checkableSizeHint(const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text);
    static CheckableLayout checkableLayout(const QRectF& bounds, const CheckableLayoutOptions& options);
    static CheckableLayout checkableLayout(const QRectF& bounds, const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text,
                                           Qt::LayoutDirection direction, Qt::Alignment alignment = Qt::AlignLeading | Qt::AlignVCenter);
    static QRectF checkableIndicatorRect(const QRectF& bounds, const QSize& indicatorSize, Qt::LayoutDirection direction);
    static QRectF checkableTextRect(const QRectF& bounds, const QSize& indicatorSize, int spacing, Qt::LayoutDirection direction);
    static QRectF checkableHitRect(const QRectF& bounds, const CheckableLayoutOptions& options);
    static QRectF checkableHitRect(const QRectF& bounds, const QSize& indicatorSize, int spacing, const QFontMetrics& fontMetrics, const QString& text,
                                   Qt::LayoutDirection direction, Qt::Alignment alignment = Qt::AlignLeading | Qt::AlignVCenter);
};

} // namespace animatedwidgets
