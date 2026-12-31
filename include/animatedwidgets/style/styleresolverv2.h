#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/stylederivation.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

#include <functional>

namespace animatedwidgets {

enum class BuiltInPropertyKind {
    None,
    FillOrColor,
    ColorOnly,
    SignedIntensity,
    UnitOpacity,
    NonNegativeReal,
    NonNegativeInt,
    EasingCurve,
    BoolOnly
};

enum class ScopeMode { Inherit, Replace };

// Maps a widget property to a Theme/Scope global property in Layer 2 (below explicit widget rules).
struct SemanticPropertyBinding {
    QString widgetProperty;
    QString globalProperty;
    QString fallbackGlobalProperty;
    bool wrapColorAsFill = false;
    // When true, matches only active Hover/Pressed/Checked states (keeping Normal/Focus/Disabled at widget default).
    bool interactiveStatesOnly = false;
    // Non-empty: binds this global property as a state-scoped semantic candidate (e.g. Focus -> accentColor).
    StateSet requiredStates;
    // Non-empty: suppresses base-property fallback when effectiveStates contains any of these states,
    // allowing explicit globalStateProperties or lower-layer widget defaults to remain visible.
    StateSet excludedStates;

    bool operator==(const SemanticPropertyBinding& other) const {
        return widgetProperty == other.widgetProperty
            && globalProperty == other.globalProperty
            && fallbackGlobalProperty == other.fallbackGlobalProperty
            && wrapColorAsFill == other.wrapColorAsFill
            && interactiveStatesOnly == other.interactiveStatesOnly
            && requiredStates == other.requiredStates
            && excludedStates == other.excludedStates;
    }

    bool operator!=(const SemanticPropertyBinding& other) const {
        return !(*this == other);
    }
};

struct ScopeLayerV2 {
    ScopeMode mode = ScopeMode::Inherit;
    ThemeSnapshotPtr replaceTheme;
    ThemeSnapshotPtr patch;
};

struct StyleResolveInputV2 {
    // Inheritance chain ordered most-specific first (e.g. {"FilledIconButton", "FilledButton", "Button"}).
    QStringList typeChain;
    QString role;
    WidgetStyleData defaults;
    QVector<SemanticPropertyBinding> semanticBindings;
    // Cross-layer widget-property fallback pairs (e.g. partiallyCheckedIconColor -> checkedIconColor).
    QMap<QString, QString> propertyFallbacks;
    QStringList derivableProperties = { StylePropertyNames::backgroundColor() };
    QStringList stateProperties = {
        StylePropertyNames::backgroundColor(),
        StylePropertyNames::borderColor(),
        StylePropertyNames::borderWidth(),
        StylePropertyNames::textColor()
    };
    StateSet supportedStates;
    // Empty (default) attaches an immutable on-demand state plan covering all valid state combinations.
    // Non-empty pre-resolves and restricts lookup strictly to the requested states.
    QVector<StateSet> requestedStates;

    ThemeSnapshotPtr globalTheme;
    // Active ancestor scopes ordered outer-to-inner.
    QVector<ScopeLayerV2> scopes;
    WidgetStyleData instanceOverrides;
    AutoDerivationConfig autoDerivation;
    // Pure-data schema table for resolving effect defaults and validating properties; nullptr uses EffectSchemaTable::builtIn().
    const EffectSchemaTable* effectSchemas = nullptr;
    ResolvedGlass defaultGlass;
    ResolvedShadowV2 defaultShadow;
    // Hosts managing a built-in DropShadowEffect (such as ShadowWidget) consume ResolvedStyleV2::shadow directly.
    bool handlesShadowBuiltIn = false;
    bool collectTrace = false;
};

struct StyleResolveResultV2 {
    bool ok = true;
    ResolvedStyleV2 style;
    QString effectiveThemeName;
    StyleResolveTrace trace;
    QVector<StyleValidationError> errors;
};

// Pure-data layered style resolver preserving per-layer candidate provenance and state derivation order.
class StyleResolverV2 final {
public:
    using CustomPropertyValidator =
        std::function<bool(const QString& propertyName, const QVariant& value, QString* errorOut)>;

    static BuiltInPropertyKind propertyKind(const QString& name);
    static StyleResolveResultV2 resolve(const StyleResolveInputV2& input);

    static QVector<StyleValidationError> validateSnapshot(
        const ThemeSnapshot& snapshot,
        const CustomPropertyValidator& customValidator = {},
        const EffectSchemaTable* effectSchemas = nullptr);

    static StateSet normalizeStates(StateSet rawStates, StateSet supportedStates = {});

    // Returns true if lhs wins over rhs under equal-cardinality conflict tie-breaking:
    // disabled > pressed > focus > error > readonly > checked > selected > hover.
    static bool isHigherStatePriority(StateSet lhs, StateSet rhs);

    // Built-in semantic global bindings for standard button variants.
    static QVector<SemanticPropertyBinding> standardButtonBindings(const QString& buttonType);
    // Built-in semantic global bindings for standard input controls.
    static QVector<SemanticPropertyBinding> standardInputBindings(const QString& inputType = {});
    // Built-in semantic global bindings and property fallbacks for standard selection controls.
    static QVector<SemanticPropertyBinding> standardSelectionBindings(const QString& selectionType = {});
    static QMap<QString, QString> standardSelectionPropertyFallbacks(const QString& selectionType = {});
    // Built-in semantic global bindings for shadow/card containers, popups, comboboxes, and calendars.
    static QVector<SemanticPropertyBinding> standardContainerBindings(const QString& containerType = {});
    static QVector<SemanticPropertyBinding> standardPopupBindings(const QString& popupType = {});
    static QVector<SemanticPropertyBinding> standardComboBoxBindings(const QString& comboBoxType = {});
    static QVector<SemanticPropertyBinding> standardCalendarBindings(const QString& calendarType = {});
    // Built-in semantic bindings shared by native and layered controls in each family.
    static QVector<SemanticPropertyBinding> standardSliderBindings();
    static QVector<SemanticPropertyBinding> standardProgressBarBindings();
    static QVector<SemanticPropertyBinding> standardSwitchBindings();
    static QVector<SemanticPropertyBinding> standardScrollBarBindings();
    static QVector<SemanticPropertyBinding> standardLabelBindings();
};

} // namespace animatedwidgets
