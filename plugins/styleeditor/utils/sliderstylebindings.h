#pragma once

#include "animatedwidgets/sliders/sliderappearance.h"
#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

#include <QColor>
#include <QIcon>
#include <QMargins>
#include <QPointer>
#include <QSize>
#include <QSlider>

#include <type_traits>

class SliderStyleBindings {
public:
    template <typename Widget>
    static void add(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using namespace animatedwidgets;
        using animatedwidgets::styleeditor::StyleEnumOption;

        bindTop<Widget, int>(builder, QStringLiteral("Animation"), QStringLiteral("sliderStyle.stateAnimationDuration"),
                             QStringLiteral("State duration (ms)"), &SliderAppearance::stateAnimationDuration,
                             QStringLiteral("stateAnimationDuration"));

        // Rail
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Rail"), QStringLiteral("rail"), &SliderAppearance::rail,
                                   QStringLiteral("normal"), QStringLiteral("Normal"),
                                   [](const SliderRailStyle& s) { return s.normalCss(); },
                                   [](SliderRailStyle& s, const QString& css) { s.setNormalCss(css); },
                                   QStringLiteral("setNormalCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Rail"), QStringLiteral("rail"), &SliderAppearance::rail,
                                   QStringLiteral("hover"), QStringLiteral("Hover"),
                                   [](const SliderRailStyle& s) { return s.hoverCss(); },
                                   [](SliderRailStyle& s, const QString& css) { s.setHoverCss(css); },
                                   QStringLiteral("setHoverCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Rail"), QStringLiteral("rail"), &SliderAppearance::rail,
                                   QStringLiteral("disabled"), QStringLiteral("Disabled"),
                                   [](const SliderRailStyle& s) { return s.disabledCss(); },
                                   [](SliderRailStyle& s, const QString& css) { s.setDisabledCss(css); },
                                   QStringLiteral("setDisabledCss"));
        bindSub<Widget>(builder, QStringLiteral("Rail"), QStringLiteral("rail"), &SliderAppearance::rail,
                        QStringLiteral("thickness"), QStringLiteral("Thickness"), &SliderRailStyle::thickness);
        bindSub<Widget>(builder, QStringLiteral("Rail"), QStringLiteral("rail"), &SliderAppearance::rail,
                        QStringLiteral("cornerRadius"), QStringLiteral("Corner radius"), &SliderRailStyle::cornerRadius);

        // Track
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                                   QStringLiteral("normal"), QStringLiteral("Normal"),
                                   [](const SliderTrackStyle& s) { return s.normalCss(); },
                                   [](SliderTrackStyle& s, const QString& css) { s.setNormalCss(css); },
                                   QStringLiteral("setNormalCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                                   QStringLiteral("hover"), QStringLiteral("Hover"),
                                   [](const SliderTrackStyle& s) { return s.hoverCss(); },
                                   [](SliderTrackStyle& s, const QString& css) { s.setHoverCss(css); },
                                   QStringLiteral("setHoverCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                                   QStringLiteral("pressed"), QStringLiteral("Pressed"),
                                   [](const SliderTrackStyle& s) { return s.pressedCss(); },
                                   [](SliderTrackStyle& s, const QString& css) { s.setPressedCss(css); },
                                   QStringLiteral("setPressedCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                                   QStringLiteral("disabled"), QStringLiteral("Disabled"),
                                   [](const SliderTrackStyle& s) { return s.disabledCss(); },
                                   [](SliderTrackStyle& s, const QString& css) { s.setDisabledCss(css); },
                                   QStringLiteral("setDisabledCss"));
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                        QStringLiteral("thickness"), QStringLiteral("Thickness"), &SliderTrackStyle::thickness);
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &SliderAppearance::track,
                        QStringLiteral("cornerRadius"), QStringLiteral("Corner radius"), &SliderTrackStyle::cornerRadius);

