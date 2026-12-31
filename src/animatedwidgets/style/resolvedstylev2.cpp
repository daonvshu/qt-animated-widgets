#include "animatedwidgets/style/resolvedstylev2.h"

#include "animatedwidgets/style/internal/resolvedstateplan.h"
#include "animatedwidgets/style/internal/stylesnapshotutils.h"

#include <QSet>

namespace animatedwidgets {

namespace {

class ResolvedStyleV2Helpers final {
public:
    static StyleChangeCategories categoryForProperty(const QString& name) {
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
            || name == StylePropertyNames::tagBackgroundColor()
            || name == StylePropertyNames::hoverIntensity()
            || name == StylePropertyNames::pressedIntensity()
            || name == StylePropertyNames::checkedIntensity()
            || name == StylePropertyNames::disabledOpacity()) {
            return StyleChangeCategory::Fill;
        }
        if (name == StylePropertyNames::borderColor()
            || name == StylePropertyNames::textColor()
            || name == StylePropertyNames::focusRingColor()
            || name == StylePropertyNames::markDotColor()
            || name == StylePropertyNames::markDotBorderColor()
            || name == StylePropertyNames::tickColor()
            || name == StylePropertyNames::tooltipTextColor()
            || name == StylePropertyNames::insideTextColor()
            || name == StylePropertyNames::accentColor()
            || name == StylePropertyNames::successColor()
            || name == StylePropertyNames::warningColor()
            || name == StylePropertyNames::errorColor()
            || name == StylePropertyNames::leadingIconHint()
            || name == StylePropertyNames::trailingIconHint()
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
            || name == StylePropertyNames::dividerColor()
            || name == StylePropertyNames::checkedIconColor()
            || name == StylePropertyNames::uncheckedIconColor()
            || name == StylePropertyNames::partiallyCheckedIconColor()
            || name == StylePropertyNames::listBackgroundColor()
            || name == StylePropertyNames::itemBackgroundColor()
            || name == StylePropertyNames::separatorColor()
            || name == StylePropertyNames::groupTitleColor()
            || name == StylePropertyNames::itemIconHint()
            || name == StylePropertyNames::arrowIconHint()
            || name == StylePropertyNames::createButtonContentColor()
            || name == StylePropertyNames::createButtonHoverContentColor()
            || name == StylePropertyNames::createButtonPressedContentColor()
            || name == StylePropertyNames::createButtonHoverBackground()
            || name == StylePropertyNames::createButtonPressedBackground()
            || name == StylePropertyNames::tagBorderColor()
            || name == StylePropertyNames::tagTextColor()
            || name == StylePropertyNames::tagIconHint()
            || name == StylePropertyNames::clearButtonColor()
            || name == StylePropertyNames::clearButtonHoverColor()
            || name == StylePropertyNames::clearButtonPressedColor()
            || name == StylePropertyNames::clearButtonHoverBackground()
            || name == StylePropertyNames::clearButtonPressedBackground()
            || name == StylePropertyNames::clearIconHint()
            || name == StylePropertyNames::arrowColor()
            || name == StylePropertyNames::arrowHoverColor()
            || name == StylePropertyNames::arrowHoverBackground()
            || name == StylePropertyNames::popupIconHint()
            || name == StylePropertyNames::adjacentMonthTextColor()
            || name == StylePropertyNames::weekdayBackgroundColor()
            || name == StylePropertyNames::weekdayTextColor()
            || name == StylePropertyNames::rangeBackgroundColor()
            || name == StylePropertyNames::todayBorderColor()
            || name == StylePropertyNames::navigationColor()
            || name == StylePropertyNames::navigationHoverColor()
            || name == StylePropertyNames::actionBackgroundColor()
            || name == StylePropertyNames::actionTextColor()) {
            return StyleChangeCategory::Color;
        }
        if (name == StylePropertyNames::cornerRadius()
            || name == StylePropertyNames::borderWidth()
            || name == StylePropertyNames::iconHint()
            || name == StylePropertyNames::iconSpacing()
            || name == StylePropertyNames::contentPadding()
            || name == StylePropertyNames::itemSelectedBold()
            || name == StylePropertyNames::createButtonCornerRadius()
            || name == StylePropertyNames::tagCornerRadius()
            || name == StylePropertyNames::tagBorderWidth()
            || name == StylePropertyNames::todayBorderWidth()
            || name == StylePropertyNames::dateCornerRadius()) {
            return StyleChangeCategory::Geometry;
        }
        if (name == StylePropertyNames::animationDuration()
            || name == StylePropertyNames::easingCurve()) {
            return StyleChangeCategory::Animation;
        }
        return StyleChangeCategory::Extras;
    }

