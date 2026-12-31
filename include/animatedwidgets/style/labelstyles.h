#pragma once

#include "animatedwidgets/style/containerstyles.h"

namespace animatedwidgets {

template <typename Derived>
class LabelStyleBase : public WidgetStyleTag {
public:
    StyleTargetKey target() const { return m_data.target(); }

    QString widgetType() const { return target().widgetType; }

    QString role() const { return target().role; }

    const WidgetStyleData& styleData() const { return m_data; }

    bool operator==(const Derived& other) const { return m_data == other.styleData(); }

    bool operator!=(const Derived& other) const { return !(*this == other); }

protected:
    LabelStyleBase(const QString& type, const QString& role)
        : m_data(StyleTargetKey::make(type, role))
    {
    }

    WidgetStyleData& storage() { return m_data; }

private:
    WidgetStyleData m_data;
};

class TagStateProxy : public StateStyleProxy<TagStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<TagStateProxy, WidgetStyleData>::StateStyleProxy;

    TagStateProxy disabled() const { return withState(StyleState::Disabled); }

    TagStateProxy& setBackgroundColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    TagStateProxy setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    TagStateProxy& setBackgroundColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    TagStateProxy setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    TagStateProxy& setBackgroundColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    TagStateProxy setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return rebind();
    }

    TagStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    TagStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    TagStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    TagStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }

    TagStateProxy& setBorderColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::borderColor(), value);
        return *this;
    }

    TagStateProxy setBorderColor(const QColor& value) && {
        setBorderColor(value);
        return rebind();
    }

    TagStateProxy& setBorderColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::borderColor());
        return *this;
    }

    TagStateProxy setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return rebind();
    }
};

class TagStyle : public SurfaceWidgetStyleBase<TagStyle> {
public:
    explicit TagStyle(const QString& role = {})
        : SurfaceWidgetStyleBase<TagStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("Tag"); }

    TagStateProxy disabled() & {
        return TagStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    TagStateProxy disabled() && = delete;

    TagStyle& setBackgroundColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    TagStyle&& setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    TagStyle& setBackgroundColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    TagStyle&& setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    TagStyle& setBackgroundColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    TagStyle&& setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return std::move(*this);
    }

    TagStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    TagStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    TagStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    TagStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }

    TagStyle& setBorderColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::borderColor(), value);
        return *this;
    }

    TagStyle&& setBorderColor(const QColor& value) && {
        setBorderColor(value);
        return std::move(*this);
    }

    TagStyle& setBorderColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::borderColor());
        return *this;
    }

    TagStyle&& setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return std::move(*this);
    }

    TagStyle& setCornerRadius(int value) & {
        storage().setProperty(StylePropertyNames::cornerRadius(), value);
        return *this;
    }

    TagStyle&& setCornerRadius(int value) && {
        setCornerRadius(value);
        return std::move(*this);
    }

    TagStyle& setCornerRadius(InheritTag) & {
        storage().clearProperty(StylePropertyNames::cornerRadius());
        return *this;
    }

    TagStyle&& setCornerRadius(InheritTag) && {
        setCornerRadius(Inherit);
        return std::move(*this);
    }

    TagStyle& setBorderWidth(qreal value) & {
        storage().setProperty(StylePropertyNames::borderWidth(), value);
        return *this;
    }

    TagStyle&& setBorderWidth(qreal value) && {
        setBorderWidth(value);
        return std::move(*this);
    }

    TagStyle& setBorderWidth(InheritTag) & {
        storage().clearProperty(StylePropertyNames::borderWidth());
        return *this;
    }

    TagStyle&& setBorderWidth(InheritTag) && {
        setBorderWidth(Inherit);
        return std::move(*this);
    }

    TagStyle& setIconHint(bool value) & {
        storage().setProperty(StylePropertyNames::iconHint(), value);
        return *this;
    }

    TagStyle&& setIconHint(bool value) && {
        setIconHint(value);
        return std::move(*this);
    }

    TagStyle& setIconHint(InheritTag) & {
        storage().clearProperty(StylePropertyNames::iconHint());
        return *this;
    }

    TagStyle&& setIconHint(InheritTag) && {
        setIconHint(Inherit);
        return std::move(*this);
    }
};

