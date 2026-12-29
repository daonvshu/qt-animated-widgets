#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QEasingCurve>
#include <QMap>
#include <QSharedDataPointer>
#include <QSharedPointer>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <optional>
#include <type_traits>
#include <utility>

namespace animatedwidgets {

class ThemeData;

// Immutable, deep-detached snapshot produced when publishing or registering a sparse ThemeData.
class ThemeSnapshot {
public:
    ThemeSnapshot() = default;

    bool isValid() const;
    QString name() const;
    ColorScheme colorScheme() const;

    bool hasNativeStyleSheet() const;
    QString nativeStyleSheet() const;

    const QVariantMap& globalProperties() const;
    bool hasGlobalProperty(const QString& name) const;
    QVariant globalProperty(const QString& name) const;

    const QMap<StateSet, StatePropertyBag>& globalStateProperties() const;
    bool hasGlobalStateProperty(StateSet states, const QString& name) const;
    QVariant globalStateProperty(StateSet states, const QString& name) const;

    const QMap<StyleTargetKey, WidgetStyleData>& widgetStyles() const;
    const WidgetStyleData* findWidgetStyle(const StyleTargetKey& target) const;
    bool containsWidgetStyle(const StyleTargetKey& target) const;

    const QVector<EffectStyleData>& themeEffects() const;
    const EffectStyleData* findThemeEffect(const QString& effectId) const;
    bool containsThemeEffect(const QString& effectId) const;

    bool operator==(const ThemeSnapshot& other) const;
    bool operator!=(const ThemeSnapshot& other) const;

private:
    friend class ThemeData;

    QString m_name;
    ColorScheme m_colorScheme = ColorScheme::Unspecified;
    std::optional<QString> m_nativeStyleSheet;
    QVariantMap m_globalProperties;
    QMap<StateSet, StatePropertyBag> m_globalStateProperties;
    QMap<StyleTargetKey, WidgetStyleData> m_widgetStyles;
    QVector<EffectStyleData> m_themeEffects;
};

using ThemeSnapshotPtr = QSharedPointer<const ThemeSnapshot>;

class ThemeGlobalStateProxy : public StateStyleProxy<ThemeGlobalStateProxy, ThemeData> {
public:
    using Base = StateStyleProxy<ThemeGlobalStateProxy, ThemeData>;

    ThemeGlobalStateProxy(ThemeData& storage, StateSet states);

    ThemeGlobalStateProxy(const ThemeGlobalStateProxy&) = delete;
    ThemeGlobalStateProxy(ThemeGlobalStateProxy&&) = delete;
    ThemeGlobalStateProxy& operator=(const ThemeGlobalStateProxy&) = delete;
    ThemeGlobalStateProxy& operator=(ThemeGlobalStateProxy&&) = delete;

    ThemeGlobalStateProxy hover() const;
    ThemeGlobalStateProxy pressed() const;
    ThemeGlobalStateProxy focus() const;
    ThemeGlobalStateProxy checked() const;
    ThemeGlobalStateProxy selected() const;
    ThemeGlobalStateProxy disabled() const;
    ThemeGlobalStateProxy readOnly() const;
    ThemeGlobalStateProxy error() const;

    ThemeGlobalStateProxy& setBackgroundColor(const QColor& color) &;
    ThemeGlobalStateProxy setBackgroundColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setBackgroundColor(const SurfaceFill& fill) &;
    ThemeGlobalStateProxy setBackgroundColor(const SurfaceFill& fill) &&;
    ThemeGlobalStateProxy& setBackgroundColor(InheritTag) &;
    ThemeGlobalStateProxy setBackgroundColor(InheritTag) &&;

    ThemeGlobalStateProxy& setSurfaceColor(const QColor& color) &;
    ThemeGlobalStateProxy setSurfaceColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setSurfaceColor(const SurfaceFill& fill) &;
    ThemeGlobalStateProxy setSurfaceColor(const SurfaceFill& fill) &&;
    ThemeGlobalStateProxy& setSurfaceColor(InheritTag) &;
    ThemeGlobalStateProxy setSurfaceColor(InheritTag) &&;

    ThemeGlobalStateProxy& setAccentColor(const QColor& color) &;
    ThemeGlobalStateProxy setAccentColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setAccentColor(InheritTag) &;
    ThemeGlobalStateProxy setAccentColor(InheritTag) &&;

    ThemeGlobalStateProxy& setTextColor(const QColor& color) &;
    ThemeGlobalStateProxy setTextColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setTextColor(InheritTag) &;
    ThemeGlobalStateProxy setTextColor(InheritTag) &&;

    ThemeGlobalStateProxy& setBorderColor(const QColor& color) &;
    ThemeGlobalStateProxy setBorderColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setBorderColor(InheritTag) &;
    ThemeGlobalStateProxy setBorderColor(InheritTag) &&;

