#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QString>
#include <QVariantMap>

#include <type_traits>
#include <utility>

namespace animatedwidgets {

class CardBoxStateProxy : public StateStyleProxy<CardBoxStateProxy, WidgetStyleData> {
public:
    using Base = StateStyleProxy<CardBoxStateProxy, WidgetStyleData>;

    CardBoxStateProxy(WidgetStyleData& storage, StateSet states);

    CardBoxStateProxy(const CardBoxStateProxy&) = delete;
    CardBoxStateProxy(CardBoxStateProxy&&) = delete;
    CardBoxStateProxy& operator=(const CardBoxStateProxy&) = delete;
    CardBoxStateProxy& operator=(CardBoxStateProxy&&) = delete;

    CardBoxStateProxy disabled() const;

    CardBoxStateProxy& setBackgroundColor(const QColor& color) &;
    CardBoxStateProxy setBackgroundColor(const QColor& color) &&;
    CardBoxStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    CardBoxStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    CardBoxStateProxy& setBackgroundColor(InheritTag) &;
    CardBoxStateProxy setBackgroundColor(InheritTag) &&;

    CardBoxStateProxy& setBorderColor(const QColor& color) &;
    CardBoxStateProxy setBorderColor(const QColor& color) &&;
    CardBoxStateProxy& setBorderColor(InheritTag) &;
    CardBoxStateProxy setBorderColor(InheritTag) &&;

    CardBoxStateProxy& setBorderWidth(qreal width) &;
    CardBoxStateProxy setBorderWidth(qreal width) &&;
    CardBoxStateProxy& setBorderWidth(InheritTag) &;
    CardBoxStateProxy setBorderWidth(InheritTag) &&;
};

template <typename Derived>
class SurfaceWidgetStyleBase : public WidgetStyleTag {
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
    SurfaceWidgetStyleBase(const QString& widgetType, const QString& role = {})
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

class ShadowWidgetStyle : public SurfaceWidgetStyleBase<ShadowWidgetStyle> {
public:
    explicit ShadowWidgetStyle(const QString& role = {});
    static QString staticWidgetType();
};

class CardBoxStyle : public SurfaceWidgetStyleBase<CardBoxStyle> {
public:
    explicit CardBoxStyle(const QString& role = {});
    static QString staticWidgetType();

    CardBoxStateProxy disabled() &;
    CardBoxStateProxy disabled() && = delete;

    CardBoxStyle& setBackgroundColor(const QColor& color) &;
    CardBoxStyle&& setBackgroundColor(const QColor& color) &&;
    CardBoxStyle& setBackgroundColor(const SurfaceFill& fill) &;
    CardBoxStyle&& setBackgroundColor(const SurfaceFill& fill) &&;
    CardBoxStyle& setBackgroundColor(InheritTag) &;
    CardBoxStyle&& setBackgroundColor(InheritTag) &&;

    CardBoxStyle& setBorderColor(const QColor& color) &;
    CardBoxStyle&& setBorderColor(const QColor& color) &&;
    CardBoxStyle& setBorderColor(InheritTag) &;
    CardBoxStyle&& setBorderColor(InheritTag) &&;

    CardBoxStyle& setBorderWidth(qreal width) &;
    CardBoxStyle&& setBorderWidth(qreal width) &&;
    CardBoxStyle& setBorderWidth(InheritTag) &;
    CardBoxStyle&& setBorderWidth(InheritTag) &&;

    CardBoxStyle& setCornerRadius(int radius) &;
    CardBoxStyle&& setCornerRadius(int radius) &&;
    CardBoxStyle& setCornerRadius(InheritTag) &;
    CardBoxStyle&& setCornerRadius(InheritTag) &&;

    CardBoxStyle& setContentPadding(int padding) &;
    CardBoxStyle&& setContentPadding(int padding) &&;
    CardBoxStyle& setContentPadding(InheritTag) &;
    CardBoxStyle&& setContentPadding(InheritTag) &&;
};

} // namespace animatedwidgets
