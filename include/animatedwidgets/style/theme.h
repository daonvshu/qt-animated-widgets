#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/stateproxy.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QEasingCurve>
#include <QJsonDocument>
#include <QJsonValue>
#include <QMap>
#include <QSharedDataPointer>
#include <QSharedPointer>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

namespace animatedwidgets {

class ThemeCodecContext;

enum class ThemeLoadMode { Lenient, Strict };

struct ThemeLoadError {
    QString source;
    QString path;
    QString reason;
    QJsonValue value = QJsonValue::Undefined;

    QString message() const;
};
class Theme;

// Immutable, deep-detached snapshot produced when publishing or registering a Theme.
class ThemeSnapshot {
public:
    ThemeSnapshot();
    ThemeSnapshot(const ThemeSnapshot& other);
    ThemeSnapshot(ThemeSnapshot&& other) noexcept;
    ~ThemeSnapshot();

    ThemeSnapshot& operator=(const ThemeSnapshot& other);
    ThemeSnapshot& operator=(ThemeSnapshot&& other) noexcept;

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
    friend class Theme;

    QString m_name;
    ColorScheme m_colorScheme = ColorScheme::Unspecified;
    std::optional<QString> m_nativeStyleSheet;
    QVariantMap m_globalProperties;
    QMap<StateSet, StatePropertyBag> m_globalStateProperties;
    QMap<StyleTargetKey, WidgetStyleData> m_widgetStyles;
    QVector<EffectStyleData> m_themeEffects;
};

using ThemeSnapshotPtr = QSharedPointer<const ThemeSnapshot>;

class ThemeGlobalStateProxy : public StateStyleProxy<ThemeGlobalStateProxy, Theme> {
public:
    using Base = StateStyleProxy<ThemeGlobalStateProxy, Theme>;

    ThemeGlobalStateProxy(Theme& storage, StateSet states);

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

// Editable value-semantic sparse theme configuration.
class Theme {
public:
    Theme();
    Theme(const Theme& other);
    Theme(Theme&& other) noexcept;
    ~Theme();

    Theme& operator=(const Theme& other);
    Theme& operator=(Theme&& other) noexcept;

    static Theme create(const QString& name);
    static Theme create(const QString& name, const Theme& base);
    static Theme fromSnapshot(const ThemeSnapshotPtr& snapshot);

    static Theme load(const QString& path, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);
    static Theme load(const QString& path, ThemeLoadError* error);
    static Theme load(const QString& path, const ThemeCodecContext& context,
                      ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);
    static Theme load(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error);
    static Theme fromJson(const QByteArray& json, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);
    static Theme fromJson(const QByteArray& json, ThemeLoadError* error);
    static Theme fromJson(const QByteArray& json, const ThemeCodecContext& context,
                          ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);
    static Theme fromJson(const QByteArray& json, const ThemeCodecContext& context, ThemeLoadError* error);
    bool save(const QString& path, ThemeLoadError* error = nullptr) const;
    bool save(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error = nullptr) const;
    QByteArray toJson(QJsonDocument::JsonFormat format = QJsonDocument::Indented, ThemeLoadError* error = nullptr) const;
    QByteArray toJson(const ThemeCodecContext& context, QJsonDocument::JsonFormat format = QJsonDocument::Indented,
                      ThemeLoadError* error = nullptr) const;

    bool isValid() const;
    QString name() const;
    ColorScheme colorScheme() const;

    bool hasNativeStyleSheet() const;
    QString nativeStyleSheet() const;

    Theme& setColorScheme(ColorScheme scheme) &;
    Theme&& setColorScheme(ColorScheme scheme) &&;
    Theme& setColorScheme(InheritTag) &;
    Theme&& setColorScheme(InheritTag) &&;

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

    Theme& setBackgroundColor(const QColor& color) &;
    Theme&& setBackgroundColor(const QColor& color) &&;
    Theme& setBackgroundColor(const SurfaceFill& fill) &;
    Theme&& setBackgroundColor(const SurfaceFill& fill) &&;
    Theme& setBackgroundColor(InheritTag) &;
    Theme&& setBackgroundColor(InheritTag) &&;

    Theme& setSurfaceColor(const QColor& color) &;
    Theme&& setSurfaceColor(const QColor& color) &&;
    Theme& setSurfaceColor(const SurfaceFill& fill) &;
    Theme&& setSurfaceColor(const SurfaceFill& fill) &&;
    Theme& setSurfaceColor(InheritTag) &;
    Theme&& setSurfaceColor(InheritTag) &&;

    Theme& setAccentColor(const QColor& color) &;
    Theme&& setAccentColor(const QColor& color) &&;
    Theme& setAccentColor(InheritTag) &;
    Theme&& setAccentColor(InheritTag) &&;

    Theme& setTextColor(const QColor& color) &;
    Theme&& setTextColor(const QColor& color) &&;
    Theme& setTextColor(InheritTag) &;
    Theme&& setTextColor(InheritTag) &&;

