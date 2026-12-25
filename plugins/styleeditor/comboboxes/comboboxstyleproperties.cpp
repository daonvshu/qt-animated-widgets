#include "comboboxstyleproperties.h"

#include "../utils/popupstylebindings.h"
#include "../utils/scrollbarstylebindings.h"
#include "../utils/stylepluginproperties.h"
#include "../utils/stylepreviewdata.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/comboboxes/cascadercombobox.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/compositecombobox.h"
#include "animatedwidgets/comboboxes/creatablecombobox.h"
#include "animatedwidgets/comboboxes/hierarchicalcombobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/comboboxes/searchcombobox.h"
#include "animatedwidgets/comboboxes/treecombobox.h"
#include "animatedwidgets/popups/defaultpopupmenumodel.h"

#include <QAbstractItemModel>
#include <QPointer>

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void ComboBoxStyleProperties::comboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addComboBoxPreviewItems(builder);
    builder.addGroups({
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::textColors(),
        arrow(),
        P::animation(),
        editing(),
        popup()
    });
    StyleWidgetBindings::effects<animatedwidgets::ComboBox>(builder);

    PopupStyleBindings::add<animatedwidgets::ComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::ComboBox>(builder);
}

void ComboBoxStyleProperties::searchComboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addComboBoxPreviewItems(builder);
    builder.addGroups({
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::textColors(),
        arrow(),
        P::animation(),
        search(),
        popup()
    });
    StyleWidgetBindings::effects<animatedwidgets::ComboBox>(builder);

    PopupStyleBindings::add<animatedwidgets::SearchComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::SearchComboBox>(builder);
}

void ComboBoxStyleProperties::creatableComboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addComboBoxPreviewItems(builder);
    builder.addGroups(
            {P::inputBackground(), P::inputBorder(), P::inputShape(), P::textColors(), arrow(), P::animation(), search(), creation(), popup()});
    StyleWidgetBindings::effects<animatedwidgets::ComboBox>(builder);

    PopupStyleBindings::add<animatedwidgets::CreatableComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::CreatableComboBox>(builder);
}

void ComboBoxStyleProperties::treeComboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addHierarchicalPreviewItems(builder);
    builder.addGroups({
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::textColors(),
        arrow(),
        P::animation(),
        hierarchy(),
        treeSearch(),
        treeSearchInput(),
        popup()
    });
    StyleWidgetBindings::effects<animatedwidgets::ComboBox>(builder);

    PopupStyleBindings::add<animatedwidgets::TreeComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::TreeComboBox>(builder);
}

void ComboBoxStyleProperties::cascaderComboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addHierarchicalPreviewItems(builder);
    builder.addGroups({
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::textColors(),
        arrow(),
        P::animation(),
        hierarchy(),
        cascader(),
        popup()
    });
    StyleWidgetBindings::effects<animatedwidgets::ComboBox>(builder);

    PopupStyleBindings::add<animatedwidgets::CascaderComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::CascaderComboBox>(builder);
}

void ComboBoxStyleProperties::multiSelectComboBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction()
    });
    addMultiSelectPreviewItems(builder);
    builder.addGroups({
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        multiContent(),
        multiClearButton(),
        multiClearButtonColors(),
        multiArrow(),
        tags(),
        tagCloseButton(),
        multiPopup()
    });
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);

    PopupStyleBindings::add<animatedwidgets::MultiSelectComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::MultiSelectComboBox>(builder);
}

void ComboBoxStyleProperties::compositeComboBox(StylePropertyBuilder& builder) {
    builder.addGroups(
            {interaction(), P::inputBackground(), P::inputBorder(), P::inputShape(), P::animation(), P::compositeLayout(), editing(), compositeContent()});
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);
    addCompositePreviewItems(builder);

    auto* widget = qobject_cast<CompositeComboBox*>(builder.object());
    auto* defaults = qobject_cast<CompositeComboBox*>(builder.defaults());
    if (widget && defaults) {
        P::editorProperties(builder, widget->editor(), defaults->editor(), {P::textColors(), arrow(), popup()});
    }

    PopupStyleBindings::add<animatedwidgets::CompositeComboBox>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::CompositeComboBox>(builder);
}

void ComboBoxStyleProperties::addComboBoxPreviewItems(StylePropertyBuilder& builder) {
    auto* widget = qobject_cast<animatedwidgets::ComboBox*>(builder.object());
    if (!widget)
        return;

    P::previewStringList(
            builder, QStringLiteral("Content"), QStringLiteral("previewItems"), QStringLiteral("Items"),
            QStringLiteral("Preview items shown in the dropdown list (one per line). Not exported to generated code."), StylePreviewData::choices(),
            [target = QPointer<animatedwidgets::ComboBox>(widget)](const QStringList& items) {
                if (!target)
                    return;
                const QString current = target->currentText();
                target->hidePopup();
                target->clear();
                target->addItems(items);
                if (!items.isEmpty()) {
                    const int index = items.indexOf(current);
                    target->setCurrentIndex(index >= 0 ? index : 0);
                }
            });
}

