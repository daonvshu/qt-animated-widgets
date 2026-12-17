#pragma once

#include "styleobjectproperties.h"

#include "animatedwidgets/scrollbars/scrollbarstyle.h"

class ScrollBarStyleBindings {
public:
    template <typename Widget>
    static void add(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& styleSheetSelector = {}) {
        add<Widget>(builder, QStringLiteral("Scrollbar"), QStringLiteral("scrollBar"),
                    &Widget::scrollBarStyle, &Widget::setScrollBarStyle, styleSheetSelector);
    }

    template <typename Widget>
    static void addPopup(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        add<Widget>(builder, QStringLiteral("Popup scrollbar"), QStringLiteral("popupScrollBar"),
                    &Widget::popupScrollBarStyle, &Widget::setPopupScrollBarStyle, QStringLiteral("animatedwidgets--PopupMenu"));
    }

private:
    template <typename Widget, typename Getter, typename Setter>
    static void add(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& name,
                    Getter getter, Setter setter, const QString& styleSheetSelector) {
        using animatedwidgets::ScrollBarStyle;
        QString setterName = name;
        setterName[0] = setterName.at(0).toUpper();
        const QString getterCode = QStringLiteral("widget->%1Style()").arg(name);
        const QString setterCode = QStringLiteral("set%1Style(style)").arg(setterName);
        const QString prefix = name + QLatin1Char('.');

        const auto field = [&](const char* key, const char* label, auto member) {
            QString qssProperty;
            if (!styleSheetSelector.isEmpty()) {
                QString suffix = QString::fromLatin1(key);
                suffix[0] = suffix.at(0).toUpper();
                qssProperty = QStringLiteral("scrollBar") + suffix;
            }
            StyleObjectProperties::add<Widget>(builder, group, prefix + QString::fromLatin1(key), QString::fromLatin1(label),
                                               member, getter, setter, getterCode, setterCode,
                                               styleSheetSelector, qssProperty);
        };
        const auto surfaceFill = [&](const char* key, const char* label,
                                     auto readCss, auto writeCss, const char* setterMethod) {
            QString qssProperty;
            if (!styleSheetSelector.isEmpty()) {
                QString suffix = QString::fromLatin1(key);
                suffix[0] = suffix.at(0).toUpper();
                qssProperty = QStringLiteral("scrollBar") + suffix;
            }
            StyleObjectProperties::surfaceFill<Widget, ScrollBarStyle>(
                builder, group, prefix + QString::fromLatin1(key), QString::fromLatin1(label),
                getter, setter, readCss, writeCss,
                getterCode, setterCode,
                QStringLiteral("style.") + QString::fromLatin1(setterMethod) + QStringLiteral("(%1);"),
                styleSheetSelector, qssProperty);
        };
        surfaceFill("handleNormal", "Handle normal",
                    [](const ScrollBarStyle& s) { return s.handleNormalCss(); },
                    [](ScrollBarStyle& s, const QString& css) { s.setHandleNormalCss(css); },
                    "setHandleNormalCss");
        surfaceFill("handleHover", "Handle hover",
                    [](const ScrollBarStyle& s) { return s.handleHoverCss(); },
                    [](ScrollBarStyle& s, const QString& css) { s.setHandleHoverCss(css); },
                    "setHandleHoverCss");
        surfaceFill("handlePressed", "Handle pressed",
                    [](const ScrollBarStyle& s) { return s.handlePressedCss(); },
                    [](ScrollBarStyle& s, const QString& css) { s.setHandlePressedCss(css); },
                    "setHandlePressedCss");
        surfaceFill("handleDisabled", "Handle disabled",
                    [](const ScrollBarStyle& s) { return s.handleDisabledCss(); },
                    [](ScrollBarStyle& s, const QString& css) { s.setHandleDisabledCss(css); },
                    "setHandleDisabledCss");
        field("extent", "Track thickness", &ScrollBarStyle::extent);
        field("handleThickness", "Handle thickness", &ScrollBarStyle::handleThickness);
        field("minimumHandleLength", "Minimum handle length", &ScrollBarStyle::minimumHandleLength);
        field("cornerRadius", "Handle corner radius", &ScrollBarStyle::cornerRadius);
        field("endInset", "End inset", &ScrollBarStyle::endInset);
        field("animationDuration", "Color duration (ms)", &ScrollBarStyle::animationDuration);
        field("autoHideEnabled", "Auto-hide", &ScrollBarStyle::autoHideEnabled);
        field("idleOpacity", "Idle opacity", &ScrollBarStyle::idleOpacity);
        field("autoHideDelay", "Hide delay (ms)", &ScrollBarStyle::autoHideDelay);
        field("autoHideAnimationDuration", "Fade duration (ms)", &ScrollBarStyle::autoHideAnimationDuration);

        const auto autoHide = prefix + QStringLiteral("autoHideEnabled");
        builder.enabledWhen(prefix + QStringLiteral("idleOpacity"), autoHide);
        builder.enabledWhen(prefix + QStringLiteral("autoHideDelay"), autoHide);
        builder.enabledWhen(prefix + QStringLiteral("autoHideAnimationDuration"), autoHide);
    }
};
