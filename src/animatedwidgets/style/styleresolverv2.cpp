#include "animatedwidgets/style/styleresolverv2.h"

#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/internal/resolvedstateplan.h"
#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/shadowstyle.h"

#include <QColor>
#include <QEasingCurve>
#include <QMutexLocker>
#include <QSet>
#include <QtMath>

#include <algorithm>
#include <limits>

namespace animatedwidgets {

namespace {

constexpr StyleState kConflictPriorityOrder[] = {
    StyleState::Disabled,
    StyleState::Pressed,
    StyleState::Focus,
    StyleState::Error,
    StyleState::ReadOnly,
    StyleState::Checked,
    StyleState::Selected,
    StyleState::Hover
};

constexpr StateSet kInteractiveMask =
    StateSet(StyleState::Disabled) | StyleState::Pressed | StyleState::Hover;

constexpr StateSet kPersistentMask =
    StateSet(StyleState::Checked) | StyleState::Selected | StyleState::Error | StyleState::ReadOnly;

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

struct LayerLookupResult {
    bool found = false;
    QVariant value;
    StateSet matchedStates;
    ResolveValueOrigin origin = ResolveValueOrigin::Default;
    QString derivationNote;
};

struct BestStateCandidate {
    bool found = false;
    StateSet states;
    QVariant value;
};

class ResolverV2Helpers final {
public:
    static BuiltInPropertyKind builtInPropertyKind(const QString& name) {
        if (name == StylePropertyNames::backgroundColor()
            || name == StylePropertyNames::surfaceColor()
            || name == StylePropertyNames::trackColor()
            || name == StylePropertyNames::handleColor()
            || name == StylePropertyNames::tooltipBackgroundColor()
            || name == StylePropertyNames::progressColor()
            || name == StylePropertyNames::successProgressColor()
            || name == StylePropertyNames::warningProgressColor()
            || name == StylePropertyNames::errorProgressColor()
            || name == StylePropertyNames::bufferColor()
            || name == StylePropertyNames::thumbColor()
            || name == StylePropertyNames::tagBackgroundColor()) {
            return BuiltInPropertyKind::FillOrColor;
        }
        if (name == StylePropertyNames::accentColor()
            || name == StylePropertyNames::textColor()
            || name == StylePropertyNames::focusRingColor()
            || name == StylePropertyNames::markDotColor()
            || name == StylePropertyNames::markDotBorderColor()
            || name == StylePropertyNames::tickColor()
            || name == StylePropertyNames::tooltipTextColor()
            || name == StylePropertyNames::insideTextColor()
            || name == StylePropertyNames::borderColor()
            || name == StylePropertyNames::successColor()
            || name == StylePropertyNames::warningColor()
            || name == StylePropertyNames::errorColor()
            || name == StylePropertyNames::leadingIconColor()
            || name == StylePropertyNames::leadingIconHoverColor()
            || name == StylePropertyNames::leadingIconPressedColor()
            || name == StylePropertyNames::leadingIconDisabledColor()
            || name == StylePropertyNames::leadingIconHoverBackground()
            || name == StylePropertyNames::leadingIconPressedBackground()
            || name == StylePropertyNames::leadingIconDisabledBackground()
            || name == StylePropertyNames::trailingIconColor()
            || name == StylePropertyNames::trailingIconHoverColor()
            || name == StylePropertyNames::trailingIconPressedColor()
            || name == StylePropertyNames::trailingIconDisabledColor()
            || name == StylePropertyNames::trailingIconHoverBackground()
            || name == StylePropertyNames::trailingIconPressedBackground()
            || name == StylePropertyNames::trailingIconDisabledBackground()
            || name == StylePropertyNames::highlightColor()
            || name == StylePropertyNames::stepButtonColor()
            || name == StylePropertyNames::stepButtonHoverColor()
            || name == StylePropertyNames::stepButtonPressedColor()
            || name == StylePropertyNames::stepButtonDisabledColor()
            || name == StylePropertyNames::stepButtonHoverBackground()
            || name == StylePropertyNames::stepButtonPressedBackground()
            || name == StylePropertyNames::stepButtonDisabledBackground()
            || name == StylePropertyNames::dividerColor()
            || name == StylePropertyNames::checkedIconColor()
            || name == StylePropertyNames::uncheckedIconColor()
            || name == StylePropertyNames::partiallyCheckedIconColor()
            || name == StylePropertyNames::listBackgroundColor()
            || name == StylePropertyNames::itemBackgroundColor()
            || name == StylePropertyNames::separatorColor()
            || name == StylePropertyNames::groupTitleColor()
            || name == StylePropertyNames::createButtonContentColor()
            || name == StylePropertyNames::createButtonHoverContentColor()
            || name == StylePropertyNames::createButtonPressedContentColor()
            || name == StylePropertyNames::createButtonHoverBackground()
            || name == StylePropertyNames::createButtonPressedBackground()
            || name == StylePropertyNames::tagBorderColor()
            || name == StylePropertyNames::tagTextColor()
            || name == StylePropertyNames::clearButtonColor()
            || name == StylePropertyNames::clearButtonHoverColor()
            || name == StylePropertyNames::clearButtonPressedColor()
            || name == StylePropertyNames::clearButtonHoverBackground()
            || name == StylePropertyNames::clearButtonPressedBackground()
            || name == StylePropertyNames::arrowColor()
            || name == StylePropertyNames::arrowHoverColor()
            || name == StylePropertyNames::arrowHoverBackground()
            || name == StylePropertyNames::adjacentMonthTextColor()
            || name == StylePropertyNames::weekdayBackgroundColor()
            || name == StylePropertyNames::weekdayTextColor()
            || name == StylePropertyNames::rangeBackgroundColor()
            || name == StylePropertyNames::todayBorderColor()
            || name == StylePropertyNames::navigationColor()
            || name == StylePropertyNames::navigationHoverColor()
            || name == StylePropertyNames::actionBackgroundColor()
            || name == StylePropertyNames::actionTextColor()) {
            return BuiltInPropertyKind::ColorOnly;
        }
        if (name == StylePropertyNames::hoverIntensity()
            || name == StylePropertyNames::pressedIntensity()
            || name == StylePropertyNames::checkedIntensity()) {
            return BuiltInPropertyKind::SignedIntensity;
        }
        if (name == StylePropertyNames::disabledOpacity())
            return BuiltInPropertyKind::UnitOpacity;
        if (name == StylePropertyNames::borderWidth())
            return BuiltInPropertyKind::NonNegativeReal;
        if (name == StylePropertyNames::cornerRadius()
            || name == StylePropertyNames::animationDuration()
            || name == StylePropertyNames::iconSpacing()
            || name == StylePropertyNames::contentPadding()
            || name == StylePropertyNames::createButtonCornerRadius()
            || name == StylePropertyNames::tagCornerRadius()
            || name == StylePropertyNames::tagBorderWidth()
            || name == StylePropertyNames::todayBorderWidth()
            || name == StylePropertyNames::dateCornerRadius()) {
            return BuiltInPropertyKind::NonNegativeInt;
        }
        if (name == StylePropertyNames::easingCurve())
            return BuiltInPropertyKind::EasingCurve;
        if (name == StylePropertyNames::iconHint()
            || name == StylePropertyNames::leadingIconHint()
            || name == StylePropertyNames::trailingIconHint()
            || name == StylePropertyNames::highlightEnabled()
            || name == StylePropertyNames::highlightBold()
            || name == StylePropertyNames::itemSelectedBold()
            || name == StylePropertyNames::itemIconHint()
            || name == StylePropertyNames::arrowIconHint()
            || name == StylePropertyNames::tagIconHint()
            || name == StylePropertyNames::clearIconHint()
            || name == StylePropertyNames::popupIconHint()) {
            return BuiltInPropertyKind::BoolOnly;
        }
        return BuiltInPropertyKind::None;
    }

    static bool extractStrictReal(const QVariant& value, double& out) {
        switch (value.userType()) {
            case QMetaType::Double:
            case QMetaType::Float:
            case QMetaType::Int:
            case QMetaType::UInt:
            case QMetaType::LongLong:
            case QMetaType::ULongLong:
            case QMetaType::Short:
            case QMetaType::UShort: {
                bool ok = false;
                const double num = value.toDouble(&ok);
                if (!ok || !qIsFinite(num))
                    return false;
                out = num;
                return true;
            }
            default:
                return false;
        }
    }

    static bool extractStrictNonNegativeInt(const QVariant& value, int& out) {
        switch (value.userType()) {
            case QMetaType::Int: {
                const int num = value.toInt();
                if (num < 0)
                    return false;
                out = num;
                return true;
            }
            case QMetaType::Short: {
                const short num = value.value<short>();
                if (num < 0)
                    return false;
                out = static_cast<int>(num);
                return true;
            }
            case QMetaType::UShort: {
                out = static_cast<int>(value.value<ushort>());
                return true;
            }
            case QMetaType::UInt: {
                const quint32 num = value.toUInt();
                if (num > static_cast<quint32>(std::numeric_limits<int>::max()))
                    return false;
                out = static_cast<int>(num);
                return true;
            }
            case QMetaType::LongLong: {
                const qint64 num = value.toLongLong();
                if (num < 0 || num > static_cast<qint64>(std::numeric_limits<int>::max()))
                    return false;
                out = static_cast<int>(num);
                return true;
            }
            case QMetaType::ULongLong: {
                const quint64 num = value.toULongLong();
                if (num > static_cast<quint64>(std::numeric_limits<int>::max()))
                    return false;
                out = static_cast<int>(num);
                return true;
            }
            default:
                return false;
        }
    }

    static QVariant normalizeFillIfNeeded(const QVariant& value, bool wrapColorAsFill) {
        if (!wrapColorAsFill || value.userType() != QMetaType::QColor)
            return value;

        const QColor color = value.value<QColor>();
        if (color.isValid())
            return QVariant::fromValue(SurfaceFill::solid(color));
        return value;
    }

