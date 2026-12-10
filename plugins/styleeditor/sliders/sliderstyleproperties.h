#pragma once

#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

class SliderStyleProperties {
public:
    static void slider(animatedwidgets::styleeditor::StylePropertyBuilder& builder);
    static void slider2(animatedwidgets::styleeditor::StylePropertyBuilder& builder);
    static void rangeSlider(animatedwidgets::styleeditor::StylePropertyBuilder& builder);

private:
    static animatedwidgets::styleeditor::StylePropertyGroup nativeRange();
    static animatedwidgets::styleeditor::StylePropertyGroup sliderCore();
    static animatedwidgets::styleeditor::StylePropertyGroup sliderAppearance(bool includeTicks = true);
    static animatedwidgets::styleeditor::StylePropertyGroup rangeCore();
    static animatedwidgets::styleeditor::StylePropertyGroup rangeInteraction();
};
