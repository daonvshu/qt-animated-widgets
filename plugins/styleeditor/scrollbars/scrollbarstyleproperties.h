#pragma once

#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

class ScrollBarStyleProperties {
public:
    static void scrollBar(animatedwidgets::styleeditor::StylePropertyBuilder& builder);

private:
    static animatedwidgets::styleeditor::StylePropertyGroup interaction();
    static animatedwidgets::styleeditor::StylePropertyGroup handleColors();
    static animatedwidgets::styleeditor::StylePropertyGroup geometry();
    static animatedwidgets::styleeditor::StylePropertyGroup animation();
};