void ComboBoxStyleProperties::addHierarchicalPreviewItems(StylePropertyBuilder& builder) {
    auto* widget = qobject_cast<animatedwidgets::HierarchicalComboBox*>(builder.object());
    if (!widget)
        return;

    P::previewStringList(
            builder, QStringLiteral("Content"), QStringLiteral("previewItems"), QStringLiteral("Items"),
            QStringLiteral("Preview hierarchy paths separated by '/' (one path per line). Not exported to generated code."), StylePreviewData::treePaths(),
            [target = QPointer<animatedwidgets::HierarchicalComboBox>(widget)](const QStringList& paths) {
                if (!target)
                    return;
                target->hidePopup();
                QPointer<QAbstractItemModel> previousModel(target->model());
                auto* model = StylePreviewData::treeFromPaths(paths, target.data());
                target->setModel(model);
                target->setCurrentModelIndex(StylePreviewData::firstLeafIndex(model));
                if (previousModel && previousModel->parent() == target.data())
                    previousModel->deleteLater();
            });
}

void ComboBoxStyleProperties::addMultiSelectPreviewItems(StylePropertyBuilder& builder) {
    auto* widget = qobject_cast<animatedwidgets::MultiSelectComboBox*>(builder.object());
    if (!widget)
        return;

    P::previewStringList(
            builder, QStringLiteral("Content"), QStringLiteral("previewItems"), QStringLiteral("Items"),
            QStringLiteral("Preview items shown in the dropdown list (one per line). Not exported to generated code."), StylePreviewData::choices(),
            [target = QPointer<animatedwidgets::MultiSelectComboBox>(widget)](const QStringList& items) {
                if (!target)
                    return;
                QStringList previousSelected;
                if (const auto* model = target->model()) {
                    for (int row : target->selectedIndexes()) {
                        const QModelIndex index = model->index(row, 0);
                        if (index.isValid())
                            previousSelected.append(index.data(Qt::DisplayRole).toString());
                    }
                }
                target->setStrings(items);
                QList<int> selected;
                for (int row = 0; row < items.size(); ++row) {
                    if (previousSelected.contains(items.at(row)))
                        selected.append(row);
                }
                if (selected.isEmpty() && !items.isEmpty()) {
                    selected.append(0);
                    if (items.size() > 1)
                        selected.append(1);
                }
                target->setSelectedIndexes(selected);
            });
}

void ComboBoxStyleProperties::addCompositePreviewItems(StylePropertyBuilder& builder) {
    auto* widget = qobject_cast<animatedwidgets::CompositeComboBox*>(builder.object());
    if (!widget || !widget->editor())
        return;

    P::previewStringList(
            builder, QStringLiteral("Content"), QStringLiteral("previewItems"), QStringLiteral("Items"),
            QStringLiteral("Preview items shown in the dropdown list (one per line). Not exported to generated code."), StylePreviewData::choices(),
            [target = QPointer<animatedwidgets::ComboBox>(widget->editor())](const QStringList& items) {
                if (!target)
                    return;
                const QString current = target->currentText();
                target->hidePopup();
                target->clear();
                target->addItems(items);
                if (!items.isEmpty()) {
                    const int index = items.indexOf(current);
                    target->setCurrentIndex(index >= 0 ? index : 0);
                }
            });
}

