#pragma once

#include "styleobjectproperties.h"

#include "animatedwidgets/scrollbars/scrollbarappearance.h"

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
        using animatedwidgets::ScrollBarAppearance;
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
            StyleObjectProperties::surfaceFill<Widget, ScrollBarAppearance>(
                builder, group, prefix + QString::fromLatin1(key), QString::fromLatin1(label),
                getter, setter, readCss, writeCss,
                getterCode, setterCode,
                QStringLiteral("style.") + QString::fromLatin1(setterMethod) + QStringLiteral("(%1);"),
                styleSheetSelector, qssProperty);
        };
        surfaceFill("handleNormal", "Handle normal",
                    [](const ScrollBarAppearance& s) { return s.handleNormalCss(); },
                    [](ScrollBarAppearance& s, const QString& css) { s.setHandleNormalCss(css); },
                    "setHandleNormalCss");
        surfaceFill("handleHover", "Handle hover",
                    [](const ScrollBarAppearance& s) { return s.handleHoverCss(); },
                    [](ScrollBarAppearance& s, const QString& css) { s.setHandleHoverCss(css); },
                    "setHandleHoverCss");
        surfaceFill("handlePressed", "Handle pressed",
                    [](const ScrollBarAppearance& s) { return s.handlePressedCss(); },
                    [](ScrollBarAppearance& s, const QString& css) { s.setHandlePressedCss(css); },
                    "setHandlePressedCss");
        surfaceFill("handleDisabled", "Handle disabled",
                    [](const ScrollBarAppearance& s) { return s.handleDisabledCss(); },
                    [](ScrollBarAppearance& s, const QString& css) { s.setHandleDisabledCss(css); },
                    "setHandleDisabledCss");
        field("extent", "Track thickness", &ScrollBarAppearance::extent);
        field("handleThickness", "Handle thickness", &ScrollBarAppearance::handleThickness);
        field("minimumHandleLength", "Minimum handle length", &ScrollBarAppearance::minimumHandleLength);
        field("cornerRadius", "Handle corner radius", &ScrollBarAppearance::cornerRadius);
        field("endInset", "End inset", &ScrollBarAppearance::endInset);
        field("animationDuration", "Color duration (ms)", &ScrollBarAppearance::animationDuration);
        field("autoHideEnabled", "Auto-hide", &ScrollBarAppearance::autoHideEnabled);
        field("idleOpacity", "Idle opacity", &ScrollBarAppearance::idleOpacity);
        field("autoHideDelay", "Hide delay (ms)", &ScrollBarAppearance::autoHideDelay);
        field("autoHideAnimationDuration", "Fade duration (ms)", &ScrollBarAppearance::autoHideAnimationDuration);

        const auto autoHide = prefix + QStringLiteral("autoHideEnabled");
        builder.enabledWhen(prefix + QStringLiteral("idleOpacity"), autoHide);
        builder.enabledWhen(prefix + QStringLiteral("autoHideDelay"), autoHide);
        builder.enabledWhen(prefix + QStringLiteral("autoHideAnimationDuration"), autoHide);
    }
};