class LabelStateProxy : public StateStyleProxy<LabelStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<LabelStateProxy, WidgetStyleData>::StateStyleProxy;

    LabelStateProxy disabled() const { return withState(StyleState::Disabled); }

    LabelStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    LabelStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    LabelStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    LabelStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class LabelStyle : public LabelStyleBase<LabelStyle> {
public:
    explicit LabelStyle(const QString& role = {})
        : LabelStyleBase<LabelStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("Label"); }

    LabelStateProxy disabled() & {
        return LabelStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    LabelStateProxy disabled() && = delete;

    LabelStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    LabelStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    LabelStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    LabelStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }
};

class IconLabelStateProxy : public StateStyleProxy<IconLabelStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<IconLabelStateProxy, WidgetStyleData>::StateStyleProxy;

    IconLabelStateProxy disabled() const { return withState(StyleState::Disabled); }

    IconLabelStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    IconLabelStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    IconLabelStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    IconLabelStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class IconLabelStyle : public LabelStyleBase<IconLabelStyle> {
public:
    explicit IconLabelStyle(const QString& role = {})
        : LabelStyleBase<IconLabelStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("IconLabel"); }

    IconLabelStateProxy disabled() & {
        return IconLabelStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    IconLabelStateProxy disabled() && = delete;

    IconLabelStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    IconLabelStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    IconLabelStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    IconLabelStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }
};

class ClickableIconLabelStateProxy : public StateStyleProxy<ClickableIconLabelStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<ClickableIconLabelStateProxy, WidgetStyleData>::StateStyleProxy;

    ClickableIconLabelStateProxy hover() const { return withState(StyleState::Hover); }

    ClickableIconLabelStateProxy pressed() const { return withState(StyleState::Pressed); }

    ClickableIconLabelStateProxy checked() const { return withState(StyleState::Checked); }

    ClickableIconLabelStateProxy disabled() const { return withState(StyleState::Disabled); }

    ClickableIconLabelStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    ClickableIconLabelStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    ClickableIconLabelStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    ClickableIconLabelStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class ClickableIconLabelStyle : public LabelStyleBase<ClickableIconLabelStyle> {
public:
    explicit ClickableIconLabelStyle(const QString& role = {})
        : LabelStyleBase<ClickableIconLabelStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("ClickableIconLabel"); }

    ClickableIconLabelStateProxy hover() & {
        return ClickableIconLabelStateProxy(storage(), StateSet(StyleState::Hover));
    }

    ClickableIconLabelStateProxy hover() && = delete;

    ClickableIconLabelStateProxy pressed() & {
        return ClickableIconLabelStateProxy(storage(), StateSet(StyleState::Pressed));
    }

    ClickableIconLabelStateProxy pressed() && = delete;

    ClickableIconLabelStateProxy checked() & {
        return ClickableIconLabelStateProxy(storage(), StateSet(StyleState::Checked));
    }

    ClickableIconLabelStateProxy checked() && = delete;

    ClickableIconLabelStateProxy disabled() & {
        return ClickableIconLabelStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    ClickableIconLabelStateProxy disabled() && = delete;

    ClickableIconLabelStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    ClickableIconLabelStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    ClickableIconLabelStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    ClickableIconLabelStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }

    ClickableIconLabelStyle& setAnimationDuration(int value) & {
        storage().setProperty(StylePropertyNames::animationDuration(), value);
        return *this;
    }

    ClickableIconLabelStyle&& setAnimationDuration(int value) && {
        setAnimationDuration(value);
        return std::move(*this);
    }

    ClickableIconLabelStyle& setAnimationDuration(InheritTag) & {
        storage().clearProperty(StylePropertyNames::animationDuration());
        return *this;
    }

    ClickableIconLabelStyle&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(*this);
    }
};