StylePropertyGroup ComboBoxStyleProperties::interaction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Combo box");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("hasError"), QStringLiteral("Error state"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::editing() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Editing");
    group.properties = {
        P::field(QStringLiteral("editable"), QStringLiteral("Editable")),
        P::when(P::field(QStringLiteral("popupOnEdit"), QStringLiteral("Open popup on editing")), QStringLiteral("editable"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::arrow() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Arrow");
    group.properties = {
        P::field(QStringLiteral("arrowVisible"), QStringLiteral("Visible")),
        P::when(P::icon(QStringLiteral("arrowIcon"), QStringLiteral("Icon")), QStringLiteral("arrowVisible")),
        P::when(P::field(QStringLiteral("arrowIconSize"), QStringLiteral("Icon size")), QStringLiteral("arrowVisible")),
        P::when(P::field(QStringLiteral("arrowRightMargin"), QStringLiteral("Right margin")), QStringLiteral("arrowVisible")),
        P::when(P::field(QStringLiteral("arrowIconHint"), QStringLiteral("Tint arrow icon")), QStringLiteral("arrowVisible"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::popup() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Popup");
    group.properties = {
        P::field(QStringLiteral("fitPopupItems"), QStringLiteral("Fit popup items")),
        P::field(QStringLiteral("popupWidth"), QStringLiteral("Width (0 = automatic)")),
        P::field(QStringLiteral("maxVisibleItems"), QStringLiteral("Maximum visible items")),
        P::horizontalAlignment(QStringLiteral("popupAlign"), QStringLiteral("Alignment")),
        P::field(QStringLiteral("itemIconHint"), QStringLiteral("Tint item icons")),
        P::field(QStringLiteral("popupScrollBarStyleSheet"), QStringLiteral("Scrollbar stylesheet"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::search() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Search");
    group.properties = {
        P::field(QStringLiteral("emptyText"), QStringLiteral("Empty text")),
        P::field(QStringLiteral("highlightEnabled"), QStringLiteral("Highlight matches")),
        P::when(P::field(QStringLiteral("highlightColor"), QStringLiteral("Highlight color")), QStringLiteral("highlightEnabled")),
        P::when(P::field(QStringLiteral("highlightBold"), QStringLiteral("Highlight bold")), QStringLiteral("highlightEnabled"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::creation() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Creation");
    group.properties = {
        P::field(QStringLiteral("creationEnabled"), QStringLiteral("Allow creation")),
        P::when(P::field(QStringLiteral("createText"), QStringLiteral("Action text")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("minimumCreateLength"), QStringLiteral("Minimum length")), QStringLiteral("creationEnabled")),
        P::when(P::enumeration(QStringLiteral("creationCaseSensitivity"), QStringLiteral("Case sensitivity"), QStringLiteral("Qt")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonContentNormal"), QStringLiteral("Button text")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonContentHover"), QStringLiteral("Button hover text")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonContentPressed"), QStringLiteral("Button pressed text")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonBackgroundHover"), QStringLiteral("Button hover background")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonBackgroundPressed"), QStringLiteral("Button pressed background")), QStringLiteral("creationEnabled")),
        P::when(P::field(QStringLiteral("createButtonCornerRadius"), QStringLiteral("Button corner radius")), QStringLiteral("creationEnabled"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::hierarchy() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Hierarchy");
    group.properties = {
        P::field(QStringLiteral("leafOnly"), QStringLiteral("Leaf selection only")),
        P::field(QStringLiteral("showFullPath"), QStringLiteral("Show full path")),
        P::when(P::field(QStringLiteral("pathSeparator"), QStringLiteral("Path separator")), QStringLiteral("showFullPath"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::treeSearch() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Search");
    group.properties = {
        P::field(QStringLiteral("searchable"), QStringLiteral("Searchable")),
        P::when(P::field(QStringLiteral("searchPlaceholderText"), QStringLiteral("Placeholder")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchSpacing"), QStringLiteral("Spacing")), QStringLiteral("searchable")),
        P::field(QStringLiteral("emptyText"), QStringLiteral("Empty text")),
        P::when(P::field(QStringLiteral("highlightEnabled"), QStringLiteral("Highlight matches")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("highlightColor"), QStringLiteral("Highlight color")), QStringLiteral("highlightEnabled")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("highlightBold"), QStringLiteral("Highlight bold")), QStringLiteral("highlightEnabled")), QStringLiteral("searchable"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::treeSearchInput() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Search input");
    group.properties = {
        P::when(P::field(QStringLiteral("searchBackgroundNormal"), QStringLiteral("Background normal")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchBackgroundHover"), QStringLiteral("Background hover")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchBackgroundFocus"), QStringLiteral("Background focus")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchBorderVisible"), QStringLiteral("Border visible")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("searchBorderNormal"), QStringLiteral("Border normal")), QStringLiteral("searchBorderVisible")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("searchBorderHover"), QStringLiteral("Border hover")), QStringLiteral("searchBorderVisible")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("searchBorderFocus"), QStringLiteral("Border focus")), QStringLiteral("searchBorderVisible")), QStringLiteral("searchable")),
        P::when(P::when(P::field(QStringLiteral("searchBorderWidth"), QStringLiteral("Border width")), QStringLiteral("searchBorderVisible")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchCornerRadius"), QStringLiteral("Corner radius")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchTextColor"), QStringLiteral("Text color")), QStringLiteral("searchable")),
        P::when(P::field(QStringLiteral("searchIconColor"), QStringLiteral("Icon color")), QStringLiteral("searchable"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::cascader() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Columns");
    group.properties = {
        P::field(QStringLiteral("columnWidth"), QStringLiteral("Column width"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::multiContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Selection");
    group.properties = {
        P::field(QStringLiteral("placeholderText"), QStringLiteral("Placeholder")),
        P::field(QStringLiteral("searchable"), QStringLiteral("Searchable")),
        P::field(QStringLiteral("tagSpacing"), QStringLiteral("Tag spacing"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::multiClearButton() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Clear button");
    group.properties = {
        P::field(QStringLiteral("clearButtonVisible"), QStringLiteral("Visible")),
        P::when(P::icon(QStringLiteral("clearIcon"), QStringLiteral("Icon"), QStringLiteral(":/animatedwidgets/inputs/clear.svg")),
                QStringLiteral("clearButtonVisible")),
        P::when(P::field(QStringLiteral("clearIconSize"), QStringLiteral("Icon size")), QStringLiteral("clearButtonVisible")),
        P::when(P::field(QStringLiteral("clearButtonSize"), QStringLiteral("Button size")), QStringLiteral("clearButtonVisible")),
        P::when(P::field(QStringLiteral("clearIconHint"), QStringLiteral("Tint clear icon")), QStringLiteral("clearButtonVisible"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::multiClearButtonColors() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Clear button colors");
    group.properties = {
        P::when(P::when(P::field(QStringLiteral("clearButtonNormalColor"), QStringLiteral("Normal")), QStringLiteral("clearIconHint")),
                QStringLiteral("clearButtonVisible")),
        P::when(P::when(P::field(QStringLiteral("clearButtonHoverColor"), QStringLiteral("Hover")), QStringLiteral("clearIconHint")),
                QStringLiteral("clearButtonVisible")),
        P::when(P::when(P::field(QStringLiteral("clearButtonPressedColor"), QStringLiteral("Pressed")), QStringLiteral("clearIconHint")),
                QStringLiteral("clearButtonVisible")),
        P::when(P::field(QStringLiteral("clearButtonBackgroundHover"), QStringLiteral("Background Hover")), QStringLiteral("clearButtonVisible")),
        P::when(P::field(QStringLiteral("clearButtonBackgroundPressed"), QStringLiteral("Background Pressed")), QStringLiteral("clearButtonVisible"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::multiArrow() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Arrow");
    group.properties = {
        P::field(QStringLiteral("arrowVisible"), QStringLiteral("Visible")),
        P::when(P::icon(QStringLiteral("arrowIcon"), QStringLiteral("Icon")), QStringLiteral("arrowVisible")),
        P::when(P::field(QStringLiteral("arrowIconSize"), QStringLiteral("Icon size")), QStringLiteral("arrowVisible")),
        P::when(P::field(QStringLiteral("arrowIconHint"), QStringLiteral("Tint arrow icon")), QStringLiteral("arrowVisible"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::tags() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Tags");
    group.properties = {
        P::surfaceFill(QStringLiteral("tagBackground"), QStringLiteral("Background")),
        P::field(QStringLiteral("tagBorder"), QStringLiteral("Border")),
        P::field(QStringLiteral("tagContent"), QStringLiteral("Content")),
        P::field(QStringLiteral("tagCornerRadius"), QStringLiteral("Corner radius")),
        P::field(QStringLiteral("tagBorderWidth"), QStringLiteral("Border width")),
        P::field(QStringLiteral("tagContentPadding"), QStringLiteral("Content padding")),
        P::field(QStringLiteral("tagIconSize"), QStringLiteral("Icon size")),
        P::field(QStringLiteral("tagIconHint"), QStringLiteral("Tint tag icons")),
        P::field(QStringLiteral("tagIconSpacing"), QStringLiteral("Icon spacing"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::tagCloseButton() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Tag close button");
    group.properties = {
        P::field(QStringLiteral("tagCloseButtonVisible"), QStringLiteral("Visible")),
        P::when(P::icon(QStringLiteral("tagCloseIcon"), QStringLiteral("Icon")), QStringLiteral("tagCloseButtonVisible")),
        P::when(P::field(QStringLiteral("tagCloseIconSize"), QStringLiteral("Icon size")), QStringLiteral("tagCloseButtonVisible")),
        P::when(P::field(QStringLiteral("tagCloseButtonSize"), QStringLiteral("Button size")), QStringLiteral("tagCloseButtonVisible"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::multiPopup() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Popup");
    group.properties = {
        P::field(QStringLiteral("fitPopupItems"), QStringLiteral("Fit popup items")),
        P::field(QStringLiteral("popupWidth"), QStringLiteral("Width (0 = automatic)")),
        P::field(QStringLiteral("maxVisibleItems"), QStringLiteral("Maximum visible items")),
        P::field(QStringLiteral("emptyText"), QStringLiteral("Empty text")),
        P::field(QStringLiteral("popupIconHint"), QStringLiteral("Tint popup icons")),
        P::field(QStringLiteral("popupScrollBarStyleSheet"), QStringLiteral("Scrollbar stylesheet"))
    };
    return group;
}

StylePropertyGroup ComboBoxStyleProperties::compositeContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("arrowVisible"), QStringLiteral("Arrow visible"))
    };
    return group;
}
