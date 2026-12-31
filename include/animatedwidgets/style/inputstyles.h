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

class InputStateProxy : public StateStyleProxy<InputStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<InputStateProxy, WidgetStyleData>;

    InputStateProxy(WidgetStyleData& storage, StateSet states);

    InputStateProxy(const InputStateProxy&) = delete;
    InputStateProxy(InputStateProxy&&) = delete;
    InputStateProxy& operator=(const InputStateProxy&) = delete;
    InputStateProxy& operator=(InputStateProxy&&) = delete;

    InputStateProxy hover() const;
    InputStateProxy focus() const;
    InputStateProxy readOnly() const;
    InputStateProxy error() const;
    InputStateProxy disabled() const;

    InputStateProxy& setBackgroundColor(const QColor& color) &;
    InputStateProxy setBackgroundColor(const QColor& color) &&;
    InputStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    InputStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    InputStateProxy& setBackgroundColor(InheritTag) &;
    InputStateProxy setBackgroundColor(InheritTag) &&;

    InputStateProxy& setBorderColor(const QColor& color) &;
    InputStateProxy setBorderColor(const QColor& color) &&;
    InputStateProxy& setBorderColor(InheritTag) &;
    InputStateProxy setBorderColor(InheritTag) &&;

    InputStateProxy& setBorderWidth(qreal width) &;
    InputStateProxy setBorderWidth(qreal width) &&;
    InputStateProxy& setBorderWidth(InheritTag) &;
    InputStateProxy setBorderWidth(InheritTag) &&;

    InputStateProxy& setTextColor(const QColor& color) &;
    InputStateProxy setTextColor(const QColor& color) &&;
    InputStateProxy& setTextColor(InheritTag) &;
    InputStateProxy setTextColor(InheritTag) &&;
};

template <typename Derived>
class InputStyleBase : public WidgetStyleTag {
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

    InputStateProxy hover() & {
        return InputStateProxy(m_data, StateSet(StyleState::Hover));
    }

    InputStateProxy hover() && = delete;

    InputStateProxy focus() & {
        return InputStateProxy(m_data, StateSet(StyleState::Focus));
    }

    InputStateProxy focus() && = delete;

    InputStateProxy readOnly() & {
        return InputStateProxy(m_data, StateSet(StyleState::ReadOnly));
    }

    InputStateProxy readOnly() && = delete;

    InputStateProxy error() & {
        return InputStateProxy(m_data, StateSet(StyleState::Error));
    }

    InputStateProxy error() && = delete;

    InputStateProxy disabled() & {
        return InputStateProxy(m_data, StateSet(StyleState::Disabled));
    }

    InputStateProxy disabled() && = delete;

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

    Derived& setContentPadding(int padding) & {
        m_data.setProperty(StylePropertyNames::contentPadding(), padding);
        return self();
    }

    Derived&& setContentPadding(int padding) && {
        setContentPadding(padding);
        return std::move(self());
    }

