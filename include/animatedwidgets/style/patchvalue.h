#pragma once

#include <QMetaType>
#include <QString>

#include <array>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

namespace animatedwidgets {

enum class TokenId {
    Canvas,
    Surface,
    SurfaceRaised,
    SurfaceHover,
    SurfacePressed,
    Accent,
    AccentHover,
    AccentPressed,
    TextPrimary,
    TextSecondary,
    TextDisabled,
    Border,
    BorderHover,
    FocusRing,
    Success,
    Warning,
    Error,
    ShadowColor,
    ShadowRadius,
    ShadowOffset,
    GlassTint,
    GlassBlurRadius,
    GlassDownsampleRatio,
    GlassSaturation,
    GlassBrightness,
    GlassHueDegrees,
    GlassEdgeHighlightColor,
    CornerRadius,
    BorderWidth,
    AnimationDuration
};

struct TokenRef {
    std::optional<TokenId> builtIn;
    QString customKey;

    static TokenRef of(TokenId id) {
        TokenRef ref;
        ref.builtIn = id;
        return ref;
    }

    static TokenRef custom(const QString& key) {
        TokenRef ref;
        ref.customKey = key;
        return ref;
    }

    bool isBuiltIn() const {
        return builtIn.has_value();
    }

    bool isCustom() const {
        return !builtIn.has_value() && !customKey.isEmpty();
    }

    bool isValid() const {
        return isBuiltIn() || isCustom();
    }

    bool operator==(const TokenRef& other) const {
        return builtIn == other.builtIn && customKey == other.customKey;
    }

    bool operator!=(const TokenRef& other) const {
        return !(*this == other);
    }
};

// Represents either a fixed value of type T or a deferred TokenRef evaluated against the active Theme.
template <typename T>
class StyleValue {
public:
    StyleValue() = default;

    StyleValue(const T& value)
        : m_data(value)
    {
    }

    StyleValue(T&& value)
        : m_data(std::move(value))
    {
    }

    StyleValue(const TokenRef& ref)
        : m_data(ref)
    {
    }

    StyleValue(TokenId id)
        : m_data(TokenRef::of(id))
    {
    }

    static StyleValue fixed(const T& value) {
        return StyleValue(value);
    }

    static StyleValue token(TokenId id) {
        return StyleValue(TokenRef::of(id));
    }

    static StyleValue customToken(const QString& key) {
        return StyleValue(TokenRef::custom(key));
    }

    bool isToken() const {
        return std::holds_alternative<TokenRef>(m_data);
    }

    bool isFixed() const {
        return std::holds_alternative<T>(m_data);
    }

    const T& value() const {
        return std::get<T>(m_data);
    }

    const TokenRef& tokenRef() const {
        return std::get<TokenRef>(m_data);
    }

    bool operator==(const StyleValue& other) const {
        return m_data == other.m_data;
    }

    bool operator!=(const StyleValue& other) const {
        return !(*this == other);
    }

private:
    std::variant<T, TokenRef> m_data = T{};
};

// Three-state patch wrapper: Inherit keeps upstream value, Set overrides it, Clear reverts to widget default.
template <typename T>
class PatchValue {
public:
    enum class Mode {
        Inherit,
        Set,
        Clear
    };

    PatchValue() = default;
    PatchValue(const PatchValue&) = default;
    PatchValue(PatchValue&&) = default;
    PatchValue& operator=(const PatchValue&) = default;
    PatchValue& operator=(PatchValue&&) = default;

    template <typename U,
              std::enable_if_t<std::is_convertible_v<U&&, T>
                                   && !std::is_same_v<std::decay_t<U>, PatchValue<T>>,
                               int> = 0>
    PatchValue(U&& value)
        : m_mode(Mode::Set)
        , m_value(std::forward<U>(value))
    {
    }

    static PatchValue inherit() {
        return {};
    }

    static PatchValue set(const T& value) {
        return PatchValue(value);
    }

    static PatchValue set(T&& value) {
        return PatchValue(std::move(value));
    }

    static PatchValue clear() {
        PatchValue result;
        result.m_mode = Mode::Clear;
        return result;
    }

    Mode mode() const {
        return m_mode;
    }

    bool isInherit() const {
        return m_mode == Mode::Inherit;
    }

    bool isSet() const {
        return m_mode == Mode::Set;
    }

    bool isClear() const {
        return m_mode == Mode::Clear;
    }

    const T& value() const {
        return m_value;
    }

    bool operator==(const PatchValue& other) const {
        if (m_mode != other.m_mode)
            return false;
        return m_mode != Mode::Set || m_value == other.m_value;
    }

    bool operator!=(const PatchValue& other) const {
        return !(*this == other);
    }

private:
    Mode m_mode = Mode::Inherit;
    T m_value{};
};

template <typename T>
using StylePatchValue = PatchValue<StyleValue<T>>;

enum class StateSlot {
    Normal = 0,
    Hover = 1,
    Pressed = 2,
    Checked = 3,
    Disabled = 4
};

inline constexpr std::array<StateSlot, 5> kAllStateSlots = {
    StateSlot::Normal,
    StateSlot::Hover,
    StateSlot::Pressed,
    StateSlot::Checked,
    StateSlot::Disabled
};

// Independent five-state container shared across backgrounds, borders, and content colors.
template <typename T>
struct StateValues {
    using Slot = StateSlot;

    T normal{};
    T hover{};
    T pressed{};
    T checked{};
    T disabled{};

    T& at(StateSlot slot) {
        switch (slot) {
            case StateSlot::Hover:
                return hover;
            case StateSlot::Pressed:
                return pressed;
            case StateSlot::Checked:
                return checked;
            case StateSlot::Disabled:
                return disabled;
            case StateSlot::Normal:
                break;
        }
        return normal;
    }

    const T& at(StateSlot slot) const {
        switch (slot) {
            case StateSlot::Hover:
                return hover;
            case StateSlot::Pressed:
                return pressed;
            case StateSlot::Checked:
                return checked;
            case StateSlot::Disabled:
                return disabled;
            case StateSlot::Normal:
                break;
        }
        return normal;
    }

    bool operator==(const StateValues& other) const {
        return normal == other.normal && hover == other.hover && pressed == other.pressed
            && checked == other.checked && disabled == other.disabled;
    }

    bool operator!=(const StateValues& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::TokenRef)
