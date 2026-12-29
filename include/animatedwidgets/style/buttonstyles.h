#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QEasingCurve>
#include <QString>
#include <QVariantMap>

#include <type_traits>
#include <utility>

namespace animatedwidgets {

class ButtonStateProxy : public StateStyleProxy<ButtonStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<ButtonStateProxy, WidgetStyleData>;

    ButtonStateProxy(WidgetStyleData& storage, StateSet states);

    ButtonStateProxy(const ButtonStateProxy&) = delete;
    ButtonStateProxy(ButtonStateProxy&&) = delete;
    ButtonStateProxy& operator=(const ButtonStateProxy&) = delete;
    ButtonStateProxy& operator=(ButtonStateProxy&&) = delete;

    ButtonStateProxy hover() const;
    ButtonStateProxy pressed() const;
    ButtonStateProxy focus() const;
    ButtonStateProxy checked() const;
    ButtonStateProxy disabled() const;

    ButtonStateProxy& setBackgroundColor(const QColor& color) &;
    ButtonStateProxy setBackgroundColor(const QColor& color) &&;
    ButtonStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    ButtonStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    ButtonStateProxy& setBackgroundColor(InheritTag) &;
    ButtonStateProxy setBackgroundColor(InheritTag) &&;

    ButtonStateProxy& setBorderColor(const QColor& color) &;
    ButtonStateProxy setBorderColor(const QColor& color) &&;
    ButtonStateProxy& setBorderColor(InheritTag) &;
    ButtonStateProxy setBorderColor(InheritTag) &&;

    ButtonStateProxy& setBorderWidth(qreal width) &;
    ButtonStateProxy setBorderWidth(qreal width) &&;
    ButtonStateProxy& setBorderWidth(InheritTag) &;
    ButtonStateProxy setBorderWidth(InheritTag) &&;

    ButtonStateProxy& setTextColor(const QColor& color) &;
    ButtonStateProxy setTextColor(const QColor& color) &&;
    ButtonStateProxy& setTextColor(InheritTag) &;
    ButtonStateProxy setTextColor(InheritTag) &&;
};

template <typename Derived>
class ButtonStyleBase : public WidgetStyleTag {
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

    ButtonStateProxy hover() & {
        return ButtonStateProxy(m_data, StateSet(StyleState::Hover));
    }

    ButtonStateProxy hover() && = delete;

    ButtonStateProxy pressed() & {
        return ButtonStateProxy(m_data, StateSet(StyleState::Pressed));
    }

    ButtonStateProxy pressed() && = delete;

    ButtonStateProxy focus() & {
        return ButtonStateProxy(m_data, StateSet(StyleState::Focus));
    }

    ButtonStateProxy focus() && = delete;

    ButtonStateProxy checked() & {
        return ButtonStateProxy(m_data, StateSet(StyleState::Checked));
    }

    ButtonStateProxy checked() && = delete;

    ButtonStateProxy disabled() & {
        return ButtonStateProxy(m_data, StateSet(StyleState::Disabled));
    }

    ButtonStateProxy disabled() && = delete;

