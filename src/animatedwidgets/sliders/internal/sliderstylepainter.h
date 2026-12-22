#pragma once

#include "animatedwidgets/sliders/internal/sliderpainter.h"
#include "animatedwidgets/sliders/sliderrenderer.h"

#include <QMarginsF>
#include <QPainter>
#include <QSharedPointer>
#include <QSize>
#include <QVector>

class QWidget;

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct SliderPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillTransition& railFill;
    SurfaceFillTransition& trackFill;
    QVector<SurfaceFillTransition*> handleFills;
};

class SliderStylePainter final {
public:
    using RendererPtr = QSharedPointer<const SliderRenderer>;

    static RendererPtr defaultRenderer();
    static QMarginsF contentInsets(const SliderLayoutOption& option, const SliderRenderer& renderer);
    static QSize sizeHint(const QWidget& widget, const SliderLayoutOption& option, const SliderRenderer& renderer);
    static QSize minimumSizeHint(const QWidget& widget, const SliderLayoutOption& option, const SliderRenderer& renderer);
    static SliderLayout computeLayout(const QRectF& contentRect, const SliderLayoutOption& option, const SliderRenderer& renderer);
    static SliderGeometry layout(const SliderPaintOption& option);
    static void draw(QPainter& painter, const SliderPaintOption& option,
                     const SliderRenderer& renderer, const SliderPaintResources& resources);
};

} // namespace animatedwidgets