    Derived& setContentPadding(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::contentPadding());
        return self();
    }

    Derived&& setContentPadding(InheritTag) && {
        setContentPadding(Inherit);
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
    InputStyleBase(const QString& widgetType, const QString& role = {})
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

template <typename Derived>
class IconInputStyleBase : public InputStyleBase<Derived> {
public:
    Derived& setIconSpacing(int spacing) & {
        this->storage().setProperty(StylePropertyNames::iconSpacing(), spacing);
        return this->self();
    }

    Derived&& setIconSpacing(int spacing) && {
        setIconSpacing(spacing);
        return std::move(this->self());
    }

    Derived& setIconSpacing(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::iconSpacing());
        return this->self();
    }

    Derived&& setIconSpacing(InheritTag) && {
        setIconSpacing(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::leadingIconHint(), enabled);
        return this->self();
    }

    Derived&& setLeadingIconHint(bool enabled) && {
        setLeadingIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setLeadingIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconHint());
        return this->self();
    }

    Derived&& setLeadingIconHint(InheritTag) && {
        setLeadingIconHint(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::trailingIconHint(), enabled);
        return this->self();
    }

    Derived&& setTrailingIconHint(bool enabled) && {
        setTrailingIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setTrailingIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconHint());
        return this->self();
    }

    Derived&& setTrailingIconHint(InheritTag) && {
        setTrailingIconHint(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconColor(), color);
        return this->self();
    }

    Derived&& setLeadingIconColor(const QColor& color) && {
        setLeadingIconColor(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconColor());
        return this->self();
    }

    Derived&& setLeadingIconColor(InheritTag) && {
        setLeadingIconColor(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconHoverColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconHoverColor(), color);
        return this->self();
    }

    Derived&& setLeadingIconHoverColor(const QColor& color) && {
        setLeadingIconHoverColor(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconHoverColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconHoverColor());
        return this->self();
    }

    Derived&& setLeadingIconHoverColor(InheritTag) && {
        setLeadingIconHoverColor(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconPressedColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconPressedColor(), color);
        return this->self();
    }

    Derived&& setLeadingIconPressedColor(const QColor& color) && {
        setLeadingIconPressedColor(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconPressedColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconPressedColor());
        return this->self();
    }

    Derived&& setLeadingIconPressedColor(InheritTag) && {
        setLeadingIconPressedColor(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconDisabledColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconDisabledColor(), color);
        return this->self();
    }

    Derived&& setLeadingIconDisabledColor(const QColor& color) && {
        setLeadingIconDisabledColor(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconDisabledColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconDisabledColor());
        return this->self();
    }

    Derived&& setLeadingIconDisabledColor(InheritTag) && {
        setLeadingIconDisabledColor(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconHoverBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconHoverBackground(), color);
        return this->self();
    }

    Derived&& setLeadingIconHoverBackground(const QColor& color) && {
        setLeadingIconHoverBackground(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconHoverBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconHoverBackground());
        return this->self();
    }

    Derived&& setLeadingIconHoverBackground(InheritTag) && {
        setLeadingIconHoverBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconPressedBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconPressedBackground(), color);
        return this->self();
    }

    Derived&& setLeadingIconPressedBackground(const QColor& color) && {
        setLeadingIconPressedBackground(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconPressedBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconPressedBackground());
        return this->self();
    }

    Derived&& setLeadingIconPressedBackground(InheritTag) && {
        setLeadingIconPressedBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setLeadingIconDisabledBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::leadingIconDisabledBackground(), color);
        return this->self();
    }

    Derived&& setLeadingIconDisabledBackground(const QColor& color) && {
        setLeadingIconDisabledBackground(color);
        return std::move(this->self());
    }

    Derived& setLeadingIconDisabledBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::leadingIconDisabledBackground());
        return this->self();
    }

    Derived&& setLeadingIconDisabledBackground(InheritTag) && {
        setLeadingIconDisabledBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconColor(), color);
        return this->self();
    }

    Derived&& setTrailingIconColor(const QColor& color) && {
        setTrailingIconColor(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconColor());
        return this->self();
    }

    Derived&& setTrailingIconColor(InheritTag) && {
        setTrailingIconColor(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconHoverColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconHoverColor(), color);
        return this->self();
    }

    Derived&& setTrailingIconHoverColor(const QColor& color) && {
        setTrailingIconHoverColor(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconHoverColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconHoverColor());
        return this->self();
    }

    Derived&& setTrailingIconHoverColor(InheritTag) && {
        setTrailingIconHoverColor(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconPressedColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconPressedColor(), color);
        return this->self();
    }

    Derived&& setTrailingIconPressedColor(const QColor& color) && {
        setTrailingIconPressedColor(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconPressedColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconPressedColor());
        return this->self();
    }

    Derived&& setTrailingIconPressedColor(InheritTag) && {
        setTrailingIconPressedColor(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconDisabledColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconDisabledColor(), color);
        return this->self();
    }

    Derived&& setTrailingIconDisabledColor(const QColor& color) && {
        setTrailingIconDisabledColor(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconDisabledColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconDisabledColor());
        return this->self();
    }

    Derived&& setTrailingIconDisabledColor(InheritTag) && {
        setTrailingIconDisabledColor(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconHoverBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconHoverBackground(), color);
        return this->self();
    }

    Derived&& setTrailingIconHoverBackground(const QColor& color) && {
        setTrailingIconHoverBackground(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconHoverBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconHoverBackground());
        return this->self();
    }

    Derived&& setTrailingIconHoverBackground(InheritTag) && {
        setTrailingIconHoverBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconPressedBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconPressedBackground(), color);
        return this->self();
    }

    Derived&& setTrailingIconPressedBackground(const QColor& color) && {
        setTrailingIconPressedBackground(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconPressedBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconPressedBackground());
        return this->self();
    }

    Derived&& setTrailingIconPressedBackground(InheritTag) && {
        setTrailingIconPressedBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setTrailingIconDisabledBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::trailingIconDisabledBackground(), color);
        return this->self();
    }

    Derived&& setTrailingIconDisabledBackground(const QColor& color) && {
        setTrailingIconDisabledBackground(color);
        return std::move(this->self());
    }

    Derived& setTrailingIconDisabledBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::trailingIconDisabledBackground());
        return this->self();
    }

    Derived&& setTrailingIconDisabledBackground(InheritTag) && {
        setTrailingIconDisabledBackground(Inherit);
        return std::move(this->self());
    }

