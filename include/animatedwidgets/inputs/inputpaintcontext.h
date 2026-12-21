#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/inputs/inputpaintoption.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>

class QWidget;

namespace animatedwidgets {

struct InputPaintResources;

struct InputGeometry {
    SurfaceGeometry surface;
    QPen borderPen;
    // The fill boundary also serves as the device-aligned centerline of the border stroke.
    QPainterPath borderPath;
    QPen dividerPen;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class InputPaintContext final {
public:
    QPainter& painter;
    const InputPaintOption& option;
    const InputGeometry& geometry;
    const QWidget* const widget;

    // Reuse the input's current fill transition without dispatching glass or effects again.
    void paintDefaultFill() const;

private:
    friend class InputStylePainter;
    InputPaintContext(QPainter& painter, const InputPaintOption& option,
                      const InputGeometry& geometry, const InputPaintResources& resources);
    Q_DISABLE_COPY(InputPaintContext)

    const InputPaintResources& m_resources;
};

} // namespace animatedwidgets
