#pragma once

#include <QMetaType>
#include <QString>
#include <QtGlobal>

namespace animatedwidgets {

// Sentinel tag passed to style setters to clear a declaration and restore inheritance.
struct InheritTag {
    explicit constexpr InheritTag() = default;
};

inline constexpr InheritTag Inherit{};

enum class ColorScheme {
    Unspecified,
    Light,
    Dark
};

// Individual interaction or validation states combinable into an order-independent StateSet.
enum class StyleState : quint16 {
    None = 0,
    Hover = 1u << 0,
    Pressed = 1u << 1,
    Focus = 1u << 2,
    Checked = 1u << 3,
    Selected = 1u << 4,
    Disabled = 1u << 5,
    ReadOnly = 1u << 6,
    Error = 1u << 7
};

class StateSet {
public:
    constexpr StateSet() = default;

    constexpr StateSet(StyleState state)
        : m_mask(static_cast<quint16>(state))
    {
    }

    static constexpr StateSet fromMask(quint16 mask) {
        StateSet set;
        set.m_mask = mask;
        return set;
    }

    constexpr bool isEmpty() const {
        return m_mask == 0;
    }

    constexpr quint16 mask() const {
        return m_mask;
    }

    int count() const;

    constexpr bool contains(StyleState state) const {
        const quint16 bit = static_cast<quint16>(state);
        return bit == 0 ? m_mask == 0 : (m_mask & bit) == bit;
    }

    constexpr bool containsAll(StateSet other) const {
        return (m_mask & other.m_mask) == other.m_mask;
    }

    constexpr bool containsAny(StateSet other) const {
        return (m_mask & other.m_mask) != 0;
    }

    constexpr StateSet with(StyleState state) const {
        return fromMask(static_cast<quint16>(m_mask | static_cast<quint16>(state)));
    }

    constexpr StateSet without(StyleState state) const {
        return fromMask(static_cast<quint16>(m_mask & ~static_cast<quint16>(state)));
    }

    // Formats states in canonical order so equivalent combinations yield identical keys.
    QString toKey() const;
    static StateSet fromKey(const QString& key, bool* ok = nullptr);

    constexpr StateSet operator|(StyleState state) const {
        return with(state);
    }

    constexpr StateSet operator|(StateSet other) const {
        return fromMask(static_cast<quint16>(m_mask | other.m_mask));
    }

    constexpr StateSet operator&(StyleState state) const {
        return fromMask(static_cast<quint16>(m_mask & static_cast<quint16>(state)));
    }

    constexpr StateSet operator&(StateSet other) const {
        return fromMask(static_cast<quint16>(m_mask & other.m_mask));
    }

    StateSet& operator|=(StyleState state) {
        m_mask = static_cast<quint16>(m_mask | static_cast<quint16>(state));
        return *this;
    }

    StateSet& operator|=(StateSet other) {
        m_mask = static_cast<quint16>(m_mask | other.m_mask);
        return *this;
    }

    StateSet& operator&=(StyleState state) {
        m_mask = static_cast<quint16>(m_mask & static_cast<quint16>(state));
        return *this;
    }

    StateSet& operator&=(StateSet other) {
        m_mask = static_cast<quint16>(m_mask & other.m_mask);
        return *this;
    }

    constexpr bool operator==(StateSet other) const {
        return m_mask == other.m_mask;
    }

    constexpr bool operator!=(StateSet other) const {
        return m_mask != other.m_mask;
    }

    constexpr bool operator<(StateSet other) const {
        return m_mask < other.m_mask;
    }

private:
    quint16 m_mask = 0;
};

constexpr StateSet operator|(StyleState lhs, StyleState rhs) {
    return StateSet(lhs) | rhs;
}

// Identifies a widget style entry by canonical widget type name and optional role.
struct StyleTargetKey {
    QString widgetType;
    QString role;

    static StyleTargetKey make(const QString& widgetType, const QString& role = {});

    bool isValid() const;
    QString toKey() const;

