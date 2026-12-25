#include "inputstyleproperties.h"

#include "../utils/popupstylebindings.h"
#include "../utils/scrollbarstylebindings.h"
#include "../utils/stylepluginproperties.h"
#include "../utils/stylepreviewdata.h"
#include "../utils/stylewidgetbindings.h"
#include "animatedwidgets/inputs/compositedoublespinbox.h"
#include "animatedwidgets/inputs/compositelineedit.h"
#include "animatedwidgets/inputs/compositeplaintextedit.h"
#include "animatedwidgets/inputs/compositespinbox.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/inputs/textedit.h"

#include <QPointer>

#include <memory>

using animatedwidgets::styleeditor::StylePropertyBuilder;
using animatedwidgets::styleeditor::StylePropertyGroup;
using P = StylePluginProperties;

void InputStyleProperties::lineEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        lineContent(),
        P::textColors()
    });
    StyleWidgetBindings::effects<animatedwidgets::LineEdit>(builder);
}

void InputStyleProperties::iconLineEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        lineContent(),
        P::textColors(),
        iconLayout(),
        P::iconButtonColors(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon colors"), QStringLiteral("leadingIconHint")),
        P::iconButtonColors(QStringLiteral("trailingIcon"), QStringLiteral("Trailing icon colors"), QStringLiteral("trailingIconHint"))
    });
    StyleWidgetBindings::effects<animatedwidgets::LineEdit>(builder);
}

void InputStyleProperties::passwordLineEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        lineContent(),
        P::textColors(),
        password(),
        passwordIconLayout(),
        P::iconButtonColors(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon colors"), QStringLiteral("leadingIconHint")),
        P::iconButtonColors(QStringLiteral("trailingIcon"), QStringLiteral("Trailing icon colors"), QStringLiteral("trailingIconHint"))
    });
    StyleWidgetBindings::effects<animatedwidgets::LineEdit>(builder);
}

void InputStyleProperties::searchLineEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        lineContent(),
        P::textColors(),
        iconLayout(),
        P::iconButtonColors(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon colors"), QStringLiteral("leadingIconHint")),
        P::iconButtonColors(QStringLiteral("trailingIcon"), QStringLiteral("Trailing icon colors"), QStringLiteral("trailingIconHint")),
        search(),
        suggestionPopup()
    });
    StyleWidgetBindings::effects<animatedwidgets::LineEdit>(builder);

    PopupStyleBindings::add<animatedwidgets::SearchLineEdit>(builder);
    ScrollBarStyleBindings::addPopup<animatedwidgets::SearchLineEdit>(builder);

    if (auto* search = qobject_cast<animatedwidgets::SearchLineEdit*>(builder.object())) {
        const QStringList defaultSuggestions = StylePreviewData::choices();
        auto candidates = std::make_shared<QStringList>(defaultSuggestions);
        const auto refreshSuggestions = [target = QPointer<animatedwidgets::SearchLineEdit>(search), candidates](const QString& query) {
            if (!target)
                return;
            const QString needle = query.trimmed();
            if (needle.isEmpty()) {
                target->clearSuggestions();
                return;
            }
            QStringList matched;
            for (const QString& item : *candidates) {
                if (item.contains(needle, Qt::CaseInsensitive))
                    matched.append(item);
            }
            target->setSuggestions(matched);
        };
        QObject::connect(search, &QLineEdit::textEdited, search, refreshSuggestions);

        P::previewStringList(
                builder, QStringLiteral("Content"), QStringLiteral("previewSuggestions"), QStringLiteral("Suggestions"),
                QStringLiteral("Preview suggestions shown when typing in the search field (one per line). Not exported to generated code."),
                defaultSuggestions, [target = QPointer<animatedwidgets::SearchLineEdit>(search), candidates, refreshSuggestions](const QStringList& items) {
                    *candidates = items;
                    if (!target)
                        return;
                    if (target->hasFocus() && !target->text().trimmed().isEmpty())
                        refreshSuggestions(target->text());
                    else
                        target->clearSuggestions();
                });
    }
}

void InputStyleProperties::plainTextEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        multilineContent(),
        P::textColors()
    });
    StyleWidgetBindings::effects<animatedwidgets::PlainTextEdit>(builder);

    ScrollBarStyleBindings::add<animatedwidgets::PlainTextEdit>(builder);
}

void InputStyleProperties::textEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        richTextContent(),
        richTextColors()
    });
    StyleWidgetBindings::effects<animatedwidgets::TextEdit>(builder);

    ScrollBarStyleBindings::add<animatedwidgets::TextEdit>(builder);
}