    ThemeGlobalStateProxy& setSuccessColor(const QColor& color) &;
    ThemeGlobalStateProxy setSuccessColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setSuccessColor(InheritTag) &;
    ThemeGlobalStateProxy setSuccessColor(InheritTag) &&;

    ThemeGlobalStateProxy& setWarningColor(const QColor& color) &;
    ThemeGlobalStateProxy setWarningColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setWarningColor(InheritTag) &;
    ThemeGlobalStateProxy setWarningColor(InheritTag) &&;

    ThemeGlobalStateProxy& setErrorColor(const QColor& color) &;
    ThemeGlobalStateProxy setErrorColor(const QColor& color) &&;
    ThemeGlobalStateProxy& setErrorColor(InheritTag) &;
    ThemeGlobalStateProxy setErrorColor(InheritTag) &&;
};

// Editable value-semantic sparse theme model backing the upcoming public Theme API.
class ThemeData {
public:
    ThemeData();
    ThemeData(const ThemeData& other);
    ThemeData(ThemeData&& other) noexcept;
    ~ThemeData();

    ThemeData& operator=(const ThemeData& other);
    ThemeData& operator=(ThemeData&& other) noexcept;

    static ThemeData create(const QString& name);
    static ThemeData create(const QString& name, const ThemeData& base);
    static ThemeData fromSnapshot(const ThemeSnapshotPtr& snapshot);

    bool isValid() const;
    QString name() const;
    ColorScheme colorScheme() const;

    ThemeData& setColorScheme(ColorScheme scheme) &;
    ThemeData&& setColorScheme(ColorScheme scheme) &&;
    ThemeData& setColorScheme(InheritTag) &;
    ThemeData&& setColorScheme(InheritTag) &&;

    ThemeGlobalStateProxy hover() &;
    ThemeGlobalStateProxy hover() && = delete;
    ThemeGlobalStateProxy pressed() &;
    ThemeGlobalStateProxy pressed() && = delete;
    ThemeGlobalStateProxy focus() &;
    ThemeGlobalStateProxy focus() && = delete;
    ThemeGlobalStateProxy checked() &;
    ThemeGlobalStateProxy checked() && = delete;
    ThemeGlobalStateProxy selected() &;
    ThemeGlobalStateProxy selected() && = delete;
    ThemeGlobalStateProxy disabled() &;
    ThemeGlobalStateProxy disabled() && = delete;
    ThemeGlobalStateProxy readOnly() &;
    ThemeGlobalStateProxy readOnly() && = delete;
    ThemeGlobalStateProxy error() &;
    ThemeGlobalStateProxy error() && = delete;

    ThemeData& setBackgroundColor(const QColor& color) &;
    ThemeData&& setBackgroundColor(const QColor& color) &&;
    ThemeData& setBackgroundColor(const SurfaceFill& fill) &;
    ThemeData&& setBackgroundColor(const SurfaceFill& fill) &&;
    ThemeData& setBackgroundColor(InheritTag) &;
    ThemeData&& setBackgroundColor(InheritTag) &&;

    ThemeData& setSurfaceColor(const QColor& color) &;
    ThemeData&& setSurfaceColor(const QColor& color) &&;
    ThemeData& setSurfaceColor(const SurfaceFill& fill) &;
    ThemeData&& setSurfaceColor(const SurfaceFill& fill) &&;
    ThemeData& setSurfaceColor(InheritTag) &;
    ThemeData&& setSurfaceColor(InheritTag) &&;

    ThemeData& setAccentColor(const QColor& color) &;
    ThemeData&& setAccentColor(const QColor& color) &&;
    ThemeData& setAccentColor(InheritTag) &;
    ThemeData&& setAccentColor(InheritTag) &&;

    ThemeData& setTextColor(const QColor& color) &;
    ThemeData&& setTextColor(const QColor& color) &&;
    ThemeData& setTextColor(InheritTag) &;
    ThemeData&& setTextColor(InheritTag) &&;

    ThemeData& setBorderColor(const QColor& color) &;
    ThemeData&& setBorderColor(const QColor& color) &&;
    ThemeData& setBorderColor(InheritTag) &;
    ThemeData&& setBorderColor(InheritTag) &&;

    ThemeData& setSuccessColor(const QColor& color) &;
    ThemeData&& setSuccessColor(const QColor& color) &&;
    ThemeData& setSuccessColor(InheritTag) &;
    ThemeData&& setSuccessColor(InheritTag) &&;

    ThemeData& setWarningColor(const QColor& color) &;
    ThemeData&& setWarningColor(const QColor& color) &&;
    ThemeData& setWarningColor(InheritTag) &;
    ThemeData&& setWarningColor(InheritTag) &&;

    ThemeData& setErrorColor(const QColor& color) &;
    ThemeData&& setErrorColor(const QColor& color) &&;
    ThemeData& setErrorColor(InheritTag) &;
    ThemeData&& setErrorColor(InheritTag) &&;

