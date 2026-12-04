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
    StylePropertyGroup layoutGroup;
    layoutGroup.name = QStringLiteral("Layout");
    layoutGroup.properties = {
        P::field(QStringLiteral("maximumLineCount"), QStringLiteral("Maximum lines (0 = unlimited)")),
        P::alignment(QStringLiteral("alignment"), QStringLiteral("Text alignment")),
        P::enumeration(QStringLiteral("elideMode"), QStringLiteral("Elide mode"), QStringLiteral("Qt")),
        P::field(QStringLiteral("contentHorizontalPadding"), QStringLiteral("Horizontal padding")),
        P::field(QStringLiteral("contentVerticalPadding"), QStringLiteral("Vertical padding"))
    };

    builder.addGroups({textContent(), layoutGroup});
}

void LabelStyleProperties::marqueeLabel(StylePropertyBuilder& builder) {
    StylePropertyGroup layoutGroup;
    layoutGroup.name = QStringLiteral("Layout");
    layoutGroup.properties = {
        P::alignment(QStringLiteral("alignment"), QStringLiteral("Text alignment")),
        P::field(QStringLiteral("contentHorizontalPadding"), QStringLiteral("Horizontal padding")),
        P::field(QStringLiteral("contentVerticalPadding"), QStringLiteral("Vertical padding"))
    };

    StylePropertyGroup scrollGroup;
    scrollGroup.name = QStringLiteral("Scrolling");
    const QString enabled = QStringLiteral("scrollEnabled");
    const QString mode = QStringLiteral("scrollMode");
    scrollGroup.properties = {
        P::field(enabled, QStringLiteral("Auto-scroll")),
        P::when(P::enumeration(mode, QStringLiteral("Scroll mode"), QStringLiteral("animatedwidgets::MarqueeLabel")), enabled),
        P::when(P::field(QStringLiteral("scrollSpeed"), QStringLiteral("Speed (px/s)")), enabled),
        P::when(P::field(QStringLiteral("startPause"), QStringLiteral("Pause at start (ms)")), enabled),
        P::when(P::field(QStringLiteral("endPause"), QStringLiteral("Pause at end (ms)")), enabled),
        P::when(P::when(P::field(QStringLiteral("loopSpacing"), QStringLiteral("Loop spacing")), mode, QStringLiteral("Continuous")), enabled),
        P::when(P::field(QStringLiteral("edgeFadeWidth"), QStringLiteral("Edge fade width (px)")), enabled),
        P::when(P::field(QStringLiteral("edgeScale"), QStringLiteral("Edge scale (0–1)")), enabled),
        P::when(P::field(QStringLiteral("edgeScaleWidth"), QStringLiteral("Edge scale width (px or ratio)")), enabled),
        P::when(P::enumeration(QStringLiteral("elideMode"), QStringLiteral("Elide mode"), QStringLiteral("Qt")), enabled, false)
    };

    builder.addGroups({textContent(), layoutGroup, scrollGroup});
}

StylePropertyGroup LabelStyleProperties::textContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("text"), QStringLiteral("Text")),
        P::field(QStringLiteral("toolTip"), QStringLiteral("Tooltip"))
    };
    return group;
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
        P::field(QStringLiteral("iconVisible"), QStringLiteral("Show icon")),
        P::when(P::field(QStringLiteral("iconRotation"), QStringLiteral("Icon rotation (°)")), QStringLiteral("iconVisible")),
        P::when(P::field(QStringLiteral("iconRotating"), QStringLiteral("Rotate icon continuously")), QStringLiteral("iconVisible")),
        P::when(P::field(QStringLiteral("iconRotationSpeed"), QStringLiteral("Rotation speed (rev/s)")), QStringLiteral("iconRotating")),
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
