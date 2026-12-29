#pragma once

#include "styleobjectproperties.h"

#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/style/glassstyle.h"

#include <QColor>
#include <QPointer>
#include <QString>

class StyleWidgetBindings {
public:
    template <typename Widget>
    static void effects(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        glass<Widget>(builder);
        sheen<Widget>(builder);
        spotlight<Widget>(builder);
    }

    template <typename Widget>
    static void visualEffects(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        sheen<Widget>(builder);
        spotlight<Widget>(builder);
    }

    template <typename Widget>
    static void glass(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        const QString group = QStringLiteral("Effects/Glass");
        const QString enabled = QStringLiteral("glassEnabled");
        glassField<Widget, bool>(builder, group, enabled, QStringLiteral("Enabled"),
                                 &animatedwidgets::GlassStyle::enabled,
                                 [](animatedwidgets::GlassStyle& style, bool value) { style.setEnabled(value); },
                                 QStringLiteral("setEnabled"));
        glassField<Widget, qreal>(builder, group, QStringLiteral("glassBlurRadius"), QStringLiteral("Blur radius"),
                                  &animatedwidgets::GlassStyle::blurRadius,
                                  [](animatedwidgets::GlassStyle& style, qreal value) { style.setBlurRadius(value); },
                                  QStringLiteral("setBlurRadius"));
        glassField<Widget, qreal>(builder, group, QStringLiteral("glassDownsampleRatio"), QStringLiteral("Downsample ratio"),
                                  &animatedwidgets::GlassStyle::downsampleRatio,
                                  [](animatedwidgets::GlassStyle& style, qreal value) { style.setDownsampleRatio(value); },
                                  QStringLiteral("setDownsampleRatio"));
        glassField<Widget, QColor>(builder, group, QStringLiteral("glassTint"), QStringLiteral("Tint"),
                                   &animatedwidgets::GlassStyle::tint,
                                   [](animatedwidgets::GlassStyle& style, const QColor& value) { style.setTint(value); },
                                   QStringLiteral("setTint"));
        glassField<Widget, qreal>(builder, group, QStringLiteral("glassSaturation"), QStringLiteral("Saturation"),
                                  &animatedwidgets::GlassStyle::saturation,
                                  [](animatedwidgets::GlassStyle& style, qreal value) { style.setSaturation(value); },
                                  QStringLiteral("setSaturation"));
        glassField<Widget, qreal>(builder, group, QStringLiteral("glassBrightness"), QStringLiteral("Brightness"),
                                  &animatedwidgets::GlassStyle::brightness,
                                  [](animatedwidgets::GlassStyle& style, qreal value) { style.setBrightness(value); },
                                  QStringLiteral("setBrightness"));
        glassField<Widget, qreal>(builder, group, QStringLiteral("glassHue"), QStringLiteral("Hue (°)"),
                                  &animatedwidgets::GlassStyle::hueDegrees,
                                  [](animatedwidgets::GlassStyle& style, qreal value) { style.setHueDegrees(value); },
                                  QStringLiteral("setHueDegrees"));
        glassField<Widget, bool>(builder, group, QStringLiteral("glassEdgeHighlight"), QStringLiteral("Edge highlight"),
                                 &animatedwidgets::GlassStyle::edgeHighlight,
                                 [](animatedwidgets::GlassStyle& style, bool value) { style.setEdgeHighlight(value); },
                                 QStringLiteral("setEdgeHighlight"));
        glassField<Widget, QColor>(builder, group, QStringLiteral("glassEdgeHighlightColor"), QStringLiteral("Edge highlight color"),
                                   &animatedwidgets::GlassStyle::edgeHighlightColor,
                                   [](animatedwidgets::GlassStyle& style, const QColor& value) { style.setEdgeHighlightColor(value); },
                                   QStringLiteral("setEdgeHighlightColor"));
        glassField<Widget, bool>(builder, group, QStringLiteral("glassRealtime"), QStringLiteral("Realtime"),
                                 &animatedwidgets::GlassStyle::realtime,
                                 [](animatedwidgets::GlassStyle& style, bool value) { style.setRealtime(value); },
                                 QStringLiteral("setRealtime"));

        for (const QString& name : {QStringLiteral("glassBlurRadius"), QStringLiteral("glassDownsampleRatio"),
                                    QStringLiteral("glassTint"), QStringLiteral("glassSaturation"),
                                    QStringLiteral("glassBrightness"), QStringLiteral("glassHue"),
                                    QStringLiteral("glassEdgeHighlight"), QStringLiteral("glassEdgeHighlightColor"),
                                    QStringLiteral("glassRealtime")}) {
            builder.enabledWhen(name, enabled);
        }
        builder.enabledWhen(QStringLiteral("glassEdgeHighlightColor"), QStringLiteral("glassEdgeHighlight"));
    }