    static bool isHigherCandidateState(StateSet lhs, StateSet rhs) {
        const int lhsCount = lhs.count();
        const int rhsCount = rhs.count();
        if (lhsCount != rhsCount)
            return lhsCount > rhsCount;

        for (const StyleState state : kConflictPriorityOrder) {
            const bool lhsHas = lhs.contains(state);
            const bool rhsHas = rhs.contains(state);
            if (lhsHas != rhsHas)
                return lhsHas;
        }
        return false;
    }

    static const SemanticPropertyBinding* findSemanticBinding(
        const QVector<SemanticPropertyBinding>& bindings, const QString& widgetProperty) {
        for (const SemanticPropertyBinding& binding : bindings) {
            if (binding.widgetProperty == widgetProperty)
                return &binding;
        }
        return nullptr;
    }

    static bool isDirectGlobalCoefficient(const QString& propName) {
        return propName == StylePropertyNames::hoverIntensity()
            || propName == StylePropertyNames::pressedIntensity()
            || propName == StylePropertyNames::checkedIntensity()
            || propName == StylePropertyNames::disabledOpacity();
    }

    static void appendRuleCandidatesForSnapshot(const ThemeSnapshotPtr& snapshot,
                                                StyleSourceLayer layer,
                                                int scopeIndex,
                                                const QStringList& typeChain,
                                                const QString& role,
                                                QVector<CompiledCandidateLayer>& out) {
        const QString trimmedRole = role.trimmed();
        if (!trimmedRole.isEmpty()) {
            for (const QString& typeName : typeChain) {
                const StyleTargetKey key = StyleTargetKey::make(typeName, trimmedRole);
                if (const WidgetStyleData* rule = snapshot->findWidgetStyle(key)) {
                    CompiledCandidateLayer src;
                    src.kind = CompiledCandidateLayer::Kind::SnapshotWidgetRule;
                    src.layer = layer;
                    src.scopeIndex = scopeIndex;
                    src.snapshotOwner = snapshot;
                    src.snapshotRule = rule;
                    out.append(std::move(src));
                }
            }
        }

        for (const QString& typeName : typeChain) {
            const StyleTargetKey key = StyleTargetKey::make(typeName);
            if (const WidgetStyleData* rule = snapshot->findWidgetStyle(key)) {
                CompiledCandidateLayer src;
                src.kind = CompiledCandidateLayer::Kind::SnapshotWidgetRule;
                src.layer = layer;
                src.scopeIndex = scopeIndex;
                src.snapshotOwner = snapshot;
                src.snapshotRule = rule;
                out.append(std::move(src));
            }
        }
    }

    static void buildCandidateChain(const StyleResolveInputV2& input,
                                    ThemeSnapshotPtr& effectiveBaseThemeOut,
                                    QVector<CompiledCandidateLayer>& candidatesOut,
                                    QVector<const ThemeSnapshot*>& orderedEffectSnapshotsOut) {
        int startScopeIdx = 0;
        effectiveBaseThemeOut = input.globalTheme;
        for (int i = input.scopes.size() - 1; i >= 0; --i) {
            if (input.scopes.at(i).mode == ScopeMode::Replace) {
                startScopeIdx = i;
                effectiveBaseThemeOut = input.scopes.at(i).replaceTheme;
                break;
            }
        }

        // Layer 5: Instance overrides (highest priority, detached copy for plan isolation).
        if (!input.instanceOverrides.isEmpty()) {
            CompiledCandidateLayer src;
            src.kind = CompiledCandidateLayer::Kind::OwnedWidgetRule;
            src.layer = StyleSourceLayer::InstanceOverride;
            src.ownedRule = input.instanceOverrides.detachedCopy();
            candidatesOut.append(std::move(src));
        }

        // Layer 4: Active scope patches ordered inner-to-outer (widget rules then scope globals per scope).
        for (int i = input.scopes.size() - 1; i >= startScopeIdx; --i) {
            const ScopeLayerV2& scope = input.scopes.at(i);
            if (!scope.patch)
                continue;

            appendRuleCandidatesForSnapshot(scope.patch, StyleSourceLayer::ScopePatch, i,
                                            input.typeChain, input.role, candidatesOut);

            if (!scope.patch->globalProperties().isEmpty() || !scope.patch->globalStateProperties().isEmpty()) {
                CompiledCandidateLayer globalSrc;
                globalSrc.kind = CompiledCandidateLayer::Kind::SnapshotGlobal;
                globalSrc.layer = StyleSourceLayer::ScopePatch;
                globalSrc.scopeIndex = i;
                globalSrc.snapshotOwner = scope.patch;
                candidatesOut.append(std::move(globalSrc));
            }
        }

        // Layer 3 (explicit widget rules) and Layer 2 (semantic globals) from effective base theme.
        if (effectiveBaseThemeOut && effectiveBaseThemeOut->isValid()) {
            appendRuleCandidatesForSnapshot(effectiveBaseThemeOut, StyleSourceLayer::ThemeRule, -1,
                                            input.typeChain, input.role, candidatesOut);

            if (!effectiveBaseThemeOut->globalProperties().isEmpty()
                || !effectiveBaseThemeOut->globalStateProperties().isEmpty()) {
                CompiledCandidateLayer globalSrc;
                globalSrc.kind = CompiledCandidateLayer::Kind::SnapshotGlobal;
                globalSrc.layer = StyleSourceLayer::SemanticGlobal;
                globalSrc.snapshotOwner = effectiveBaseThemeOut;
                candidatesOut.append(std::move(globalSrc));
            }
            orderedEffectSnapshotsOut.append(effectiveBaseThemeOut.data());
        }

        // Active snapshots ordered low-to-high for deterministic effect accumulation.
        for (int i = startScopeIdx; i < input.scopes.size(); ++i) {
            if (input.scopes.at(i).patch)
                orderedEffectSnapshotsOut.append(input.scopes.at(i).patch.data());
        }

        // Layer 1: Widget defaults (lowest priority, detached copy for plan isolation).
        CompiledCandidateLayer defaultSrc;
        defaultSrc.kind = CompiledCandidateLayer::Kind::OwnedWidgetRule;
        defaultSrc.layer = StyleSourceLayer::WidgetDefault;
        defaultSrc.ownedRule = input.defaults.detachedCopy();
        candidatesOut.append(std::move(defaultSrc));
    }

    static bool hasBasePropertyInMap(const QVariantMap& baseProps, const QString& propName,
                                     bool wrapColorAsFill, QVariant& valueOut) {
        const auto it = baseProps.constFind(propName);
        if (it == baseProps.constEnd())
            return false;
        valueOut = normalizeFillIfNeeded(it.value(), wrapColorAsFill);
        return true;
    }

    static bool findStateProperty(const QMap<StateSet, StatePropertyBag>& stateProps,
                                  StateSet key,
                                  const QString& propName,
                                  bool wrapColorAsFill,
                                  QVariant& valueOut) {
        const auto it = stateProps.constFind(key);
        if (it == stateProps.constEnd() || !it.value().hasProperty(propName))
            return false;
        valueOut = normalizeFillIfNeeded(it.value().property(propName), wrapColorAsFill);
        return true;
    }

    // D-026: Same-layer ButtonLegacy Auto sibling fallback, strictly gated to unset derivation coefficients.
    static bool tryButtonLegacyAutoChecked(const QMap<StateSet, StatePropertyBag>& stateProps,
                                           const QString& propName,
                                           bool wrapColorAsFill,
                                           const DerivationCoefficients& coefficients,
                                           const AutoDerivationConfig& autoConfig,
                                           LayerLookupResult& resultOut) {
        if (autoConfig.fallbackPolicy != AutoFallbackPolicy::ButtonLegacy
            || coefficients.checkedIntensity.has_value()) {
            return false;
        }

        QVariant sibling;
        if (findStateProperty(stateProps, StateSet(StyleState::Pressed), propName, wrapColorAsFill, sibling)) {
            resultOut.found = true;
            resultOut.value = StyleSnapshotUtils::detachedValue(sibling);
            resultOut.matchedStates = StateSet(StyleState::Pressed);
            resultOut.origin = ResolveValueOrigin::Derived;
            resultOut.derivationNote = QStringLiteral("derived(auto:checked-from-pressed)");
            return true;
        }
        if (findStateProperty(stateProps, StateSet(StyleState::Hover), propName, wrapColorAsFill, sibling)) {
            resultOut.found = true;
            resultOut.value = StyleSnapshotUtils::detachedValue(
                StyleDerivationUtils::deriveAutoFactor(sibling, autoConfig.checkedFromHoverFactor));
            resultOut.matchedStates = StateSet(StyleState::Hover);
            resultOut.origin = ResolveValueOrigin::Derived;
            resultOut.derivationNote = QStringLiteral("derived(auto:checked-from-hover)");
            return true;
        }
        return false;
    }

    static bool tryButtonLegacyAutoPressed(const QMap<StateSet, StatePropertyBag>& stateProps,
                                           const QString& propName,
                                           bool wrapColorAsFill,
                                           const DerivationCoefficients& coefficients,
                                           const AutoDerivationConfig& autoConfig,
                                           LayerLookupResult& resultOut) {
        if (autoConfig.fallbackPolicy != AutoFallbackPolicy::ButtonLegacy
            || coefficients.pressedIntensity.has_value()) {
            return false;
        }

        QVariant hoverVal;
        if (findStateProperty(stateProps, StateSet(StyleState::Hover), propName, wrapColorAsFill, hoverVal)) {
            resultOut.found = true;
            resultOut.value = StyleSnapshotUtils::detachedValue(
                StyleDerivationUtils::deriveAutoFactor(hoverVal, autoConfig.pressedFromHoverFactor));
            resultOut.matchedStates = StateSet(StyleState::Hover);
            resultOut.origin = ResolveValueOrigin::Derived;
            resultOut.derivationNote = QStringLiteral("derived(auto:pressed-from-hover)");
            return true;
        }
        return false;
    }

