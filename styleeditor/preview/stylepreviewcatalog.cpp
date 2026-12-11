#include "stylepreviewcatalog.h"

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
#include "../../plugins/styleeditor/tags/tagstyleplugin.h"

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
        result.append(TagStylePlugin().widgetTypes());
        return result;
    }();

    for (const auto& type : types) {
        if (type.id == id)
            return &type;
    }
    return nullptr;
}