    static SurfaceFill variantToFill(const QVariant& value) {
        if (value.userType() == qMetaTypeId<SurfaceFill>())
            return value.value<SurfaceFill>();
        if (value.userType() == QMetaType::QColor)
            return SurfaceFill::solid(value.value<QColor>());
        return {};
    }

    static void diffPropertyMaps(const QVariantMap& prevMap,
                                 const QVariantMap& nextMap,
                                 QVariantMap& updatedOut,
                                 QStringList& removedOut,
                                 StyleChangeCategories& categoriesOut) {
        for (auto it = nextMap.constBegin(); it != nextMap.constEnd(); ++it) {
            const auto prevIt = prevMap.constFind(it.key());
            if (prevIt == prevMap.constEnd() || !StyleSnapshotUtils::variantsEqual(prevIt.value(), it.value())) {
                updatedOut.insert(it.key(), StyleSnapshotUtils::detachedValue(it.value()));
                categoriesOut |= categoryForProperty(it.key());
            }
        }
        for (auto it = prevMap.constBegin(); it != prevMap.constEnd(); ++it) {
            if (!nextMap.contains(it.key())) {
                removedOut.append(it.key());
                categoriesOut |= categoryForProperty(it.key());
            }
        }
    }

    static bool plansStructurallyEqual(const QSharedPointer<const ResolvedStatePlan>& a,
                                       const QSharedPointer<const ResolvedStatePlan>& b) {
        if (a.data() == b.data())
            return true;
        if (!a || !b)
            return false;
        return a->structurallyEquals(*b);
    }

    static QMap<StateSet, ResolvedStateStyle> detachedStateMap(const QMap<StateSet, ResolvedStateStyle>& source) {
        QMap<StateSet, ResolvedStateStyle> copy;
        for (auto it = source.constBegin(); it != source.constEnd(); ++it) {
            ResolvedStateStyle entry;
            entry.states = it.value().states;
            entry.properties = StyleSnapshotUtils::detachedMap(it.value().properties);
            copy.insert(it.key(), std::move(entry));
        }
        return copy;
    }

    static void addCategoriesForPlanProperties(const ResolvedStatePlan& plan, StyleChangeCategories& categoriesOut) {
        const QSet<QString> props = plan.collectDeclaredStateProperties();
        for (const QString& prop : props)
            categoriesOut |= categoryForProperty(prop);
    }

    static void addCategoriesForStateMap(const QMap<StateSet, ResolvedStateStyle>& stateMap,
                                         StyleChangeCategories& categoriesOut) {
        for (auto it = stateMap.constBegin(); it != stateMap.constEnd(); ++it) {
            for (auto propIt = it.value().properties.constBegin();
                 propIt != it.value().properties.constEnd(); ++propIt) {
                categoriesOut |= categoryForProperty(propIt.key());
            }
        }
    }

    // Collects categories affected by structural changes between two plans without evaluating unvisited states.
    static void addCategoriesForPlanDifference(const ResolvedStatePlan& prevPlan,
                                               const ResolvedStatePlan& nextPlan,
                                               StyleChangeCategories& categoriesOut) {
        addCategoriesForPlanProperties(prevPlan, categoriesOut);
        addCategoriesForPlanProperties(nextPlan, categoriesOut);

        if (prevPlan.effectiveCoefficients != nextPlan.effectiveCoefficients
            || prevPlan.autoDerivation != nextPlan.autoDerivation
            || prevPlan.supportedStates != nextPlan.supportedStates
            || prevPlan.derivableProperties != nextPlan.derivableProperties) {
            for (const QString& prop : prevPlan.derivableProperties)
                categoriesOut |= categoryForProperty(prop);
            for (const QString& prop : nextPlan.derivableProperties)
                categoriesOut |= categoryForProperty(prop);
        }
    }
};

} // namespace