    Derived& setBackgroundColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(color));
        return self();
    }

    Derived&& setBackgroundColor(const QColor& color) && {
        setBackgroundColor(color);
        return std::move(self());
    }

    Derived& setBackgroundColor(const SurfaceFill& fill) & {
        m_data.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
        return self();
    }

    Derived&& setBackgroundColor(const SurfaceFill& fill) && {
        setBackgroundColor(fill);
        return std::move(self());
    }

    Derived& setBackgroundColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::backgroundColor());
        return self();
    }

    Derived&& setBackgroundColor(InheritTag) && {
        setBackgroundColor(Inherit);
        return std::move(self());
    }

    Derived& setBorderColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::borderColor(), color);
        return self();
    }

    Derived&& setBorderColor(const QColor& color) && {
        setBorderColor(color);
        return std::move(self());
    }

    Derived& setBorderColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::borderColor());
        return self();
    }

    Derived&& setBorderColor(InheritTag) && {
        setBorderColor(Inherit);
        return std::move(self());
    }

    Derived& setBorderWidth(qreal width) & {
        m_data.setProperty(StylePropertyNames::borderWidth(), width);
        return self();
    }

    Derived&& setBorderWidth(qreal width) && {
        setBorderWidth(width);
        return std::move(self());
    }

    Derived& setBorderWidth(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::borderWidth());
        return self();
    }

    Derived&& setBorderWidth(InheritTag) && {
        setBorderWidth(Inherit);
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

    Derived& setCornerRadius(int radius) & {
        m_data.setProperty(StylePropertyNames::cornerRadius(), radius);
        return self();
    }

    Derived&& setCornerRadius(int radius) && {
        setCornerRadius(radius);
        return std::move(self());
    }

    Derived& setCornerRadius(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::cornerRadius());
        return self();
    }

    Derived&& setCornerRadius(InheritTag) && {
        setCornerRadius(Inherit);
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

    Derived& setEasingCurve(QEasingCurve::Type curve) & {
        m_data.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));
        return self();
    }

    Derived&& setEasingCurve(QEasingCurve::Type curve) && {
        setEasingCurve(curve);
        return std::move(self());
    }

    Derived& setEasingCurve(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::easingCurve());
        return self();
    }

    Derived&& setEasingCurve(InheritTag) && {
        setEasingCurve(Inherit);
        return std::move(self());
    }

    Derived& setHoverIntensity(qreal intensity) & {
        m_data.setProperty(StylePropertyNames::hoverIntensity(), intensity);
        return self();
    }

    Derived&& setHoverIntensity(qreal intensity) && {
        setHoverIntensity(intensity);
        return std::move(self());
    }

    Derived& setHoverIntensity(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::hoverIntensity());
        return self();
    }

    Derived&& setHoverIntensity(InheritTag) && {
        setHoverIntensity(Inherit);
        return std::move(self());
    }

    Derived& setPressedIntensity(qreal intensity) & {
        m_data.setProperty(StylePropertyNames::pressedIntensity(), intensity);
        return self();
    }

    Derived&& setPressedIntensity(qreal intensity) && {
        setPressedIntensity(intensity);
        return std::move(self());
    }

    Derived& setPressedIntensity(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::pressedIntensity());
        return self();
    }

    Derived&& setPressedIntensity(InheritTag) && {
        setPressedIntensity(Inherit);
        return std::move(self());
    }

    Derived& setCheckedIntensity(qreal intensity) & {
        m_data.setProperty(StylePropertyNames::checkedIntensity(), intensity);
        return self();
    }

    Derived&& setCheckedIntensity(qreal intensity) && {
        setCheckedIntensity(intensity);
        return std::move(self());
    }

    Derived& setCheckedIntensity(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::checkedIntensity());
        return self();
    }

    Derived&& setCheckedIntensity(InheritTag) && {
        setCheckedIntensity(Inherit);
        return std::move(self());
    }

    Derived& setDisabledOpacity(qreal opacity) & {
        m_data.setProperty(StylePropertyNames::disabledOpacity(), opacity);
        return self();
    }

    Derived&& setDisabledOpacity(qreal opacity) && {
        setDisabledOpacity(opacity);
        return std::move(self());
    }

    Derived& setDisabledOpacity(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::disabledOpacity());
        return self();
    }

    Derived&& setDisabledOpacity(InheritTag) && {
        setDisabledOpacity(Inherit);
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

    Derived& setIconSpacing(int spacing) & {
        m_data.setProperty(StylePropertyNames::iconSpacing(), spacing);
        return self();
    }

    Derived&& setIconSpacing(int spacing) && {
        setIconSpacing(spacing);
        return std::move(self());
    }

    Derived& setIconSpacing(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::iconSpacing());
        return self();
    }

    Derived&& setIconSpacing(InheritTag) && {
        setIconSpacing(Inherit);
        return std::move(self());
    }

    Derived& setRenderer(const QString& rendererId, const QVariantMap& properties = {}) & {
        m_data.setRenderer(RendererRef::byId(rendererId, properties));
        return self();
    }

    Derived&& setRenderer(const QString& rendererId, const QVariantMap& properties = {}) && {
        setRenderer(rendererId, properties);
        return std::move(self());
    }

    template <typename RendererT>
    Derived& setRenderer(const QVariantMap& properties = {}) & {
        m_data.setRenderer(RendererRef::byType<RendererT>(properties));
        return self();
    }

    template <typename RendererT>
    Derived&& setRenderer(const QVariantMap& properties = {}) && {
        setRenderer<RendererT>(properties);
        return std::move(self());
    }

    Derived& setRenderer(const RendererRef& renderer) & {
        m_data.setRenderer(renderer);
        return self();
    }

    Derived&& setRenderer(const RendererRef& renderer) && {
        setRenderer(renderer);
        return std::move(self());
    }

    Derived& setRenderer(InheritTag) & {
        m_data.clearRenderer();
        return self();
    }

    Derived&& setRenderer(InheritTag) && {
        setRenderer(Inherit);
        return std::move(self());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived& add(const EffectT& effect) & {
        m_data.setEffect(effect.styleData());
        return self();
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived&& add(const EffectT& effect) && {
        add(effect);
        return std::move(self());
    }

    Derived& addEffect(const EffectStyleData& effect) & {
        m_data.setEffect(effect);
        return self();
    }

    Derived&& addEffect(const EffectStyleData& effect) && {
        addEffect(effect);
        return std::move(self());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived& disable() & {
        m_data.disableEffect(EffectT::staticEffectId());
        return self();
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived&& disable() && {
        disable<EffectT>();
        return std::move(self());
    }

    Derived& disableEffect(const QString& effectId) & {
        m_data.disableEffect(effectId);
        return self();
    }

    Derived&& disableEffect(const QString& effectId) && {
        disableEffect(effectId);
        return std::move(self());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived& remove() & {
        m_data.removeEffect(EffectT::staticEffectId());
        return self();
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Derived&& remove() && {
        remove<EffectT>();
        return std::move(self());
    }

    Derived& removeEffect(const QString& effectId) & {
        m_data.removeEffect(effectId);
        return self();
    }

    Derived&& removeEffect(const QString& effectId) && {
        removeEffect(effectId);
        return std::move(self());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    bool contains() const {
        return m_data.containsEffect(EffectT::staticEffectId());
    }

    bool containsEffect(const QString& effectId) const {
        return m_data.containsEffect(effectId);
    }

    bool operator==(const Derived& other) const {
        return m_data == other.m_data;
    }

    bool operator!=(const Derived& other) const {
        return m_data != other.m_data;
    }

protected:
    ButtonStyleBase(const QString& widgetType, const QString& role = {})
        : m_data(StyleTargetKey::make(widgetType, role))
    {
    }

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

private:
    WidgetStyleData m_data;
};

class ButtonStyle : public ButtonStyleBase<ButtonStyle> {
public:
    explicit ButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class FilledButtonStyle : public ButtonStyleBase<FilledButtonStyle> {
public:
    explicit FilledButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class OutlineButtonStyle : public ButtonStyleBase<OutlineButtonStyle> {
public:
    explicit OutlineButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class BorderedButtonStyle : public ButtonStyleBase<BorderedButtonStyle> {
public:
    explicit BorderedButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class HoverButtonStyle : public ButtonStyleBase<HoverButtonStyle> {
public:
    explicit HoverButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class FilledIconButtonStyle : public ButtonStyleBase<FilledIconButtonStyle> {
public:
    explicit FilledIconButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class OutlineIconButtonStyle : public ButtonStyleBase<OutlineIconButtonStyle> {
public:
    explicit OutlineIconButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class BorderedIconButtonStyle : public ButtonStyleBase<BorderedIconButtonStyle> {
public:
    explicit BorderedIconButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

class HoverIconButtonStyle : public ButtonStyleBase<HoverIconButtonStyle> {
public:
    explicit HoverIconButtonStyle(const QString& role = {});
    static QString staticWidgetType();
};

} // namespace animatedwidgets
