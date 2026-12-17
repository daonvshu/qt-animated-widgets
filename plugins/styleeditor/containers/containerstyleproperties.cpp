#include "containerstyleproperties.h"

#include "../utils/stylepluginproperties.h"

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void ContainerStyleProperties::cardBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        card(),
        border(),
        shape(),
        shadow(),
        P::glass(),
        P::sheen(),
        P::spotlight()
    });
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

StylePropertyGroup ContainerStyleProperties::shadow() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Shadow");
    const QString visible = QStringLiteral("shadowVisible");
    group.properties = {
        P::field(visible, QStringLiteral("Visible")),
        P::when(P::field(QStringLiteral("shadowColor"), QStringLiteral("Color")), visible),
        P::when(P::field(QStringLiteral("shadowRadius"), QStringLiteral("Radius")), visible),
        P::when(P::field(QStringLiteral("shadowOffsetX"), QStringLiteral("Offset X")), visible),
        P::when(P::field(QStringLiteral("shadowOffsetY"), QStringLiteral("Offset Y")), visible)
    };
    return group;
}
