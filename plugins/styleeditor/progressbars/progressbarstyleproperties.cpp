#include "progressbarstyleproperties.h"

#include "../utils/progressbarstylebindings.h"
#include "../utils/stylepluginproperties.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/progressbars/progressbar2.h"

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void ProgressBarStyleProperties::progressBar(StylePropertyBuilder& builder) {
    builder.addGroups({
        content(),
        appearance(),
        P::valueAnimation()
    });
}

void ProgressBarStyleProperties::progressBar2(StylePropertyBuilder& builder) {
    builder.addGroups({
        content2(),
        P::valueAnimation()
    });

    ProgressBarStyleBindings::add<animatedwidgets::ProgressBar2>(builder);
    StyleWidgetBindings::effects<animatedwidgets::ProgressBar2>(builder);
}

StylePropertyGroup ProgressBarStyleProperties::content() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Progress");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("realValue"), QStringLiteral("Value")),
        P::field(QStringLiteral("valueDecimals"), QStringLiteral("Decimals")),
        P::field(QStringLiteral("format"), QStringLiteral("Text format")),
        P::field(QStringLiteral("textVisible"), QStringLiteral("Text visible")),
        P::horizontalAlignment(QStringLiteral("alignment"), QStringLiteral("Text alignment"), true),
        P::enumeration(QStringLiteral("orientation"), QStringLiteral("Orientation"), QStringLiteral("Qt")),
        P::field(QStringLiteral("invertedAppearance"), QStringLiteral("Inverted appearance"))
    };
    return group;
}

StylePropertyGroup ProgressBarStyleProperties::content2() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Progress");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("realValue"), QStringLiteral("Value")),
        P::field(QStringLiteral("valueDecimals"), QStringLiteral("Decimals")),
        P::field(QStringLiteral("secondaryValueVisible"), QStringLiteral("Show buffer")),
        P::when(P::field(QStringLiteral("secondaryValue"), QStringLiteral("Buffer value")), QStringLiteral("secondaryValueVisible")),
        P::enumeration(QStringLiteral("status"), QStringLiteral("Status"), QStringLiteral("animatedwidgets::ProgressBar2::Status")),
        P::field(QStringLiteral("statusIconVisible"), QStringLiteral("Status icon")),
        P::field(QStringLiteral("format"), QStringLiteral("Text format")),
        P::field(QStringLiteral("textVisible"), QStringLiteral("Text visible")),
        P::enumeration(QStringLiteral("textPlacement"), QStringLiteral("Text placement"),
                       QStringLiteral("animatedwidgets::ProgressBar2::TextPlacement")),
        P::enumeration(QStringLiteral("orientation"), QStringLiteral("Orientation"), QStringLiteral("Qt")),
        P::field(QStringLiteral("invertedAppearance"), QStringLiteral("Inverted appearance")),
        P::field(QStringLiteral("stepCount"), QStringLiteral("Steps (0 = continuous)")),
        P::field(QStringLiteral("stepSpacing"), QStringLiteral("Step spacing"))
    };
    return group;
}

StylePropertyGroup ProgressBarStyleProperties::appearance() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Appearance");
    group.properties = {
        P::field(QStringLiteral("trackColor"), QStringLiteral("Track")),
        P::field(QStringLiteral("progressColor"), QStringLiteral("Progress")),
        P::field(QStringLiteral("border"), QStringLiteral("Border")),
        P::field(QStringLiteral("textColor"), QStringLiteral("Text")),
        P::field(QStringLiteral("borderWidth"), QStringLiteral("Border width")),
        P::field(QStringLiteral("cornerRadius"), QStringLiteral("Corner radius"))
    };
    return group;
}