protected:
    IconInputStyleBase(const QString& widgetType, const QString& role = {})
        : InputStyleBase<Derived>(widgetType, role)
    {
    }
};

class InputStyle : public InputStyleBase<InputStyle> {
public:
    explicit InputStyle(const QString& role = {});
    static QString staticWidgetType();
};

class LineEditStyle : public InputStyleBase<LineEditStyle> {
public:
    explicit LineEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class IconLineEditStyle : public IconInputStyleBase<IconLineEditStyle> {
public:
    explicit IconLineEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class PasswordLineEditStyle : public IconInputStyleBase<PasswordLineEditStyle> {
public:
    explicit PasswordLineEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class SearchLineEditStyle : public IconInputStyleBase<SearchLineEditStyle> {
public:
    explicit SearchLineEditStyle(const QString& role = {});
    static QString staticWidgetType();

    SearchLineEditStyle& setHighlightEnabled(bool enabled) &;
    SearchLineEditStyle&& setHighlightEnabled(bool enabled) &&;
    SearchLineEditStyle& setHighlightEnabled(InheritTag) &;
    SearchLineEditStyle&& setHighlightEnabled(InheritTag) &&;

    SearchLineEditStyle& setHighlightColor(const QColor& color) &;
    SearchLineEditStyle&& setHighlightColor(const QColor& color) &&;
    SearchLineEditStyle& setHighlightColor(InheritTag) &;
    SearchLineEditStyle&& setHighlightColor(InheritTag) &&;

    SearchLineEditStyle& setHighlightBold(bool bold) &;
    SearchLineEditStyle&& setHighlightBold(bool bold) &&;
    SearchLineEditStyle& setHighlightBold(InheritTag) &;
    SearchLineEditStyle&& setHighlightBold(InheritTag) &&;
};

class PlainTextEditStyle : public InputStyleBase<PlainTextEditStyle> {
public:
    explicit PlainTextEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class TextEditStyle : public InputStyleBase<TextEditStyle> {
public:
    explicit TextEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class TextBrowserStyle : public InputStyleBase<TextBrowserStyle> {
public:
    explicit TextBrowserStyle(const QString& role = {});
    static QString staticWidgetType();
};

template <typename Derived>
class SpinBoxStyleBase : public InputStyleBase<Derived> {
public:
    Derived& setIconHint(bool enabled) & {
        this->storage().setProperty(StylePropertyNames::iconHint(), enabled);
        return this->self();
    }

    Derived&& setIconHint(bool enabled) && {
        setIconHint(enabled);
        return std::move(this->self());
    }

    Derived& setIconHint(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::iconHint());
        return this->self();
    }

    Derived&& setIconHint(InheritTag) && {
        setIconHint(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonColor(), color);
        return this->self();
    }

    Derived&& setStepButtonColor(const QColor& color) && {
        setStepButtonColor(color);
        return std::move(this->self());
    }

    Derived& setStepButtonColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonColor());
        return this->self();
    }

    Derived&& setStepButtonColor(InheritTag) && {
        setStepButtonColor(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonHoverColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonHoverColor(), color);
        return this->self();
    }

    Derived&& setStepButtonHoverColor(const QColor& color) && {
        setStepButtonHoverColor(color);
        return std::move(this->self());
    }

    Derived& setStepButtonHoverColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonHoverColor());
        return this->self();
    }