bool PropertyResolveTrace::operator==(const PropertyResolveTrace& other) const {
    return propertyName == other.propertyName
        && requestedStates == other.requestedStates
        && sourceLayer == other.sourceLayer
        && scopeIndex == other.scopeIndex
        && matchedRule == other.matchedRule
        && matchedStates == other.matchedStates
        && origin == other.origin
        && derivationNote == other.derivationNote
        && StyleSnapshotUtils::variantsEqual(resolvedValue, other.resolvedValue);
}

bool PropertyResolveTrace::operator!=(const PropertyResolveTrace& other) const {
    return !(*this == other);
}

const PropertyResolveTrace* StyleResolveTrace::find(const QString& propertyName, StateSet states) const {
    const QString trimmed = propertyName.trimmed();
    if (trimmed.isEmpty())
        return nullptr;

    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, supportedStates);
    if (!normalized.isEmpty()) {
        const auto directIt = entries.constFind(qMakePair(normalized, trimmed));
        if (directIt != entries.constEnd())
            return &directIt.value();

        if (statePlan && statePlan->collectTrace) {
            const CachedStateEntry& cached = statePlan->resolveState(normalized, true);
            const auto traceIt = cached.traces.constFind(trimmed);
            if (traceIt != cached.traces.constEnd())
                return &traceIt.value();
        }
    }

    // Fall back to the base (Normal) property trace, matching ResolvedStyleV2::property().
    const auto baseIt = entries.constFind(qMakePair(StateSet(), trimmed));
    if (baseIt != entries.constEnd())
        return &baseIt.value();
    return nullptr;
}

bool StyleResolveTrace::isEmpty() const {
    return entries.isEmpty() && (!statePlan || !statePlan->collectTrace);
}

bool StyleResolveTrace::operator==(const StyleResolveTrace& other) const {
    return effectiveThemeName == other.effectiveThemeName
        && supportedStates == other.supportedStates
        && effectiveCoefficients == other.effectiveCoefficients
        && entries == other.entries
        && ResolvedStyleV2Helpers::plansStructurallyEqual(statePlan, other.statePlan);
}

bool StyleResolveTrace::operator!=(const StyleResolveTrace& other) const {
    return !(*this == other);
}

bool ResolvedStateStyle::hasProperty(const QString& name) const {
    return properties.contains(name.trimmed());
}

QVariant ResolvedStateStyle::property(const QString& name) const {
    return properties.value(name.trimmed());
}

SurfaceFill ResolvedStateStyle::backgroundFill() const {
    return ResolvedStyleV2Helpers::variantToFill(properties.value(StylePropertyNames::backgroundColor()));
}

QColor ResolvedStateStyle::borderColor() const {
    return properties.value(StylePropertyNames::borderColor()).value<QColor>();
}

QColor ResolvedStateStyle::textColor() const {
    return properties.value(StylePropertyNames::textColor()).value<QColor>();
}

qreal ResolvedStateStyle::borderWidth(qreal fallback) const {
    const auto it = properties.constFind(StylePropertyNames::borderWidth());
    return it != properties.constEnd() ? it.value().toDouble() : fallback;
}

bool ResolvedStateStyle::operator==(const ResolvedStateStyle& other) const {
    return states == other.states && StyleSnapshotUtils::mapsEqual(properties, other.properties);
}

bool ResolvedStateStyle::operator!=(const ResolvedStateStyle& other) const {
    return !(*this == other);
}

StateSet ResolvedStyleV2::normalizeStates(StateSet rawStates, StateSet supported) {
    StateSet effective = supported.isEmpty() ? rawStates : (rawStates & supported);
    if (effective.contains(StyleState::Disabled)) {
        effective = effective.without(StyleState::Hover)
                        .without(StyleState::Pressed)
                        .without(StyleState::Focus);
    } else if (effective.contains(StyleState::Pressed)) {
        effective = effective.without(StyleState::Hover);
    }
    return effective;
}

