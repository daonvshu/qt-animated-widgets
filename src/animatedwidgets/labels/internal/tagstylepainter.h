#pragma once

#include "animatedwidgets/labels/tagrenderer.h"
#include "animatedwidgets/style/surfacefillpainter.h"

#include <QMargins>
#include <QSharedPointer>
#include <QSize>

namespace animatedwidgets {

class SurfacePipeline;

struct TagPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    SurfaceFillPainter::Cache* fillCache = nullptr;
};

class TagStylePainter final {
public:
    using RendererPtr = QSharedPointer<const TagRenderer>;

    static RendererPtr defaultRenderer();
    static QMarginsF contentInsets(const TagLayoutOption& option, const TagRenderer& renderer);
    static QMargins roundedInsets(const QMarginsF& insets);
    static QSize sizeHint(const QWidget& widget, const TagLayoutOption& option, const TagRenderer& renderer);

    static TagGeometry layout(const QPainter& painter, const TagPaintOption& option);
    static void draw(QPainter& painter, const TagPaintOption& option, const TagRenderer& renderer,
                     const TagPaintResources& resources);
};

} // namespace animatedwidgets