    template <typename Widget>
    static void sheen(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using Sheen = animatedwidgets::SheenEffect;
        using Trigger = Sheen::Trigger;
        const QString group = QStringLiteral("Effects/Sheen");
        const QString enabled = QStringLiteral("sheenEnabled");
        const QList<animatedwidgets::styleeditor::StyleEnumOption> triggerOptions = {
            {QStringLiteral("Manual"), int(Trigger::Manual), QStringLiteral("animatedwidgets::SheenEffect::Trigger::Manual")},
            {QStringLiteral("OnHover"), int(Trigger::OnHover), QStringLiteral("animatedwidgets::SheenEffect::Trigger::OnHover")},
            {QStringLiteral("Loop"), int(Trigger::Loop), QStringLiteral("animatedwidgets::SheenEffect::Trigger::Loop")}
        };

        StyleObjectProperties::method<Widget, bool>(
                builder, group, enabled, QStringLiteral("Enabled"),
                [](Widget* w) { return w->effects()->template isEnabled<Sheen>(); },
                [](Widget* w, bool v) { w->effects()->template setEnabled<Sheen>(v); },
                QStringLiteral("effects()->setEnabled<animatedwidgets::SheenEffect>(%1)"));
        StyleObjectProperties::enumMethod<Widget, Trigger>(
                builder, group, QStringLiteral("sheenTrigger"), QStringLiteral("Trigger"),
                [](Widget* w) {
                    const QVariant value = w->effects()->template property<Sheen>(
                            QStringLiteral("trigger"), int(Sheen::defaultTrigger()));
                    if (value.userType() == QMetaType::QString) {
                        const QString key = value.toString();
                        if (key == QLatin1String("Manual"))
                            return Trigger::Manual;
                        if (key == QLatin1String("Loop"))
                            return Trigger::Loop;
                        return Trigger::OnHover;
                    }
                    return static_cast<Trigger>(value.toInt());
                },
                [](Widget* w, Trigger v) { w->effects()->template setProperty<Sheen>(QStringLiteral("trigger"), v); },
                triggerOptions, QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"trigger\"), %1)"));
        StyleObjectProperties::method<Widget, QColor>(
                builder, group, QStringLiteral("sheenColor"), QStringLiteral("Color"),
                [](Widget* w) {
                    return w->effects()->template property<Sheen>(QStringLiteral("color"), Sheen::defaultColor()).template value<QColor>();
                },
                [](Widget* w, const QColor& v) { w->effects()->template setProperty<Sheen>(QStringLiteral("color"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"color\"), %1)"));
        StyleObjectProperties::method<Widget, double>(
                builder, group, QStringLiteral("sheenAngle"), QStringLiteral("Angle (°)"),
                [](Widget* w) {
                    return w->effects()->template property<Sheen>(QStringLiteral("angle"), Sheen::defaultAngle()).toDouble();
                },
                [](Widget* w, double v) { w->effects()->template setProperty<Sheen>(QStringLiteral("angle"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"angle\"), %1)"));
        StyleObjectProperties::method<Widget, double>(
                builder, group, QStringLiteral("sheenWidth"), QStringLiteral("Band width"),
                [](Widget* w) {
                    return w->effects()->template property<Sheen>(QStringLiteral("width"), Sheen::defaultWidth()).toDouble();
                },
                [](Widget* w, double v) { w->effects()->template setProperty<Sheen>(QStringLiteral("width"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"width\"), %1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("sheenDuration"), QStringLiteral("Duration (ms)"),
                [](Widget* w) {
                    return w->effects()->template property<Sheen>(QStringLiteral("duration"), Sheen::defaultDuration()).toInt();
                },
                [](Widget* w, int v) { w->effects()->template setProperty<Sheen>(QStringLiteral("duration"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"duration\"), %1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("sheenInterval"), QStringLiteral("Interval (ms)"),
                [](Widget* w) {
                    return w->effects()->template property<Sheen>(QStringLiteral("interval"), Sheen::defaultInterval()).toInt();
                },
                [](Widget* w, int v) { w->effects()->template setProperty<Sheen>(QStringLiteral("interval"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"interval\"), %1)"));

        for (const QString& name : {QStringLiteral("sheenTrigger"), QStringLiteral("sheenColor"),
                                    QStringLiteral("sheenAngle"), QStringLiteral("sheenWidth"),
                                    QStringLiteral("sheenDuration"), QStringLiteral("sheenInterval")}) {
            builder.enabledWhen(name, enabled);
        }
        builder.enabledWhen(QStringLiteral("sheenInterval"), QStringLiteral("sheenTrigger"), QStringLiteral("Loop"));
    }

    template <typename Widget>
    static void spotlight(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        using Spotlight = animatedwidgets::SpotlightEffect;
        const QString group = QStringLiteral("Effects/Spotlight");
        const QString enabled = QStringLiteral("spotlightEnabled");
        StyleObjectProperties::method<Widget, bool>(
                builder, group, enabled, QStringLiteral("Enabled"),
                [](Widget* w) { return w->effects()->template isEnabled<Spotlight>(); },
                [](Widget* w, bool v) { w->effects()->template setEnabled<Spotlight>(v); },
                QStringLiteral("effects()->setEnabled<animatedwidgets::SpotlightEffect>(%1)"));
        StyleObjectProperties::method<Widget, QColor>(
                builder, group, QStringLiteral("spotlightColor"), QStringLiteral("Color"),
                [](Widget* w) {
                    return w->effects()->template property<Spotlight>(QStringLiteral("color"), Spotlight::defaultColor()).template value<QColor>();
                },
                [](Widget* w, const QColor& v) { w->effects()->template setProperty<Spotlight>(QStringLiteral("color"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SpotlightEffect>(QStringLiteral(\"color\"), %1)"));
        StyleObjectProperties::method<Widget, double>(
                builder, group, QStringLiteral("spotlightRadius"), QStringLiteral("Radius"),
                [](Widget* w) {
                    return w->effects()->template property<Spotlight>(QStringLiteral("radius"), Spotlight::defaultRadius()).toDouble();
                },
                [](Widget* w, double v) { w->effects()->template setProperty<Spotlight>(QStringLiteral("radius"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SpotlightEffect>(QStringLiteral(\"radius\"), %1)"));
        StyleObjectProperties::method<Widget, bool>(
                builder, group, QStringLiteral("spotlightBorderHighlight"), QStringLiteral("Border highlight"),
                [](Widget* w) {
                    return w->effects()->template property<Spotlight>(QStringLiteral("borderHighlight"), Spotlight::defaultBorderHighlight()).toBool();
                },
                [](Widget* w, bool v) { w->effects()->template setProperty<Spotlight>(QStringLiteral("borderHighlight"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SpotlightEffect>(QStringLiteral(\"borderHighlight\"), %1)"));
        StyleObjectProperties::method<Widget, QColor>(
                builder, group, QStringLiteral("spotlightBorderColor"), QStringLiteral("Border color"),
                [](Widget* w) {
                    return w->effects()->template property<Spotlight>(QStringLiteral("borderColor"), Spotlight::defaultBorderColor()).template value<QColor>();
                },
                [](Widget* w, const QColor& v) { w->effects()->template setProperty<Spotlight>(QStringLiteral("borderColor"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SpotlightEffect>(QStringLiteral(\"borderColor\"), %1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("spotlightFadeDuration"), QStringLiteral("Fade duration (ms)"),
                [](Widget* w) {
                    return w->effects()->template property<Spotlight>(QStringLiteral("fadeDuration"), Spotlight::defaultFadeDuration()).toInt();
                },
                [](Widget* w, int v) { w->effects()->template setProperty<Spotlight>(QStringLiteral("fadeDuration"), v); },
                QStringLiteral("effects()->setProperty<animatedwidgets::SpotlightEffect>(QStringLiteral(\"fadeDuration\"), %1)"));

        for (const QString& name : {QStringLiteral("spotlightColor"), QStringLiteral("spotlightRadius"),
                                    QStringLiteral("spotlightBorderHighlight"), QStringLiteral("spotlightBorderColor"),
                                    QStringLiteral("spotlightFadeDuration")}) {
            builder.enabledWhen(name, enabled);
        }
        builder.enabledWhen(QStringLiteral("spotlightBorderColor"), QStringLiteral("spotlightBorderHighlight"));
    }

    template <typename Widget>
    static void shadow(animatedwidgets::styleeditor::StylePropertyBuilder& builder) {
        const QString group = QStringLiteral("Shadow");
        const QString visible = QStringLiteral("shadowVisible");
        StyleObjectProperties::method<Widget, bool>(
                builder, group, visible, QStringLiteral("Visible"),
                [](Widget* w) { return w->isShadowVisible(); },
                [](Widget* w, bool v) { w->setShadowVisible(v); },
                QStringLiteral("setShadowVisible(%1)"));
        StyleObjectProperties::method<Widget, QColor>(
                builder, group, QStringLiteral("shadowColor"), QStringLiteral("Color"),
                [](Widget* w) { return w->shadowColor(); },
                [](Widget* w, const QColor& v) { w->setShadowColor(v); },
                QStringLiteral("setShadowColor(%1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("shadowRadius"), QStringLiteral("Radius"),
                [](Widget* w) { return w->shadowRadius(); },
                [](Widget* w, int v) { w->setShadowRadius(v); },
                QStringLiteral("setShadowRadius(%1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("shadowOffsetX"), QStringLiteral("Offset X"),
                [](Widget* w) { return w->shadowOffsetX(); },
                [](Widget* w, int v) { w->setShadowOffsetX(v); },
                QStringLiteral("setShadowOffsetX(%1)"));
        StyleObjectProperties::method<Widget, int>(
                builder, group, QStringLiteral("shadowOffsetY"), QStringLiteral("Offset Y"),
                [](Widget* w) { return w->shadowOffsetY(); },
                [](Widget* w, int v) { w->setShadowOffsetY(v); },
                QStringLiteral("setShadowOffsetY(%1)"));

        for (const QString& name : {QStringLiteral("shadowColor"), QStringLiteral("shadowRadius"),
                                    QStringLiteral("shadowOffsetX"), QStringLiteral("shadowOffsetY")}) {
            builder.enabledWhen(name, visible);
        }
    }

private:
    template <typename Widget, typename Value, typename Setter>
    static void glassField(animatedwidgets::styleeditor::StylePropertyBuilder& builder,
                           const QString& group, const QString& name, const QString& label,
                           Value animatedwidgets::GlassStyle::* styleMember,
                           Setter setter,
                           const QString& setterName) {
        auto* widget = qobject_cast<Widget*>(builder.object());
        auto* defaults = qobject_cast<Widget*>(builder.defaults());
        if (!widget || !defaults)
            return;

        animatedwidgets::styleeditor::StyleProperty property;
        property.name = name;
        property.group = group;
        property.label = label;
        if constexpr (std::is_same_v<Value, QColor>)
            property.type = animatedwidgets::styleeditor::StylePropertyType::Color;
        else if constexpr (std::is_same_v<Value, bool>)
            property.type = animatedwidgets::styleeditor::StylePropertyType::Boolean;
        else
            property.type = animatedwidgets::styleeditor::StylePropertyType::Real;

        property.value = QVariant::fromValue(widget->effects()->glassStyle().*styleMember);
        property.defaultValue = QVariant::fromValue(defaults->effects()->glassStyle().*styleMember);
        property.apply = [target = QPointer<Widget>(widget), setter](const QVariant& value) {
            if (!target)
                return;
            target->effects()->setGlass([setter, val = value.value<Value>()](animatedwidgets::GlassStyle& style) {
                setter(style, val);
            });
        };
        property.codeExpression = [](const QVariant& value) {
            using animatedwidgets::styleeditor::StyleCodeExpressions;
            if constexpr (std::is_same_v<Value, QColor>)
                return StyleCodeExpressions::color(value.value<QColor>());
            else if constexpr (std::is_same_v<Value, bool>)
                return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
            else
                return StyleCodeExpressions::real(value.toDouble());
        };
        property.codeStatement = [setterName, expr = property.codeExpression](const QVariant& value) {
            return QStringLiteral(
                       "widget->effects()->setGlass([](animatedwidgets::GlassStyle& style) {\n"
                       "    style.%1(%2);\n"
                       "});\n")
                .arg(setterName, expr(value));
        };
        builder.add(property);
    }
};
