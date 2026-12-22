#pragma once

#include "animatedwidgets/progressbars/progressbarrenderer.h"

#include <QMarginsF>
#include <QPainter>
#include <QSharedPointer>
#include <QSize>

class QWidget;

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct ProgressBarPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillTransition& trackFill;
    SurfaceFillTransition& bufferFill;
    SurfaceFillTransition& progressFill;
};

class ProgressBarStylePainter final {
public:
    using RendererPtr = QSharedPointer<const ProgressBarRenderer>;

    static RendererPtr defaultRenderer();
    static QMarginsF contentInsets(const ProgressBarLayoutOption& option, const ProgressBarRenderer& renderer);
    static QSize sizeHint(const QWidget& widget, const ProgressBarLayoutOption& option, const ProgressBarRenderer& renderer);
    static QSize minimumSizeHint(const QWidget& widget, const ProgressBarLayoutOption& option, const ProgressBarRenderer& renderer);
    static ProgressBarGeometry layout(const ProgressBarPaintOption& option);
    static void draw(QPainter& painter, const ProgressBarPaintOption& option,
                     const ProgressBarRenderer& renderer, const ProgressBarPaintResources& resources);
};

} // namespace animatedwidgets
