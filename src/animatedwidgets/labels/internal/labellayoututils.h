#pragma once

#include "animatedwidgets/utils/widgetmarginutils.h"

namespace animatedwidgets {

class LabelLayoutUtils {
public:
    static QMargins textMargins(const QWidget& widget, int horizontalPadding, int verticalPadding) {
        return WidgetMarginUtils::contentMargins(widget) + QMargins(horizontalPadding, verticalPadding, horizontalPadding, verticalPadding);
    }
};

} // namespace animatedwidgets