void InputStyleProperties::textBrowser(StylePropertyBuilder& builder) {
    builder.addGroups({
        browserInteraction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        multilineContent(),
        richTextColors()
    });
    StyleWidgetBindings::effects<animatedwidgets::TextBrowser>(builder);

    ScrollBarStyleBindings::add<animatedwidgets::TextBrowser>(builder);
}

void InputStyleProperties::spinBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        numberContent(),
        P::textColors(),
        stepButtons(),
        P::iconButtonColors(QStringLiteral("stepButton"), QStringLiteral("Step button colors"))
    });
    StyleWidgetBindings::effects<animatedwidgets::SpinBox>(builder);
}

void InputStyleProperties::doubleSpinBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        numberContent(),
        P::textColors(),
        stepButtons(),
        P::iconButtonColors(QStringLiteral("stepButton"), QStringLiteral("Step button colors")),
        decimals()
    });
    StyleWidgetBindings::effects<animatedwidgets::DoubleSpinBox>(builder);
}

void InputStyleProperties::compositeLineEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        P::compositeLayout(),
        compositeLineContent()
    });
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);

    auto* widget = qobject_cast<CompositeLineEdit*>(builder.object());
    auto* defaults = qobject_cast<CompositeLineEdit*>(builder.defaults());
    if (widget && defaults) {
        P::editorProperties(builder, widget->editor(), defaults->editor(),
                            {iconLayout(), P::textColors(),
                             P::iconButtonColors(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon colors"), QStringLiteral("leadingIconHint")),
                             P::iconButtonColors(QStringLiteral("trailingIcon"), QStringLiteral("Trailing icon colors"), QStringLiteral("trailingIconHint"))});
    }
}

void InputStyleProperties::compositePlainTextEdit(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        P::compositeLayout(),
        multilineContent(),
        P::textColors()
    });
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);

    ScrollBarStyleBindings::add<animatedwidgets::CompositePlainTextEdit>(builder);
}

void InputStyleProperties::compositeSpinBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        P::compositeLayout(),
        compositeNumberContent()
    });
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);

    auto* widget = qobject_cast<CompositeSpinBox*>(builder.object());
    auto* defaults = qobject_cast<CompositeSpinBox*>(builder.defaults());
    if (widget && defaults) {
        P::editorProperties(builder, widget->editor(), defaults->editor(),
                            {stepButtons(), P::textColors(), P::iconButtonColors(QStringLiteral("stepButton"), QStringLiteral("Step button colors"))});
    }
}

void InputStyleProperties::compositeDoubleSpinBox(StylePropertyBuilder& builder) {
    builder.addGroups({
        interaction(),
        P::inputBackground(),
        P::inputBorder(),
        P::inputShape(),
        P::animation(),
        P::compositeLayout(),
        compositeNumberContent(),
        decimals()
    });
    StyleWidgetBindings::effects<animatedwidgets::CompositeInputBase>(builder);

    auto* widget = qobject_cast<CompositeDoubleSpinBox*>(builder.object());
    auto* defaults = qobject_cast<CompositeDoubleSpinBox*>(builder.defaults());
    if (widget && defaults) {
        P::editorProperties(builder, widget->editor(), defaults->editor(),
                            {stepButtons(), P::textColors(), P::iconButtonColors(QStringLiteral("stepButton"), QStringLiteral("Step button colors"))});
    }
}