    static StyleState singleInteractiveState(StateSet activeInteractive) {
        if (activeInteractive.contains(StyleState::Disabled))
            return StyleState::Disabled;
        if (activeInteractive.contains(StyleState::Pressed))
            return StyleState::Pressed;
        if (activeInteractive.contains(StyleState::Hover))
            return StyleState::Hover;
        return StyleState::None;
    }

    static bool isBackgroundProperty(const QString& propName) {
        return propName == StylePropertyNames::backgroundColor()
            || propName == StylePropertyNames::surfaceColor();
    }

    static LayerLookupResult deriveInteractiveFromBase(const QVariantMap& baseProps,
                                                       const QMap<StateSet, StatePropertyBag>& stateProps,
                                                       const QString& propName,
                                                       StateSet effectiveStates,
                                                       StyleState interactiveBit,
                                                       bool wrapColorAsFill,
                                                       const DerivationCoefficients& coefficients,
                                                       const AutoDerivationConfig& autoConfig) {
        LayerLookupResult result;

        // D-026: Same-layer ButtonLegacy Auto sibling fallback for Pressed when Checked is not active.
        if (interactiveBit == StyleState::Pressed && !effectiveStates.contains(StyleState::Checked)) {
            if (tryButtonLegacyAutoPressed(stateProps, propName, wrapColorAsFill, coefficients, autoConfig, result))
                return result;
        }

        QVariant baseVal;
        if (!hasBasePropertyInMap(baseProps, propName, wrapColorAsFill, baseVal))
            return result;

        QVariant currentVal = baseVal;
        QString combinedNote;
        StateSet matchedFrom = StateSet();
        if (effectiveStates.contains(StyleState::Checked)) {
            LayerLookupResult checkedAuto;
            if (tryButtonLegacyAutoChecked(stateProps, propName, wrapColorAsFill, coefficients, autoConfig, checkedAuto)) {
                currentVal = checkedAuto.value;
                combinedNote = checkedAuto.derivationNote;
                matchedFrom = checkedAuto.matchedStates;
            } else {
                QString checkedNote;
                currentVal = StyleDerivationUtils::derivePropertyValue(
                    currentVal, StyleState::Checked, coefficients, autoConfig, &checkedNote);
                combinedNote = checkedNote;
            }
        }

        QString interactiveNote;
        currentVal = StyleDerivationUtils::derivePropertyValue(
            currentVal, interactiveBit, coefficients, autoConfig, &interactiveNote);
        if (!combinedNote.isEmpty() && !interactiveNote.isEmpty())
            combinedNote += QStringLiteral(" -> ") + interactiveNote;
        else if (combinedNote.isEmpty())
            combinedNote = interactiveNote;

        result.found = true;
        result.value = StyleSnapshotUtils::detachedValue(currentVal);
        result.matchedStates = matchedFrom;
        result.origin = ResolveValueOrigin::Derived;
        result.derivationNote = combinedNote;
        return result;
    }

    static LayerLookupResult matchDerivableInteractive(const QVariantMap& baseProps,
                                                       const QMap<StateSet, StatePropertyBag>& stateProps,
                                                       const QString& propName,
                                                       StateSet effectiveStates,
                                                       StateSet activeInteractive,
                                                       bool wrapColorAsFill,
                                                       StyleSourceLayer sourceLayer,
                                                       const DerivationCoefficients& coefficients,
                                                       const AutoDerivationConfig& autoConfig) {
        LayerLookupResult result;
        const ResolveValueOrigin directOrigin = sourceLayer == StyleSourceLayer::WidgetDefault
            ? ResolveValueOrigin::Default
            : ResolveValueOrigin::Explicit;
        const StyleState interactiveBit = singleInteractiveState(activeInteractive);

        // Step 1: Explicit multi-state background containing the active interactive state.
        BestStateCandidate bestMulti;
        for (auto it = stateProps.constBegin(); it != stateProps.constEnd(); ++it) {
            const StateSet s = it.key();
            if (s.count() < 2 || !effectiveStates.containsAll(s) || !s.containsAll(activeInteractive))
                continue;
            if (!it.value().hasProperty(propName))
                continue;
            if (!bestMulti.found || isHigherCandidateState(s, bestMulti.states)) {
                bestMulti.found = true;
                bestMulti.states = s;
                bestMulti.value = normalizeFillIfNeeded(it.value().property(propName), wrapColorAsFill);
            }
        }
        if (bestMulti.found) {
            result.found = true;
            result.value = StyleSnapshotUtils::detachedValue(bestMulti.value);
            result.matchedStates = bestMulti.states;
            result.origin = directOrigin;
            return result;
        }

        // Step 2: Derive from the highest-priority matching persistent-state background in this layer.
        BestStateCandidate bestPersistent;
        for (auto it = stateProps.constBegin(); it != stateProps.constEnd(); ++it) {
            const StateSet s = it.key();
            if (!effectiveStates.containsAll(s) || s.containsAny(kInteractiveMask) || !s.containsAny(kPersistentMask))
                continue;
            if (!it.value().hasProperty(propName))
                continue;
            if (!bestPersistent.found || isHigherCandidateState(s, bestPersistent.states)) {
                bestPersistent.found = true;
                bestPersistent.states = s;
                bestPersistent.value = normalizeFillIfNeeded(it.value().property(propName), wrapColorAsFill);
            }
        }
        if (bestPersistent.found) {
            QString note;
            result.found = true;
            result.value = StyleSnapshotUtils::detachedValue(
                StyleDerivationUtils::derivePropertyValue(
                    bestPersistent.value, interactiveBit, coefficients, autoConfig, &note));
            result.matchedStates = bestPersistent.states;
            result.origin = ResolveValueOrigin::Derived;
            result.derivationNote = note;
            return result;
        }

        // Step 3: Explicit single interactive-state background in this layer.
        QVariant singleVal;
        if (findStateProperty(stateProps, activeInteractive, propName, wrapColorAsFill, singleVal)) {
            result.found = true;
            result.value = StyleSnapshotUtils::detachedValue(singleVal);
            result.matchedStates = activeInteractive;
            result.origin = directOrigin;
            return result;
        }

        // Step 4: Same-layer Pressed fallback and base-background derivation.
        return deriveInteractiveFromBase(baseProps, stateProps, propName, effectiveStates,
                                         interactiveBit, wrapColorAsFill, coefficients, autoConfig);
    }

    static LayerLookupResult matchInPropertyMaps(const QVariantMap& baseProps,
                                                 const QMap<StateSet, StatePropertyBag>& stateProps,
                                                 const QString& propName,
                                                 StateSet effectiveStates,
                                                 bool derivable,
                                                 bool wrapColorAsFill,
                                                 StyleSourceLayer sourceLayer,
                                                 const DerivationCoefficients& coefficients,
                                                 const AutoDerivationConfig& autoConfig) {
        LayerLookupResult result;
        const ResolveValueOrigin directOrigin = sourceLayer == StyleSourceLayer::WidgetDefault
            ? ResolveValueOrigin::Default
            : ResolveValueOrigin::Explicit;

        if (effectiveStates.isEmpty()) {
            QVariant baseVal;
            if (hasBasePropertyInMap(baseProps, propName, wrapColorAsFill, baseVal)) {
                result.found = true;
                result.value = StyleSnapshotUtils::detachedValue(baseVal);
                result.matchedStates = StateSet();
                result.origin = directOrigin;
            }
            return result;
        }

        // Only background/surface properties use the dedicated interactive derivation order (D-058).
        const StateSet activeInteractive = effectiveStates & kInteractiveMask;
        if (derivable && !activeInteractive.isEmpty() && isBackgroundProperty(propName)) {
            return matchDerivableInteractive(baseProps, stateProps, propName, effectiveStates,
                                             activeInteractive, wrapColorAsFill, sourceLayer,
                                             coefficients, autoConfig);
        }

        // Non-background properties (including derivable borderColor/textColor) and non-interactive states:
        // 1. Best matching explicit state subset by cardinality and conflict priority.
        BestStateCandidate best;
        for (auto it = stateProps.constBegin(); it != stateProps.constEnd(); ++it) {
            const StateSet candidateStates = it.key();
            if (!effectiveStates.containsAll(candidateStates) || !it.value().hasProperty(propName))
                continue;
            if (!best.found || isHigherCandidateState(candidateStates, best.states)) {
                best.found = true;
                best.states = candidateStates;
                best.value = normalizeFillIfNeeded(it.value().property(propName), wrapColorAsFill);
            }
        }

        if (best.found) {
            result.found = true;
            result.value = StyleSnapshotUtils::detachedValue(best.value);
            result.matchedStates = best.states;
            result.origin = directOrigin;
            return result;
        }

        // 2. Missing explicit state on derivable non-background property (borderColor / textColor):
        //    derive via sibling Pressed fallback or base property.
        if (derivable && !activeInteractive.isEmpty()) {
            return deriveInteractiveFromBase(baseProps, stateProps, propName, effectiveStates,
                                             singleInteractiveState(activeInteractive), wrapColorAsFill,
                                             coefficients, autoConfig);
        }

        // 3. Same-layer ButtonLegacy Auto sibling fallback for Checked when no explicit Checked state matched.
        if (derivable && effectiveStates.contains(StyleState::Checked)) {
            if (tryButtonLegacyAutoChecked(stateProps, propName, wrapColorAsFill, coefficients, autoConfig, result))
                return result;
        }

        // 4. Fallback to base property (with checked derivation when derivable & Checked is active).
        QVariant baseVal;
        if (!hasBasePropertyInMap(baseProps, propName, wrapColorAsFill, baseVal))
            return result;

        if (derivable && effectiveStates.contains(StyleState::Checked)) {
            QString note;
            result.found = true;
            result.value = StyleSnapshotUtils::detachedValue(
                StyleDerivationUtils::derivePropertyValue(
                    baseVal, StyleState::Checked, coefficients, autoConfig, &note));
            result.matchedStates = StateSet();
            result.origin = ResolveValueOrigin::Derived;
            result.derivationNote = note;
            return result;
        }

        result.found = true;
        result.value = StyleSnapshotUtils::detachedValue(baseVal);
        result.matchedStates = StateSet();
        result.origin = directOrigin;
        return result;
    }