        // Handle
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                                   QStringLiteral("normal"), QStringLiteral("Fill normal"),
                                   [](const SliderHandleStyle& s) { return s.normalCss(); },
                                   [](SliderHandleStyle& s, const QString& css) { s.setNormalCss(css); },
                                   QStringLiteral("setNormalCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                                   QStringLiteral("hover"), QStringLiteral("Fill hover"),
                                   [](const SliderHandleStyle& s) { return s.hoverCss(); },
                                   [](SliderHandleStyle& s, const QString& css) { s.setHoverCss(css); },
                                   QStringLiteral("setHoverCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                                   QStringLiteral("pressed"), QStringLiteral("Fill pressed"),
                                   [](const SliderHandleStyle& s) { return s.pressedCss(); },
                                   [](SliderHandleStyle& s, const QString& css) { s.setPressedCss(css); },
                                   QStringLiteral("setPressedCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                                   QStringLiteral("disabled"), QStringLiteral("Fill disabled"),
                                   [](const SliderHandleStyle& s) { return s.disabledCss(); },
                                   [](SliderHandleStyle& s, const QString& css) { s.setDisabledCss(css); },
                                   QStringLiteral("setDisabledCss"));
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("borderNormal"), QStringLiteral("Border normal"), &SliderHandleStyle::borderNormal);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("borderHover"), QStringLiteral("Border hover"), &SliderHandleStyle::borderHover);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("borderPressed"), QStringLiteral("Border pressed"), &SliderHandleStyle::borderPressed);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("borderDisabled"), QStringLiteral("Border disabled"), &SliderHandleStyle::borderDisabled);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("borderWidth"), QStringLiteral("Border width"), &SliderHandleStyle::borderWidth);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("focusRingColor"), QStringLiteral("Focus ring"), &SliderHandleStyle::focusRingColor);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("focusRingWidth"), QStringLiteral("Focus ring width"), &SliderHandleStyle::focusRingWidth);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("normalSize"), QStringLiteral("Normal size"), &SliderHandleStyle::normalSize);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("hoverSize"), QStringLiteral("Hover size"), &SliderHandleStyle::hoverSize);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("pressedSize"), QStringLiteral("Pressed size"), &SliderHandleStyle::pressedSize);
        bindSubChoice<Widget>(
                builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                QStringLiteral("shape"), QStringLiteral("Shape"), &SliderHandleStyle::shape,
                {{QStringLiteral("Circle"), int(SliderHandleShape::Circle), QStringLiteral("animatedwidgets::SliderHandleShape::Circle")},
                 {QStringLiteral("RoundedRect"), int(SliderHandleShape::RoundedRect), QStringLiteral("animatedwidgets::SliderHandleShape::RoundedRect")},
                 {QStringLiteral("Rect"), int(SliderHandleShape::Rect), QStringLiteral("animatedwidgets::SliderHandleShape::Rect")},
                 {QStringLiteral("None"), int(SliderHandleShape::None), QStringLiteral("animatedwidgets::SliderHandleShape::None")}});
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("cornerRadius"), QStringLiteral("Corner radius"), &SliderHandleStyle::cornerRadius);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("icon"), QStringLiteral("Icon"), &SliderHandleStyle::icon);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconSize"), QStringLiteral("Icon size"), &SliderHandleStyle::iconSize);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconHint"), QStringLiteral("Tint icon"), &SliderHandleStyle::iconHint);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconNormal"), QStringLiteral("Icon normal"), &SliderHandleStyle::iconNormal);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconHover"), QStringLiteral("Icon hover"), &SliderHandleStyle::iconHover);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconPressed"), QStringLiteral("Icon pressed"), &SliderHandleStyle::iconPressed);
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("iconDisabled"), QStringLiteral("Icon disabled"), &SliderHandleStyle::iconDisabled);
        for (const QString& key : {QStringLiteral("iconNormal"), QStringLiteral("iconHover"), QStringLiteral("iconPressed"), QStringLiteral("iconDisabled")})
            builder.enabledWhen(QStringLiteral("sliderStyle.handle.") + key, QStringLiteral("sliderStyle.handle.iconHint"));
        bindSub<Widget>(builder, QStringLiteral("Handle"), QStringLiteral("handle"), &SliderAppearance::handle,
                        QStringLiteral("hitRadius"), QStringLiteral("Hit radius"), &SliderHandleStyle::hitRadius);

        // Marks
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotNormal"), QStringLiteral("Dot fill normal"), &SliderMarkStyle::dotNormal);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotActive"), QStringLiteral("Dot fill active"), &SliderMarkStyle::dotActive);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotDisabled"), QStringLiteral("Dot fill disabled"), &SliderMarkStyle::dotDisabled);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotBorderNormal"), QStringLiteral("Dot border normal"), &SliderMarkStyle::dotBorderNormal);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotBorderActive"), QStringLiteral("Dot border active"), &SliderMarkStyle::dotBorderActive);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotBorderDisabled"), QStringLiteral("Dot border disabled"), &SliderMarkStyle::dotBorderDisabled);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotSize"), QStringLiteral("Dot size"), &SliderMarkStyle::dotSize);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("dotBorderWidth"), QStringLiteral("Dot border width"), &SliderMarkStyle::dotBorderWidth);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("labelColor"), QStringLiteral("Label normal"), &SliderMarkStyle::labelColor);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("activeLabelColor"), QStringLiteral("Label active"), &SliderMarkStyle::activeLabelColor);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("disabledLabelColor"), QStringLiteral("Label disabled"), &SliderMarkStyle::disabledLabelColor);
        bindSub<Widget>(builder, QStringLiteral("Marks"), QStringLiteral("mark"), &SliderAppearance::mark,
                        QStringLiteral("labelSpacing"), QStringLiteral("Label spacing"), &SliderMarkStyle::labelSpacing);

        // Ticks
        builder.setGroup(QStringLiteral("Ticks"));
        builder.enumeration(QStringLiteral("tickPosition"), QStringLiteral("Position"), QStringLiteral("QSlider"));
        builder.add(QStringLiteral("tickInterval"), QStringLiteral("Interval"));
        bindSub<Widget>(builder, QStringLiteral("Ticks"), QStringLiteral("tick"), &SliderAppearance::tick,
                        QStringLiteral("normal"), QStringLiteral("Normal"), &SliderTickStyle::normal);
        bindSub<Widget>(builder, QStringLiteral("Ticks"), QStringLiteral("tick"), &SliderAppearance::tick,
                        QStringLiteral("disabled"), QStringLiteral("Disabled"), &SliderTickStyle::disabled);
        bindSub<Widget>(builder, QStringLiteral("Ticks"), QStringLiteral("tick"), &SliderAppearance::tick,
                        QStringLiteral("width"), QStringLiteral("Width"), &SliderTickStyle::width);
        bindSub<Widget>(builder, QStringLiteral("Ticks"), QStringLiteral("tick"), &SliderAppearance::tick,
                        QStringLiteral("height"), QStringLiteral("Height"), &SliderTickStyle::height);
        bindSub<Widget>(builder, QStringLiteral("Ticks"), QStringLiteral("tick"), &SliderAppearance::tick,
                        QStringLiteral("spacing"), QStringLiteral("Spacing"), &SliderTickStyle::spacing);

        // Tooltip
        bindSubChoice<Widget>(
                builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                QStringLiteral("trigger"), QStringLiteral("Trigger"), &SliderTooltipStyle::trigger,
                {{QStringLiteral("Never"), int(SliderTooltipTrigger::Never), QStringLiteral("animatedwidgets::SliderTooltipTrigger::Never")},
                 {QStringLiteral("OnHover"), int(SliderTooltipTrigger::OnHover), QStringLiteral("animatedwidgets::SliderTooltipTrigger::OnHover")},
                 {QStringLiteral("OnDrag"), int(SliderTooltipTrigger::OnDrag), QStringLiteral("animatedwidgets::SliderTooltipTrigger::OnDrag")},
                 {QStringLiteral("Always"), int(SliderTooltipTrigger::Always), QStringLiteral("animatedwidgets::SliderTooltipTrigger::Always")}});
        bindSubChoice<Widget>(
                builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                QStringLiteral("placement"), QStringLiteral("Placement"), &SliderTooltipStyle::placement,
                {{QStringLiteral("Auto"), int(SliderTooltipPlacement::Auto), QStringLiteral("animatedwidgets::SliderTooltipPlacement::Auto")},
                 {QStringLiteral("Top"), int(SliderTooltipPlacement::Top), QStringLiteral("animatedwidgets::SliderTooltipPlacement::Top")},
                 {QStringLiteral("Bottom"), int(SliderTooltipPlacement::Bottom), QStringLiteral("animatedwidgets::SliderTooltipPlacement::Bottom")},
                 {QStringLiteral("Left"), int(SliderTooltipPlacement::Left), QStringLiteral("animatedwidgets::SliderTooltipPlacement::Left")},
                 {QStringLiteral("Right"), int(SliderTooltipPlacement::Right), QStringLiteral("animatedwidgets::SliderTooltipPlacement::Right")}});
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                                   QStringLiteral("background"), QStringLiteral("Background"),
                                   [](const SliderTooltipStyle& s) { return s.backgroundCss(); },
                                   [](SliderTooltipStyle& s, const QString& css) { s.setBackgroundCss(css); },
                                   QStringLiteral("setBackgroundCss"));
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("textColor"), QStringLiteral("Text color"), &SliderTooltipStyle::textColor);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("borderColor"), QStringLiteral("Border color"), &SliderTooltipStyle::borderColor);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("borderWidth"), QStringLiteral("Border width"), &SliderTooltipStyle::borderWidth);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("cornerRadius"), QStringLiteral("Corner radius"), &SliderTooltipStyle::cornerRadius);
        bindSubMargins<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                               QStringLiteral("padding"), &SliderTooltipStyle::padding);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("shadowColor"), QStringLiteral("Shadow color"), &SliderTooltipStyle::shadowColor);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("shadowRadius"), QStringLiteral("Shadow radius"), &SliderTooltipStyle::shadowRadius);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("offset"), QStringLiteral("Offset"), &SliderTooltipStyle::offset);
        bindSub<Widget>(builder, QStringLiteral("Tooltip"), QStringLiteral("tooltip"), &SliderAppearance::tooltip,
                        QStringLiteral("arrowSize"), QStringLiteral("Arrow size"), &SliderTooltipStyle::arrowSize);

        // Decorations
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("startIcon"), QStringLiteral("Start icon"), &SliderDecorationStyle::startIcon);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("endIcon"), QStringLiteral("End icon"), &SliderDecorationStyle::endIcon);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("iconSize"), QStringLiteral("Icon size"), &SliderDecorationStyle::iconSize);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("spacing"), QStringLiteral("Spacing"), &SliderDecorationStyle::spacing);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("iconTextSpacing"), QStringLiteral("Icon-text spacing"), &SliderDecorationStyle::iconTextSpacing);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("iconColor"), QStringLiteral("Icon normal"), &SliderDecorationStyle::iconColor);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("activeIconColor"), QStringLiteral("Icon active"), &SliderDecorationStyle::activeIconColor);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("disabledIconColor"), QStringLiteral("Icon disabled"), &SliderDecorationStyle::disabledIconColor);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("iconHint"), QStringLiteral("Tint icons"), &SliderDecorationStyle::iconHint);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("minimumText"), QStringLiteral("Minimum text"), &SliderDecorationStyle::minimumText);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("maximumText"), QStringLiteral("Maximum text"), &SliderDecorationStyle::maximumText);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("textColor"), QStringLiteral("Text color"), &SliderDecorationStyle::textColor);
        bindSub<Widget>(builder, QStringLiteral("Decorations"), QStringLiteral("decoration"), &SliderAppearance::decoration,
                        QStringLiteral("disabledTextColor"), QStringLiteral("Disabled text"), &SliderDecorationStyle::disabledTextColor);
    }

