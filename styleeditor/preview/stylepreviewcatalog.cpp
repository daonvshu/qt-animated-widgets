#include "stylepreviewcatalog.h"

#include "animatedwidgets/buttons/animatedbuttonbase.h"
#include "animatedwidgets/buttons/checkbox.h"
#include "animatedwidgets/buttons/radiobutton.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/inputs/compositeinputbase.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/inputs/textedit.h"
#include "animatedwidgets/shadow/shadowwidget.h"
#include "animatedwidgets/theme/themebinding.h"

#include "../../plugins/styleeditor/buttons/buttonstyleplugin.h"
#include "../../plugins/styleeditor/calendars/calendarstyleplugin.h"
#include "../../plugins/styleeditor/comboboxes/comboboxstyleplugin.h"
#include "../../plugins/styleeditor/containers/containerstyleplugin.h"
#include "../../plugins/styleeditor/inputs/inputstyleplugin.h"
#include "../../plugins/styleeditor/labels/labelstyleplugin.h"
#include "../../plugins/styleeditor/popups/popupstyleplugin.h"
#include "../../plugins/styleeditor/progressbars/progressbarstyleplugin.h"
#include "../../plugins/styleeditor/scrollbars/scrollbarstyleplugin.h"
#include "../../plugins/styleeditor/selections/selectionstyleplugin.h"
#include "../../plugins/styleeditor/sliders/sliderstyleplugin.h"
#include "../../plugins/styleeditor/switches/switchstyleplugin.h"

using animatedwidgets::styleeditor::StyleEditorWidgetType;

const StyleEditorWidgetType* StylePreviewCatalog::findType(const QString& id) {
    static const auto types = [] {
        QList<StyleEditorWidgetType> result;
        result.append(ButtonStylePlugin().widgetTypes());
        result.append(CalendarStylePlugin().widgetTypes());
        result.append(ComboBoxStylePlugin().widgetTypes());
        result.append(ContainerStylePlugin().widgetTypes());
        result.append(InputStylePlugin().widgetTypes());
        result.append(LabelStylePlugin().widgetTypes());
        result.append(PopupStylePlugin().widgetTypes());
        result.append(ProgressBarStylePlugin().widgetTypes());
        result.append(ScrollBarStylePlugin().widgetTypes());
        result.append(SelectionStylePlugin().widgetTypes());
        result.append(SliderStylePlugin().widgetTypes());
        result.append(SwitchStylePlugin().widgetTypes());
        return result;
    }();

    for (const auto& type : types) {
        if (type.id == id)
            return &type;
    }
    return nullptr;
}

namespace {

class PreviewStates {
public:
    static animatedwidgets::StateSet current(QWidget* widget) {
        using namespace animatedwidgets;
        StateSet states;
        if (read<AnimatedButtonBase, CheckBox, RadioButton, ComboBox, CompositeInputBase, LineEdit, SpinBox,
                 DoubleSpinBox, PlainTextEdit, TextEdit, TextBrowser, ShadowWidget>(widget, states))
            return states;
        if (!widget->isEnabled())
            states |= StyleState::Disabled;
        if (widget->underMouse())
            states |= StyleState::Hover;
        if (widget->hasFocus())
            states |= StyleState::Focus;
        if (widget->property("checked").toBool())
            states |= StyleState::Checked;
        if (widget->property("down").toBool())
            states |= StyleState::Pressed;
        if (widget->property("readOnly").toBool())
            states |= StyleState::ReadOnly;
        if (widget->property("hasError").toBool())
            states |= StyleState::Error;
        return states;
    }

private:
    template<class... Types>
    static bool read(QWidget* widget, animatedwidgets::StateSet& states) {
        return (readWidget<Types>(widget, states) || ...);
    }

    template<class Widget>
    static bool readWidget(QWidget* widget, animatedwidgets::StateSet& states) {
        const auto* target = qobject_cast<const Widget*>(widget);
        if (!target)
            return false;
        states = target->currentStyleStates();
        return true;
    }
};

} // namespace

QString StylePreviewCatalog::styleSources(QWidget* widget, int previewState) {
    using namespace animatedwidgets;
    const auto* binding = ThemeBinding::find(widget);
    if (!binding)
        return QObject::tr("No theme binding for this widget.");
    static const QVector<StateSet> states{{}, StateSet(StyleState::Hover), StateSet(StyleState::Pressed),
                                          StateSet(StyleState::Disabled), StateSet(StyleState::Checked)};
    const auto state = ResolvedStyleV2::normalizeStates(PreviewStates::current(widget) | states.value(previewState),
                                                        binding->widgetSpec().supportedStates);
    const auto trace = binding->inspectStyle(state);
    const QMap<StyleSourceLayer, QString> layers{
        {StyleSourceLayer::WidgetDefault, QObject::tr("Default")},
        {StyleSourceLayer::SemanticGlobal, QObject::tr("Global")},
        {StyleSourceLayer::ThemeRule, QObject::tr("Theme")},
        {StyleSourceLayer::ScopePatch, QObject::tr("Scope")},
        {StyleSourceLayer::InstanceOverride, QObject::tr("Instance override")}
    };
    QStringList keys = binding->widgetSpec().stateProperties;
    for (const auto& entry : trace.entries)
        keys.append(entry.propertyName);
    keys.removeDuplicates();
    keys.sort();
    QStringList lines{state.isEmpty() ? QObject::tr("Normal") : state.toKey()};
    for (const auto& key : keys) {
        const auto* entry = trace.find(key, state);
        if (!entry)
            continue;
        const auto& value = entry->resolvedValue;
        QString display = value.toString();
        if (value.userType() == qMetaTypeId<SurfaceFill>())
            display = value.value<SurfaceFill>().toCssString();
        else if (value.userType() == QMetaType::QColor)
            display = value.value<QColor>().name(QColor::HexArgb);
        QStringList source{layers.value(entry->sourceLayer)};
        if (entry->matchedRule.isValid())
            source.append(entry->matchedRule.toKey());
        if (!entry->matchedStates.isEmpty())
            source.append(entry->matchedStates.toKey());
        if (entry->origin == ResolveValueOrigin::Derived)
            source.append(QObject::tr("Derived %1").arg(entry->derivationNote));
        lines.append(QStringLiteral("%1 = %2    [%3]").arg(key, display, source.join(QStringLiteral(" / "))));
    }
    return lines.join(QLatin1Char('\n'));
}
