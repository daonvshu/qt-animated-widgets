#pragma once

#include "animatedwidgets/style/containerstyles.h"

#include <QMetaClassInfo>
#include <QMetaObject>

#define AW_STYLE_NAME(name) Q_CLASSINFO("AW.StyleName", name)
#define AW_STYLE_PROPERTIES(...) Q_CLASSINFO("AW.StyleProperties", #__VA_ARGS__)
#define AW_STYLE_STATE_PROPERTIES(...) Q_CLASSINFO("AW.StyleStateProperties", #__VA_ARGS__)
#define AW_STYLE_PROPERTY(Type, Suffix, Property) \
    auto& set##Suffix(const Type& value) & { \
        return this->setProperty(QStringLiteral(#Property), QVariant::fromValue(value)); \
    } \
    auto&& set##Suffix(const Type& value) && { \
        return std::move(*this).setProperty(QStringLiteral(#Property), QVariant::fromValue(value)); \
    } \
    auto& set##Suffix(::animatedwidgets::InheritTag) & { \
        return this->setProperty(QStringLiteral(#Property), ::animatedwidgets::Inherit); \
    } \
    auto&& set##Suffix(::animatedwidgets::InheritTag) && { \
        return std::move(*this).setProperty(QStringLiteral(#Property), ::animatedwidgets::Inherit); \
    }

namespace animatedwidgets {

class WidgetStyleMetadata final {
public:
    static QString classInfo(const QMetaObject& meta, const char* key) {
        const int index = meta.indexOfClassInfo(key);
        return index < meta.classInfoOffset() ? QString() : QString::fromUtf8(meta.classInfo(index).value()).trimmed();
    }

    static QString name(const QMetaObject& meta) {
        const QString declared = classInfo(meta, "AW.StyleName");
        return declared.isEmpty() ? QString::fromUtf8(meta.className()) : declared;
    }
};

class CustomStateProxy : public StateStyleProxy<CustomStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<CustomStateProxy, WidgetStyleData>::StateStyleProxy;

    CustomStateProxy hover() const { return withState(StyleState::Hover); }

    CustomStateProxy pressed() const { return withState(StyleState::Pressed); }

    CustomStateProxy focus() const { return withState(StyleState::Focus); }

    CustomStateProxy checked() const { return withState(StyleState::Checked); }

    CustomStateProxy selected() const { return withState(StyleState::Selected); }

    CustomStateProxy disabled() const { return withState(StyleState::Disabled); }

    CustomStateProxy readOnly() const { return withState(StyleState::ReadOnly); }

    CustomStateProxy error() const { return withState(StyleState::Error); }

    CustomStateProxy& setProperty(const QString& name, const QVariant& value) & {
        storage().setStateProperty(states(), name, value);
        return *this;
    }

    CustomStateProxy setProperty(const QString& name, const QVariant& value) && {
        setProperty(name, value);
        return rebind();
    }

    CustomStateProxy& setProperty(const QString& name, InheritTag) & {
        storage().clearStateProperty(states(), name);
        return *this;
    }

    CustomStateProxy setProperty(const QString& name, InheritTag) && {
        setProperty(name, Inherit);
        return rebind();
    }
};

template <typename Widget, typename Derived>
class CustomWidgetStyle : public SurfaceWidgetStyleBase<Derived> {
public:
    explicit CustomWidgetStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<Derived>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() {
        return WidgetStyleMetadata::name(Widget::staticMetaObject);
    }

    Derived& setProperty(const QString& name, const QVariant& value) & {
        this->storage().setProperty(name, value);
        return this->self();
    }

    Derived&& setProperty(const QString& name, const QVariant& value) && {
        return std::move(setProperty(name, value));
    }

    Derived& setProperty(const QString& name, InheritTag) & {
        this->storage().clearProperty(name);
        return this->self();
    }

    Derived&& setProperty(const QString& name, InheritTag) && {
        return std::move(setProperty(name, Inherit));
    }

    AW_STYLE_PROPERTY(QColor, BackgroundColor, backgroundColor)
    AW_STYLE_PROPERTY(QColor, BorderColor, borderColor)
    AW_STYLE_PROPERTY(QColor, TextColor, textColor)
    AW_STYLE_PROPERTY(qreal, BorderWidth, borderWidth)
    AW_STYLE_PROPERTY(int, CornerRadius, cornerRadius)
    AW_STYLE_PROPERTY(int, AnimationDuration, animationDuration)

    CustomStateProxy hover() & {
        return CustomStateProxy(this->storage(), StyleState::Hover);
    }

    CustomStateProxy hover() && = delete;

    CustomStateProxy pressed() & {
        return CustomStateProxy(this->storage(), StyleState::Pressed);
    }

    CustomStateProxy pressed() && = delete;

    CustomStateProxy focus() & {
        return CustomStateProxy(this->storage(), StyleState::Focus);
    }

    CustomStateProxy focus() && = delete;

    CustomStateProxy checked() & {
        return CustomStateProxy(this->storage(), StyleState::Checked);
    }

    CustomStateProxy checked() && = delete;

    CustomStateProxy selected() & {
        return CustomStateProxy(this->storage(), StyleState::Selected);
    }

    CustomStateProxy selected() && = delete;

    CustomStateProxy disabled() & {
        return CustomStateProxy(this->storage(), StyleState::Disabled);
    }

    CustomStateProxy disabled() && = delete;

    CustomStateProxy readOnly() & {
        return CustomStateProxy(this->storage(), StyleState::ReadOnly);
    }

    CustomStateProxy readOnly() && = delete;

    CustomStateProxy error() & {
        return CustomStateProxy(this->storage(), StyleState::Error);
    }

    CustomStateProxy error() && = delete;
};

template <typename Widget>
class WidgetStyle : public CustomWidgetStyle<Widget, WidgetStyle<Widget>> {
public:
    using CustomWidgetStyle<Widget, WidgetStyle<Widget>>::CustomWidgetStyle;
};

template <typename Effect, typename Derived>
class CustomEffectStyle : public EffectStyleBase<Derived> {
public:
    CustomEffectStyle()
        : EffectStyleBase<Derived>(staticEffectId())
    {
    }

    static QString staticEffectId() {
        return Effect::staticEffectId();
    }

    Derived& setProperty(const QString& name, const QVariant& value) & {
        return this->setEffectProperty(name, value);
    }

    Derived&& setProperty(const QString& name, const QVariant& value) && {
        return std::move(setProperty(name, value));
    }

    Derived& setProperty(const QString& name, InheritTag) & {
        return this->clearEffectProperty(name);
    }

    Derived&& setProperty(const QString& name, InheritTag) && {
        return std::move(setProperty(name, Inherit));
    }
};

template <typename Effect>
class EffectStyle : public CustomEffectStyle<Effect, EffectStyle<Effect>> {
};

} // namespace animatedwidgets
