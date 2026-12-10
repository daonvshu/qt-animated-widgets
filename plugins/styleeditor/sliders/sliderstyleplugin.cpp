#include "sliderstyleplugin.h"

#include "sliderstyleproperties.h"
#include "../utils/styleplugintypeutils.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/sliders/slider2.h"

using animatedwidgets::styleeditor::StyleEditorWidgetType;
using animatedwidgets::styleeditor::StyleWidgetTypeOptions;

QString SliderStylePlugin::pluginId() const {
    return QStringLiteral("animatedwidgets.sliders");
}

QString SliderStylePlugin::pluginName() const {
    return QStringLiteral("Animated Widgets Sliders");
}

QList<StyleEditorWidgetType> SliderStylePlugin::widgetTypes() const {
    StyleWidgetTypeOptions slider;
    slider.id = QStringLiteral("slider");
    slider.name = QStringLiteral("Slider");
    slider.category = QStringLiteral("Sliders");
    slider.categoryOrder = 600.0;
    slider.order = 100.0;
    slider.suggestedSize = QSize(280, 36);
    slider.defineProperties = &SliderStyleProperties::slider;

    StyleWidgetTypeOptions slider2;
    slider2.id = QStringLiteral("slider2");
    slider2.name = QStringLiteral("Slider2");
    slider2.category = QStringLiteral("Sliders");
    slider2.categoryOrder = 600.0;
    slider2.order = 150.0;
    slider2.suggestedSize = QSize(280, 44);
    slider2.defineProperties = &SliderStyleProperties::slider2;

    StyleWidgetTypeOptions rangeSlider;
    rangeSlider.id = QStringLiteral("rangeslider");
    rangeSlider.name = QStringLiteral("RangeSlider");
    rangeSlider.category = QStringLiteral("Sliders");
    rangeSlider.categoryOrder = 600.0;
    rangeSlider.order = 200.0;
    rangeSlider.suggestedSize = QSize(280, 44);
    rangeSlider.defineProperties = &SliderStyleProperties::rangeSlider;

    return {
        StylePluginTypeUtils::create<animatedwidgets::Slider>(slider, [](animatedwidgets::Slider* widget) {
            widget->setOrientation(Qt::Horizontal);
            widget->setValue(40);
        }),
        StylePluginTypeUtils::create<animatedwidgets::Slider2>(slider2, [](animatedwidgets::Slider2* widget) {
            widget->setOrientation(Qt::Horizontal);
            widget->setRange(0, 100);
            widget->setValue(40);
        }),
        StylePluginTypeUtils::create<animatedwidgets::RangeSlider>(rangeSlider, [](animatedwidgets::RangeSlider* widget) {
            widget->setOrientation(Qt::Horizontal);
            widget->setRange(0, 100);
            widget->setValues({20, 75});
        })
    };
}
