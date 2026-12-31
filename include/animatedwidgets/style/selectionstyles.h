#pragma once

#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QString>

#include <utility>

namespace animatedwidgets {

class SelectionStateProxy : public StateStyleProxy<SelectionStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<SelectionStateProxy, WidgetStyleData>;

    SelectionStateProxy(WidgetStyleData& storage, StateSet states);

    SelectionStateProxy(const SelectionStateProxy&) = delete;
    SelectionStateProxy(SelectionStateProxy&&) = delete;
    SelectionStateProxy& operator=(const SelectionStateProxy&) = delete;
    SelectionStateProxy& operator=(SelectionStateProxy&&) = delete;

    SelectionStateProxy hover() const;
    SelectionStateProxy pressed() const;
    SelectionStateProxy checked() const;
    SelectionStateProxy focus() const;
    SelectionStateProxy disabled() const;

    SelectionStateProxy& setCheckedIconColor(const QColor& color) &;
    SelectionStateProxy setCheckedIconColor(const QColor& color) &&;
    SelectionStateProxy& setCheckedIconColor(InheritTag) &;
    SelectionStateProxy setCheckedIconColor(InheritTag) &&;

    SelectionStateProxy& setUncheckedIconColor(const QColor& color) &;
    SelectionStateProxy setUncheckedIconColor(const QColor& color) &&;
    SelectionStateProxy& setUncheckedIconColor(InheritTag) &;
    SelectionStateProxy setUncheckedIconColor(InheritTag) &&;

    SelectionStateProxy& setTextColor(const QColor& color) &;
    SelectionStateProxy setTextColor(const QColor& color) &&;
    SelectionStateProxy& setTextColor(InheritTag) &;
    SelectionStateProxy setTextColor(InheritTag) &&;
};

class CheckBoxStateProxy : public StateStyleProxy<CheckBoxStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<CheckBoxStateProxy, WidgetStyleData>;

    CheckBoxStateProxy(WidgetStyleData& storage, StateSet states);

    CheckBoxStateProxy(const CheckBoxStateProxy&) = delete;
    CheckBoxStateProxy(CheckBoxStateProxy&&) = delete;
    CheckBoxStateProxy& operator=(const CheckBoxStateProxy&) = delete;
    CheckBoxStateProxy& operator=(CheckBoxStateProxy&&) = delete;

    CheckBoxStateProxy hover() const;
    CheckBoxStateProxy pressed() const;
    CheckBoxStateProxy checked() const;
    CheckBoxStateProxy focus() const;
    CheckBoxStateProxy disabled() const;

    CheckBoxStateProxy& setCheckedIconColor(const QColor& color) &;
    CheckBoxStateProxy setCheckedIconColor(const QColor& color) &&;
    CheckBoxStateProxy& setCheckedIconColor(InheritTag) &;
    CheckBoxStateProxy setCheckedIconColor(InheritTag) &&;

    CheckBoxStateProxy& setUncheckedIconColor(const QColor& color) &;
    CheckBoxStateProxy setUncheckedIconColor(const QColor& color) &&;
    CheckBoxStateProxy& setUncheckedIconColor(InheritTag) &;
    CheckBoxStateProxy setUncheckedIconColor(InheritTag) &&;

    CheckBoxStateProxy& setPartiallyCheckedIconColor(const QColor& color) &;
    CheckBoxStateProxy setPartiallyCheckedIconColor(const QColor& color) &&;
    CheckBoxStateProxy& setPartiallyCheckedIconColor(InheritTag) &;
    CheckBoxStateProxy setPartiallyCheckedIconColor(InheritTag) &&;

    CheckBoxStateProxy& setTextColor(const QColor& color) &;
    CheckBoxStateProxy setTextColor(const QColor& color) &&;
    CheckBoxStateProxy& setTextColor(InheritTag) &;
    CheckBoxStateProxy setTextColor(InheritTag) &&;
};

template <typename Derived, typename StateProxy = SelectionStateProxy>
class SelectionStyleBase : public WidgetStyleTag {
public:
    StyleTargetKey target() const {
        return m_data.target();
    }

    QString widgetType() const {
        return m_data.target().widgetType;
    }

    QString role() const {
        return m_data.target().role;
    }

    const WidgetStyleData& styleData() const {
        return m_data;
    }

    StateProxy hover() & {
        return StateProxy(m_data, StateSet(StyleState::Hover));
    }

