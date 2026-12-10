#include "progressbarstyleplugin.h"

#include "progressbarstyleproperties.h"
#include "../utils/styleplugintypeutils.h"
#include "animatedwidgets/progressbars/progressbar.h"
#include "animatedwidgets/progressbars/progressbar2.h"

using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleWidgetTypeOptions;

QString ProgressBarStylePlugin::pluginId() const {
    return QStringLiteral("animatedwidgets.progressbars");
}

QString ProgressBarStylePlugin::pluginName() const {
    return QStringLiteral("Animated Widgets Progressbars");
}

QList<StyleEditorWidgetType> ProgressBarStylePlugin::widgetTypes() const {
    StyleWidgetTypeOptions progressBar;
    progressBar.id = QStringLiteral("progressbar");
    progressBar.name = QStringLiteral("Progress Bar");
    progressBar.category = QStringLiteral("Progress bars");
    progressBar.categoryOrder = 700.0;
    progressBar.order = 100.0;
    progressBar.suggestedSize = QSize(280, 28);
    progressBar.defineProperties = &ProgressBarStyleProperties::progressBar;

    StyleWidgetTypeOptions progressBar2;
    progressBar2.id = QStringLiteral("progressbar2");
    progressBar2.name = QStringLiteral("Progress Bar 2");
    progressBar2.category = QStringLiteral("Progress bars");
    progressBar2.categoryOrder = 700.0;
    progressBar2.order = 200.0;
    progressBar2.suggestedSize = QSize(280, 28);
    progressBar2.defineProperties = &ProgressBarStyleProperties::progressBar2;

    return {
        StylePluginTypeUtils::create<animatedwidgets::ProgressBar>(progressBar, [](animatedwidgets::ProgressBar* widget) {
            widget->setRealValue(65.5);
        }),
        StylePluginTypeUtils::create<animatedwidgets::ProgressBar2>(progressBar2, [](animatedwidgets::ProgressBar2* widget) {
            widget->setRealValue(65.0);
        })
    };
}
