#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/glass/glassstyle.h"

#include <QColor>
#include <QImage>
#include <QMargins>
#include <QPainterPath>
#include <QPoint>
#include <QScopedPointer>
#include <QWidget>

class QPainter;

namespace animatedwidgets {

class GlassSurface;
class SurfacePipeline;

class ShadowWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool glassEnabled READ isGlassEnabled WRITE setGlassEnabled)
    Q_PROPERTY(double glassBlurRadius READ glassBlurRadius WRITE setGlassBlurRadius)
    Q_PROPERTY(double glassDownsampleRatio READ glassDownsampleRatio WRITE setGlassDownsampleRatio)
    Q_PROPERTY(QColor glassTint READ glassTint WRITE setGlassTint)
    Q_PROPERTY(double glassSaturation READ glassSaturation WRITE setGlassSaturation)
    Q_PROPERTY(double glassBrightness READ glassBrightness WRITE setGlassBrightness)
    Q_PROPERTY(double glassHue READ glassHue WRITE setGlassHue)
    Q_PROPERTY(bool glassEdgeHighlight READ glassEdgeHighlight WRITE setGlassEdgeHighlight)
    Q_PROPERTY(QColor glassEdgeHighlightColor READ glassEdgeHighlightColor WRITE setGlassEdgeHighlightColor)
    Q_PROPERTY(bool glassRealtime READ isGlassRealtime WRITE setGlassRealtime)

public:
    explicit ShadowWidget(QWidget* parent = nullptr);
    ~ShadowWidget() override;

    void setShadowColor(const QColor& color);
    void setShadowRadius(int radius);
    bool isShadowVisible() const;
    void setShadowVisible(bool visible);
    QPoint shadowOffset() const;
    void setShadowOffset(const QPoint& offset);

    GlassStyle glassStyle() const;
    virtual void setGlassStyle(const GlassStyle& style);
    bool isGlassEnabled() const;
    void setGlassEnabled(bool enabled);
    double glassBlurRadius() const;
    void setGlassBlurRadius(double radius);
    double glassDownsampleRatio() const;
    void setGlassDownsampleRatio(double ratio);
    QColor glassTint() const;
    void setGlassTint(const QColor& color);
    double glassSaturation() const;
    void setGlassSaturation(double saturation);
    double glassBrightness() const;
    void setGlassBrightness(double brightness);
    double glassHue() const;
    void setGlassHue(double degrees);
    bool glassEdgeHighlight() const;
    void setGlassEdgeHighlight(bool enabled);
    QColor glassEdgeHighlightColor() const;
    void setGlassEdgeHighlightColor(const QColor& color);
    bool isGlassRealtime() const;
    void setGlassRealtime(bool realtime);
    GlassSurface* glassSurface() const;
    SurfacePipeline* surfacePipeline() const;
    QWidget* glassBackdropOwner() const;
    void setGlassBackdropOwner(QWidget* owner);
    void refreshGlassBackdrop();

    void showArrow(bool show = true);
    void resizeContent(int width, int height);
    void setContentFixedSize(int width, int height);
    void setContentFixedWidth(int width);
    void setContentFixedHeight(int height);

protected:
    void setShadowEdges(Qt::Edges edges);
    void setAutoExpandShadowSize(bool enabled);
    void setAutoAdjustShadowPosition(bool enabled);
    void ensureShadowSizeExpanded();
    void updateShadowLayoutMargins();
    virtual QMargins effectiveContentsMargins() const;
    virtual qreal glassEdgeHighlightBorderWidth() const;

    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawShadow(QPainter& painter, const QRect& contentRect);
    virtual void drawArrow(QPainter& painter);
    virtual SurfaceGeometry contentSurfaceGeometry(const QPainter& painter, const QRect& contentRect) const;
    virtual void drawContentBackground(QPainter& painter, const QRect& contentRect);
    virtual void drawContentBorder(QPainter& painter, const QRect& contentRect);

    int shadowRadius = 12;
    QColor shadowColor = QColor(QStringLiteral("#a9acb6"));
    int shadowCornerRadius = 8;
    QImage shadowImage;
    Qt::Alignment arrowPosAlign = Qt::AlignHCenter;
    Qt::Edge arrowEdgeAlign = Qt::TopEdge;
    Qt::Edges shadowEdges = Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge;
    QColor arrowFilledColor = Qt::white;

    QImage createShadow(qreal blurRadius, const QColor& color, const QSizeF& contentSize, qreal cornerRadius,
                        const QPointF& offset = QPointF()) const;
    QPainterPath createArrowPath() const;
    QMargins shadowMargins() const;

private:
    using QWidget::setFixedHeight;
    using QWidget::setFixedSize;
    using QWidget::setFixedWidth;

    QSize outerSizeForContent(const QSize& contentSize) const;
    void adjustSizeForShadowMargins(const QMargins& oldMargins, const QMargins& newMargins);
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