    StateProxy hover() && = delete;

    StateProxy pressed() & {
        return StateProxy(m_data, StateSet(StyleState::Pressed));
    }

    StateProxy pressed() && = delete;

    StateProxy checked() & {
        return StateProxy(m_data, StateSet(StyleState::Checked));
    }

    StateProxy checked() && = delete;

    StateProxy focus() & {
        return StateProxy(m_data, StateSet(StyleState::Focus));
    }

    StateProxy focus() && = delete;

    StateProxy disabled() & {
        return StateProxy(m_data, StateSet(StyleState::Disabled));
    }

    StateProxy disabled() && = delete;

    Derived& setCheckedIconColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::checkedIconColor(), color);
        return self();
    }

    Derived&& setCheckedIconColor(const QColor& color) && {
        setCheckedIconColor(color);
        return std::move(self());
    }

    Derived& setCheckedIconColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::checkedIconColor());
        return self();
    }

    Derived&& setCheckedIconColor(InheritTag) && {
        setCheckedIconColor(Inherit);
        return std::move(self());
    }

    Derived& setUncheckedIconColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::uncheckedIconColor(), color);
        return self();
    }

    Derived&& setUncheckedIconColor(const QColor& color) && {
        setUncheckedIconColor(color);
        return std::move(self());
    }

    Derived& setUncheckedIconColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::uncheckedIconColor());
        return self();
    }

    Derived&& setUncheckedIconColor(InheritTag) && {
        setUncheckedIconColor(Inherit);
        return std::move(self());
    }

    Derived& setTextColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::textColor(), color);
        return self();
    }

    Derived&& setTextColor(const QColor& color) && {
        setTextColor(color);
        return std::move(self());
    }

    Derived& setTextColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::textColor());
        return self();
    }

    Derived&& setTextColor(InheritTag) && {
        setTextColor(Inherit);
        return std::move(self());
    }

    Derived& setAnimationDuration(int milliseconds) & {
        m_data.setProperty(StylePropertyNames::animationDuration(), milliseconds);
        return self();
    }

    Derived&& setAnimationDuration(int milliseconds) && {
        setAnimationDuration(milliseconds);
        return std::move(self());
    }

    Derived& setAnimationDuration(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::animationDuration());
        return self();
    }

    Derived&& setAnimationDuration(InheritTag) && {
        setAnimationDuration(Inherit);
        return std::move(self());
    }

    Derived& setIconHint(bool enabled) & {
        m_data.setProperty(StylePropertyNames::iconHint(), enabled);
        return self();
    }

    Derived&& setIconHint(bool enabled) && {
        setIconHint(enabled);
        return std::move(self());
    }

    Derived& setIconHint(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::iconHint());
        return self();
    }

    Derived&& setIconHint(InheritTag) && {
        setIconHint(Inherit);
        return std::move(self());
    }

    bool operator==(const Derived& other) const {
        return m_data == other.m_data;
    }

    bool operator!=(const Derived& other) const {
        return m_data != other.m_data;
    }

protected:
    SelectionStyleBase(const QString& widgetType, const QString& role = {})
        : m_data(StyleTargetKey::make(widgetType, role))
    {
    }

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    WidgetStyleData& storage() {
        return m_data;
    }

private:
    WidgetStyleData m_data;
};

class SelectionStyle : public SelectionStyleBase<SelectionStyle, SelectionStateProxy> {
public:
    static QString staticWidgetType();
    explicit SelectionStyle(const QString& role = {});
};

class CheckBoxStyle : public SelectionStyleBase<CheckBoxStyle, CheckBoxStateProxy> {
public:
    static QString staticWidgetType();
    explicit CheckBoxStyle(const QString& role = {});

    CheckBoxStyle& setPartiallyCheckedIconColor(const QColor& color) &;
    CheckBoxStyle&& setPartiallyCheckedIconColor(const QColor& color) &&;
    CheckBoxStyle& setPartiallyCheckedIconColor(InheritTag) &;
    CheckBoxStyle&& setPartiallyCheckedIconColor(InheritTag) &&;
};

class RadioButtonStyle : public SelectionStyleBase<RadioButtonStyle, SelectionStateProxy> {
public:
    static QString staticWidgetType();
    explicit RadioButtonStyle(const QString& role = {});
};

} // namespace animatedwidgets
