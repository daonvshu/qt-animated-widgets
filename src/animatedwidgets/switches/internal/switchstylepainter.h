#pragma once

#include "animatedwidgets/switches/switchrenderer.h"

#include <QSharedPointer>
#include <QSize>

namespace animatedwidgets {

class SurfaceFillTransition;
class SurfacePipeline;

struct SwitchPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillTransition& trackFill;
    SurfaceFillTransition& thumbFill;
};

class SwitchStylePainter final {
public:
    using RendererPtr = QSharedPointer<const SwitchRenderer>;

    static RendererPtr defaultRenderer();
    static QMarginsF contentInsets(const SwitchLayoutOption& option, const SwitchRenderer& renderer);
    static QSize sizeHint(const QWidget& widget, const SwitchLayoutOption& option, const SwitchRenderer& renderer);

    static SwitchGeometry layout(const SwitchPaintOption& option);
    static void draw(QPainter& painter, const SwitchPaintOption& option, const SwitchRenderer& renderer,
                     const SwitchPaintResources& resources);
};

} // namespace animatedwidgets
