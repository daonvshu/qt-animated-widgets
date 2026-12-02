#pragma once

#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

class LabelStyleProperties {
public:
    static void iconLabel(animatedwidgets::styleeditor::StylePropertyBuilder& builder);
    static void clickableIconLabel(animatedwidgets::styleeditor::StylePropertyBuilder& builder);
    static void multilineLabel(animatedwidgets::styleeditor::StylePropertyBuilder& builder);
    static void marqueeLabel(animatedwidgets::styleeditor::StylePropertyBuilder& builder);

private:
    static animatedwidgets::styleeditor::StylePropertyGroup content();
    static animatedwidgets::styleeditor::StylePropertyGroup textContent();
    static animatedwidgets::styleeditor::StylePropertyGroup layout(const QString& placementScope);
    static animatedwidgets::styleeditor::StylePropertyGroup colors();
    static animatedwidgets::styleeditor::StylePropertyGroup clickableColors();
    static animatedwidgets::styleeditor::StylePropertyGroup interaction();
    static animatedwidgets::styleeditor::StylePropertyGroup animation();
};