class MultilineLabelStateProxy : public StateStyleProxy<MultilineLabelStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<MultilineLabelStateProxy, WidgetStyleData>::StateStyleProxy;

    MultilineLabelStateProxy disabled() const { return withState(StyleState::Disabled); }

    MultilineLabelStateProxy& setBackgroundColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    MultilineLabelStateProxy setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    MultilineLabelStateProxy& setBackgroundColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    MultilineLabelStateProxy setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    MultilineLabelStateProxy& setBackgroundColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    MultilineLabelStateProxy setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return rebind();
    }

    MultilineLabelStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    MultilineLabelStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    MultilineLabelStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    MultilineLabelStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class MultilineLabelStyle : public LabelStyleBase<MultilineLabelStyle> {
public:
    explicit MultilineLabelStyle(const QString& role = {})
        : LabelStyleBase<MultilineLabelStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("MultilineLabel"); }

    MultilineLabelStateProxy disabled() & {
        return MultilineLabelStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    MultilineLabelStateProxy disabled() && = delete;

    MultilineLabelStyle& setBackgroundColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    MultilineLabelStyle&& setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    MultilineLabelStyle& setBackgroundColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    MultilineLabelStyle&& setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    MultilineLabelStyle& setBackgroundColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    MultilineLabelStyle&& setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return std::move(*this);
    }

    MultilineLabelStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    MultilineLabelStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    MultilineLabelStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    MultilineLabelStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }
};

class MarqueeLabelStateProxy : public StateStyleProxy<MarqueeLabelStateProxy, WidgetStyleData> {
public:
    using StateStyleProxy<MarqueeLabelStateProxy, WidgetStyleData>::StateStyleProxy;

    MarqueeLabelStateProxy disabled() const { return withState(StyleState::Disabled); }

    MarqueeLabelStateProxy& setBackgroundColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    MarqueeLabelStateProxy setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    MarqueeLabelStateProxy& setBackgroundColor(const SurfaceFill& value) & {
        storage().setStateProperty(states(), StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    MarqueeLabelStateProxy setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return rebind();
    }

    MarqueeLabelStateProxy& setBackgroundColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::backgroundColor());
        return *this;
    }

    MarqueeLabelStateProxy setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return rebind();
    }

    MarqueeLabelStateProxy& setTextColor(const QColor& value) & {
        storage().setStateProperty(states(), StylePropertyNames::textColor(), value);
        return *this;
    }

    MarqueeLabelStateProxy setTextColor(const QColor& value) && {
        setTextColor(value);
        return rebind();
    }

    MarqueeLabelStateProxy& setTextColor(InheritTag) & {
        storage().clearStateProperty(states(), StylePropertyNames::textColor());
        return *this;
    }

    MarqueeLabelStateProxy setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return rebind();
    }
};

class MarqueeLabelStyle : public LabelStyleBase<MarqueeLabelStyle> {
public:
    explicit MarqueeLabelStyle(const QString& role = {})
        : LabelStyleBase<MarqueeLabelStyle>(staticWidgetType(), role)
    {
    }

    static QString staticWidgetType() { return QStringLiteral("MarqueeLabel"); }

    MarqueeLabelStateProxy disabled() & {
        return MarqueeLabelStateProxy(storage(), StateSet(StyleState::Disabled));
    }

    MarqueeLabelStateProxy disabled() && = delete;

    MarqueeLabelStyle& setBackgroundColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(value));
        return *this;
    }

    MarqueeLabelStyle&& setBackgroundColor(const QColor& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    MarqueeLabelStyle& setBackgroundColor(const SurfaceFill& value) & {
        storage().setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(value));
        return *this;
    }

    MarqueeLabelStyle&& setBackgroundColor(const SurfaceFill& value) && {
        setBackgroundColor(value);
        return std::move(*this);
    }

    MarqueeLabelStyle& setBackgroundColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::backgroundColor());
        return *this;
    }

    MarqueeLabelStyle&& setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return std::move(*this);
    }

    MarqueeLabelStyle& setTextColor(const QColor& value) & {
        storage().setProperty(StylePropertyNames::textColor(), value);
        return *this;
    }

    MarqueeLabelStyle&& setTextColor(const QColor& value) && {
        setTextColor(value);
        return std::move(*this);
    }

    MarqueeLabelStyle& setTextColor(InheritTag) & {
        storage().clearProperty(StylePropertyNames::textColor());
        return *this;
    }

    MarqueeLabelStyle&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(*this);
    }
};

} // namespace animatedwidgets
