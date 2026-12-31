#pragma once

#include "animatedwidgets/sliders/sliderappearance.h"

#include <QPoint>
#include <QSizeF>
#include <QString>
#include <QWidget>

namespace animatedwidgets {

class SliderTooltipPopup final : public QWidget {
    Q_OBJECT

public:
    explicit SliderTooltipPopup(QWidget* owner = nullptr);
    ~SliderTooltipPopup() override = default;

    void showForAnchor(QWidget* owner, const QPoint& globalAnchor, const QSizeF& handleSize,
                       Qt::Orientation orientation, const QString& text, const SliderTooltipStyle& style);
    void hideTooltip();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    enum class ResolvedSide {
        Top,
        Bottom,
        Left,
        Right
    };

    ResolvedSide resolveSide(SliderTooltipPlacement placement, Qt::Orientation orientation) const;
    QPoint computeBubbleOrigin(const QPoint& globalAnchor, const QSizeF& handleSize, const QSize& bubbleSize,
                               ResolvedSide side, int offset, int arrowSize) const;

    QString m_text;
    SliderTooltipStyle m_style;
    ResolvedSide m_side = ResolvedSide::Top;
    qreal m_arrowOffset = 0.0;
    QRectF m_bubbleRect;
};

} // namespace animatedwidgets