StylePropertyGroup InputStyleProperties::interaction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Input");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("readOnly"), QStringLiteral("Read only")),
        P::field(QStringLiteral("hasError"), QStringLiteral("Error state"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::browserInteraction() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Browser");
    group.properties = {
        P::field(QStringLiteral("enabled"), QStringLiteral("Enabled")),
        P::field(QStringLiteral("hasError"), QStringLiteral("Error state")),
        P::field(QStringLiteral("openLinks"), QStringLiteral("Open links")),
        P::field(QStringLiteral("openExternalLinks"), QStringLiteral("Open external links"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::lineContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("text"), QStringLiteral("Text")),
        P::field(QStringLiteral("placeholderText"), QStringLiteral("Placeholder")),
        P::field(QStringLiteral("maxLength"), QStringLiteral("Maximum length")),
        P::field(QStringLiteral("clearButtonEnabled"), QStringLiteral("Clear button")),
        P::alignment(QStringLiteral("alignment"), QStringLiteral("Alignment"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::compositeLineContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("text"), QStringLiteral("Text")),
        P::field(QStringLiteral("placeholderText"), QStringLiteral("Placeholder"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::multilineContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Content");
    group.properties = {
        P::field(QStringLiteral("plainText"), QStringLiteral("Text")),
        P::field(QStringLiteral("placeholderText"), QStringLiteral("Placeholder"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::richTextContent() {
    auto group = multilineContent();
    group.properties.append(P::field(QStringLiteral("acceptRichText"), QStringLiteral("Accept rich text")));
    return group;
}

StylePropertyGroup InputStyleProperties::richTextColors() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Text colors");
    group.properties = {
        P::field(QStringLiteral("defaultTextColor"), QStringLiteral("Normal")),
        P::field(QStringLiteral("disabledTextColor"), QStringLiteral("Disabled"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::numberContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Number");
    group.properties = {
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("singleStep"), QStringLiteral("Single step")),
        P::field(QStringLiteral("value"), QStringLiteral("Value")),
        P::field(QStringLiteral("prefix"), QStringLiteral("Prefix")),
        P::field(QStringLiteral("suffix"), QStringLiteral("Suffix")),
        P::field(QStringLiteral("wrapping"), QStringLiteral("Wrapping")),
        P::alignment(QStringLiteral("alignment"), QStringLiteral("Alignment"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::compositeNumberContent() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Number");
    group.properties = {
        P::field(QStringLiteral("minimum"), QStringLiteral("Minimum")),
        P::field(QStringLiteral("maximum"), QStringLiteral("Maximum")),
        P::field(QStringLiteral("singleStep"), QStringLiteral("Single step")),
        P::field(QStringLiteral("value"), QStringLiteral("Value")),
        P::field(QStringLiteral("prefix"), QStringLiteral("Prefix")),
        P::field(QStringLiteral("suffix"), QStringLiteral("Suffix")),
        P::field(QStringLiteral("stepButtonsVisible"), QStringLiteral("Step buttons visible"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::decimals() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Number");
    group.properties = {
        P::field(QStringLiteral("decimals"), QStringLiteral("Decimals"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::iconLayout() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Icons");
    group.properties = {
        P::icon(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon")),
        P::field(QStringLiteral("leadingIconVisible"), QStringLiteral("Leading visible")),
        P::field(QStringLiteral("leadingIconSize"), QStringLiteral("Leading size")),
        P::field(QStringLiteral("leadingIconHint"), QStringLiteral("Tint leading icon")),
        P::when(P::field(QStringLiteral("leadingIconRotation"), QStringLiteral("Leading rotation (°)")), QStringLiteral("leadingIconVisible")),
        P::when(P::field(QStringLiteral("leadingIconRotating"), QStringLiteral("Rotate leading icon")), QStringLiteral("leadingIconVisible")),
        P::when(P::field(QStringLiteral("leadingIconRotationSpeed"), QStringLiteral("Leading Rotation speed (rev/s)")), QStringLiteral("leadingIconRotating")),
        P::icon(QStringLiteral("trailingIcon"), QStringLiteral("Trailing icon")),
        P::field(QStringLiteral("trailingIconVisible"), QStringLiteral("Trailing visible")),
        P::field(QStringLiteral("trailingIconSize"), QStringLiteral("Trailing size")),
        P::field(QStringLiteral("trailingIconHint"), QStringLiteral("Tint trailing icon")),
        P::when(P::field(QStringLiteral("trailingIconRotation"), QStringLiteral("Trailing rotation (°)")), QStringLiteral("trailingIconVisible")),
        P::when(P::field(QStringLiteral("trailingIconRotating"), QStringLiteral("Rotate trailing icon")), QStringLiteral("trailingIconVisible")),
        P::when(P::field(QStringLiteral("trailingIconRotationSpeed"), QStringLiteral("Trailing Rotation speed (rev/s)")), QStringLiteral("trailingIconRotating")),
        P::field(QStringLiteral("iconSpacing"), QStringLiteral("Icon spacing"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::passwordIconLayout() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Icons");
    group.properties = {
        P::icon(QStringLiteral("leadingIcon"), QStringLiteral("Leading icon")),
        P::field(QStringLiteral("leadingIconVisible"), QStringLiteral("Leading visible")),
        P::field(QStringLiteral("leadingIconSize"), QStringLiteral("Leading size")),
        P::field(QStringLiteral("leadingIconHint"), QStringLiteral("Tint leading icon")),
        P::when(P::field(QStringLiteral("leadingIconRotation"), QStringLiteral("Leading rotation (°)")), QStringLiteral("leadingIconVisible")),
        P::when(P::field(QStringLiteral("leadingIconRotating"), QStringLiteral("Rotate leading icon")), QStringLiteral("leadingIconVisible")),
        P::when(P::field(QStringLiteral("leadingIconRotationSpeed"), QStringLiteral("Leading Rotation speed (rev/s)")), QStringLiteral("leadingIconRotating")),
        P::field(QStringLiteral("trailingIconVisible"), QStringLiteral("Password toggle visible")),
        P::field(QStringLiteral("trailingIconSize"), QStringLiteral("Password toggle size")),
        P::field(QStringLiteral("trailingIconHint"), QStringLiteral("Tint password toggle icon")),
        P::when(P::field(QStringLiteral("trailingIconRotation"), QStringLiteral("Toggle rotation (°)")), QStringLiteral("trailingIconVisible")),
        P::when(P::field(QStringLiteral("trailingIconRotating"), QStringLiteral("Rotate trailing icon")), QStringLiteral("trailingIconVisible")),
        P::when(P::field(QStringLiteral("trailingIconRotationSpeed"), QStringLiteral("Trailing Rotation speed (rev/s)")), QStringLiteral("trailingIconRotating")),
        P::field(QStringLiteral("iconSpacing"), QStringLiteral("Icon spacing"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::search() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Search");
    group.properties = {
        P::field(QStringLiteral("highlightEnabled"), QStringLiteral("Highlight matches")),
        P::when(P::field(QStringLiteral("highlightColor"), QStringLiteral("Highlight color")), QStringLiteral("highlightEnabled")),
        P::when(P::field(QStringLiteral("highlightBold"), QStringLiteral("Highlight bold")), QStringLiteral("highlightEnabled"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::suggestionPopup() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Popup");
    group.properties = {
        P::field(QStringLiteral("popupWidth"), QStringLiteral("Width (0 = automatic)")),
        P::field(QStringLiteral("maximumVisibleItems"), QStringLiteral("Maximum visible items")),
        P::horizontalAlignment(QStringLiteral("popupAlign"), QStringLiteral("Alignment")),
        P::field(QStringLiteral("popupScrollBarStyleSheet"), QStringLiteral("Scrollbar stylesheet"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::password() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Password");
    group.properties = {
        P::field(QStringLiteral("passwordVisible"), QStringLiteral("Visible")),
        P::icon(QStringLiteral("showPasswordIcon"), QStringLiteral("Show icon"), QStringLiteral(":/animatedwidgets/inputs/eyeopen.svg")),
        P::icon(QStringLiteral("hidePasswordIcon"), QStringLiteral("Hide icon"), QStringLiteral(":/animatedwidgets/inputs/eyeclosed.svg")),
        P::field(QStringLiteral("autoHideEnabled"), QStringLiteral("Auto hide")),
        P::when(P::field(QStringLiteral("autoHideDuration"), QStringLiteral("Auto hide delay (ms)")), QStringLiteral("autoHideEnabled"))
    };
    return group;
}

StylePropertyGroup InputStyleProperties::stepButtons() {
    StylePropertyGroup group;
    group.name = QStringLiteral("Step buttons");
    group.properties = {
        P::field(QStringLiteral("stepButtonsVisible"), QStringLiteral("Visible")),
        P::when(P::field(QStringLiteral("stepButtonSize"), QStringLiteral("Button size")), QStringLiteral("stepButtonsVisible")),
        P::when(P::field(QStringLiteral("stepButtonSpacing"), QStringLiteral("Spacing")), QStringLiteral("stepButtonsVisible")),
        P::when(P::field(QStringLiteral("stepButtonRightMargin"), QStringLiteral("Right margin")), QStringLiteral("stepButtonsVisible")),
        P::when(P::field(QStringLiteral("stepIconSize"), QStringLiteral("Icon size")), QStringLiteral("stepButtonsVisible")),
        P::when(P::icon(QStringLiteral("stepUpIcon"), QStringLiteral("Up icon"), QStringLiteral(":/animatedwidgets/inputs/stepup.svg")), QStringLiteral("stepButtonsVisible")),
        P::when(P::icon(QStringLiteral("stepDownIcon"), QStringLiteral("Down icon"), QStringLiteral(":/animatedwidgets/inputs/stepdown.svg")), QStringLiteral("stepButtonsVisible")),
        P::field(QStringLiteral("iconHint"), QStringLiteral("Tint icons"))
    };
    return group;
}
