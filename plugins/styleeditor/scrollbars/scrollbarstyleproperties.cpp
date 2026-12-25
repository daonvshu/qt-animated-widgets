#include "scrollbarstyleproperties.h"

#include "../utils/stylepluginproperties.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/scrollbars/scrollbar.h"

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void ScrollBarStyleProperties::scrollBar(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        handleColors(),
        geometry(),
        animation()
    });
    StyleWidgetBindings::visualEffects<animatedwidgets::ScrollBar>(builder);
}

StylePropertyGroup ScrollBarStyleProperties::interaction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Scrollbar");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::enumeration(QStringLiteral("orientation"), QStringLiteral("Orientation"), QStringLiteral("Qt")),
        P::field(QStringLiteral("pageStep"), QStringLiteral("Page step"))
    };
    return group;
}

StylePropertyGroup ScrollBarStyleProperties::handleColors() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Handle fill");
    group.properties = {
        P::surfaceFill(QStringLiteral("handleNormal"), QStringLiteral("Normal")),
        P::surfaceFill(QStringLiteral("handleHover"), QStringLiteral("Hover")),
        P::surfaceFill(QStringLiteral("handlePressed"), QStringLiteral("Pressed")),
        P::surfaceFill(QStringLiteral("handleDisabled"), QStringLiteral("Disabled"))
    };
    return group;
}

StylePropertyGroup ScrollBarStyleProperties::geometry() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Geometry");
    group.properties = {
        P::field(QStringLiteral("extent"), QStringLiteral("Track thickness")),
        P::field(QStringLiteral("handleThickness"), QStringLiteral("Handle thickness")),
        P::field(QStringLiteral("minimumHandleLength"), QStringLiteral("Minimum handle length")),
        P::field(QStringLiteral("cornerRadius"), QStringLiteral("Corner radius")),
        P::field(QStringLiteral("endInset"), QStringLiteral("End inset"))
    };
    return group;
}

StylePropertyGroup ScrollBarStyleProperties::animation() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Animation");
    group.properties = {
        P::field(QStringLiteral("animationDuration"), QStringLiteral("Color duration (ms)")),
        P::field(QStringLiteral("autoHideEnabled"), QStringLiteral("Auto-hide")),
        P::when(P::field(QStringLiteral("idleOpacity"), QStringLiteral("Idle opacity")), QStringLiteral("autoHideEnabled")),
        P::when(P::field(QStringLiteral("autoHideDelay"), QStringLiteral("Hide delay (ms)")), QStringLiteral("autoHideEnabled")),
        P::when(P::field(QStringLiteral("autoHideAnimationDuration"), QStringLiteral("Fade duration (ms)")), QStringLiteral("autoHideEnabled"))
    };
    return group;
}
