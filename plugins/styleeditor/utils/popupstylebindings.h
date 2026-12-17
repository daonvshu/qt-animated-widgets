#pragma once

#include "styleobjectproperties.h"

#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"

class PopupStyleBindings {
public:
    template <typename Widget>
    static void add(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        addBody<Widget>(builder);
        addList<Widget>(builder);
    }

private:
    template <typename Widget>
    static void addBody(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using animatedwidgets::DefaultPopupMenuStyle;
        const QString group = QStringLiteral("Popup body");
        const QString prefix = QStringLiteral("popupStyle.");
        const auto getter = [](Widget* widget) { return widget->popupStyle(); };
        const auto setter = [](Widget* widget, const DefaultPopupMenuStyle& style) { widget->setPopupStyle(style); };
        const QString getterCode = QStringLiteral("widget->popupStyle()");
        const QString setterCode = QStringLiteral("setPopupStyle(style)");

        const QString popupSelector = QStringLiteral("animatedwidgets--PopupMenu");
        const auto field = [&](const char* key, const char* label, auto member, const char* qssProperty) {
            StyleObjectProperties::add<Widget>(builder, group, prefix + QString::fromLatin1(key), QString::fromLatin1(label),
                                               member, getter, setter, getterCode, setterCode,
                                               popupSelector, QString::fromLatin1(qssProperty));
        };
        StyleObjectProperties::surfaceFill<Widget, DefaultPopupMenuStyle>(
                builder, group, prefix + QStringLiteral("popupBackground"), QStringLiteral("Background"), getter, setter,
                [](const DefaultPopupMenuStyle& style) { return style.popupBackgroundCss(); },
                [](DefaultPopupMenuStyle& style, const QString& css) { style.setPopupBackgroundCss(css); },
                getterCode, setterCode, QStringLiteral("style.setPopupBackgroundCss(%1);"),
                popupSelector, QStringLiteral("popupBackground"));
        field("popupBorder", "Border", &DefaultPopupMenuStyle::popupBorder, "popupBorder");
        field("shadowColor", "Shadow color", &DefaultPopupMenuStyle::shadowColor, "popupShadowColor");
        field("popupBorderWidth", "Border width", &DefaultPopupMenuStyle::popupBorderWidth, "popupBorderWidth");
        field("popupCornerRadius", "Corner radius", &DefaultPopupMenuStyle::popupCornerRadius, "popupCornerRadius");
        field("shadowRadius", "Shadow radius", &DefaultPopupMenuStyle::shadowRadius, "popupShadowRadius");
        field("shadowVisible", "Shadow visible", &DefaultPopupMenuStyle::shadowVisible, "popupShadowVisible");
        field("borderVisible", "Border visible", &DefaultPopupMenuStyle::borderVisible, "popupBorderVisible");

        builder.enabledWhen(prefix + QStringLiteral("popupBorder"), prefix + QStringLiteral("borderVisible"));
        builder.enabledWhen(prefix + QStringLiteral("popupBorderWidth"), prefix + QStringLiteral("borderVisible"));
        builder.enabledWhen(prefix + QStringLiteral("shadowColor"), prefix + QStringLiteral("shadowVisible"));
        builder.enabledWhen(prefix + QStringLiteral("shadowRadius"), prefix + QStringLiteral("shadowVisible"));
    }