    static LayerLookupResult matchSemanticBinding(const ThemeSnapshot& snapshot,
                                                  const SemanticPropertyBinding& binding,
                                                  StateSet effectiveStates,
                                                  bool derivable,
                                                  StyleSourceLayer layer,
                                                  const DerivationCoefficients& coefficients,
                                                  const AutoDerivationConfig& autoConfig) {
        if (binding.interactiveStatesOnly) {
            constexpr StateSet kActiveFillMask =
                StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked;
            if (!effectiveStates.containsAny(kActiveFillMask)
                || effectiveStates.contains(StyleState::Disabled)) {
                return {};
            }
        }

        if (!binding.requiredStates.isEmpty()) {
            if (!effectiveStates.containsAll(binding.requiredStates)
                || effectiveStates.containsAny(binding.excludedStates)) {
                return {};
            }

            auto tryStateScopedProp = [&](const QString& globalProp) -> LayerLookupResult {
                LayerLookupResult hit = matchInPropertyMaps(snapshot.globalProperties(),
                                                            snapshot.globalStateProperties(),
                                                            globalProp,
                                                            effectiveStates,
                                                            false,
                                                            binding.wrapColorAsFill,
                                                            layer,
                                                            coefficients,
                                                            autoConfig);
                if (hit.found)
                    hit.matchedStates = hit.matchedStates | binding.requiredStates;
                return hit;
            };

            LayerLookupResult primary = tryStateScopedProp(binding.globalProperty);
            if (primary.found || binding.fallbackGlobalProperty.isEmpty())
                return primary;
            return tryStateScopedProp(binding.fallbackGlobalProperty);
        }

        // When excludedStates matches, check explicit global state bags only without falling back to base.
        static const QVariantMap kEmptyBase;
        const bool skipBase = effectiveStates.containsAny(binding.excludedStates);
        const QVariantMap& baseMap = skipBase ? kEmptyBase : snapshot.globalProperties();
        const bool allowDerive = derivable && !skipBase;

        LayerLookupResult primary = matchInPropertyMaps(baseMap,
                                                        snapshot.globalStateProperties(),
                                                        binding.globalProperty,
                                                        effectiveStates,
                                                        allowDerive,
                                                        binding.wrapColorAsFill,
                                                        layer,
                                                        coefficients,
                                                        autoConfig);
        if (primary.found || binding.fallbackGlobalProperty.isEmpty())
            return primary;

        return matchInPropertyMaps(baseMap,
                                   snapshot.globalStateProperties(),
                                   binding.fallbackGlobalProperty,
                                   effectiveStates,
                                   allowDerive,
                                   binding.wrapColorAsFill,
                                   layer,
                                   coefficients,
                                   autoConfig);
    }

    static LayerLookupResult lookupInCandidate(const CompiledCandidateLayer& candidate,
                                               const QString& widgetProperty,
                                               StateSet effectiveStates,
                                               bool derivable,
                                               const QVector<SemanticPropertyBinding>& bindings,
                                               const DerivationCoefficients& coefficients,
                                               const AutoDerivationConfig& autoConfig) {
        if (const WidgetStyleData* rule = candidate.widgetRule()) {
            return matchInPropertyMaps(rule->baseProperties(),
                                       rule->stateProperties(),
                                       widgetProperty,
                                       effectiveStates,
                                       derivable,
                                       false,
                                       candidate.layer,
                                       coefficients,
                                       autoConfig);
        }

        const ThemeSnapshot* snapshot = candidate.globalSnapshot();
        if (!snapshot)
            return {};

        bool hasAnyBinding = false;
        LayerLookupResult best;
        for (const SemanticPropertyBinding& binding : bindings) {
            if (binding.widgetProperty != widgetProperty)
                continue;
            hasAnyBinding = true;

            const LayerLookupResult hit = matchSemanticBinding(
                *snapshot, binding, effectiveStates, derivable, candidate.layer, coefficients, autoConfig);
            if (!hit.found)
                continue;

            if (!best.found || isHigherCandidateState(hit.matchedStates, best.matchedStates))
                best = hit;
        }

        if (hasAnyBinding)
            return best;

        if (!isDirectGlobalCoefficient(widgetProperty))
            return {};
        return matchInPropertyMaps(snapshot->globalProperties(),
                                   snapshot->globalStateProperties(),
                                   widgetProperty,
                                   effectiveStates,
                                   false,
                                   false,
                                   candidate.layer,
                                   coefficients,
                                   autoConfig);
    }

    static std::optional<qreal> resolveCoefficient(const QVector<CompiledCandidateLayer>& candidates,
                                                   const QVector<SemanticPropertyBinding>& bindings,
                                                   const QString& coeffName,
                                                   double minValue,
                                                   double maxValue,
                                                   const AutoDerivationConfig& autoConfig) {
        const DerivationCoefficients emptyCoeffs;
        for (const CompiledCandidateLayer& candidate : candidates) {
            const LayerLookupResult hit = lookupInCandidate(
                candidate, coeffName, StateSet(), false, bindings, emptyCoeffs, autoConfig);
            if (!hit.found)
                continue;

            // D-028: Ignore malformed/non-numeric values rather than coercing to 0.0.
            double num = 0.0;
            if (extractStrictReal(hit.value, num) && num >= minValue && num <= maxValue)
                return num;
        }
        return std::nullopt;
    }

    static bool resolvePropertyAcrossLayers(const QVector<CompiledCandidateLayer>& candidates,
                                            const QVector<SemanticPropertyBinding>& bindings,
                                            const QString& propName,
                                            StateSet effectiveStates,
                                            bool derivable,
                                            const DerivationCoefficients& coefficients,
                                            const AutoDerivationConfig& autoConfig,
                                            QVariant& valueOut,
                                            StateSet* matchedStatesOut,
                                            PropertyResolveTrace* traceOut) {
        for (const CompiledCandidateLayer& candidate : candidates) {
            const LayerLookupResult hit = lookupInCandidate(
                candidate, propName, effectiveStates, derivable, bindings, coefficients, autoConfig);
            if (!hit.found)
                continue;

            valueOut = hit.value;
            if (matchedStatesOut)
                *matchedStatesOut = hit.matchedStates;
            if (traceOut) {
                traceOut->propertyName = propName;
                traceOut->requestedStates = effectiveStates;
                traceOut->sourceLayer = candidate.layer;
                traceOut->scopeIndex = candidate.scopeIndex;
                const WidgetStyleData* rule = candidate.widgetRule();
                traceOut->matchedRule = rule ? rule->target() : StyleTargetKey();
                traceOut->matchedStates = hit.matchedStates;
                traceOut->origin = hit.origin;
                traceOut->derivationNote = hit.derivationNote;
                traceOut->resolvedValue = hit.value;
            }
            return true;
        }
        return false;
    }

    static bool resolvePropertyWithFallback(const QVector<CompiledCandidateLayer>& candidates,
                                            const QVector<SemanticPropertyBinding>& bindings,
                                            const QMap<QString, QString>& propertyFallbacks,
                                            const QString& propName,
                                            StateSet effectiveStates,
                                            bool derivable,
                                            const DerivationCoefficients& coefficients,
                                            const AutoDerivationConfig& autoConfig,
                                            QVariant& valueOut,
                                            StateSet* matchedStatesOut,
                                            PropertyResolveTrace* traceOut) {
        QString currentProp = propName;
        QSet<QString> visited;
        while (!currentProp.isEmpty() && !visited.contains(currentProp)) {
            visited.insert(currentProp);
            PropertyResolveTrace localTrace;
            StateSet localMatched;
            if (resolvePropertyAcrossLayers(candidates, bindings, currentProp, effectiveStates,
                                            derivable, coefficients, autoConfig,
                                            valueOut, &localMatched, traceOut ? &localTrace : nullptr)) {
                if (matchedStatesOut)
                    *matchedStatesOut = localMatched;
                if (traceOut) {
                    localTrace.propertyName = propName;
                    if (currentProp != propName) {
                        localTrace.origin = ResolveValueOrigin::Derived;
                        const QString fallbackNote = QStringLiteral("fallback(%1)").arg(currentProp);
                        localTrace.derivationNote = localTrace.derivationNote.isEmpty()
                            ? fallbackNote
                            : (fallbackNote + QStringLiteral(" -> ") + localTrace.derivationNote);
                    }
                    *traceOut = std::move(localTrace);
                }
                return true;
            }
            const auto fallbackIt = propertyFallbacks.constFind(currentProp);
            if (fallbackIt == propertyFallbacks.constEnd())
                break;
            currentProp = fallbackIt.value();
        }
        return false;
    }