    bool operator==(const StyleTargetKey& other) const;
    bool operator!=(const StyleTargetKey& other) const;
    bool operator<(const StyleTargetKey& other) const;
};

// Canonical property keys shared across sparse style storage, resolver, and serialization.
class StylePropertyNames final {
public:
    static QString backgroundColor();
    static QString surfaceColor();
    static QString accentColor();
    static QString textColor();
    static QString borderColor();
    static QString successColor();
    static QString warningColor();
    static QString errorColor();
    static QString cornerRadius();
    static QString borderWidth();
    static QString animationDuration();
    static QString easingCurve();
    static QString hoverIntensity();
    static QString pressedIntensity();
    static QString checkedIntensity();
    static QString disabledOpacity();
    static QString iconHint();
    static QString iconSpacing();
    static QString contentPadding();
    static QString leadingIconHint();
    static QString trailingIconHint();
    static QString leadingIconColor();
    static QString leadingIconHoverColor();
    static QString leadingIconPressedColor();
    static QString leadingIconDisabledColor();
    static QString leadingIconHoverBackground();
    static QString leadingIconPressedBackground();
    static QString leadingIconDisabledBackground();
    static QString trailingIconColor();
    static QString trailingIconHoverColor();
    static QString trailingIconPressedColor();
    static QString trailingIconDisabledColor();
    static QString trailingIconHoverBackground();
    static QString trailingIconPressedBackground();
    static QString trailingIconDisabledBackground();
    static QString highlightEnabled();
    static QString highlightColor();
    static QString highlightBold();
    static QString stepButtonColor();
    static QString stepButtonHoverColor();
    static QString stepButtonPressedColor();
    static QString stepButtonDisabledColor();
    static QString stepButtonHoverBackground();
    static QString stepButtonPressedBackground();
    static QString stepButtonDisabledBackground();
    static QString dividerColor();
    static QString checkedIconColor();
    static QString uncheckedIconColor();
    static QString partiallyCheckedIconColor();

    // Popups & menus
    static QString listBackgroundColor();
    static QString itemBackgroundColor();
    static QString itemSelectedBold();
    static QString separatorColor();
    static QString groupTitleColor();

    // ComboBoxes & composite comboboxes
    static QString itemIconHint();
    static QString arrowIconHint();
    static QString createButtonContentColor();
    static QString createButtonHoverContentColor();
    static QString createButtonPressedContentColor();
    static QString createButtonHoverBackground();
    static QString createButtonPressedBackground();
    static QString createButtonCornerRadius();
    static QString tagBackgroundColor();
    static QString tagBorderColor();
    static QString tagTextColor();
    static QString tagCornerRadius();
    static QString tagBorderWidth();
    static QString tagIconHint();
    static QString clearButtonColor();
    static QString clearButtonHoverColor();
    static QString clearButtonPressedColor();
    static QString clearButtonHoverBackground();
    static QString clearButtonPressedBackground();
    static QString clearIconHint();
    static QString arrowColor();
    static QString arrowHoverColor();
    static QString arrowHoverBackground();
    static QString popupIconHint();

    // Calendars
    static QString adjacentMonthTextColor();
    static QString weekdayBackgroundColor();
    static QString weekdayTextColor();
    static QString rangeBackgroundColor();
    static QString todayBorderColor();
    static QString todayBorderWidth();
    static QString dateCornerRadius();
    static QString navigationColor();
    static QString navigationHoverColor();
    static QString actionBackgroundColor();
    static QString actionTextColor();

    // Slider, progress and switch surfaces
    static QString trackColor();
    static QString handleColor();
    static QString tooltipBackgroundColor();
    static QString progressColor();
    static QString successProgressColor();
    static QString warningProgressColor();
    static QString errorProgressColor();
    static QString bufferColor();
    static QString thumbColor();
    static QString focusRingColor();
    static QString markDotColor();
    static QString markDotBorderColor();
    static QString tickColor();
    static QString tooltipTextColor();
    static QString insideTextColor();
};

// Tag bases used to disambiguate widget styles from effect styles in container APIs.
struct WidgetStyleTag {
};

struct EffectStyleTag {
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::ColorScheme)
Q_DECLARE_METATYPE(animatedwidgets::StyleState)
Q_DECLARE_METATYPE(animatedwidgets::StateSet)
