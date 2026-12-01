#include "labelstyleproperties.h"

#include "../utils/stylepluginproperties.h"

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void LabelStyleProperties::iconLabel(StylePropertyBuilder& builder) {
    builder.addGroups({
        content(),
        layout(QStringLiteral("animatedwidgets::IconLabel::IconPlacement")),
        colors()
    });
}

void LabelStyleProperties::clickableIconLabel(StylePropertyBuilder& builder) {
    builder.addGroups({
        content(),
        layout(QStringLiteral("animatedwidgets::ClickableIconLabel::IconPlacement")),
        clickableColors(),
        interaction(),
        animation()
    });
}

void LabelStyleProperties::multilineLabel(StylePropertyBuilder& builder) {
    StylePropertyGroup contentGroup;
    contentGroup.name = QStringLiteral("Content");
    contentGroup.properties = {
        P::field(QStringLiteral("text"), QStringLiteral("Text")),
        P::field(QStringLiteral("toolTip"), QStringLiteral("Tooltip"))
    };

    StylePropertyGroup layoutGroup;
    layoutGroup.name = QStringLiteral("Layout");
    layoutGroup.properties = {
        P::field(QStringLiteral("maximumLineCount"), QStringLiteral("Maximum lines (0 = unlimited)")),
        P::alignment(QStringLiteral("alignment"), QStringLiteral("Text alignment")),
        P::enumeration(QStringLiteral("elideMode"), QStringLiteral("Elide mode"), QStringLiteral("Qt")),
        P::field(QStringLiteral("contentHorizontalPadding"), QStringLiteral("Horizontal padding")),
        P::field(QStringLiteral("contentVerticalPadding"), QStringLiteral("Vertical padding"))
    };

    builder.addGroups({contentGroup, layoutGroup});
}

StylePropertyGroup LabelStyleProperties::content() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("text"), QStringLiteral("Text")),
        P::icon(QStringLiteral("icon"), QStringLiteral("Icon")),
        P::field(QStringLiteral("iconSize"), QStringLiteral("Icon size")),
        P::field(QStringLiteral("iconHint"), QStringLiteral("Tint icon")),
        P::field(QStringLiteral("toolTip"), QStringLiteral("Tooltip"))
    };
    return group;
}

StylePropertyGroup LabelStyleProperties::layout(const QString& placementScope) {
    StylePropertyGroup group;
    group.name = QStringLiteral("Layout");
    group.properties = {
        P::alignment(QStringLiteral("contentAlignment"), QStringLiteral("Content alignment")),
        P::field(QStringLiteral("contentHorizontalPadding"), QStringLiteral("Horizontal padding")),
        P::field(QStringLiteral("contentVerticalPadding"), QStringLiteral("Vertical padding")),
        P::field(QStringLiteral("iconSpacing"), QStringLiteral("Icon spacing")),
        P::enumeration(QStringLiteral("iconPlacement"), QStringLiteral("Icon placement"), placementScope)
    };
    return group;
}

StylePropertyGroup LabelStyleProperties::colors() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Colors");
    group.properties = {
        P::field(QStringLiteral("contentNormal"), QStringLiteral("Normal")),
        P::field(QStringLiteral("contentDisabled"), QStringLiteral("Disabled"))
    };
    return group;
}

StylePropertyGroup LabelStyleProperties::clickableColors() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Colors");
    group.properties = {
        P::field(QStringLiteral("contentNormal"), QStringLiteral("Normal")),
        P::field(QStringLiteral("contentHover"), QStringLiteral("Hover")),
        P::field(QStringLiteral("contentPressed"), QStringLiteral("Pressed")),
        P::field(QStringLiteral("contentDisabled"), QStringLiteral("Disabled")),
        P::when(P::field(QStringLiteral("contentChecked"), QStringLiteral("Checked")), QStringLiteral("checkable"))
    };
    return group;
}

StylePropertyGroup LabelStyleProperties::interaction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Interaction");
    group.properties = {
        P::field(QStringLiteral("checkable"), QStringLiteral("Checkable")),
        P::when(P::field(QStringLiteral("checked"), QStringLiteral("Checked")), QStringLiteral("checkable")),
        P::field(QStringLiteral("shortcut"), QStringLiteral("Shortcut")),
        P::field(QStringLiteral("underlineOnFocus"), QStringLiteral("Underline on focus"))
    };
    return group;
}

StylePropertyGroup LabelStyleProperties::animation() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Animation");
    group.properties = {
        P::field(QStringLiteral("animateContentColor"), QStringLiteral("Animate content")),
        P::when(P::field(QStringLiteral("animationDuration"), QStringLiteral("Duration (ms)")), QStringLiteral("animateContentColor")),
        P::field(QStringLiteral("darkerStep"), QStringLiteral("Darker step"))
    };
    return group;
}