    static QVector<EffectStyleData> collectOrderedEffects(const StyleResolveInputV2& input,
                                                          const QVector<const ThemeSnapshot*>& orderedSnapshots) {
        QVector<EffectStyleData> merged;

        for (const EffectStyleData& fx : input.defaults.effects())
            EffectStyleData::upsertInOrder(merged, fx);

        const QString trimmedRole = input.role.trimmed();
        for (const ThemeSnapshot* snapshot : orderedSnapshots) {
            for (const EffectStyleData& fx : snapshot->themeEffects())
                EffectStyleData::upsertInOrder(merged, fx);

            for (int i = input.typeChain.size() - 1; i >= 0; --i) {
                if (const WidgetStyleData* rule = snapshot->findWidgetStyle(StyleTargetKey::make(input.typeChain.at(i)))) {
                    for (const EffectStyleData& fx : rule->effects())
                        EffectStyleData::upsertInOrder(merged, fx);
                }
            }

            if (!trimmedRole.isEmpty()) {
                for (int i = input.typeChain.size() - 1; i >= 0; --i) {
                    const StyleTargetKey key = StyleTargetKey::make(input.typeChain.at(i), trimmedRole);
                    if (const WidgetStyleData* rule = snapshot->findWidgetStyle(key)) {
                        for (const EffectStyleData& fx : rule->effects())
                            EffectStyleData::upsertInOrder(merged, fx);
                    }
                }
            }
        }

        for (const EffectStyleData& fx : input.instanceOverrides.effects())
            EffectStyleData::upsertInOrder(merged, fx);

        return merged;
    }

    static void validateEffectsList(const QVector<EffectStyleData>& effects,
                                    const QString& themeName,
                                    const QString& selector,
                                    const EffectSchemaTable& schemas,
                                    QVector<StyleValidationError>& errors) {
        for (const EffectStyleData& fx : effects) {
            const QString id = fx.effectId.trimmed();
            if (id.isEmpty()) {
                StyleValidationError err;
                err.themeId = themeName;
                err.selector = selector;
                err.field = QStringLiteral("effects");
                err.message = QStringLiteral("Effect ID must be non-empty.");
                errors.append(std::move(err));
                continue;
            }
            if (fx.policy != EffectPolicy::Enable)
                continue;

            if (id == GlassStyle::staticEffectId()) {
                GlassStyle::validateEffectData(fx, themeName, selector, errors);
                continue;
            }

            if (const EffectSchema* schema = schemas.find(id)) {
                for (auto it = fx.properties.constBegin(); it != fx.properties.constEnd(); ++it) {
                    QString propErr;
                    if (!schemas.validateProperty(id, it.key(), it.value(), nullptr, &propErr)) {
                        StyleValidationError err;
                        err.themeId = themeName;
                        err.selector = selector;
                        err.effectId = id;
                        err.field = QStringLiteral("effects.%1.%2").arg(id, it.key());
                        err.message = propErr;
                        errors.append(std::move(err));
                    }
                }
            } else {
                for (auto it = fx.properties.constBegin(); it != fx.properties.constEnd(); ++it) {
                    if (it.value().userType() == QMetaType::QColor && !it.value().value<QColor>().isValid()) {
                        StyleValidationError err;
                        err.themeId = themeName;
                        err.selector = selector;
                        err.effectId = id;
                        err.field = QStringLiteral("effects.%1.%2").arg(id, it.key());
                        err.message = QStringLiteral("Invalid QColor value on effect property.");
                        errors.append(std::move(err));
                    }
                }
            }
        }
    }

    static QVariantMap buildNormalizedEffectProperties(const EffectStyleData& fx,
                                                       const QString& id,
                                                       const QString& themeName,
                                                       const QString& selector,
                                                       const EffectSchemaTable& schemas,
                                                       const EffectSchema* schema,
                                                       StyleResolveResultV2& resultOut) {
        QVariantMap props = schema ? schema->defaultPropertyValues() : QVariantMap();
        for (auto it = fx.properties.constBegin(); it != fx.properties.constEnd(); ++it) {
            if (schema) {
                QVariant normalized;
                QString propErr;
                if (!schemas.validateProperty(id, it.key(), it.value(), &normalized, &propErr)) {
                    StyleValidationError err;
                    err.themeId = themeName;
                    err.selector = selector;
                    err.effectId = id;
                    err.field = QStringLiteral("effects.%1.%2").arg(id, it.key());
                    err.message = propErr;
                    resultOut.errors.append(std::move(err));
                    resultOut.ok = false;
                    continue;
                }
                props.insert(it.key(), StyleSnapshotUtils::detachedValue(normalized));
            } else {
                props.insert(it.key(), StyleSnapshotUtils::detachedValue(it.value()));
            }
        }
        return props;
    }

    static void materializeResolvedEffects(const StyleResolveInputV2& input,
                                           const QString& themeName,
                                           const EffectSchemaTable& schemas,
                                           const QVector<EffectStyleData>& mergedEffects,
                                           ResolvedStyleV2& styleOut,
                                           StyleResolveResultV2& resultOut) {
        styleOut.glass = input.defaultGlass;
        styleOut.shadow = input.defaultShadow;
        styleOut.resolvedEffects.clear();

        const QString glassId = GlassStyle::staticEffectId();
        const QString shadowId = ShadowStyle::staticEffectId();
        const QString selector = input.typeChain.isEmpty()
            ? QString()
            : StyleTargetKey::make(input.typeChain.first(), input.role).toKey();

        for (const EffectStyleData& fx : mergedEffects) {
            const QString id = fx.effectId.trimmed();
            if (id.isEmpty())
                continue;

            if (id == glassId) {
                if (fx.isDisabled()) {
                    styleOut.glass = ResolvedGlass{};
                } else if (fx.isEnabled()) {
                    if (!GlassStyle::validateEffectData(fx, themeName, selector, resultOut.errors))
                        resultOut.ok = false;
                    styleOut.glass = GlassStyle::resolveFromEffectData(fx);
                }
                continue;
            }

            if (id == shadowId) {
                if (fx.isDisabled()) {
                    styleOut.shadow = ResolvedShadowV2{};
                    continue;
                }
                if (!fx.isEnabled())
                    continue;

                const EffectSchema* schema = schemas.find(id);
                const QVariantMap props =
                    buildNormalizedEffectProperties(fx, id, themeName, selector, schemas, schema, resultOut);

                const int allEdges = int(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge);
                ResolvedShadowV2 resolvedShadow;
                resolvedShadow.visible = true;
                resolvedShadow.color =
                    props.value(QStringLiteral("color"), QColor(QStringLiteral("#a9acb6"))).value<QColor>();
                resolvedShadow.blurRadius = qMax<qreal>(0.0, props.value(QStringLiteral("blurRadius"), 12.0).toDouble());
                resolvedShadow.offset = props.value(QStringLiteral("offset"), QPointF()).toPointF();
                resolvedShadow.edges = Qt::Edges(props.value(QStringLiteral("edges"), allEdges).toInt());
                styleOut.shadow = resolvedShadow;

                if (!input.handlesShadowBuiltIn) {
                    ResolvedEffect resolved;
                    resolved.effectId = StyleSnapshotUtils::detachedString(id);
                    resolved.enabled = true;
                    resolved.zOrder = fx.zOrder.value_or(schema ? schema->defaultZOrder : -100);
                    resolved.properties = StyleSnapshotUtils::detachedMap(props);
                    styleOut.resolvedEffects.append(std::move(resolved));
                }
                continue;
            }

            if (!fx.isEnabled())
                continue;

            const EffectSchema* schema = schemas.find(id);
            const QVariantMap props =
                buildNormalizedEffectProperties(fx, id, themeName, selector, schemas, schema, resultOut);

            ResolvedEffect resolved;
            resolved.effectId = StyleSnapshotUtils::detachedString(id);
            resolved.enabled = true;
            resolved.zOrder = fx.zOrder.value_or(schema ? schema->defaultZOrder : 0);
            resolved.properties = StyleSnapshotUtils::detachedMap(props);
            styleOut.resolvedEffects.append(std::move(resolved));
        }
    }

    static void validatePropertyMap(const QVariantMap& props,
                                    const QString& themeName,
                                    const QString& selector,
                                    const QString& statePrefix,
                                    const StyleResolverV2::CustomPropertyValidator& customValidator,
                                    QVector<StyleValidationError>& errors) {
        auto addError = [&](const QString& field, const QString& message) {
            StyleValidationError err;
            err.themeId = themeName;
            err.selector = selector;
            err.field = statePrefix.isEmpty() ? field : (statePrefix + QLatin1Char('.') + field);
            err.message = message;
            errors.append(std::move(err));
        };

        for (auto it = props.constBegin(); it != props.constEnd(); ++it) {
            const QString& key = it.key();
            const QVariant& val = it.value();
            const BuiltInPropertyKind kind = builtInPropertyKind(key);

            switch (kind) {
                case BuiltInPropertyKind::FillOrColor:
                    if (val.userType() == qMetaTypeId<SurfaceFill>())
                        break;
                    if (val.userType() == QMetaType::QColor) {
                        if (!val.value<QColor>().isValid())
                            addError(key, QStringLiteral("Invalid QColor value."));
                        break;
                    }
                    addError(key, QStringLiteral("Expected SurfaceFill or valid QColor."));
                    break;

                case BuiltInPropertyKind::ColorOnly:
                    if (val.userType() != QMetaType::QColor)
                        addError(key, QStringLiteral("Expected QColor value."));
                    else if (!val.value<QColor>().isValid())
                        addError(key, QStringLiteral("Invalid QColor value."));
                    break;

                case BuiltInPropertyKind::SignedIntensity: {
                    double num = 0.0;
                    if (!extractStrictReal(val, num) || num < -1.0 || num > 1.0)
                        addError(key, QStringLiteral("Derivation intensity must be a finite number within [-1.0, 1.0]."));
                    break;
                }

                case BuiltInPropertyKind::UnitOpacity: {
                    double num = 0.0;
                    if (!extractStrictReal(val, num) || num < 0.0 || num > 1.0)
                        addError(key, QStringLiteral("disabledOpacity must be a finite number within [0.0, 1.0]."));
                    break;
                }

                case BuiltInPropertyKind::NonNegativeReal: {
                    double num = 0.0;
                    if (!extractStrictReal(val, num) || num < 0.0)
                        addError(key, QStringLiteral("Numeric property must be a finite non-negative number."));
                    break;
                }

                case BuiltInPropertyKind::NonNegativeInt: {
                    int num = 0;
                    if (!extractStrictNonNegativeInt(val, num))
                        addError(key, QStringLiteral("Integer property must be a non-negative integer without fractional part or overflow."));
                    break;
                }

                case BuiltInPropertyKind::EasingCurve: {
                    int curveCode = -1;
                    if (val.userType() == qMetaTypeId<QEasingCurve::Type>()) {
                        curveCode = static_cast<int>(val.value<QEasingCurve::Type>());
                    } else if (!extractStrictNonNegativeInt(val, curveCode)) {
                        addError(key, QStringLiteral("easingCurve must be a valid QEasingCurve::Type enumerator."));
                        break;
                    }
                    if (curveCode < 0 || curveCode >= static_cast<int>(QEasingCurve::NCurveTypes))
                        addError(key, QStringLiteral("easingCurve value is out of QEasingCurve::Type range."));
                    break;
                }

                case BuiltInPropertyKind::BoolOnly:
                    if (val.userType() != QMetaType::Bool)
                        addError(key, QStringLiteral("Expected boolean value."));
                    break;

                case BuiltInPropertyKind::None:
                    if (customValidator) {
                        QString customError;
                        if (!customValidator(key, val, &customError)) {
                            addError(key, customError.isEmpty()
                                              ? QStringLiteral("Custom property validation failed.")
                                              : customError);
                        }
                    } else if (val.userType() == QMetaType::QColor && !val.value<QColor>().isValid()) {
                        addError(key, QStringLiteral("Invalid QColor value."));
                    }
                    break;
            }
        }
    }

