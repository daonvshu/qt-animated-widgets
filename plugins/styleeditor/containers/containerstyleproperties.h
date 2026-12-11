#pragma once

#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

class ContainerStyleProperties {
public:
    static void cardBox(animatedwidgets::styleeditor::StylePropertyBuilder& builder);

private:
    static animatedwidgets::styleeditor::StylePropertyGroup card();
    static animatedwidgets::styleeditor::StylePropertyGroup border();
    static animatedwidgets::styleeditor::StylePropertyGroup shape();
    static animatedwidgets::styleeditor::StylePropertyGroup shadow();
};
