#include "scrollbarstyleplugin.h"

#include "scrollbarstyleproperties.h"
#include "../utils/styleplugintypeutils.h"
#include "animatedwidgets/scrollbars/scrollbar.h"

using animatedwidgets::ScrollBar;
using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleWidgetTypeOptions;

QString ScrollBarStylePlugin::pluginId() const {
    return QStringLiteral("animatedwidgets.scrollbars");
}

QString ScrollBarStylePlugin::pluginName() const {
    return QStringLiteral("Animated Widgets Scrollbars");
}

QList<StyleEditorWidgetType> ScrollBarStylePlugin::widgetTypes() const {
    StyleWidgetTypeOptions vertical;
    vertical.id = QStringLiteral("verticalscrollbar");
    vertical.name = QStringLiteral("Vertical Scrollbar");
    vertical.category = QStringLiteral("Scrollbars");
    vertical.categoryOrder = 650.0;
    vertical.order = 100.0;
    vertical.suggestedSize = QSize(12, 240);
    vertical.defineProperties = &ScrollBarStyleProperties::scrollBar;

    StyleWidgetTypeOptions horizontal = vertical;
    horizontal.id = QStringLiteral("horizontalscrollbar");
    horizontal.name = QStringLiteral("Horizontal Scrollbar");
    horizontal.order = 200.0;
    horizontal.suggestedSize.transpose();

    return {
        StylePluginTypeUtils::create<ScrollBar>(vertical, [](ScrollBar* widget) {
            widget->setValue(40);
        }),
        StylePluginTypeUtils::create<ScrollBar>(horizontal, [](ScrollBar* widget) {
            widget->setOrientation(Qt::Horizontal);
            widget->setValue(40);
        })
    };
}