    Derived&& setStepButtonHoverColor(InheritTag) && {
        setStepButtonHoverColor(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonPressedColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonPressedColor(), color);
        return this->self();
    }

    Derived&& setStepButtonPressedColor(const QColor& color) && {
        setStepButtonPressedColor(color);
        return std::move(this->self());
    }

    Derived& setStepButtonPressedColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonPressedColor());
        return this->self();
    }

    Derived&& setStepButtonPressedColor(InheritTag) && {
        setStepButtonPressedColor(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonDisabledColor(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonDisabledColor(), color);
        return this->self();
    }

    Derived&& setStepButtonDisabledColor(const QColor& color) && {
        setStepButtonDisabledColor(color);
        return std::move(this->self());
    }

    Derived& setStepButtonDisabledColor(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonDisabledColor());
        return this->self();
    }

    Derived&& setStepButtonDisabledColor(InheritTag) && {
        setStepButtonDisabledColor(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonHoverBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonHoverBackground(), color);
        return this->self();
    }

    Derived&& setStepButtonHoverBackground(const QColor& color) && {
        setStepButtonHoverBackground(color);
        return std::move(this->self());
    }

    Derived& setStepButtonHoverBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonHoverBackground());
        return this->self();
    }

    Derived&& setStepButtonHoverBackground(InheritTag) && {
        setStepButtonHoverBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonPressedBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonPressedBackground(), color);
        return this->self();
    }

    Derived&& setStepButtonPressedBackground(const QColor& color) && {
        setStepButtonPressedBackground(color);
        return std::move(this->self());
    }

    Derived& setStepButtonPressedBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonPressedBackground());
        return this->self();
    }

    Derived&& setStepButtonPressedBackground(InheritTag) && {
        setStepButtonPressedBackground(Inherit);
        return std::move(this->self());
    }

    Derived& setStepButtonDisabledBackground(const QColor& color) & {
        this->storage().setProperty(StylePropertyNames::stepButtonDisabledBackground(), color);
        return this->self();
    }

    Derived&& setStepButtonDisabledBackground(const QColor& color) && {
        setStepButtonDisabledBackground(color);
        return std::move(this->self());
    }

    Derived& setStepButtonDisabledBackground(InheritTag) & {
        this->storage().clearProperty(StylePropertyNames::stepButtonDisabledBackground());
        return this->self();
    }

    Derived&& setStepButtonDisabledBackground(InheritTag) && {
        setStepButtonDisabledBackground(Inherit);
        return std::move(this->self());
    }

protected:
    SpinBoxStyleBase(const QString& widgetType, const QString& role = {})
        : InputStyleBase<Derived>(widgetType, role)
    {
    }
};

