#pragma once

#include <QScopedPointer>
#include <QColor>
#include <QImage>
#include <QMargins>
#include <QPainterPath>
#include <QWidget>

class QPainter;

namespace animatedwidgets {

class ShadowWidget : public QWidget {
public:
    explicit ShadowWidget(QWidget* parent = nullptr);
    ~ShadowWidget() override;

    void setShadowColor(const QColor& color);
    void setShadowRadius(int radius);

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

    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawShadow(QPainter& painter, const QRect& contentRect);
    virtual void drawArrow(QPainter& painter);
    virtual void drawContentBackground(QPainter& painter, const QRect& contentRect);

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