    ThemeData& setCornerRadius(int radius) &;
    ThemeData&& setCornerRadius(int radius) &&;
    ThemeData& setCornerRadius(InheritTag) &;
    ThemeData&& setCornerRadius(InheritTag) &&;

    ThemeData& setBorderWidth(qreal width) &;
    ThemeData&& setBorderWidth(qreal width) &&;
    ThemeData& setBorderWidth(InheritTag) &;
    ThemeData&& setBorderWidth(InheritTag) &&;

    ThemeData& setAnimationDuration(int milliseconds) &;
    ThemeData&& setAnimationDuration(int milliseconds) &&;
    ThemeData& setAnimationDuration(InheritTag) &;
    ThemeData&& setAnimationDuration(InheritTag) &&;

    ThemeData& setEasingCurve(QEasingCurve::Type curve) &;
    ThemeData&& setEasingCurve(QEasingCurve::Type curve) &&;
    ThemeData& setEasingCurve(InheritTag) &;
    ThemeData&& setEasingCurve(InheritTag) &&;

    ThemeData& setHoverIntensity(qreal intensity) &;
    ThemeData&& setHoverIntensity(qreal intensity) &&;
    ThemeData& setHoverIntensity(InheritTag) &;
    ThemeData&& setHoverIntensity(InheritTag) &&;

    ThemeData& setPressedIntensity(qreal intensity) &;
    ThemeData&& setPressedIntensity(qreal intensity) &&;
    ThemeData& setPressedIntensity(InheritTag) &;
    ThemeData&& setPressedIntensity(InheritTag) &&;

    ThemeData& setCheckedIntensity(qreal intensity) &;
    ThemeData&& setCheckedIntensity(qreal intensity) &&;
    ThemeData& setCheckedIntensity(InheritTag) &;
    ThemeData&& setCheckedIntensity(InheritTag) &&;

    ThemeData& setDisabledOpacity(qreal opacity) &;
    ThemeData&& setDisabledOpacity(qreal opacity) &&;
    ThemeData& setDisabledOpacity(InheritTag) &;
    ThemeData&& setDisabledOpacity(InheritTag) &&;

    ThemeData& setNativeStyleSheet(const QString& styleSheet) &;
    ThemeData&& setNativeStyleSheet(const QString& styleSheet) &&;
    ThemeData& setNativeStyleSheet(InheritTag) &;
    ThemeData&& setNativeStyleSheet(InheritTag) &&;

    void setGlobalProperty(const QString& name, const QVariant& value);
    void clearGlobalProperty(const QString& name);
    void setGlobalStateProperty(StateSet states, const QString& name, const QVariant& value);
    void clearGlobalStateProperty(StateSet states, const QString& name);

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    ThemeData& add(const StyleT& style) & {
        return addWidgetStyle(style.styleData());
    }

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    ThemeData&& add(const StyleT& style) && {
        addWidgetStyle(style.styleData());
        return std::move(*this);
    }

    ThemeData& addWidgetStyle(const WidgetStyleData& style) &;
    ThemeData&& addWidgetStyle(const WidgetStyleData& style) &&;

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    bool contains(const QString& role = {}) const {
        return containsWidgetStyle(StyleTargetKey::make(StyleT::staticWidgetType(), role));
    }

    bool containsWidgetStyle(const StyleTargetKey& target) const;

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    bool remove(const QString& role = {}) {
        return removeWidgetStyle(StyleTargetKey::make(StyleT::staticWidgetType(), role));
    }

    bool removeWidgetStyle(const StyleTargetKey& target);

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    ThemeData& add(const EffectT& effect) & {
        return addEffect(effect.styleData());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    ThemeData&& add(const EffectT& effect) && {
        addEffect(effect.styleData());
        return std::move(*this);
    }

    ThemeData& addEffect(const EffectStyleData& effect) &;
    ThemeData&& addEffect(const EffectStyleData& effect) &&;

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    ThemeData& disable() & {
        return disableEffect(EffectT::staticEffectId());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    ThemeData&& disable() && {
        disableEffect(EffectT::staticEffectId());
        return std::move(*this);
    }

    ThemeData& disableEffect(const QString& effectId) &;
    ThemeData&& disableEffect(const QString& effectId) &&;

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    bool contains() const {
        return containsEffect(EffectT::staticEffectId());
    }

    bool containsEffect(const QString& effectId) const;

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    bool remove() {
        return removeEffect(EffectT::staticEffectId());
    }

    bool removeEffect(const QString& effectId);

    // Clears all explicit properties, widget rules, effects, and native stylesheet while preserving name().
    ThemeData& clear() &;
    ThemeData&& clear() &&;

    ThemeSnapshotPtr snapshot() const;

    bool operator==(const ThemeData& other) const;
    bool operator!=(const ThemeData& other) const;

private:
    class Private;
    QSharedDataPointer<Private> d;
};

} // namespace animatedwidgets