bool ResolvedStyleV2::isStateResolved(StateSet stateSet) const {
    const StateSet normalized = normalizeStates(stateSet, supportedStates);
    if (normalized.isEmpty())
        return true;
    if (states.contains(normalized))
        return true;
    return static_cast<bool>(statePlan);
}

const ResolvedStateStyle* ResolvedStyleV2::findState(StateSet stateSet) const {
    const StateSet normalized = normalizeStates(stateSet, supportedStates);
    if (normalized.isEmpty())
        return nullptr;

    const auto it = states.constFind(normalized);
    if (it != states.constEnd())
        return &it.value();

    if (statePlan)
        return &statePlan->resolveState(normalized, statePlan->collectTrace).style;

    return nullptr;
}

int ResolvedStyleV2::cachedStateCount() const {
    return statePlan ? statePlan->cachedStateCount() : 0;
}

QVector<StateSet> ResolvedStyleV2::declaredStatesForProperty(const QString& name) const {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return {};

    if (statePlan)
        return statePlan->collectDeclaredStatesForProperty(trimmed);

    QVector<StateSet> declared;
    for (auto it = states.constBegin(); it != states.constEnd(); ++it) {
        if (it.value().hasProperty(trimmed))
            declared.append(it.key());
    }
    return declared;
}

bool ResolvedStyleV2::hasProperty(const QString& name, StateSet stateSet) const {
    const QString trimmed = name.trimmed();
    const StateSet normalized = normalizeStates(stateSet, supportedStates);
    if (!normalized.isEmpty()) {
        if (const ResolvedStateStyle* state = findState(normalized)) {
            if (state->hasProperty(trimmed))
                return true;
        }
    }
    return baseProperties.contains(trimmed);
}

QVariant ResolvedStyleV2::property(const QString& name, StateSet stateSet) const {
    const QString trimmed = name.trimmed();
    const StateSet normalized = normalizeStates(stateSet, supportedStates);
    if (!normalized.isEmpty()) {
        if (const ResolvedStateStyle* state = findState(normalized)) {
            if (state->hasProperty(trimmed))
                return state->property(trimmed);
        }
    }
    return baseProperties.value(trimmed);
}

StateSet ResolvedStyleV2::matchedStatesForProperty(const QString& name, StateSet stateSet) const {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return {};

    const StateSet normalized = normalizeStates(stateSet, supportedStates);
    if (normalized.isEmpty() || !statePlan)
        return {};

    return statePlan->resolveState(normalized, statePlan->collectTrace).matchedStates.value(trimmed);
}

SurfaceFill ResolvedStyleV2::fill(const QString& name, StateSet stateSet) const {
    return ResolvedStyleV2Helpers::variantToFill(property(name, stateSet));
}

SurfaceFill ResolvedStyleV2::backgroundFill(StateSet stateSet) const {
    return fill(StylePropertyNames::backgroundColor(), stateSet);
}

QColor ResolvedStyleV2::borderColor(StateSet stateSet) const {
    return property(StylePropertyNames::borderColor(), stateSet).value<QColor>();
}

QColor ResolvedStyleV2::dividerColor(StateSet stateSet) const {
    return property(StylePropertyNames::dividerColor(), stateSet).value<QColor>();
}

QColor ResolvedStyleV2::textColor(StateSet stateSet) const {
    return property(StylePropertyNames::textColor(), stateSet).value<QColor>();
}

QColor ResolvedStyleV2::checkedIconColor(StateSet stateSet) const {
    return property(StylePropertyNames::checkedIconColor(), stateSet).value<QColor>();
}

QColor ResolvedStyleV2::uncheckedIconColor(StateSet stateSet) const {
    return property(StylePropertyNames::uncheckedIconColor(), stateSet).value<QColor>();
}

QColor ResolvedStyleV2::partiallyCheckedIconColor(StateSet stateSet) const {
    return property(StylePropertyNames::partiallyCheckedIconColor(), stateSet).value<QColor>();
}

qreal ResolvedStyleV2::borderWidth(StateSet stateSet, qreal fallback) const {
    const QVariant value = property(StylePropertyNames::borderWidth(), stateSet);
    return value.isValid() ? value.toDouble() : fallback;
}

