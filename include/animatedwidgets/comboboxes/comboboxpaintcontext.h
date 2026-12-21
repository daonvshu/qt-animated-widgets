#pragma once

#include "animatedwidgets/comboboxes/comboboxpaintoption.h"
#include "animatedwidgets/effects/surfacegeometry.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <QString>

class QWidget;

namespace animatedwidgets {

struct ComboBoxPaintResources;

struct ComboBoxGeometry {
    SurfaceGeometry surface;
    QPen borderPen;
    // The fill boundary also serves as the device-aligned centerline of the border stroke.
    QPainterPath borderPath;
    QRectF arrowRect;
    QRectF contentClipRect;
    QRectF iconRect;
    QRectF textRect;
    QString displayText;
};

// All references and the widget pointer are borrowed for the duration of one renderer callback.
class ComboBoxPaintContext final {
public:
    ComboBoxPaintContext(QPainter& painter, const ComboBoxPaintOption& option,
                         const ComboBoxGeometry& geometry, const ComboBoxPaintResources& resources);

    // Reuse the combo box's current fill transition without dispatching glass or effects again.
    void paintDefaultFill() const;

    QPainter& painter;
    const ComboBoxPaintOption& option;
    const ComboBoxGeometry& geometry;
    const QWidget* widget = nullptr;

private:
    const ComboBoxPaintResources& m_resources;
};

} // namespace animatedwidgets