    Theme& setBorderColor(const QColor& color) &;
    Theme&& setBorderColor(const QColor& color) &&;
    Theme& setBorderColor(InheritTag) &;
    Theme&& setBorderColor(InheritTag) &&;

    Theme& setSuccessColor(const QColor& color) &;
    Theme&& setSuccessColor(const QColor& color) &&;
    Theme& setSuccessColor(InheritTag) &;
    Theme&& setSuccessColor(InheritTag) &&;

    Theme& setWarningColor(const QColor& color) &;
    Theme&& setWarningColor(const QColor& color) &&;
    Theme& setWarningColor(InheritTag) &;
    Theme&& setWarningColor(InheritTag) &&;

    Theme& setErrorColor(const QColor& color) &;
    Theme&& setErrorColor(const QColor& color) &&;
    Theme& setErrorColor(InheritTag) &;
    Theme&& setErrorColor(InheritTag) &&;

    Theme& setCornerRadius(int radius) &;
    Theme&& setCornerRadius(int radius) &&;
    Theme& setCornerRadius(InheritTag) &;
    Theme&& setCornerRadius(InheritTag) &&;

    Theme& setBorderWidth(qreal width) &;
    Theme&& setBorderWidth(qreal width) &&;
    Theme& setBorderWidth(InheritTag) &;
    Theme&& setBorderWidth(InheritTag) &&;

    Theme& setAnimationDuration(int milliseconds) &;
    Theme&& setAnimationDuration(int milliseconds) &&;
    Theme& setAnimationDuration(InheritTag) &;
    Theme&& setAnimationDuration(InheritTag) &&;

    Theme& setEasingCurve(QEasingCurve::Type curve) &;
    Theme&& setEasingCurve(QEasingCurve::Type curve) &&;
    Theme& setEasingCurve(InheritTag) &;
    Theme&& setEasingCurve(InheritTag) &&;

    Theme& setHoverIntensity(qreal intensity) &;
    Theme&& setHoverIntensity(qreal intensity) &&;
    Theme& setHoverIntensity(InheritTag) &;
    Theme&& setHoverIntensity(InheritTag) &&;

    Theme& setPressedIntensity(qreal intensity) &;
    Theme&& setPressedIntensity(qreal intensity) &&;
    Theme& setPressedIntensity(InheritTag) &;
    Theme&& setPressedIntensity(InheritTag) &&;

    Theme& setCheckedIntensity(qreal intensity) &;
    Theme&& setCheckedIntensity(qreal intensity) &&;
    Theme& setCheckedIntensity(InheritTag) &;
    Theme&& setCheckedIntensity(InheritTag) &&;

    Theme& setDisabledOpacity(qreal opacity) &;
    Theme&& setDisabledOpacity(qreal opacity) &&;
    Theme& setDisabledOpacity(InheritTag) &;
    Theme&& setDisabledOpacity(InheritTag) &&;

    Theme& setNativeStyleSheet(const QString& styleSheet) &;
    Theme&& setNativeStyleSheet(const QString& styleSheet) &&;
    Theme& setNativeStyleSheet(InheritTag) &;
    Theme&& setNativeStyleSheet(InheritTag) &&;

    void setGlobalProperty(const QString& name, const QVariant& value);
    void clearGlobalProperty(const QString& name);
    void setGlobalStateProperty(StateSet states, const QString& name, const QVariant& value);
    void clearGlobalStateProperty(StateSet states, const QString& name);

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    Theme& add(const StyleT& style) & {
        return addWidgetStyle(style.styleData());
    }

    template <typename StyleT, std::enable_if_t<std::is_base_of_v<WidgetStyleTag, StyleT>, int> = 0>
    Theme&& add(const StyleT& style) && {
        addWidgetStyle(style.styleData());
        return std::move(*this);
    }

    Theme& addWidgetStyle(const WidgetStyleData& style) &;
    Theme&& addWidgetStyle(const WidgetStyleData& style) &&;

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
    Theme& add(const EffectT& effect) & {
        return addEffect(effect.styleData());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Theme&& add(const EffectT& effect) && {
        addEffect(effect.styleData());
        return std::move(*this);
    }

    Theme& addEffect(const EffectStyleData& effect) &;
    Theme&& addEffect(const EffectStyleData& effect) &&;

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Theme& disable() & {
        return disableEffect(EffectT::staticEffectId());
    }

    template <typename EffectT, std::enable_if_t<std::is_base_of_v<EffectStyleTag, EffectT>, int> = 0>
    Theme&& disable() && {
        disableEffect(EffectT::staticEffectId());
        return std::move(*this);
    }

    Theme& disableEffect(const QString& effectId) &;
    Theme&& disableEffect(const QString& effectId) &&;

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
    Theme& clear() &;
    Theme&& clear() &&;

    ThemeSnapshotPtr snapshot() const;

    bool operator==(const Theme& other) const;
    bool operator!=(const Theme& other) const;

private:

    class Private;
    QSharedDataPointer<Private> d;
};

} // namespace animatedwidgets
