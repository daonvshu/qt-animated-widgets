#pragma once

#include "animatedwidgets/utils/icontextlayout.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QWidget>

namespace animatedwidgets {

class IconLabelContent final {
public:
    IconTextOptions options(const QWidget& widget, const QIcon& icon, const QSize& iconSize, const QString& text, const QColor& color) const {
        IconTextOptions content;
        content.icon = icon;
        content.iconSize = iconSize;
        content.text = text;
        content.font = widget.font();
        content.color = color;
        content.spacing = spacing;
        content.placement = placement;
        content.alignment = alignment;
        content.horizontalPadding = horizontalPadding;
        content.verticalPadding = verticalPadding;
        content.direction = widget.layoutDirection();
        content.iconHint = iconHint;
        content.enabled = widget.isEnabled();
        content.iconVisible = iconVisible;
        content.iconRotation = iconRotation;
        return content;
    }

    QSize sizeHint(const QWidget& widget, const IconTextOptions& options) const {
        const QSize content = IconTextLayout::sizeHint(options) + QSize(2 * horizontalPadding, 2 * verticalPadding);
        return WidgetMarginUtils::expandByMargins(content, WidgetMarginUtils::contentMargins(widget));
    }

    bool iconHint = false;
    bool iconVisible = true;
    double iconRotation = 0.0;
    int spacing = 6;
    IconTextOptions::Placement placement = IconTextOptions::Placement::BeforeText;
    Qt::Alignment alignment = Qt::AlignCenter;
    int horizontalPadding = 0;
    int verticalPadding = 0;
};

} // namespace animatedwidgets