class SpinBoxStyle : public SpinBoxStyleBase<SpinBoxStyle> {
public:
    explicit SpinBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class DoubleSpinBoxStyle : public SpinBoxStyleBase<DoubleSpinBoxStyle> {
public:
    explicit DoubleSpinBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CompositeInputStateProxy : public StateStyleProxy<CompositeInputStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<CompositeInputStateProxy, WidgetStyleData>;

    CompositeInputStateProxy(WidgetStyleData& storage, StateSet states);

    CompositeInputStateProxy(const CompositeInputStateProxy&) = delete;
    CompositeInputStateProxy(CompositeInputStateProxy&&) = delete;
    CompositeInputStateProxy& operator=(const CompositeInputStateProxy&) = delete;
    CompositeInputStateProxy& operator=(CompositeInputStateProxy&&) = delete;

    CompositeInputStateProxy hover() const;
    CompositeInputStateProxy focus() const;
    CompositeInputStateProxy readOnly() const;
    CompositeInputStateProxy error() const;
    CompositeInputStateProxy disabled() const;

    CompositeInputStateProxy& setBackgroundColor(const QColor& color) &;
    CompositeInputStateProxy setBackgroundColor(const QColor& color) &&;
    CompositeInputStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    CompositeInputStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    CompositeInputStateProxy& setBackgroundColor(InheritTag) &;
    CompositeInputStateProxy setBackgroundColor(InheritTag) &&;

    CompositeInputStateProxy& setBorderColor(const QColor& color) &;
    CompositeInputStateProxy setBorderColor(const QColor& color) &&;
    CompositeInputStateProxy& setBorderColor(InheritTag) &;
    CompositeInputStateProxy setBorderColor(InheritTag) &&;

    CompositeInputStateProxy& setBorderWidth(qreal width) &;
    CompositeInputStateProxy setBorderWidth(qreal width) &&;
    CompositeInputStateProxy& setBorderWidth(InheritTag) &;
    CompositeInputStateProxy setBorderWidth(InheritTag) &&;

    CompositeInputStateProxy& setDividerColor(const QColor& color) &;
    CompositeInputStateProxy setDividerColor(const QColor& color) &&;
    CompositeInputStateProxy& setDividerColor(InheritTag) &;
    CompositeInputStateProxy setDividerColor(InheritTag) &&;
};

template <typename Derived>
class CompositeInputStyleBase : public WidgetStyleTag {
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

    CompositeInputStateProxy hover() & {
        return CompositeInputStateProxy(m_data, StateSet(StyleState::Hover));
    }

    CompositeInputStateProxy hover() && = delete;

    CompositeInputStateProxy focus() & {
        return CompositeInputStateProxy(m_data, StateSet(StyleState::Focus));
    }

    CompositeInputStateProxy focus() && = delete;

    CompositeInputStateProxy readOnly() & {
        return CompositeInputStateProxy(m_data, StateSet(StyleState::ReadOnly));
    }

    CompositeInputStateProxy readOnly() && = delete;

    CompositeInputStateProxy error() & {
        return CompositeInputStateProxy(m_data, StateSet(StyleState::Error));
    }

    CompositeInputStateProxy error() && = delete;

    CompositeInputStateProxy disabled() & {
        return CompositeInputStateProxy(m_data, StateSet(StyleState::Disabled));
    }

    CompositeInputStateProxy disabled() && = delete;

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

    Derived& setDividerColor(const QColor& color) & {
        m_data.setProperty(StylePropertyNames::dividerColor(), color);
        return self();
    }

    Derived&& setDividerColor(const QColor& color) && {
        setDividerColor(color);
        return std::move(self());
    }

    Derived& setDividerColor(InheritTag) & {
        m_data.clearProperty(StylePropertyNames::dividerColor());
        return self();
    }

    Derived&& setDividerColor(InheritTag) && {
        setDividerColor(Inherit);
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
    CompositeInputStyleBase(const QString& widgetType, const QString& role = {})
        : m_data(StyleTargetKey::make(widgetType, role))
    {
    }

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    const Derived& self() const {
        return static_cast<const Derived&>(*this);
    }

    WidgetStyleData& storage() {
        return m_data;
    }

private:
    WidgetStyleData m_data;
};

class CompositeInputStyle : public CompositeInputStyleBase<CompositeInputStyle> {
public:
    explicit CompositeInputStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CompositeLineEditStyle : public CompositeInputStyleBase<CompositeLineEditStyle> {
public:
    explicit CompositeLineEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CompositePlainTextEditStyle : public CompositeInputStyleBase<CompositePlainTextEditStyle> {
public:
    explicit CompositePlainTextEditStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CompositeSpinBoxStyle : public CompositeInputStyleBase<CompositeSpinBoxStyle> {
public:
    explicit CompositeSpinBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CompositeDoubleSpinBoxStyle : public CompositeInputStyleBase<CompositeDoubleSpinBoxStyle> {
public:
    explicit CompositeDoubleSpinBoxStyle(const QString& role = {});
    static QString staticWidgetType();
};

} // namespace animatedwidgets
