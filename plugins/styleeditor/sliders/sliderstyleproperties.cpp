#include "sliderstyleproperties.h"

#include "../utils/sliderstylebindings.h"
#include "../utils/stylepluginproperties.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider.h"
#include "animatedwidgets/sliders/slider2.h"

#include <QPointer>

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

namespace {

QVector<animatedwidgets::SliderMark> parsePreviewMarks(const QStringList& lines) {
    QVector<animatedwidgets::SliderMark> marks;
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const int sep = line.indexOf(QLatin1Char(':'));
        bool ok = false;
        const int val = (sep >= 0 ? line.left(sep) : line).trimmed().toInt(&ok);
        if (!ok)
            continue;
        animatedwidgets::SliderMark mark;
        mark.value = val;
        mark.label = sep >= 0 ? line.mid(sep + 1).trimmed() : QString::number(val);
        marks.append(mark);
    }
    return marks;
}

} // namespace

void SliderStyleProperties::slider(StylePropertyBuilder& builder) {
    builder.addGroups({
        nativeRange(),
        sliderAppearance(),
        P::valueAnimation()
    });
}

void SliderStyleProperties::slider2(StylePropertyBuilder& builder) {
    builder.addGroups({
        sliderCore(),
        sliderAppearance(false),
        P::valueAnimation()
    });

    if (auto* widget = qobject_cast<animatedwidgets::Slider2*>(builder.object())) {
        P::previewStringList(
                builder, QStringLiteral("Marks"), QStringLiteral("previewMarks"), QStringLiteral("Preview marks (value:label)"),
                QStringLiteral("Preview marks as 'value:label' lines (e.g. 0:0°C). Not exported to generated code."), QStringList(),
                [target = QPointer<animatedwidgets::Slider2>(widget)](const QStringList& lines) {
                    if (target)
                        target->setMarks(parsePreviewMarks(lines));
                });
    }

    SliderStyleBindings::add<animatedwidgets::Slider2>(builder);
    StyleWidgetBindings::effects<animatedwidgets::Slider2>(builder);
}

void SliderStyleProperties::rangeSlider(StylePropertyBuilder& builder) {
    builder.addGroups({
        rangeCore(),
        rangeInteraction(),
        P::valueAnimation()
    });

    if (auto* widget = qobject_cast<animatedwidgets::RangeSlider*>(builder.object())) {
        P::previewStringList(
                builder, QStringLiteral("Marks"), QStringLiteral("previewMarks"), QStringLiteral("Preview marks (value:label)"),
                QStringLiteral("Preview marks as 'value:label' lines (e.g. 0:0°C). Not exported to generated code."), QStringList(),
                [target = QPointer<animatedwidgets::RangeSlider>(widget)](const QStringList& lines) {
                    if (target)
                        target->setMarks(parsePreviewMarks(lines));
                });
    }

    SliderStyleBindings::add<animatedwidgets::RangeSlider>(builder);
    StyleWidgetBindings::effects<animatedwidgets::RangeSlider>(builder);
}

StylePropertyGroup SliderStyleProperties::nativeRange() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Slider");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("value"), QStringLiteral("Value")),
        P::field(QStringLiteral("singleStep"), QStringLiteral("Single step")),
        P::field(QStringLiteral("pageStep"), QStringLiteral("Page step")),
        P::field(QStringLiteral("tracking"), QStringLiteral("Tracking"))
    };
    return group;
}

StylePropertyGroup SliderStyleProperties::sliderCore() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Slider");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("value"), QStringLiteral("Value")),
        P::field(QStringLiteral("singleStep"), QStringLiteral("Single step")),
        P::field(QStringLiteral("pageStep"), QStringLiteral("Page step")),
        P::field(QStringLiteral("tracking"), QStringLiteral("Tracking")),
        P::field(QStringLiteral("included"), QStringLiteral("Included")),
        P::field(QStringLiteral("dots"), QStringLiteral("Show dots")),
        P::field(QStringLiteral("snapToMarksOnly"), QStringLiteral("Snap to marks only")),
        P::field(QStringLiteral("hasStartPoint"), QStringLiteral("Custom start point")),
        P::when(P::field(QStringLiteral("startPoint"), QStringLiteral("Start point")), QStringLiteral("hasStartPoint")),
        P::field(QStringLiteral("reverse"), QStringLiteral("Reverse"))
    };
    return group;
}

StylePropertyGroup SliderStyleProperties::sliderAppearance(bool includeTicks) {
    StylePropertyGroup group;
    group.name = QStringLiteral("Appearance");
    group.properties = {
        P::enumeration(QStringLiteral("orientation"), QStringLiteral("Orientation"), QStringLiteral("Qt"))
    };
    if (includeTicks) {
        group.properties.append(P::enumeration(QStringLiteral("tickPosition"), QStringLiteral("Tick position"), QStringLiteral("QSlider")));
        group.properties.append(P::field(QStringLiteral("tickInterval"), QStringLiteral("Tick interval")));
    }
    group.properties.append(P::field(QStringLiteral("invertedAppearance"), QStringLiteral("Inverted appearance")));
    group.properties.append(P::field(QStringLiteral("invertedControls"), QStringLiteral("Inverted controls")));
    group.properties.append(P::field(QStringLiteral("styleSheet"), QStringLiteral("Stylesheet")));
    return group;
}

StylePropertyGroup SliderStyleProperties::rangeCore() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Range slider");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::enumeration(QStringLiteral("orientation"), QStringLiteral("Orientation"), QStringLiteral("Qt")),
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("singleStep"), QStringLiteral("Single step")),
        P::field(QStringLiteral("pageStep"), QStringLiteral("Page step")),
        P::field(QStringLiteral("reverse"), QStringLiteral("Reverse")),
        P::field(QStringLiteral("included"), QStringLiteral("Included")),
        P::field(QStringLiteral("dots"), QStringLiteral("Show dots")),
        P::field(QStringLiteral("snapToMarksOnly"), QStringLiteral("Snap to marks only")),
        P::field(QStringLiteral("tracking"), QStringLiteral("Tracking"))
    };
    return group;
}

StylePropertyGroup SliderStyleProperties::rangeInteraction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Handles");
    group.properties = {
        P::field(QStringLiteral("draggableTrack"), QStringLiteral("Draggable track")),
        P::field(QStringLiteral("editable"), QStringLiteral("Editable handles")),
        P::field(QStringLiteral("minimumHandleCount"), QStringLiteral("Minimum handles")),
        P::field(QStringLiteral("maximumHandleCount"), QStringLiteral("Maximum handles")),
        P::field(QStringLiteral("minimumDistance"), QStringLiteral("Minimum distance")),
        P::enumeration(QStringLiteral("crossingBehavior"), QStringLiteral("Crossing behavior"), QStringLiteral("animatedwidgets::RangeSlider::CrossingBehavior"))
    };
    return group;
}
