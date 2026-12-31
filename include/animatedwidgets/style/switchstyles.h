#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

class SwitchStateProxy : public StateStyleProxy<SwitchStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<SwitchStateProxy, WidgetStyleData>::StateStyleProxy;

    SwitchStateProxy hover() const { return withState(StyleState::Hover); }

    SwitchStateProxy pressed() const { return withState(StyleState::Pressed); }

    SwitchStateProxy checked() const { return withState(StyleState::Checked); }

    SwitchStateProxy focus() const { return withState(StyleState::Focus); }

    SwitchStateProxy disabled() const { return withState(StyleState::Disabled); }

    SwitchStateProxy& setTrackColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SwitchStateProxy setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return rebind();
    }

    SwitchStateProxy& setTrackColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    SwitchStateProxy setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return rebind();
    }

    SwitchStateProxy& setTrackColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    SwitchStateProxy setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return rebind();
    }

    SwitchStateProxy& setThumbColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::thumbColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SwitchStateProxy setThumbColor(const QColor& value) && {
        setThumbColor(value);
        return rebind();
    }

    SwitchStateProxy& setThumbColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::thumbColor(), QVariant::fromValue(value));
        return *this;
    }

    SwitchStateProxy setThumbColor(const SurfaceFill& value) && {
        setThumbColor(value);
        return rebind();
    }

    SwitchStateProxy& setThumbColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::thumbColor());
        return *this;
    }

    SwitchStateProxy setThumbColor(InheritTag) && {
        setThumbColor(Inherit);
        return rebind();
    }

    SwitchStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    SwitchStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    SwitchStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    SwitchStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class SwitchStyle : public SurfaceWidgetStyleBase<SwitchStyle> {
public:
    explicit SwitchStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<SwitchStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("Switch"); }

    SwitchStateProxy hover() & {
        return SwitchStateProxy(storage(), StateSet(StyleState::Hover));
    }

    SwitchStateProxy hover() && = delete;

    SwitchStateProxy pressed() & {
        return SwitchStateProxy(storage(), StateSet(StyleState::Pressed));
    }

    SwitchStateProxy pressed() && = delete;

    SwitchStateProxy checked() & {
        return SwitchStateProxy(storage(), StateSet(StyleState::Checked));
    }

    SwitchStateProxy checked() && = delete;

    SwitchStateProxy focus() & {
        return SwitchStateProxy(storage(), StateSet(StyleState::Focus));
    }

    SwitchStateProxy focus() && = delete;

    SwitchStateProxy disabled() & {
        return SwitchStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    SwitchStateProxy disabled() && = delete;

    SwitchStyle& setTrackColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SwitchStyle&& setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    SwitchStyle& setTrackColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    SwitchStyle&& setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    SwitchStyle& setTrackColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    SwitchStyle&& setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return std::move(*this);
    }

    SwitchStyle& setThumbColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::thumbColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SwitchStyle&& setThumbColor(const QColor& value) && {
        setThumbColor(value);
        return std::move(*this);
    }

    SwitchStyle& setThumbColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::thumbColor(), QVariant::fromValue(value));
        return *this;
    }

    SwitchStyle&& setThumbColor(const SurfaceFill& value) && {
        setThumbColor(value);
        return std::move(*this);
    }

    SwitchStyle& setThumbColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::thumbColor());
        return *this;
    }

    SwitchStyle&& setThumbColor(InheritTag) && {
        setThumbColor(Inherit);
        return std::move(*this);
    }

    SwitchStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    SwitchStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    SwitchStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    SwitchStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }

    SwitchStyle& setAnimationDuration(int value) & {
        storage().setProperty(StylePropertyNames::animationDuration(), value);
        return *this;
    }

    SwitchStyle&& setAnimationDuration(int value) && {
        setAnimationDuration(value);
        return std::move(*this);
    }

    SwitchStyle& setAnimationDuration(InheritTag) & {
        storage().clearProperty(StylePropertyNames::animationDuration());
        return *this;
    }

    SwitchStyle&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(*this);
    }
};

} // namespace animatedwidgets
