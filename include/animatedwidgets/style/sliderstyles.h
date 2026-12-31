#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

class SliderStateProxy : public StateStyleProxy<SliderStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<SliderStateProxy, WidgetStyleData>::StateStyleProxy;

    SliderStateProxy hover() const { return withState(StyleState::Hover); }

    SliderStateProxy pressed() const { return withState(StyleState::Pressed); }

    SliderStateProxy focus() const { return withState(StyleState::Focus); }

    SliderStateProxy disabled() const { return withState(StyleState::Disabled); }

    SliderStateProxy& setRailColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStateProxy setRailColor(const QColor& value) && {
        setRailColor(value);
        return rebind();
    }

    SliderStateProxy& setRailColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStateProxy setRailColor(const SurfaceFill& value) && {
        setRailColor(value);
        return rebind();
    }

    SliderStateProxy& setRailColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    SliderStateProxy setRailColor(InheritTag) && {
        setRailColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setTrackColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::trackColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStateProxy setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return rebind();
    }

    SliderStateProxy& setTrackColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::trackColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStateProxy setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return rebind();
    }

    SliderStateProxy& setTrackColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::trackColor());
        return *this;
    }

    SliderStateProxy setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setHandleColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::handleColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStateProxy setHandleColor(const QColor& value) && {
        setHandleColor(value);
        return rebind();
    }

    SliderStateProxy& setHandleColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::handleColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStateProxy setHandleColor(const SurfaceFill& value) && {
        setHandleColor(value);
        return rebind();
    }

    SliderStateProxy& setHandleColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::handleColor());
        return *this;
    }

    SliderStateProxy setHandleColor(InheritTag) && {
        setHandleColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setHandleBorderColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::borderColor(), value);
        return *this;
    }

    SliderStateProxy setHandleBorderColor(const QColor& value) && {
        setHandleBorderColor(value);
        return rebind();
    }

    SliderStateProxy& setHandleBorderColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::borderColor());
        return *this;
    }

    SliderStateProxy setHandleBorderColor(InheritTag) && {
        setHandleBorderColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    SliderStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    SliderStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    SliderStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setMarkDotColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::markDotColor(), value);
        return *this;
    }

    SliderStateProxy setMarkDotColor(const QColor& value) && {
        setMarkDotColor(value);
        return rebind();
    }

    SliderStateProxy& setMarkDotColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::markDotColor());
        return *this;
    }

    SliderStateProxy setMarkDotColor(InheritTag) && {
        setMarkDotColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setMarkDotBorderColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::markDotBorderColor(), value);
        return *this;
    }

    SliderStateProxy setMarkDotBorderColor(const QColor& value) && {
        setMarkDotBorderColor(value);
        return rebind();
    }

    SliderStateProxy& setMarkDotBorderColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::markDotBorderColor());
        return *this;
    }

    SliderStateProxy setMarkDotBorderColor(InheritTag) && {
        setMarkDotBorderColor(Inherit);
        return rebind();
    }

    SliderStateProxy& setTickColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::tickColor(), value);
        return *this;
    }

    SliderStateProxy setTickColor(const QColor& value) && {
        setTickColor(value);
        return rebind();
    }

    SliderStateProxy& setTickColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::tickColor());
        return *this;
    }

    SliderStateProxy setTickColor(InheritTag) && {
        setTickColor(Inherit);
        return rebind();
    }
};

