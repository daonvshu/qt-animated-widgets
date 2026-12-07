#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>
#include "animatedwidgets/labels/labelbase.h"

class QPainter;

namespace animatedwidgets {

class MarqueeLabel : public LabelBase {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(Qt::Alignment alignment READ alignment WRITE setAlignment)
    Q_PROPERTY(bool scrollEnabled READ isScrollEnabled WRITE setScrollEnabled)
    Q_PROPERTY(ScrollMode scrollMode READ scrollMode WRITE setScrollMode)
    Q_PROPERTY(double scrollSpeed READ scrollSpeed WRITE setScrollSpeed)
    Q_PROPERTY(int startPause READ startPause WRITE setStartPause)
    Q_PROPERTY(int endPause READ endPause WRITE setEndPause)
    Q_PROPERTY(int loopSpacing READ loopSpacing WRITE setLoopSpacing)
    Q_PROPERTY(int edgeFadeWidth READ edgeFadeWidth WRITE setEdgeFadeWidth)
    Q_PROPERTY(double edgeScale READ edgeScale WRITE setEdgeScale)
    Q_PROPERTY(double edgeScaleWidth READ edgeScaleWidth WRITE setEdgeScaleWidth)
    Q_PROPERTY(Qt::TextElideMode elideMode READ elideMode WRITE setElideMode)
    Q_PROPERTY(int contentHorizontalPadding READ contentHorizontalPadding WRITE setContentHorizontalPadding)
    Q_PROPERTY(int contentVerticalPadding READ contentVerticalPadding WRITE setContentVerticalPadding)

public:
    enum ScrollMode { PauseAtEnds, Continuous };
    Q_ENUM(ScrollMode)

    explicit MarqueeLabel(QWidget* parent = nullptr);
    ~MarqueeLabel() override;

    QString text() const;
    void setText(const QString& text);
    Qt::Alignment alignment() const;
    void setAlignment(Qt::Alignment alignment);

    bool isScrollEnabled() const;
    void setScrollEnabled(bool enabled);
    ScrollMode scrollMode() const;
    void setScrollMode(ScrollMode mode);

    // Scroll speed is measured in logical pixels per second. Zero stops scrolling.
    double scrollSpeed() const;
    void setScrollSpeed(double speed);

    // Pauses when the start or end of the text aligns with its viewport edge, in milliseconds.
    int startPause() const;
    void setStartPause(int milliseconds);
    int endPause() const;
    void setEndPause(int milliseconds);

    // Gap between repeated copies of the text in Continuous mode, in logical pixels.
    int loopSpacing() const;
    void setLoopSpacing(int spacing);

    // Width of the fade at a clipped text edge, in logical pixels. Zero disables the fade.
    int edgeFadeWidth() const;
    void setEdgeFadeWidth(int width);

    // Text height scale at either viewport edge. A value of 1 disables deformation.
    double edgeScale() const;
    void setEdgeScale(double scale);

    // Values strictly between 0 and 1 specify the combined fraction of the text viewport width,
    // split equally between the two edges. Values of 1 or more are logical pixels per edge.
    // Zero disables deformation.
    double edgeScaleWidth() const;
    void setEdgeScaleWidth(double width);

    Qt::TextElideMode elideMode() const;
    void setElideMode(Qt::TextElideMode mode);

    int contentHorizontalPadding() const;
    void setContentHorizontalPadding(int padding);
    int contentVerticalPadding() const;
    void setContentVerticalPadding(int padding);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawBackground(QPainter& painter);
    virtual void drawText(QPainter& painter, const QRect& textRect);
    virtual void drawScrollingText(QPainter& painter, const QRectF& area, const QRectF& textRect, qreal repeatOffset, int flags);

private:
    void updateTextPixmap(const QSizeF& textSize, const QColor& color, int flags);
    bool drawWarpedText(QPainter& painter, const QRectF& area, const QRectF& textRect, qreal repeatOffset, int flags);
    void refreshLayout();
    void scheduleRestart();
    void restartScrolling();
    void beginPass();
    void scrollToOffset(qreal target);
    bool canScroll() const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
