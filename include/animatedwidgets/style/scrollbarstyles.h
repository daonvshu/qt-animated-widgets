#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

class ScrollBarStateProxy : public StateStyleProxy<ScrollBarStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<ScrollBarStateProxy, WidgetStyleData>::StateStyleProxy;

    ScrollBarStateProxy hover() const { return withState(StyleState::Hover); }

    ScrollBarStateProxy pressed() const { return withState(StyleState::Pressed); }

    ScrollBarStateProxy disabled() const { return withState(StyleState::Disabled); }

    ScrollBarStateProxy& setHandleColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ScrollBarStateProxy setHandleColor(const QColor& value) && {
        setHandleColor(value);
        return rebind();
    }

    ScrollBarStateProxy& setHandleColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    ScrollBarStateProxy setHandleColor(const SurfaceFill& value) && {
        setHandleColor(value);
        return rebind();
    }

    ScrollBarStateProxy& setHandleColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    ScrollBarStateProxy setHandleColor(InheritTag) && {
        setHandleColor(Inherit);
        return rebind();
    }
};

class ScrollBarStyle : public SurfaceWidgetStyleBase<ScrollBarStyle> {
public:
    explicit ScrollBarStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<ScrollBarStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("ScrollBar"); }

    ScrollBarStateProxy hover() & {
        return ScrollBarStateProxy(storage(), StateSet(StyleState::Hover));
    }

    ScrollBarStateProxy hover() && = delete;

    ScrollBarStateProxy pressed() & {
        return ScrollBarStateProxy(storage(), StateSet(StyleState::Pressed));
    }

    ScrollBarStateProxy pressed() && = delete;

    ScrollBarStateProxy disabled() & {
        return ScrollBarStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    ScrollBarStateProxy disabled() && = delete;

    ScrollBarStyle& setHandleColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ScrollBarStyle&& setHandleColor(const QColor& value) && {
        setHandleColor(value);
        return std::move(*this);
    }

    ScrollBarStyle& setHandleColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    ScrollBarStyle&& setHandleColor(const SurfaceFill& value) && {
        setHandleColor(value);
        return std::move(*this);
    }

    ScrollBarStyle& setHandleColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    ScrollBarStyle&& setHandleColor(InheritTag) && {
        setHandleColor(Inherit);
        return std::move(*this);
    }

    ScrollBarStyle& setCornerRadius(int value) & {
        storage().setProperty(StylePropertyNames::cornerRadius(), value);
        return *this;
    }

    ScrollBarStyle&& setCornerRadius(int value) && {
        setCornerRadius(value);
        return std::move(*this);
    }

    ScrollBarStyle& setCornerRadius(InheritTag) & {
        storage().clearProperty(StylePropertyNames::cornerRadius());
        return *this;
    }

    ScrollBarStyle&& setCornerRadius(InheritTag) && {
        setCornerRadius(Inherit);
        return std::move(*this);
    }

    ScrollBarStyle& setAnimationDuration(int value) & {
        storage().setProperty(StylePropertyNames::animationDuration(), value);
        return *this;
    }

    ScrollBarStyle&& setAnimationDuration(int value) && {
        setAnimationDuration(value);
        return std::move(*this);
    }

    ScrollBarStyle& setAnimationDuration(InheritTag) & {
        storage().clearProperty(StylePropertyNames::animationDuration());
        return *this;
    }

    ScrollBarStyle&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(*this);
    }
};

} // namespace animatedwidgets
