#include "containerstyleproperties.h"

#include "../utils/stylepluginproperties.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/containers/cardbox.h"

using animatedwidgets::CardBox;
using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void ContainerStyleProperties::cardBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        card(),
        border(),
        shape()
    });
    StyleWidgetBindings::shadow<CardBox>(builder);
    StyleWidgetBindings::effects<CardBox>(builder);
}

StylePropertyGroup ContainerStyleProperties::card() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Card");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::surfaceFill(QStringLiteral("backgroundColor"), QStringLiteral("Background"))
    };
    return group;
}

StylePropertyGroup ContainerStyleProperties::border() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Border");
    group.properties = {
        P::field(QStringLiteral("borderVisible"), QStringLiteral("Visible")),
        P::when(P::field(QStringLiteral("borderColor"), QStringLiteral("Color")), QStringLiteral("borderVisible")),
        P::when(P::field(QStringLiteral("borderWidth"), QStringLiteral("Width")), QStringLiteral("borderVisible"))
    };
    return group;
}

StylePropertyGroup ContainerStyleProperties::shape() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Shape");
    group.properties = {
        P::field(QStringLiteral("cornerRadius"), QStringLiteral("Corner radius")),
        P::field(QStringLiteral("contentPadding"), QStringLiteral("Content padding"))
    };
    return group;
}