class SliderStyle : public SurfaceWidgetStyleBase<SliderStyle> {
public:
    explicit SliderStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<SliderStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("Slider"); }

    SliderStateProxy hover() & {
        return SliderStateProxy(storage(), StateSet(StyleState::Hover));
    }

    SliderStateProxy hover() && = delete;

    SliderStateProxy pressed() & {
        return SliderStateProxy(storage(), StateSet(StyleState::Pressed));
    }

    SliderStateProxy pressed() && = delete;

    SliderStateProxy focus() & {
        return SliderStateProxy(storage(), StateSet(StyleState::Focus));
    }

    SliderStateProxy focus() && = delete;

    SliderStateProxy disabled() & {
        return SliderStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    SliderStateProxy disabled() && = delete;

    SliderStyle& setRailColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStyle&& setRailColor(const QColor& value) && {
        setRailColor(value);
        return std::move(*this);
    }

    SliderStyle& setRailColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStyle&& setRailColor(const SurfaceFill& value) && {
        setRailColor(value);
        return std::move(*this);
    }

    SliderStyle& setRailColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    SliderStyle&& setRailColor(InheritTag) && {
        setRailColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setTrackColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::trackColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStyle&& setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    SliderStyle& setTrackColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::trackColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStyle&& setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    SliderStyle& setTrackColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::trackColor());
        return *this;
    }

    SliderStyle&& setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setHandleColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::handleColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStyle&& setHandleColor(const QColor& value) && {
        setHandleColor(value);
        return std::move(*this);
    }

    SliderStyle& setHandleColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::handleColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStyle&& setHandleColor(const SurfaceFill& value) && {
        setHandleColor(value);
        return std::move(*this);
    }

    SliderStyle& setHandleColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::handleColor());
        return *this;
    }

    SliderStyle&& setHandleColor(InheritTag) && {
        setHandleColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setHandleBorderColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::borderColor(), value);
        return *this;
    }

    SliderStyle&& setHandleBorderColor(const QColor& value) && {
        setHandleBorderColor(value);
        return std::move(*this);
    }

    SliderStyle& setHandleBorderColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::borderColor());
        return *this;
    }

    SliderStyle&& setHandleBorderColor(InheritTag) && {
        setHandleBorderColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    SliderStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    SliderStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    SliderStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setMarkDotColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::markDotColor(), value);
        return *this;
    }

    SliderStyle&& setMarkDotColor(const QColor& value) && {
        setMarkDotColor(value);
        return std::move(*this);
    }

    SliderStyle& setMarkDotColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::markDotColor());
        return *this;
    }

    SliderStyle&& setMarkDotColor(InheritTag) && {
        setMarkDotColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setMarkDotBorderColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::markDotBorderColor(), value);
        return *this;
    }

    SliderStyle&& setMarkDotBorderColor(const QColor& value) && {
        setMarkDotBorderColor(value);
        return std::move(*this);
    }

    SliderStyle& setMarkDotBorderColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::markDotBorderColor());
        return *this;
    }

    SliderStyle&& setMarkDotBorderColor(InheritTag) && {
        setMarkDotBorderColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setTickColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::tickColor(), value);
        return *this;
    }

    SliderStyle&& setTickColor(const QColor& value) && {
        setTickColor(value);
        return std::move(*this);
    }

    SliderStyle& setTickColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::tickColor());
        return *this;
    }

    SliderStyle&& setTickColor(InheritTag) && {
        setTickColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setActiveTextColor(const QColor& color) & {
        storage().setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::textColor(), color);
        return *this;
    }

    SliderStyle&& setActiveTextColor(const QColor& color) && {
        setActiveTextColor(color);
        return std::move(*this);
    }

    SliderStyle& setActiveTextColor(InheritTag) & {
        storage().clearStateProperty(StateSet(StyleState::Checked), StylePropertyNames::textColor());
        return *this;
    }

    SliderStyle&& setActiveTextColor(InheritTag) && {
        setActiveTextColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setActiveMarkDotColor(const QColor& color) & {
        storage().setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotColor(), color);
        return *this;
    }

    SliderStyle&& setActiveMarkDotColor(const QColor& color) && {
        setActiveMarkDotColor(color);
        return std::move(*this);
    }

    SliderStyle& setActiveMarkDotColor(InheritTag) & {
        storage().clearStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotColor());
        return *this;
    }

    SliderStyle&& setActiveMarkDotColor(InheritTag) && {
        setActiveMarkDotColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setActiveMarkDotBorderColor(const QColor& color) & {
        storage().setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotBorderColor(), color);
        return *this;
    }

    SliderStyle&& setActiveMarkDotBorderColor(const QColor& color) && {
        setActiveMarkDotBorderColor(color);
        return std::move(*this);
    }

    SliderStyle& setActiveMarkDotBorderColor(InheritTag) & {
        storage().clearStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotBorderColor());
        return *this;
    }

    SliderStyle&& setActiveMarkDotBorderColor(InheritTag) && {
        setActiveMarkDotBorderColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setFocusRingColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::focusRingColor(), value);
        return *this;
    }

    SliderStyle&& setFocusRingColor(const QColor& value) && {
        setFocusRingColor(value);
        return std::move(*this);
    }

    SliderStyle& setFocusRingColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::focusRingColor());
        return *this;
    }

    SliderStyle&& setFocusRingColor(InheritTag) && {
        setFocusRingColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setTooltipBackgroundColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::tooltipBackgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    SliderStyle&& setTooltipBackgroundColor(const QColor& value) && {
        setTooltipBackgroundColor(value);
        return std::move(*this);
    }

    SliderStyle& setTooltipBackgroundColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::tooltipBackgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    SliderStyle&& setTooltipBackgroundColor(const SurfaceFill& value) && {
        setTooltipBackgroundColor(value);
        return std::move(*this);
    }

    SliderStyle& setTooltipBackgroundColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::tooltipBackgroundColor());
        return *this;
    }

    SliderStyle&& setTooltipBackgroundColor(InheritTag) && {
        setTooltipBackgroundColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setTooltipTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::tooltipTextColor(), value);
        return *this;
    }

    SliderStyle&& setTooltipTextColor(const QColor& value) && {
        setTooltipTextColor(value);
        return std::move(*this);
    }

    SliderStyle& setTooltipTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::tooltipTextColor());
        return *this;
    }

    SliderStyle&& setTooltipTextColor(InheritTag) && {
        setTooltipTextColor(Inherit);
        return std::move(*this);
    }

    SliderStyle& setAnimationDuration(int value) & {
        storage().setProperty(StylePropertyNames::animationDuration(), value);
        return *this;
    }

    SliderStyle&& setAnimationDuration(int value) && {
        setAnimationDuration(value);
        return std::move(*this);
    }

    SliderStyle& setAnimationDuration(InheritTag) & {
        storage().clearProperty(StylePropertyNames::animationDuration());
        return *this;
    }

    SliderStyle&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(*this);
    }
};

} // namespace animatedwidgets