private:
    template <typename Value>
    static animatedwidgets::styleeditor::StylePropertyType propertyType() {
        using animatedwidgets::styleeditor::StylePropertyType;
        if constexpr (std::is_same_v<Value, QColor>)
            return StylePropertyType::Color;
        else if constexpr (std::is_same_v<Value, bool>)
            return StylePropertyType::Boolean;
        else if constexpr (std::is_same_v<Value, int>)
            return StylePropertyType::Integer;
        else if constexpr (std::is_same_v<Value, QSize>)
            return StylePropertyType::Size;
        else if constexpr (std::is_same_v<Value, QIcon>)
            return StylePropertyType::Icon;
        else
            return StylePropertyType::Text;
    }

    template <typename Value>
    static QString codeExpression(const QVariant& value) {
        using animatedwidgets::styleeditor::StyleCodeExpressions;
        if constexpr (std::is_same_v<Value, QColor>)
            return StyleCodeExpressions::color(value.value<QColor>());
        else if constexpr (std::is_same_v<Value, bool>)
            return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
        else if constexpr (std::is_same_v<Value, int>)
            return QString::number(value.toInt());
        else if constexpr (std::is_same_v<Value, QSize>)
            return QStringLiteral("QSize(%1, %2)").arg(value.toSize().width()).arg(value.toSize().height());
        else if constexpr (std::is_same_v<Value, QIcon>)
            return StyleCodeExpressions::icon(value.toString());
        else
            return StyleCodeExpressions::text(value.toString());
    }

    static QString qssPropertyName(const QString& subName, const QString& fieldName) {
        QString suffix = fieldName;
        if (!suffix.isEmpty())
            suffix[0] = suffix.at(0).toUpper();
        return subName + suffix;
    }

    template <typename Widget, typename Value>
    static void bindTop(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& name,
                        const QString& label, Value animatedwidgets::SliderAppearance::* member, const QString& fieldPath) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = name;
        property.group = group;
        property.label = label;
        property.type = propertyType<Value>();
        property.styleSheetProperty = fieldPath;
        property.value = QVariant::fromValue(widget->sliderStyle().*member);
        property.defaultValue = QVariant::fromValue(defaults->sliderStyle().*member);
        property.apply = [target = QPointer<Widget>(widget), member](const QVariant& value) {
            if (!target)
                return;
            auto style = target->sliderStyle();
            style.*member = value.value<Value>();
            target->setSliderStyle(style);
        };
        property.codeExpression = &codeExpression<Value>;
        property.codeStatement = [fieldPath](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->sliderStyle();\n    style.%1 = %2;\n    widget->setSliderStyle(style);\n}\n")
                .arg(fieldPath, codeExpression<Value>(value));
        };
        builder.add(property);
    }

    template <typename Widget, typename SubStyle, typename Value>
    static void bindSub(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                        SubStyle animatedwidgets::SliderAppearance::* subMember, const QString& fieldName, const QString& label,
                        Value SubStyle::* member) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = QStringLiteral("sliderStyle.%1.%2").arg(subName, fieldName);
        property.group = group;
        property.label = label;
        property.type = propertyType<Value>();
        if constexpr (!std::is_same_v<Value, QString>)
            property.styleSheetProperty = qssPropertyName(subName, fieldName);
        if constexpr (std::is_same_v<Value, QIcon>) {
            property.value = QString();
            property.defaultValue = QString();
        } else {
            property.value = QVariant::fromValue((widget->sliderStyle().*subMember).*member);
            property.defaultValue = QVariant::fromValue((defaults->sliderStyle().*subMember).*member);
        }
        property.apply = [target = QPointer<Widget>(widget), subMember, member](const QVariant& value) {
            if (!target)
                return;
            auto style = target->sliderStyle();
            if constexpr (std::is_same_v<Value, QIcon>)
                (style.*subMember).*member = QIcon(value.toString());
            else
                (style.*subMember).*member = value.value<Value>();
            target->setSliderStyle(style);
        };
        property.codeExpression = &codeExpression<Value>;
        property.codeStatement = [subName, fieldName](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->sliderStyle();\n    style.%1.%2 = %3;\n    widget->setSliderStyle(style);\n}\n")
                .arg(subName, fieldName, codeExpression<Value>(value));
        };
        builder.add(property);
    }

    template <typename Widget, typename SubStyle, typename Value>
    static void bindSubChoice(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                              SubStyle animatedwidgets::SliderAppearance::* subMember, const QString& fieldName, const QString& label,
                              Value SubStyle::* member, const QList<animatedwidgets::styleeditor::StyleEnumOption>& options) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = QStringLiteral("sliderStyle.%1.%2").arg(subName, fieldName);
        property.group = group;
        property.label = label;
        property.type = animatedwidgets::styleeditor::StylePropertyType::Enum;
        property.styleSheetProperty = qssPropertyName(subName, fieldName);
        for (const auto& option : options) {
            property.enumNames.append(option.name);
            property.enumExpressions.append(option.expression);
            if (int((widget->sliderStyle().*subMember).*member) == option.value)
                property.value = option.name;
            if (int((defaults->sliderStyle().*subMember).*member) == option.value)
                property.defaultValue = option.name;
        }
        property.apply = [target = QPointer<Widget>(widget), subMember, member, options](const QVariant& value) {
            if (!target)
                return;
            for (const auto& option : options) {
                if (option.name == value.toString()) {
                    auto style = target->sliderStyle();
                    (style.*subMember).*member = Value(option.value);
                    target->setSliderStyle(style);
                    return;
                }
            }
        };
        property.codeExpression = [options](const QVariant& value) {
            for (const auto& option : options) {
                if (option.name == value.toString())
                    return option.expression;
            }
            return QString();
        };
        property.codeStatement = [subName, fieldName, expr = property.codeExpression](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->sliderStyle();\n    style.%1.%2 = %3;\n    widget->setSliderStyle(style);\n}\n")
                .arg(subName, fieldName, expr(value));
        };
        builder.add(property);
    }

    template <typename Widget, typename SubStyle>
    static void bindSubMargins(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                               SubStyle animatedwidgets::SliderAppearance::* subMember, const QString& fieldName, QMargins SubStyle::* member) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        const QStringList edges = {QStringLiteral("Left"), QStringLiteral("Top"), QStringLiteral("Right"), QStringLiteral("Bottom")};
        for (int edge = 0; edge < edges.size(); ++edge) {
            auto readEdge = [edge](const QMargins& m) {
                if (edge == 0)
                    return m.left();
                if (edge == 1)
                    return m.top();
                if (edge == 2)
                    return m.right();
                return m.bottom();
            };

            animatedwidgets::styleeditor::StyleProperty property;
            property.name = QStringLiteral("sliderStyle.%1.%2%3").arg(subName, fieldName, edges.at(edge));
            property.group = group;
            property.label = QStringLiteral("Padding ") + edges.at(edge).toLower();
            property.type = animatedwidgets::styleeditor::StylePropertyType::Integer;
            property.styleSheetProperty = qssPropertyName(subName, fieldName) + edges.at(edge);
            property.value = readEdge((widget->sliderStyle().*subMember).*member);
            property.defaultValue = readEdge((defaults->sliderStyle().*subMember).*member);
            property.apply = [target = QPointer<Widget>(widget), subMember, member, edge](const QVariant& value) {
                if (!target)
                    return;
                auto style = target->sliderStyle();
                auto& m = (style.*subMember).*member;
                if (edge == 0)
                    m.setLeft(value.toInt());
                else if (edge == 1)
                    m.setTop(value.toInt());
                else if (edge == 2)
                    m.setRight(value.toInt());
                else
                    m.setBottom(value.toInt());
                target->setSliderStyle(style);
            };
            property.codeExpression = &codeExpression<int>;
            property.codeStatement = [subName, fieldName, edgeName = edges.at(edge)](const QVariant& value) {
                return QStringLiteral("{\n    auto style = widget->sliderStyle();\n    style.%1.%2.set%3(%4);\n    widget->setSliderStyle(style);\n}\n")
                    .arg(subName, fieldName, edgeName, codeExpression<int>(value));
            };
            builder.add(property);
        }
    }

    template <typename Widget, typename SubStyle, typename Reader, typename Writer>
    static void bindSubSurfaceFill(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                                   SubStyle animatedwidgets::SliderAppearance::* subMember, const QString& fieldName, const QString& label,
                                   Reader readCss, Writer writeCss, const QString& setterMethod) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = QStringLiteral("sliderStyle.%1.%2").arg(subName, fieldName);
        property.group = group;
        property.label = label;
        property.type = animatedwidgets::styleeditor::StylePropertyType::SurfaceFill;
        property.styleSheetProperty = qssPropertyName(subName, fieldName);
        property.value = readCss(widget->sliderStyle().*subMember);
        property.defaultValue = readCss(defaults->sliderStyle().*subMember);
        property.apply = [target = QPointer<Widget>(widget), subMember, writeCss](const QVariant& value) {
            if (!target)
                return;
            auto style = target->sliderStyle();
            writeCss(style.*subMember, value.toString());
            target->setSliderStyle(style);
        };
        property.codeExpression = &codeExpression<QString>;
        property.codeStatement = [subName, setterMethod](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->sliderStyle();\n    style.%1.%2(%3);\n    widget->setSliderStyle(style);\n}\n")
                .arg(subName, setterMethod, codeExpression<QString>(value));
        };
        builder.add(property);
    }
};