int ResolvedStyleV2::cornerRadius(int fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::cornerRadius());
    return it != baseProperties.constEnd() ? it.value().toInt() : fallback;
}

int ResolvedStyleV2::animationDuration(int fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::animationDuration());
    return it != baseProperties.constEnd() ? it.value().toInt() : fallback;
}

QEasingCurve::Type ResolvedStyleV2::easingCurve(QEasingCurve::Type fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::easingCurve());
    return it != baseProperties.constEnd()
        ? static_cast<QEasingCurve::Type>(it.value().toInt())
        : fallback;
}

bool ResolvedStyleV2::iconHint(bool fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::iconHint());
    return it != baseProperties.constEnd() ? it.value().toBool() : fallback;
}

int ResolvedStyleV2::iconSpacing(int fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::iconSpacing());
    return it != baseProperties.constEnd() ? it.value().toInt() : fallback;
}

int ResolvedStyleV2::contentPadding(int fallback) const {
    const auto it = baseProperties.constFind(StylePropertyNames::contentPadding());
    return it != baseProperties.constEnd() ? it.value().toInt() : fallback;
}

const ResolvedEffect* ResolvedStyleV2::findResolvedEffect(const QString& effectId) const {
    const int idx = indexOfResolvedEffect(effectId);
    return idx >= 0 ? &resolvedEffects.at(idx) : nullptr;
}

int ResolvedStyleV2::indexOfResolvedEffect(const QString& effectId) const {
    for (int i = 0; i < resolvedEffects.size(); ++i) {
        if (resolvedEffects.at(i).effectId == effectId)
            return i;
    }
    return -1;
}

bool ResolvedStyleV2::operator==(const ResolvedStyleV2& other) const {
    if (supportedStates != other.supportedStates
        || !StyleSnapshotUtils::mapsEqual(baseProperties, other.baseProperties)
        || effectiveCoefficients != other.effectiveCoefficients
        || renderer != other.renderer
        || effects != other.effects
        || glass != other.glass
        || shadow != other.shadow
        || resolvedEffects != other.resolvedEffects) {
        return false;
    }

    // Compare by mode and compiled plan structure directly without warming unvisited state caches.
    if (statePlan && other.statePlan)
        return ResolvedStyleV2Helpers::plansStructurallyEqual(statePlan, other.statePlan);
    if (static_cast<bool>(statePlan) != static_cast<bool>(other.statePlan))
        return false;

    return states == other.states;
}

bool ResolvedStyleV2::operator!=(const ResolvedStyleV2& other) const {
    return !(*this == other);
}

bool StyleDiffV2::isEmpty() const {
    return updatedBaseProperties.isEmpty()
        && removedBaseProperties.isEmpty()
        && !replaceStates
        && updatedStateProperties.isEmpty()
        && removedStateProperties.isEmpty()
        && removedStates.isEmpty()
        && !supportedStatesChanged
        && !coefficientsChanged
        && !rendererChanged
        && !effectsChanged
        && !glassChanged
        && !shadowChanged
        && !resolvedEffectsChanged
        && !statePlanChanged;
}

