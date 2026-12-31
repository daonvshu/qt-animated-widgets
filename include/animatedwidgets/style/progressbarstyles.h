#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

class ProgressBarStateProxy : public StateStyleProxy<ProgressBarStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<ProgressBarStateProxy, WidgetStyleData>::StateStyleProxy;

    ProgressBarStateProxy disabled() const { return withState(StyleState::Disabled); }

    ProgressBarStateProxy& setTrackColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStateProxy setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setTrackColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStateProxy setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setTrackColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    ProgressBarStateProxy setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return rebind();
    }

    ProgressBarStateProxy& setProgressColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::progressColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStateProxy setProgressColor(const QColor& value) && {
        setProgressColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setProgressColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::progressColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStateProxy setProgressColor(const SurfaceFill& value) && {
        setProgressColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setProgressColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::progressColor());
        return *this;
    }

    ProgressBarStateProxy setProgressColor(InheritTag) && {
        setProgressColor(Inherit);
        return rebind();
    }

    ProgressBarStateProxy& setBorderColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::borderColor(), value);
        return *this;
    }

    ProgressBarStateProxy setBorderColor(const QColor& value) && {
        setBorderColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setBorderColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::borderColor());
        return *this;
    }

    ProgressBarStateProxy setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return rebind();
    }

    ProgressBarStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    ProgressBarStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    ProgressBarStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    ProgressBarStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class ProgressBarStyle : public SurfaceWidgetStyleBase<ProgressBarStyle> {
public:
    explicit ProgressBarStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<ProgressBarStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("ProgressBar"); }

    ProgressBarStateProxy disabled() & {
        return ProgressBarStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    ProgressBarStateProxy disabled() && = delete;

    ProgressBarStyle& setTrackColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setTrackColor(const QColor& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setTrackColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setTrackColor(const SurfaceFill& value) && {
        setTrackColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setTrackColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    ProgressBarStyle&& setTrackColor(InheritTag) && {
        setTrackColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setProgressColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::progressColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setProgressColor(const QColor& value) && {
        setProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setProgressColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::progressColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setProgressColor(const SurfaceFill& value) && {
        setProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setProgressColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::progressColor());
        return *this;
    }

    ProgressBarStyle&& setProgressColor(InheritTag) && {
        setProgressColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setBorderColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::borderColor(), value);
        return *this;
    }

    ProgressBarStyle&& setBorderColor(const QColor& value) && {
        setBorderColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setBorderColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::borderColor());
        return *this;
    }

    ProgressBarStyle&& setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    ProgressBarStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    ProgressBarStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setSuccessProgressColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::successProgressColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setSuccessProgressColor(const QColor& value) && {
        setSuccessProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setSuccessProgressColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::successProgressColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setSuccessProgressColor(const SurfaceFill& value) && {
        setSuccessProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setSuccessProgressColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::successProgressColor());
        return *this;
    }

    ProgressBarStyle&& setSuccessProgressColor(InheritTag) && {
        setSuccessProgressColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setWarningProgressColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::warningProgressColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setWarningProgressColor(const QColor& value) && {
        setWarningProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setWarningProgressColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::warningProgressColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setWarningProgressColor(const SurfaceFill& value) && {
        setWarningProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setWarningProgressColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::warningProgressColor());
        return *this;
    }

    ProgressBarStyle&& setWarningProgressColor(InheritTag) && {
        setWarningProgressColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setErrorProgressColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::errorProgressColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setErrorProgressColor(const QColor& value) && {
        setErrorProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setErrorProgressColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::errorProgressColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setErrorProgressColor(const SurfaceFill& value) && {
        setErrorProgressColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setErrorProgressColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::errorProgressColor());
        return *this;
    }

    ProgressBarStyle&& setErrorProgressColor(InheritTag) && {
        setErrorProgressColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setBufferColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::bufferColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    ProgressBarStyle&& setBufferColor(const QColor& value) && {
        setBufferColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setBufferColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::bufferColor(), QVariant::fromValue(value));
        return *this;
    }

    ProgressBarStyle&& setBufferColor(const SurfaceFill& value) && {
        setBufferColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setBufferColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::bufferColor());
        return *this;
    }

    ProgressBarStyle&& setBufferColor(InheritTag) && {
        setBufferColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setInsideTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::insideTextColor(), value);
        return *this;
    }

    ProgressBarStyle&& setInsideTextColor(const QColor& value) && {
        setInsideTextColor(value);
        return std::move(*this);
    }

    ProgressBarStyle& setInsideTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::insideTextColor());
        return *this;
    }

    ProgressBarStyle&& setInsideTextColor(InheritTag) && {
        setInsideTextColor(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setCornerRadius(int value) & {
        storage().setProperty(StylePropertyNames::cornerRadius(), value);
        return *this;
    }

    ProgressBarStyle&& setCornerRadius(int value) && {
        setCornerRadius(value);
        return std::move(*this);
    }

    ProgressBarStyle& setCornerRadius(InheritTag) & {
        storage().clearProperty(StylePropertyNames::cornerRadius());
        return *this;
    }

    ProgressBarStyle&& setCornerRadius(InheritTag) && {
        setCornerRadius(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setBorderWidth(qreal value) & {
        storage().setProperty(StylePropertyNames::borderWidth(), value);
        return *this;
    }

    ProgressBarStyle&& setBorderWidth(qreal value) && {
        setBorderWidth(value);
        return std::move(*this);
    }

    ProgressBarStyle& setBorderWidth(InheritTag) & {
        storage().clearProperty(StylePropertyNames::borderWidth());
        return *this;
    }

    ProgressBarStyle&& setBorderWidth(InheritTag) && {
        setBorderWidth(Inherit);
        return std::move(*this);
    }

    ProgressBarStyle& setAnimationDuration(int value) & {
        storage().setProperty(StylePropertyNames::animationDuration(), value);
        return *this;
    }

    ProgressBarStyle&& setAnimationDuration(int value) && {
        setAnimationDuration(value);
        return std::move(*this);
    }

    ProgressBarStyle& setAnimationDuration(InheritTag) & {
        storage().clearProperty(StylePropertyNames::animationDuration());
        return *this;
    }

    ProgressBarStyle&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(*this);
    }
};

} // namespace animatedwidgets
