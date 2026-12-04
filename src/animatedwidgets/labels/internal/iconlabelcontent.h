#pragma once

#include "animatedwidgets/utils/buttonpainter.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QWidget>

namespace animatedwidgets {

class IconLabelContent final {
public:
    ButtonContentOptions options(const QWidget& widget, const QIcon& icon, const QSize& iconSize, const QString& text, const QColor& color) const {
        return {icon, iconSize, text, widget.font(), color, spacing, false, placement, alignment, horizontalPadding, verticalPadding,
                widget.layoutDirection(), iconHint, widget.isEnabled(), iconVisible, iconRotation};
    }

    QSize sizeHint(const QWidget& widget, const ButtonContentOptions& options) const {
        const QSize content = ButtonPainter::contentSize(options) + QSize(2 * horizontalPadding, 2 * verticalPadding);
        return WidgetMarginUtils::expandByMargins(content, WidgetMarginUtils::contentMargins(widget));
    }

    bool iconHint = false;
    bool iconVisible = true;
    double iconRotation = 0.0;
    int spacing = 6;
    ButtonContentOptions::Placement placement = ButtonContentOptions::Placement::BeforeText;
    Qt::Alignment alignment = Qt::AlignCenter;
    int horizontalPadding = 0;
    int verticalPadding = 0;
};

} // namespace animatedwidgets