StyleDiffV2 StyleDiffV2::compute(const ResolvedStyleV2& previous, const ResolvedStyleV2& next) {
    StyleDiffV2 diff;

    if (previous.supportedStates != next.supportedStates) {
        diff.supportedStatesChanged = true;
        diff.supportedStates = next.supportedStates;
    }

    ResolvedStyleV2Helpers::diffPropertyMaps(
        previous.baseProperties, next.baseProperties,
        diff.updatedBaseProperties, diff.removedBaseProperties, diff.categories);

    if (previous.effectiveCoefficients != next.effectiveCoefficients) {
        diff.coefficientsChanged = true;
        diff.effectiveCoefficients = next.effectiveCoefficients;
        diff.categories |= StyleChangeCategory::Fill;
    }

    if (previous.renderer != next.renderer) {
        diff.rendererChanged = true;
        diff.renderer = next.renderer.has_value()
            ? std::optional<RendererRef>(next.renderer->detachedCopy())
            : std::nullopt;
        diff.categories |= StyleChangeCategory::Renderer;
    }

    if (previous.effects != next.effects) {
        diff.effectsChanged = true;
        diff.effects.reserve(next.effects.size());
        for (const EffectStyleData& effect : next.effects)
            diff.effects.append(effect.detachedCopy());
    }

    if (previous.glass != next.glass) {
        diff.glassChanged = true;
        diff.glass = next.glass;
        diff.categories |= StyleChangeCategory::Glass;
    }

    if (previous.shadow != next.shadow) {
        diff.shadowChanged = true;
        diff.shadow = next.shadow;
        diff.categories |= StyleChangeCategory::Shadow;
        if (previous.shadow.affectsGeometryComparedTo(next.shadow))
            diff.categories |= StyleChangeCategory::Geometry;
    }

    if (previous.resolvedEffects != next.resolvedEffects) {
        diff.resolvedEffectsChanged = true;
        diff.resolvedEffects.reserve(next.resolvedEffects.size());
        for (const ResolvedEffect& effect : next.resolvedEffects) {
            ResolvedEffect copy;
            copy.effectId = StyleSnapshotUtils::detachedString(effect.effectId);
            copy.enabled = effect.enabled;
            copy.zOrder = effect.zOrder;
            copy.properties = StyleSnapshotUtils::detachedMap(effect.properties);
            diff.resolvedEffects.append(std::move(copy));
        }
        diff.categories |= StyleChangeCategory::Effects;
    }

    // Handle all four resolution mode transitions cleanly without speculative powerset/cross-product evaluation.
    if (previous.statePlan && next.statePlan) {
        // Mode 1: On-demand -> On-demand. Structural equivalence fast-paths with zero state evaluation.
        if (!ResolvedStyleV2Helpers::plansStructurallyEqual(previous.statePlan, next.statePlan)) {
            diff.statePlanChanged = true;
            diff.statePlan = next.statePlan;
            ResolvedStyleV2Helpers::addCategoriesForPlanDifference(*previous.statePlan, *next.statePlan, diff.categories);

            // Re-evaluate only states already visited/cached in previous; unvisited combinations stay lazy.
            const QVector<StateSet> activeKeys = previous.statePlan->cachedStateKeys();
            for (const StateSet stateKey : activeKeys) {
                ResolvedStateStyle prevCached;
                if (!previous.statePlan->copyCachedState(stateKey, prevCached))
                    continue;
                const StateSet nextKey = ResolvedStyleV2::normalizeStates(stateKey, next.supportedStates);
                if (nextKey.isEmpty()) {
                    diff.removedStates.append(stateKey);
                    continue;
                }
                const ResolvedStateStyle& nextResolved =
                    next.statePlan->resolveState(nextKey, next.statePlan->collectTrace).style;
                QVariantMap updated;
                QStringList removed;
                ResolvedStyleV2Helpers::diffPropertyMaps(
                    prevCached.properties, nextResolved.properties, updated, removed, diff.categories);
                if (!updated.isEmpty())
                    diff.updatedStateProperties.insert(nextKey, std::move(updated));
                if (!removed.isEmpty())
                    diff.removedStateProperties.insert(nextKey, std::move(removed));
            }
        }
    } else if (previous.statePlan && !next.statePlan) {
        // Mode 2: On-demand -> Explicit. Replace state storage wholesale so unchanged fields are preserved.
        diff.statePlanChanged = true;
        diff.statePlan.reset();
        diff.replaceStates = true;
        diff.replacementStates = ResolvedStyleV2Helpers::detachedStateMap(next.states);
        ResolvedStyleV2Helpers::addCategoriesForPlanProperties(*previous.statePlan, diff.categories);
        ResolvedStyleV2Helpers::addCategoriesForStateMap(next.states, diff.categories);
    } else if (!previous.statePlan && next.statePlan) {
        // Mode 3: Explicit -> On-demand. Attach new plan without warming unvisited state caches.
        diff.statePlanChanged = true;
        diff.statePlan = next.statePlan;
        ResolvedStyleV2Helpers::addCategoriesForStateMap(previous.states, diff.categories);
        ResolvedStyleV2Helpers::addCategoriesForPlanProperties(*next.statePlan, diff.categories);
    } else {
        // Mode 4: Explicit -> Explicit. Exact incremental diff of materialized state tables.
        const QVariantMap emptyMap;
        for (auto it = next.states.constBegin(); it != next.states.constEnd(); ++it) {
            const auto prevIt = previous.states.constFind(it.key());
            const QVariantMap& prevProps = prevIt != previous.states.constEnd() ? prevIt.value().properties : emptyMap;
            QVariantMap updated;
            QStringList removed;
            ResolvedStyleV2Helpers::diffPropertyMaps(
                prevProps, it.value().properties, updated, removed, diff.categories);
            if (!updated.isEmpty())
                diff.updatedStateProperties.insert(it.key(), std::move(updated));
            else if (prevIt == previous.states.constEnd() && it.value().properties.isEmpty())
                diff.updatedStateProperties.insert(it.key(), QVariantMap());
            if (!removed.isEmpty())
                diff.removedStateProperties.insert(it.key(), std::move(removed));
        }

        for (auto it = previous.states.constBegin(); it != previous.states.constEnd(); ++it) {
            if (!next.states.contains(it.key())) {
                diff.removedStates.append(it.key());
                for (auto propIt = it.value().properties.constBegin();
                     propIt != it.value().properties.constEnd(); ++propIt) {
                    diff.categories |= ResolvedStyleV2Helpers::categoryForProperty(propIt.key());
                }
            }
        }
    }

    return diff;
}