    template <typename Widget>
    static void addList(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using animatedwidgets::DefaultPopupMenuListStyle;
        const QString group = QStringLiteral("Popup items");
        const QString prefix = QStringLiteral("popupListStyle.");
        const auto getter = [](Widget* widget) { return widget->popupListStyle(); };
        const auto setter = [](Widget* widget, const DefaultPopupMenuListStyle& style) { widget->setPopupListStyle(style); };
        const QString getterCode = QStringLiteral("widget->popupListStyle()");
        const QString setterCode = QStringLiteral("setPopupListStyle(style)");

        const QString popupSelector = QStringLiteral("animatedwidgets--PopupMenu");
        const auto field = [&](const char* key, const char* label, auto member, const char* qssProperty = nullptr) {
            StyleObjectProperties::add<Widget>(builder, group, prefix + QString::fromLatin1(key), QString::fromLatin1(label),
                                               member, getter, setter, getterCode, setterCode,
                                               qssProperty ? popupSelector : QString(),
                                               qssProperty ? QString::fromLatin1(qssProperty) : QString());
        };
        field("background", "List background", &DefaultPopupMenuListStyle::background, "listBackground");
        field("itemBackground", "Item background", &DefaultPopupMenuListStyle::itemBackground, "itemBackground");
        field("itemHoverBackground", "Item hover", &DefaultPopupMenuListStyle::itemHoverBackground, "itemHoverBackground");
        field("itemSelectedBackground", "Item selected", &DefaultPopupMenuListStyle::itemSelectedBackground, "itemSelectedBackground");
        field("itemText", "Item text", &DefaultPopupMenuListStyle::itemText, "itemText");
        field("itemHoverText", "Item hover text", &DefaultPopupMenuListStyle::itemHoverText, "itemHoverText");
        field("itemSelectedText", "Item selected text", &DefaultPopupMenuListStyle::itemSelectedText, "itemSelectedText");
        field("itemDisabledText", "Item disabled text", &DefaultPopupMenuListStyle::itemDisabledText, "itemDisabledText");
        field("itemSelectedBold", "Bold selected item", &DefaultPopupMenuListStyle::itemSelectedBold, "itemSelectedBold");
        field("separator", "Separator", &DefaultPopupMenuListStyle::separator, "separatorColor");
        field("groupTitleText", "Group title text", &DefaultPopupMenuListStyle::groupTitleText, "groupTitleText");
        field("groupTitleHeight", "Group title height", &DefaultPopupMenuListStyle::groupTitleHeight);
        field("checkedIcon", "Checked icon", &DefaultPopupMenuListStyle::checkedIcon);
        field("uncheckedIcon", "Unchecked icon", &DefaultPopupMenuListStyle::uncheckedIcon);
        field("checkedIconSize", "Checked icon size", &DefaultPopupMenuListStyle::checkedIconSize);
        field("itemHeight", "Item height", &DefaultPopupMenuListStyle::itemHeight);
        field("itemSpacing", "Item spacing", &DefaultPopupMenuListStyle::itemSpacing);
        field("itemCornerRadius", "Item corner radius", &DefaultPopupMenuListStyle::itemCornerRadius);
        field("cornerRadius", "List corner radius", &DefaultPopupMenuListStyle::cornerRadius);
        field("contentPadding", "Content padding", &DefaultPopupMenuListStyle::contentPadding);
        field("itemIconSize", "Item icon size", &DefaultPopupMenuListStyle::itemIconSize);
        field("itemIconSpacing", "Item icon spacing", &DefaultPopupMenuListStyle::itemIconSpacing);
        field("iconSpacing", "Check icon spacing", &DefaultPopupMenuListStyle::iconSpacing);
        field("checkedIconVisible", "Checked icon visible", &DefaultPopupMenuListStyle::checkedIconVisible);
        field("separatorVisible", "Separator visible", &DefaultPopupMenuListStyle::separatorVisible);

        const QList<animatedwidgets::styleeditor::StyleEnumOption> alignments = {
            {QStringLiteral("Left"), Qt::AlignLeft, QStringLiteral("Qt::AlignLeft")},
            {QStringLiteral("Right"), Qt::AlignRight, QStringLiteral("Qt::AlignRight")}
        };
        StyleObjectProperties::choice<Widget>(builder, group, prefix + QStringLiteral("checkedIconAlignment"),
                                              QStringLiteral("Check icon alignment"),
                                              &DefaultPopupMenuListStyle::checkedIconAlignment,
                                              getter, setter, alignments, getterCode, setterCode);

        builder.enabledWhen(prefix + QStringLiteral("checkedIcon"), prefix + QStringLiteral("checkedIconVisible"));
        builder.enabledWhen(prefix + QStringLiteral("uncheckedIcon"), prefix + QStringLiteral("checkedIconVisible"));
        builder.enabledWhen(prefix + QStringLiteral("checkedIconSize"), prefix + QStringLiteral("checkedIconVisible"));
        builder.enabledWhen(prefix + QStringLiteral("checkedIconAlignment"), prefix + QStringLiteral("checkedIconVisible"));
        builder.enabledWhen(prefix + QStringLiteral("separator"), prefix + QStringLiteral("separatorVisible"));

        StyleObjectProperties::margins<Widget, DefaultPopupMenuListStyle>(builder, QStringLiteral("Popup margins"),
                                                                          prefix + QStringLiteral("viewMargins"),
                                                                          &DefaultPopupMenuListStyle::viewMargins,
                                                                          getter, setter, getterCode, setterCode);
        StyleObjectProperties::font<Widget, DefaultPopupMenuListStyle>(builder, QStringLiteral("Popup item font"),
                                                                       prefix + QStringLiteral("itemFont"),
                                                                       &DefaultPopupMenuListStyle::itemFont,
                                                                       getter, setter, getterCode, setterCode);
        StyleObjectProperties::font<Widget, DefaultPopupMenuListStyle>(builder, QStringLiteral("Popup group title font"),
                                                                       prefix + QStringLiteral("groupTitleFont"),
                                                                       &DefaultPopupMenuListStyle::groupTitleFont,
                                                                       getter, setter, getterCode, setterCode);
    }
};
