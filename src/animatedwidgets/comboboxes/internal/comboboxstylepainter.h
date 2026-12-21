#pragma once

#include "animatedwidgets/comboboxes/comboboxrenderer.h"

#include <QMargins>
#include <QSharedPointer>

namespace animatedwidgets {

class InputSurfaceFillState;
class SurfacePipeline;

struct ComboBoxPaintResources {
    const QWidget& widget;
    const SurfacePipeline& pipeline;
    InputSurfaceFillState& backgroundFill;
};

class ComboBoxStylePainter final {
public:
    using RendererPtr = QSharedPointer<const ComboBoxRenderer>;

    static RendererPtr defaultRenderer();
    static InputState resolveState(bool enabled, bool hasError, bool focused, bool hovered);
    static QMarginsF contentInsets(const ComboBoxLayoutOption& option, const ComboBoxRenderer& renderer);
    static QMargins roundedInsets(const QMarginsF& insets);

    static ComboBoxGeometry layout(const QPainter& painter, const ComboBoxPaintOption& option);
    static void draw(QPainter& painter, const ComboBoxPaintOption& option, const ComboBoxRenderer& renderer,
                     const ComboBoxPaintResources& resources);
};

} // namespace animatedwidgets