    static void validateStateMap(const QMap<StateSet, StatePropertyBag>& states,
                                 const QString& themeName,
                                 const QString& selector,
                                 const StyleResolverV2::CustomPropertyValidator& customValidator,
                                 QVector<StyleValidationError>& errors) {
        for (auto it = states.constBegin(); it != states.constEnd(); ++it) {
            const StateSet stateSet = it.key();
            const QString stateKey = stateSet.toKey();
            const StateSet normalized = ResolvedStyleV2::normalizeStates(stateSet);
            if (normalized != stateSet) {
                StyleValidationError err;
                err.themeId = themeName;
                err.selector = selector;
                err.field = QStringLiteral("states.") + stateKey;
                err.message = QStringLiteral("Unreachable state combination '%1' (normalized to '%2').")
                                  .arg(stateKey, normalized.toKey());
                errors.append(std::move(err));
            }
            validatePropertyMap(it.value().properties, themeName, selector,
                                QStringLiteral("states.") + stateKey, customValidator, errors);
        }
    }
};

} // namespace

bool CompiledCandidateLayer::structurallyEquals(const CompiledCandidateLayer& other) const {
    if (kind != other.kind || layer != other.layer || scopeIndex != other.scopeIndex)
        return false;

    switch (kind) {
        case Kind::OwnedWidgetRule:
            return ownedRule == other.ownedRule;
        case Kind::SnapshotWidgetRule:
            if (snapshotRule == other.snapshotRule)
                return true;
            return snapshotRule && other.snapshotRule && *snapshotRule == *other.snapshotRule;
        case Kind::SnapshotGlobal:
            if (snapshotOwner.data() == other.snapshotOwner.data())
                return true;
            return snapshotOwner && other.snapshotOwner
                && StyleSnapshotUtils::mapsEqual(snapshotOwner->globalProperties(),
                                                 other.snapshotOwner->globalProperties())
                && snapshotOwner->globalStateProperties() == other.snapshotOwner->globalStateProperties();
    }
    return false;
}

const CachedStateEntry& ResolvedStatePlan::resolveState(StateSet normalizedStates, bool requireTraces) const {
    QMutexLocker locker(&cacheMutex);
    const quint16 key = normalizedStates.mask();
    auto it = cache.find(key);
    if (it != cache.end()) {
        if (!requireTraces || it->second.hasTraces)
            return it->second;

        // Populate missing trace entries in place without moving the cached ResolvedStateStyle address.
        for (const QString& propName : statePropertyNames) {
            QVariant resolved;
            StateSet matchedStates;
            PropertyResolveTrace traceEntry;
            const bool found = ResolverV2Helpers::resolvePropertyWithFallback(
                candidates, semanticBindings, propertyFallbacks, propName, normalizedStates,
                derivableProperties.contains(propName), effectiveCoefficients, autoDerivation,
                resolved, &matchedStates, &traceEntry);
            if (found) {
                it->second.matchedStates.insert(propName, matchedStates);
                it->second.traces.insert(propName, std::move(traceEntry));
            }
        }
        it->second.hasTraces = true;
        return it->second;
    }

    CachedStateEntry entry;
    entry.style.states = normalizedStates;
    const bool buildTraces = collectTrace || requireTraces;
    entry.hasTraces = buildTraces;

    for (const QString& propName : statePropertyNames) {
        QVariant resolved;
        StateSet matchedStates;
        PropertyResolveTrace traceEntry;
        const bool found = ResolverV2Helpers::resolvePropertyWithFallback(
            candidates, semanticBindings, propertyFallbacks, propName, normalizedStates,
            derivableProperties.contains(propName), effectiveCoefficients, autoDerivation,
            resolved, &matchedStates, buildTraces ? &traceEntry : nullptr);
        if (found) {
            entry.style.properties.insert(propName, resolved);
            entry.matchedStates.insert(propName, matchedStates);
            if (buildTraces)
                entry.traces.insert(propName, std::move(traceEntry));
        }
    }

    auto inserted = cache.emplace(key, std::move(entry));
    return inserted.first->second;
}

bool ResolvedStatePlan::structurallyEquals(const ResolvedStatePlan& other) const {
    if (supportedStates != other.supportedStates
        || effectiveCoefficients != other.effectiveCoefficients
        || autoDerivation != other.autoDerivation
        || semanticBindings != other.semanticBindings
        || propertyFallbacks != other.propertyFallbacks
        || derivableProperties != other.derivableProperties
        || statePropertyNames != other.statePropertyNames
        || candidates.size() != other.candidates.size()) {
        return false;
    }

    for (int i = 0; i < candidates.size(); ++i) {
        if (!candidates.at(i).structurallyEquals(other.candidates.at(i)))
            return false;
    }
    return true;
}

int ResolvedStatePlan::cachedStateCount() const {
    QMutexLocker locker(&cacheMutex);
    return static_cast<int>(cache.size());
}

QVector<StateSet> ResolvedStatePlan::cachedStateKeys() const {
    QMutexLocker locker(&cacheMutex);
    QVector<StateSet> keys;
    keys.reserve(static_cast<int>(cache.size()));
    for (const auto& pair : cache)
        keys.append(StateSet::fromMask(pair.first));
    return keys;
}

bool ResolvedStatePlan::copyCachedState(StateSet normalizedStates, ResolvedStateStyle& out) const {
    QMutexLocker locker(&cacheMutex);
    const auto it = cache.find(normalizedStates.mask());
    if (it == cache.end())
        return false;
    out.states = it->second.style.states;
    out.properties = StyleSnapshotUtils::detachedMap(it->second.style.properties);
    return true;
}

QSet<QString> ResolvedStatePlan::collectDeclaredStateProperties() const {
    QSet<QString> props;
    for (const CompiledCandidateLayer& candidate : candidates) {
        if (const WidgetStyleData* rule = candidate.widgetRule()) {
            const auto& bags = rule->stateProperties();
            for (auto it = bags.constBegin(); it != bags.constEnd(); ++it) {
                for (auto propIt = it.value().properties.constBegin();
                     propIt != it.value().properties.constEnd(); ++propIt) {
                    props.insert(propIt.key());
                }
            }
            for (const QString& derivable : derivableProperties) {
                if (rule->hasProperty(derivable))
                    props.insert(derivable);
            }
        } else if (const ThemeSnapshot* snapshot = candidate.globalSnapshot()) {
            const auto& globalBags = snapshot->globalStateProperties();
            for (const SemanticPropertyBinding& binding : semanticBindings) {
                for (auto it = globalBags.constBegin(); it != globalBags.constEnd(); ++it) {
                    if (it.value().hasProperty(binding.globalProperty)
                        || (!binding.fallbackGlobalProperty.isEmpty()
                            && it.value().hasProperty(binding.fallbackGlobalProperty))) {
                        props.insert(binding.widgetProperty);
                        break;
                    }
                }
                if ((!binding.requiredStates.isEmpty() || derivableProperties.contains(binding.widgetProperty))
                    && (snapshot->hasGlobalProperty(binding.globalProperty)
                        || (!binding.fallbackGlobalProperty.isEmpty()
                            && snapshot->hasGlobalProperty(binding.fallbackGlobalProperty)))) {
                    props.insert(binding.widgetProperty);
                }
            }
        }
    }
    bool addedFallback = true;
    while (addedFallback) {
        addedFallback = false;
        for (auto it = propertyFallbacks.constBegin(); it != propertyFallbacks.constEnd(); ++it) {
            if (props.contains(it.value()) && !props.contains(it.key())) {
                props.insert(it.key());
                addedFallback = true;
            }
        }
    }
    return props;
}

QVector<StateSet> ResolvedStatePlan::collectDeclaredStatesForProperty(const QString& propName) const {
    QVector<StateSet> declared;
    QSet<quint16> seenMasks;
    auto addNormalized = [&](StateSet rawState) {
        const StateSet normalized = ResolvedStyleV2::normalizeStates(rawState, supportedStates);
        if (normalized.isEmpty() || seenMasks.contains(normalized.mask()))
            return;
        seenMasks.insert(normalized.mask());
        declared.append(normalized);
    };

    QStringList propChain;
    QSet<QString> visitedProps;
    QString currentProp = propName;
    while (!currentProp.isEmpty() && !visitedProps.contains(currentProp)) {
        visitedProps.insert(currentProp);
        propChain.append(currentProp);
        const auto fallbackIt = propertyFallbacks.constFind(currentProp);
        if (fallbackIt == propertyFallbacks.constEnd())
            break;
        currentProp = fallbackIt.value();
    }

    for (const QString& targetProp : propChain) {
        for (const CompiledCandidateLayer& candidate : candidates) {
            if (const WidgetStyleData* rule = candidate.widgetRule()) {
                const auto& bags = rule->stateProperties();
                for (auto it = bags.constBegin(); it != bags.constEnd(); ++it) {
                    if (it.value().hasProperty(targetProp))
                        addNormalized(it.key());
                }
            } else if (const ThemeSnapshot* snapshot = candidate.globalSnapshot()) {
                const auto& globalBags = snapshot->globalStateProperties();
                for (const SemanticPropertyBinding& binding : semanticBindings) {
                    if (binding.widgetProperty != targetProp)
                        continue;
                    if (!binding.requiredStates.isEmpty()
                        && (snapshot->hasGlobalProperty(binding.globalProperty)
                            || (!binding.fallbackGlobalProperty.isEmpty()
                                && snapshot->hasGlobalProperty(binding.fallbackGlobalProperty)))) {
                        addNormalized(binding.requiredStates);
                    }
                    for (auto it = globalBags.constBegin(); it != globalBags.constEnd(); ++it) {
                        if (!it.value().hasProperty(binding.globalProperty)
                            && (binding.fallbackGlobalProperty.isEmpty()
                                || !it.value().hasProperty(binding.fallbackGlobalProperty))) {
                            continue;
                        }
                        if (binding.interactiveStatesOnly) {
                            constexpr StateSet kActiveFillMask =
                                StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked;
                            const StateSet norm = ResolvedStyleV2::normalizeStates(it.key(), supportedStates);
                            if (!norm.containsAny(kActiveFillMask) || norm.contains(StyleState::Disabled))
                                continue;
                        }
                        addNormalized(it.key() | binding.requiredStates);
                    }
                }
            }
        }
    }

    return declared;
}

StateSet StyleResolverV2::normalizeStates(StateSet rawStates, StateSet supportedStates) {
    return ResolvedStyleV2::normalizeStates(rawStates, supportedStates);
}

bool StyleResolverV2::isHigherStatePriority(StateSet lhs, StateSet rhs) {
    return ResolverV2Helpers::isHigherCandidateState(lhs, rhs);
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardButtonBindings(const QString& buttonType) {
    QVector<SemanticPropertyBinding> bindings = {
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false},
        {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false},
        {StylePropertyNames::easingCurve(), StylePropertyNames::easingCurve(), {}, false}
    };

    if (buttonType == QLatin1String("FilledButton") || buttonType == QLatin1String("FilledIconButton")) {
        bindings.prepend({StylePropertyNames::backgroundColor(), StylePropertyNames::accentColor(), {}, true});
    } else if (buttonType == QLatin1String("OutlineButton") || buttonType == QLatin1String("OutlineIconButton")) {
        bindings.prepend({StylePropertyNames::textColor(), StylePropertyNames::accentColor(), {}, false});
        bindings.prepend({StylePropertyNames::borderColor(), StylePropertyNames::accentColor(), {}, false});
    } else if (buttonType == QLatin1String("BorderedButton") || buttonType == QLatin1String("BorderedIconButton")) {
        bindings.prepend({StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false});
        bindings.prepend({StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false});
        bindings.prepend({StylePropertyNames::backgroundColor(), StylePropertyNames::backgroundColor(), {}, true});
    } else if (buttonType == QLatin1String("HoverButton") || buttonType == QLatin1String("HoverIconButton")) {
        bindings.prepend({StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false});
        bindings.prepend({StylePropertyNames::backgroundColor(),
                          StylePropertyNames::backgroundColor(),
                          StylePropertyNames::surfaceColor(),
                          true,
                          true});
    }

    return bindings;
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardInputBindings(const QString&) {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::backgroundColor(), {}, true, false, {}, {}},
        {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false, false, {},
         StateSet(StyleState::Focus) | StyleState::Error | StyleState::Disabled},
        {StylePropertyNames::borderColor(), StylePropertyNames::accentColor(), {}, false, false,
         StateSet(StyleState::Focus), {}},
        {StylePropertyNames::borderColor(), StylePropertyNames::errorColor(), {}, false, false,
         StateSet(StyleState::Error), StateSet(StyleState::Disabled)},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {},
         StateSet(StyleState::Disabled)},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}},
        {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false, false, {}, {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}},
        {StylePropertyNames::easingCurve(), StylePropertyNames::easingCurve(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardSelectionBindings(const QString&) {
    return {
        {StylePropertyNames::checkedIconColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}},
        {StylePropertyNames::uncheckedIconColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}}
    };
}