void StyleDiffV2::applyTo(ResolvedStyleV2& target) const {
    if (supportedStatesChanged)
        target.supportedStates = supportedStates;

    for (const QString& key : removedBaseProperties)
        target.baseProperties.remove(key);
    for (auto it = updatedBaseProperties.constBegin(); it != updatedBaseProperties.constEnd(); ++it)
        target.baseProperties.insert(it.key(), StyleSnapshotUtils::detachedValue(it.value()));

    if (statePlanChanged) {
        target.statePlan = statePlan;
        if (target.statePlan)
            target.states.clear();
    }

    if (replaceStates) {
        target.states = ResolvedStyleV2Helpers::detachedStateMap(replacementStates);
    } else if (!target.statePlan) {
        for (const StateSet stateSet : removedStates)
            target.states.remove(stateSet);

        for (auto it = removedStateProperties.constBegin(); it != removedStateProperties.constEnd(); ++it) {
            auto stateIt = target.states.find(it.key());
            if (stateIt == target.states.end())
                continue;
            for (const QString& key : it.value())
                stateIt.value().properties.remove(key);
        }

        for (auto it = updatedStateProperties.constBegin(); it != updatedStateProperties.constEnd(); ++it) {
            ResolvedStateStyle& state = target.states[it.key()];
            state.states = it.key();
            for (auto propIt = it.value().constBegin(); propIt != it.value().constEnd(); ++propIt)
                state.properties.insert(propIt.key(), StyleSnapshotUtils::detachedValue(propIt.value()));
        }
    }

    if (coefficientsChanged)
        target.effectiveCoefficients = effectiveCoefficients;

    if (rendererChanged) {
        target.renderer = renderer.has_value()
            ? std::optional<RendererRef>(renderer->detachedCopy())
            : std::nullopt;
    }

    if (effectsChanged) {
        target.effects.clear();
        target.effects.reserve(effects.size());
        for (const EffectStyleData& effect : effects)
            target.effects.append(effect.detachedCopy());
    }

    if (glassChanged)
        target.glass = glass;

    if (shadowChanged)
        target.shadow = shadow;

    if (resolvedEffectsChanged) {
        target.resolvedEffects.clear();
        target.resolvedEffects.reserve(resolvedEffects.size());
        for (const ResolvedEffect& effect : resolvedEffects) {
            ResolvedEffect copy;
            copy.effectId = StyleSnapshotUtils::detachedString(effect.effectId);
            copy.enabled = effect.enabled;
            copy.zOrder = effect.zOrder;
            copy.properties = StyleSnapshotUtils::detachedMap(effect.properties);
            target.resolvedEffects.append(std::move(copy));
        }
    }
}

} // namespace animatedwidgets
