#pragma once

#include "animatedwidgets/progressbars/progressbarappearance.h"
#include "animatedwidgets/styleeditor/api/stylepropertybuilder.h"

#include <QColor>
#include <QIcon>
#include <QPointer>
#include <QSize>

#include <type_traits>

class ProgressBarStyleBindings {
public:
    template <typename Widget>
    static void add(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using namespace animatedwidgets;

        bindTop<Widget, int>(builder, QStringLiteral("Animation"), QStringLiteral("progressBarStyle.stateAnimationDuration"),
                             QStringLiteral("State duration (ms)"), &ProgressBarAppearance::stateAnimationDuration,
                             QStringLiteral("stateAnimationDuration"));

        // Track
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                                   QStringLiteral("normal"), QStringLiteral("Normal"),
                                   [](const ProgressBarTrackStyle& s) { return s.normalCss(); },
                                   [](ProgressBarTrackStyle& s, const QString& css) { s.setNormalCss(css); },
                                   QStringLiteral("setNormalCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                                   QStringLiteral("disabled"), QStringLiteral("Disabled"),
                                   [](const ProgressBarTrackStyle& s) { return s.disabledCss(); },
                                   [](ProgressBarTrackStyle& s, const QString& css) { s.setDisabledCss(css); },
                                   QStringLiteral("setDisabledCss"));
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                        QStringLiteral("border"), QStringLiteral("Border"), &ProgressBarTrackStyle::border);
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                        QStringLiteral("disabledBorder"), QStringLiteral("Disabled border"), &ProgressBarTrackStyle::disabledBorder);
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                        QStringLiteral("borderWidth"), QStringLiteral("Border width"), &ProgressBarTrackStyle::borderWidth);
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                        QStringLiteral("thickness"), QStringLiteral("Thickness"), &ProgressBarTrackStyle::thickness);
        bindSub<Widget>(builder, QStringLiteral("Track"), QStringLiteral("track"), &ProgressBarAppearance::track,
                        QStringLiteral("cornerRadius"), QStringLiteral("Corner radius (-1 = auto)"), &ProgressBarTrackStyle::cornerRadius);

        // Fill
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("normal"), QStringLiteral("Normal"),
                                   [](const ProgressBarFillStyle& s) { return s.normalCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setNormalCss(css); },
                                   QStringLiteral("setNormalCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("success"), QStringLiteral("Success"),
                                   [](const ProgressBarFillStyle& s) { return s.successCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setSuccessCss(css); },
                                   QStringLiteral("setSuccessCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("warning"), QStringLiteral("Warning"),
                                   [](const ProgressBarFillStyle& s) { return s.warningCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setWarningCss(css); },
                                   QStringLiteral("setWarningCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("error"), QStringLiteral("Error"),
                                   [](const ProgressBarFillStyle& s) { return s.errorCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setErrorCss(css); },
                                   QStringLiteral("setErrorCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("disabled"), QStringLiteral("Disabled"),
                                   [](const ProgressBarFillStyle& s) { return s.disabledCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setDisabledCss(css); },
                                   QStringLiteral("setDisabledCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("buffer"), QStringLiteral("Buffer"),
                                   [](const ProgressBarFillStyle& s) { return s.bufferCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setBufferCss(css); },
                                   QStringLiteral("setBufferCss"));
        bindSubSurfaceFill<Widget>(builder, QStringLiteral("Fill"), QStringLiteral("fill"), &ProgressBarAppearance::fill,
                                   QStringLiteral("disabledBuffer"), QStringLiteral("Disabled buffer"),
                                   [](const ProgressBarFillStyle& s) { return s.disabledBufferCss(); },
                                   [](ProgressBarFillStyle& s, const QString& css) { s.setDisabledBufferCss(css); },
                                   QStringLiteral("setDisabledBufferCss"));

        // Text
        bindSub<Widget>(builder, QStringLiteral("Text"), QStringLiteral("text"), &ProgressBarAppearance::text,
                        QStringLiteral("normal"), QStringLiteral("Normal"), &ProgressBarTextStyle::normal);
        bindSub<Widget>(builder, QStringLiteral("Text"), QStringLiteral("text"), &ProgressBarAppearance::text,
                        QStringLiteral("inside"), QStringLiteral("Inside fill"), &ProgressBarTextStyle::inside);
        bindSub<Widget>(builder, QStringLiteral("Text"), QStringLiteral("text"), &ProgressBarAppearance::text,
                        QStringLiteral("disabled"), QStringLiteral("Disabled"), &ProgressBarTextStyle::disabled);
        bindSub<Widget>(builder, QStringLiteral("Text"), QStringLiteral("text"), &ProgressBarAppearance::text,
                        QStringLiteral("spacing"), QStringLiteral("Outside spacing"), &ProgressBarTextStyle::spacing);
        bindSub<Widget>(builder, QStringLiteral("Text"), QStringLiteral("text"), &ProgressBarAppearance::text,
                        QStringLiteral("insidePadding"), QStringLiteral("Inside padding"), &ProgressBarTextStyle::insidePadding);

        // Status icons
        bindSub<Widget>(builder, QStringLiteral("Status icons"), QStringLiteral("icon"), &ProgressBarAppearance::icon,
                        QStringLiteral("successIcon"), QStringLiteral("Success icon"), &ProgressBarIconStyle::successIcon,
                        QStringLiteral("iconSuccess"));
        bindSub<Widget>(builder, QStringLiteral("Status icons"), QStringLiteral("icon"), &ProgressBarAppearance::icon,
                        QStringLiteral("warningIcon"), QStringLiteral("Warning icon"), &ProgressBarIconStyle::warningIcon,
                        QStringLiteral("iconWarning"));
        bindSub<Widget>(builder, QStringLiteral("Status icons"), QStringLiteral("icon"), &ProgressBarAppearance::icon,
                        QStringLiteral("errorIcon"), QStringLiteral("Error icon"), &ProgressBarIconStyle::errorIcon,
                        QStringLiteral("iconError"));
        bindSub<Widget>(builder, QStringLiteral("Status icons"), QStringLiteral("icon"), &ProgressBarAppearance::icon,
                        QStringLiteral("size"), QStringLiteral("Icon size"), &ProgressBarIconStyle::size,
                        QStringLiteral("iconSize"));
        bindSub<Widget>(builder, QStringLiteral("Status icons"), QStringLiteral("icon"), &ProgressBarAppearance::icon,
                        QStringLiteral("iconHint"), QStringLiteral("Tint custom icons"), &ProgressBarIconStyle::iconHint,
                        QStringLiteral("iconHint"));

        // Motion
        builder.setGroup(QStringLiteral("Motion"));
        builder.enumeration(QStringLiteral("motionEffect"), QStringLiteral("Effect"),
                            QStringLiteral("animatedwidgets::ProgressBar2::MotionEffect"));
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("highlightColor"), QStringLiteral("Highlight color"), &ProgressBarMotionStyle::highlightColor);
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("shimmerDuration"), QStringLiteral("Shimmer duration (ms)"), &ProgressBarMotionStyle::shimmerDuration);
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("stripeWidth"), QStringLiteral("Stripe width"), &ProgressBarMotionStyle::stripeWidth);
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("stripeDuration"), QStringLiteral("Stripe duration (ms)"), &ProgressBarMotionStyle::stripeDuration);
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("indeterminateDuration"), QStringLiteral("Busy duration (ms)"),
                        &ProgressBarMotionStyle::indeterminateDuration);
        bindSub<Widget>(builder, QStringLiteral("Motion"), QStringLiteral("motion"), &ProgressBarAppearance::motion,
                        QStringLiteral("indeterminateSpan"), QStringLiteral("Busy bar span"),
                        &ProgressBarMotionStyle::indeterminateSpan);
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
        else if constexpr (std::is_same_v<Value, double>)
            return StylePropertyType::Real;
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
        else if constexpr (std::is_same_v<Value, double>)
            return StyleCodeExpressions::real(value.toDouble());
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
                        const QString& label, Value animatedwidgets::ProgressBarAppearance::* member, const QString& fieldPath) {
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
        property.value = QVariant::fromValue(widget->progressBarStyle().*member);
        property.defaultValue = QVariant::fromValue(defaults->progressBarStyle().*member);
        property.apply = [target = QPointer<Widget>(widget), member](const QVariant& value) {
            if (!target)
                return;
            auto style = target->progressBarStyle();
            style.*member = value.value<Value>();
            target->setProgressBarStyle(style);
        };
        property.codeExpression = &codeExpression<Value>;
        property.codeStatement = [fieldPath](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->progressBarStyle();\n    style.%1 = %2;\n    widget->setProgressBarStyle(style);\n}\n")
                .arg(fieldPath, codeExpression<Value>(value));
        };
        builder.add(property);
    }

    template <typename Widget, typename SubStyle, typename Value>
    static void bindSub(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                        SubStyle animatedwidgets::ProgressBarAppearance::* subMember, const QString& fieldName, const QString& label,
                        Value SubStyle::* member, const QString& explicitQssName = {}) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = QStringLiteral("progressBarStyle.%1.%2").arg(subName, fieldName);
        property.group = group;
        property.label = label;
        property.type = propertyType<Value>();
        if constexpr (!std::is_same_v<Value, QString>)
            property.styleSheetProperty = explicitQssName.isEmpty() ? qssPropertyName(subName, fieldName) : explicitQssName;
        if constexpr (std::is_same_v<Value, QIcon>) {
            property.value = QString();
            property.defaultValue = QString();
        } else {
            property.value = QVariant::fromValue((widget->progressBarStyle().*subMember).*member);
            property.defaultValue = QVariant::fromValue((defaults->progressBarStyle().*subMember).*member);
        }
        property.apply = [target = QPointer<Widget>(widget), subMember, member](const QVariant& value) {
            if (!target)
                return;
            auto style = target->progressBarStyle();
            if constexpr (std::is_same_v<Value, QIcon>)
                (style.*subMember).*member = QIcon(value.toString());
            else
                (style.*subMember).*member = value.value<Value>();
            target->setProgressBarStyle(style);
        };
        property.codeExpression = &codeExpression<Value>;
        property.codeStatement = [subName, fieldName](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->progressBarStyle();\n    style.%1.%2 = %3;\n    widget->setProgressBarStyle(style);\n}\n")
                .arg(subName, fieldName, codeExpression<Value>(value));
        };
        builder.add(property);
    }

    template <typename Widget, typename SubStyle, typename Reader, typename Writer>
    static void bindSubSurfaceFill(animatedwidgets::styleeditor::StylePropertyBuilder& builder, const QString& group, const QString& subName,
                                   SubStyle animatedwidgets::ProgressBarAppearance::* subMember, const QString& fieldName, const QString& label,
                                   Reader readCss, Writer writeCss, const QString& setterMethod, const QString& explicitQssName = {}) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = QStringLiteral("progressBarStyle.%1.%2").arg(subName, fieldName);
        property.group = group;
        property.label = label;
        property.type = animatedwidgets::styleeditor::StylePropertyType::SurfaceFill;
        property.styleSheetProperty = explicitQssName.isEmpty() ? qssPropertyName(subName, fieldName) : explicitQssName;
        property.value = readCss(widget->progressBarStyle().*subMember);
        property.defaultValue = readCss(defaults->progressBarStyle().*subMember);
        property.apply = [target = QPointer<Widget>(widget), subMember, writeCss](const QVariant& value) {
            if (!target)
                return;
            auto style = target->progressBarStyle();
            writeCss(style.*subMember, value.toString());
            target->setProgressBarStyle(style);
        };
        property.codeExpression = &codeExpression<QString>;
        property.codeStatement = [subName, setterMethod](const QVariant& value) {
            return QStringLiteral("{\n    auto style = widget->progressBarStyle();\n    style.%1.%2(%3);\n    widget->setProgressBarStyle(style);\n}\n")
                .arg(subName, setterMethod, codeExpression<QString>(value));
        };
        builder.add(property);
    }
};
