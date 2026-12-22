#pragma once

#include "animatedwidgets/shadow/shadowsurfacerenderer.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QMargins>
#include <QPainterPath>
#include <QSharedPointer>

namespace animatedwidgets {

class SurfacePipeline;

struct ShadowSurfacePaintResources {
    QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillPainter::Cache* fillCache = nullptr;
    const QPainterPath* arrowPath = nullptr;
    qreal glassEdgeHighlightBorderWidth = 1.0;
};

class ShadowSurfaceStylePainter final {
public:
    using RendererPtr = QSharedPointer<const ShadowSurfaceRenderer>;

    static RendererPtr defaultRenderer();
    static QMarginsF contentInsets(const ShadowSurfaceLayoutOption& option, const ShadowSurfaceRenderer& renderer);
    static QMargins roundedInsets(const QMarginsF& insets);

    static ShadowSurfaceGeometry layout(const QPainter& painter, const ShadowSurfacePaintOption& option,
                                        const ShadowSurfacePaintResources& resources);
    static void draw(QPainter& painter, const ShadowSurfacePaintOption& option, const ShadowSurfaceRenderer& renderer,
                     const ShadowSurfacePaintResources& resources);
};

} // namespace animatedwidgets