QMap<QString, QString> StyleResolverV2::standardSelectionPropertyFallbacks(const QString& selectionType) {
    if (selectionType == QLatin1String("CheckBox")) {
        return {
            {StylePropertyNames::partiallyCheckedIconColor(), StylePropertyNames::checkedIconColor()}
        };
    }
    return {};
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardContainerBindings(const QString& containerType) {
    if (containerType == QLatin1String("CardBox")) {
        return {
            {StylePropertyNames::backgroundColor(), StylePropertyNames::surfaceColor(),
             StylePropertyNames::backgroundColor(), true, false, {}, {}},
            {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
            {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false, false, {}, {}},
            {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}}
        };
    }
    return {};
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardPopupBindings(const QString& popupType) {
    const StateSet itemStates =
        StateSet(StyleState::Hover) | StyleState::Selected | StyleState::Checked;
    QVector<SemanticPropertyBinding> bindings = {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::surfaceColor(),
         StylePropertyNames::backgroundColor(), true, false, {}, itemStates},
        {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
        {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false, false, {}, {}},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}}
    };

    if (popupType != QLatin1String("Popup")) {
        bindings.append({StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {},
                         StateSet(StyleState::Disabled) | StyleState::Selected | StyleState::Checked});
        bindings.append({StylePropertyNames::textColor(), StylePropertyNames::accentColor(), {}, false, false,
                         StateSet(StyleState::Selected), StateSet(StyleState::Disabled)});
        bindings.append({StylePropertyNames::separatorColor(), StylePropertyNames::borderColor(), {}, false, false,
                         {}, {}});
        if (popupType == QLatin1String("SearchPopupMenu") || popupType == QLatin1String("TreePopupMenu")) {
            bindings.append({StylePropertyNames::highlightColor(), StylePropertyNames::accentColor(), {}, false, false,
                             {}, {}});
        }
    }
    return bindings;
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardComboBoxBindings(const QString& comboBoxType) {
    QVector<SemanticPropertyBinding> bindings = standardInputBindings(comboBoxType);
    if (comboBoxType == QLatin1String("SearchComboBox")
        || comboBoxType == QLatin1String("CreatableComboBox")
        || comboBoxType == QLatin1String("TreeComboBox")) {
        bindings.append({StylePropertyNames::highlightColor(), StylePropertyNames::accentColor(), {}, false, false,
                         {}, {}});
    }
    if (comboBoxType == QLatin1String("CreatableComboBox")) {
        bindings.append({StylePropertyNames::createButtonContentColor(), StylePropertyNames::accentColor(), {}, false,
                         false, {}, {}});
    }
    if (comboBoxType == QLatin1String("MultiSelectComboBox")) {
        bindings.append({StylePropertyNames::dividerColor(), StylePropertyNames::borderColor(), {}, false, false,
                         {}, {}});
        bindings.append({StylePropertyNames::tagBorderColor(), StylePropertyNames::borderColor(), {}, false, false,
                         {}, {}});
        bindings.append({StylePropertyNames::tagTextColor(), StylePropertyNames::textColor(), {}, false, false,
                         {}, {}});
        bindings.append({StylePropertyNames::clearButtonHoverColor(), StylePropertyNames::accentColor(), {}, false,
                         false, {}, {}});
        bindings.append({StylePropertyNames::arrowHoverColor(), StylePropertyNames::accentColor(), {}, false, false,
                         {}, {}});
    } else if (comboBoxType == QLatin1String("CompositeComboBox")) {
        bindings.append({StylePropertyNames::dividerColor(), StylePropertyNames::borderColor(), {}, false, false,
                         {}, {}});
    }
    return bindings;
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardCalendarBindings(const QString&) {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::surfaceColor(),
         StylePropertyNames::backgroundColor(), true, false, {},
         StateSet(StyleState::Hover) | StyleState::Selected},
        {StylePropertyNames::backgroundColor(), StylePropertyNames::accentColor(), {}, true, false,
         StateSet(StyleState::Selected), StateSet(StyleState::Disabled)},
        {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
        {StylePropertyNames::separatorColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {},
         StateSet(StyleState::Selected) | StyleState::Disabled},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}},
        {StylePropertyNames::todayBorderColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}},
        {StylePropertyNames::navigationColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::navigationHoverColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}},
        {StylePropertyNames::actionBackgroundColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardSliderBindings() {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor(), {}, true, false, {}, {}},
        {StylePropertyNames::trackColor(), StylePropertyNames::accentColor(), {}, true, false, {}, {}},
        {StylePropertyNames::borderColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}},
        {StylePropertyNames::focusRingColor(), StylePropertyNames::accentColor(), {}, false, false, {}, {}},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::tickColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::markDotBorderColor(), StylePropertyNames::borderColor(), {}, false, false, {}, StateSet(StyleState::Checked)},
        {StylePropertyNames::markDotBorderColor(), StylePropertyNames::accentColor(), {}, false, false, StateSet(StyleState::Checked), {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardProgressBarBindings() {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor(), StylePropertyNames::backgroundColor(), true, false, {}, {}},
        {StylePropertyNames::progressColor(), StylePropertyNames::accentColor(), {}, true, false, {}, {}},
        {StylePropertyNames::successProgressColor(), StylePropertyNames::successColor(), {}, true, false, {}, {}},
        {StylePropertyNames::warningProgressColor(), StylePropertyNames::warningColor(), {}, true, false, {}, {}},
        {StylePropertyNames::errorProgressColor(), StylePropertyNames::errorColor(), {}, true, false, {}, {}},
        {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false, false, {}, {}},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}},
        {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false, false, {}, {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardSwitchBindings() {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::accentColor(), {}, true, false, StateSet(StyleState::Checked), {}},
        {StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor(), {}, true, false, {}, StateSet(StyleState::Checked)},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardScrollBarBindings() {
    return {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::accentColor(), {}, true, false, StateSet(StyleState::Pressed), {}},
        {StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor(), {}, true, false, {}, StateSet(StyleState::Pressed)},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false, false, {}, {}},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false, false, {}, {}}
    };
}

