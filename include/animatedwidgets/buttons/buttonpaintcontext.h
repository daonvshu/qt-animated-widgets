#pragma once

#include "animatedwidgets/buttons/buttonpaintoption.h"
#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/utils/icontextgeometry.h"

#include <QPainter>

class QWidget;

namespace animatedwidgets {

struct ButtonPaintResources;

struct ButtonGeometry {
    SurfaceGeometry surface;
    IconTextGeometry content;
    QPen borderPen;
    // The fill boundary also serves as the device-aligned centerline of the border stroke.
    QPainterPath borderPath;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class ButtonPaintContext final {
public:
    QPainter& painter;
    const ButtonPaintOption& option;
    const ButtonGeometry& geometry;
    const QWidget* const widget;

    // Reuse the button's current fill transition without dispatching glass or effects again.
    void paintDefaultFill() const;

private:
    friend class ButtonStylePainter;
    ButtonPaintContext(QPainter& painter, const ButtonPaintOption& option,
                       const ButtonGeometry& geometry, const ButtonPaintResources& resources);
    Q_DISABLE_COPY(ButtonPaintContext)

    const ButtonPaintResources& m_resources;
};

} // namespace animatedwidgets
