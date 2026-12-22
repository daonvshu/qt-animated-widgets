#pragma once

#include "animatedwidgets/effects/surfacegeometry.h"
#include "animatedwidgets/labels/tagpaintoption.h"
#include "animatedwidgets/utils/icontextgeometry.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>

class QWidget;

namespace animatedwidgets {

struct TagPaintResources;

struct TagGeometry {
    SurfaceGeometry surface;
    IconTextGeometry content;
    QPen borderPen;
    // The fill boundary also serves as the device-aligned centerline of the border stroke.
    QPainterPath borderPath;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class TagPaintContext final {
public:
    QPainter& painter;
    const TagPaintOption& option;
    const TagGeometry& geometry;
    const QWidget* const widget;

    // Reuse the tag's configured background fill without dispatching glass or effects again.
    void paintDefaultFill() const;

private:
    friend class TagStylePainter;
    TagPaintContext(QPainter& painter, const TagPaintOption& option,
                    const TagGeometry& geometry, const TagPaintResources& resources);
    Q_DISABLE_COPY(TagPaintContext)

    const TagPaintResources& m_resources;
};

} // namespace animatedwidgets