QVector<SemanticPropertyBinding> StyleResolverV2::standardLabelBindings() {
    return {
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false, false, {}, {}}
    };
}

QVector<StyleValidationError> StyleResolverV2::validateSnapshot(
    const ThemeSnapshot& snapshot,
    const CustomPropertyValidator& customValidator,
    const EffectSchemaTable* effectSchemas) {
    QVector<StyleValidationError> errors;
    if (!snapshot.isValid()) {
        StyleValidationError err;
        err.field = QStringLiteral("name");
        err.message = QStringLiteral("Theme name must be non-empty.");
        errors.append(std::move(err));
        return errors;
    }

    const EffectSchemaTable& activeSchemas = effectSchemas ? *effectSchemas : EffectSchemaTable::builtIn();
    const QString themeName = snapshot.name();
    ResolverV2Helpers::validatePropertyMap(
        snapshot.globalProperties(), themeName, QString(), QString(), customValidator, errors);
    ResolverV2Helpers::validateStateMap(
        snapshot.globalStateProperties(), themeName, QString(), customValidator, errors);
    ResolverV2Helpers::validateEffectsList(
        snapshot.themeEffects(), themeName, QString(), activeSchemas, errors);

    const auto& widgetStyles = snapshot.widgetStyles();
    for (auto it = widgetStyles.constBegin(); it != widgetStyles.constEnd(); ++it) {
        const QString selector = it.key().toKey();
        ResolverV2Helpers::validatePropertyMap(
            it.value().baseProperties(), themeName, selector, QString(), customValidator, errors);
        ResolverV2Helpers::validateStateMap(
            it.value().stateProperties(), themeName, selector, customValidator, errors);
        ResolverV2Helpers::validateEffectsList(
            it.value().effects(), themeName, selector, activeSchemas, errors);
    }

    return errors;
}

StyleResolveResultV2 StyleResolverV2::resolve(const StyleResolveInputV2& input) {
    StyleResolveResultV2 result;
    result.style.supportedStates = input.supportedStates;

    auto plan = QSharedPointer<ResolvedStatePlan>::create();
    plan->supportedStates = input.supportedStates;
    plan->autoDerivation = input.autoDerivation;
    plan->semanticBindings = input.semanticBindings;
    plan->propertyFallbacks = input.propertyFallbacks;
    plan->collectTrace = input.collectTrace;

    ThemeSnapshotPtr effectiveBaseTheme;
    QVector<const ThemeSnapshot*> orderedEffectSnapshots;
    ResolverV2Helpers::buildCandidateChain(input, effectiveBaseTheme, plan->candidates, orderedEffectSnapshots);

    result.effectiveThemeName = effectiveBaseTheme && effectiveBaseTheme->isValid()
        ? effectiveBaseTheme->name()
        : QString();

    // Pass 1: Resolve derivation coefficients strictly (malformed types are skipped, never coerced to 0.0).
    DerivationCoefficients coeffs;
    coeffs.hoverIntensity = ResolverV2Helpers::resolveCoefficient(
        plan->candidates, plan->semanticBindings, StylePropertyNames::hoverIntensity(), -1.0, 1.0, input.autoDerivation);
    coeffs.pressedIntensity = ResolverV2Helpers::resolveCoefficient(
        plan->candidates, plan->semanticBindings, StylePropertyNames::pressedIntensity(), -1.0, 1.0, input.autoDerivation);
    coeffs.checkedIntensity = ResolverV2Helpers::resolveCoefficient(
        plan->candidates, plan->semanticBindings, StylePropertyNames::checkedIntensity(), -1.0, 1.0, input.autoDerivation);
    coeffs.disabledOpacity = ResolverV2Helpers::resolveCoefficient(
        plan->candidates, plan->semanticBindings, StylePropertyNames::disabledOpacity(), 0.0, 1.0, input.autoDerivation);
    plan->effectiveCoefficients = coeffs;
    result.style.effectiveCoefficients = coeffs;

    if (input.collectTrace) {
        result.trace.effectiveThemeName = result.effectiveThemeName;
        result.trace.supportedStates = input.supportedStates;
        result.trace.effectiveCoefficients = coeffs;
    }

    // Collect base and state property sets across active layers without dropping custom properties.
    QSet<QString> basePropertySet;
    QSet<QString> statePropertySet;

    for (const QString& prop : input.derivableProperties)
        plan->derivableProperties.insert(prop);
    for (const QString& prop : input.stateProperties)
        statePropertySet.insert(prop);
    for (const SemanticPropertyBinding& binding : input.semanticBindings) {
        basePropertySet.insert(binding.widgetProperty);
        if (!binding.requiredStates.isEmpty())
            statePropertySet.insert(binding.widgetProperty);
    }
    for (auto it = input.propertyFallbacks.constBegin(); it != input.propertyFallbacks.constEnd(); ++it)
        basePropertySet.insert(it.key());

    for (const CompiledCandidateLayer& candidate : plan->candidates) {
        if (const WidgetStyleData* rule = candidate.widgetRule()) {
            const QVariantMap& baseProps = rule->baseProperties();
            for (auto it = baseProps.constBegin(); it != baseProps.constEnd(); ++it)
                basePropertySet.insert(it.key());
            const auto& stateProps = rule->stateProperties();
            for (auto it = stateProps.constBegin(); it != stateProps.constEnd(); ++it) {
                for (auto propIt = it.value().properties.constBegin();
                     propIt != it.value().properties.constEnd(); ++propIt) {
                    statePropertySet.insert(propIt.key());
                }
            }
        } else if (const ThemeSnapshot* snapshot = candidate.globalSnapshot()) {
            const QVariantMap& globalProps = snapshot->globalProperties();
            for (auto it = globalProps.constBegin(); it != globalProps.constEnd(); ++it) {
                if (ResolverV2Helpers::isDirectGlobalCoefficient(it.key()))
                    basePropertySet.insert(it.key());
            }
        }
    }

    plan->statePropertyNames.reserve(statePropertySet.size());
    for (const QString& prop : statePropertySet)
        plan->statePropertyNames.append(prop);
    std::sort(plan->statePropertyNames.begin(), plan->statePropertyNames.end());

    // Pass 2: Resolve base (Normal) properties layer by layer.
    for (const QString& propName : basePropertySet) {
        QVariant resolved;
        PropertyResolveTrace traceEntry;
        const bool found = ResolverV2Helpers::resolvePropertyWithFallback(
            plan->candidates, plan->semanticBindings, plan->propertyFallbacks, propName, StateSet(),
            plan->derivableProperties.contains(propName), coeffs, input.autoDerivation,
            resolved, nullptr, input.collectTrace ? &traceEntry : nullptr);
        if (found) {
            result.style.baseProperties.insert(propName, resolved);
            if (input.collectTrace)
                result.trace.entries.insert(qMakePair(StateSet(), propName), std::move(traceEntry));
        }
    }

    // Pass 3: Default empty requestedStates attaches the immutable on-demand plan (no powerset pre-generation);
    // explicit non-empty requestedStates pre-resolves and restricts results strictly to those states.
    if (input.requestedStates.isEmpty()) {
        result.style.statePlan = plan;
        if (input.collectTrace)
            result.trace.statePlan = plan;
    } else {
        QSet<quint16> resolvedStateMasks;
        for (const StateSet rawState : input.requestedStates) {
            const StateSet effective = normalizeStates(rawState, input.supportedStates);
            if (effective.isEmpty() || resolvedStateMasks.contains(effective.mask()))
                continue;
            resolvedStateMasks.insert(effective.mask());

            const CachedStateEntry& cached = plan->resolveState(effective, input.collectTrace);
            result.style.states.insert(effective, cached.style);
            if (input.collectTrace) {
                for (auto traceIt = cached.traces.constBegin(); traceIt != cached.traces.constEnd(); ++traceIt)
                    result.trace.entries.insert(qMakePair(effective, traceIt.key()), traceIt.value());
            }
        }
    }

    // Pass 4: Resolve renderer (first explicit rule layer from highest to lowest) and ordered effects.
    for (const CompiledCandidateLayer& candidate : plan->candidates) {
        if (const WidgetStyleData* rule = candidate.widgetRule(); rule && rule->hasRenderer()) {
            result.style.renderer = rule->renderer()->detachedCopy();
            break;
        }
    }
    const EffectSchemaTable& activeSchemas =
        input.effectSchemas ? *input.effectSchemas : EffectSchemaTable::builtIn();
    result.style.effects = ResolverV2Helpers::collectOrderedEffects(input, orderedEffectSnapshots);
    ResolverV2Helpers::materializeResolvedEffects(
        input, result.effectiveThemeName, activeSchemas, result.style.effects, result.style, result);

    return result;
}

} // namespace animatedwidgets
