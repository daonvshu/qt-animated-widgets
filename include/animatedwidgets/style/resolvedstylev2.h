#pragma once

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/stylederivation.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QEasingCurve>
#include <QMap>
#include <QPair>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <optional>

namespace animatedwidgets {

struct ResolvedStatePlan;

enum class StyleSourceLayer {
    WidgetDefault,
    SemanticGlobal,
    ThemeRule,
    ScopePatch,
    InstanceOverride
};

enum class ResolveValueOrigin {
    Explicit,
    Derived,
    Default
};

// Diagnostic provenance record for a single resolved (StateSet, property) pair.
struct PropertyResolveTrace {
    QString propertyName;
    StateSet requestedStates;
    StyleSourceLayer sourceLayer = StyleSourceLayer::WidgetDefault;
    int scopeIndex = -1;
    StyleTargetKey matchedRule;
    StateSet matchedStates;
    ResolveValueOrigin origin = ResolveValueOrigin::Default;
    QString derivationNote;
    QVariant resolvedValue;

    bool operator==(const PropertyResolveTrace& other) const;
    bool operator!=(const PropertyResolveTrace& other) const;
};

struct StyleResolveTrace {
    QString effectiveThemeName;
    StateSet supportedStates;
    DerivationCoefficients effectiveCoefficients;
    QMap<QPair<StateSet, QString>, PropertyResolveTrace> entries;
    QSharedPointer<const ResolvedStatePlan> statePlan;

    // Uses the same state filtering, normalization, and base-property fallback as ResolvedStyleV2::property().
    const PropertyResolveTrace* find(const QString& propertyName, StateSet states = {}) const;
    bool isEmpty() const;

    bool operator==(const StyleResolveTrace& other) const;
    bool operator!=(const StyleResolveTrace& other) const;
};

struct ResolvedStateStyle {
    StateSet states;
    QVariantMap properties;

    bool hasProperty(const QString& name) const;
    QVariant property(const QString& name) const;

    SurfaceFill backgroundFill() const;
    QColor borderColor() const;
    QColor textColor() const;
    qreal borderWidth(qreal fallback = 1.0) const;

    bool operator==(const ResolvedStateStyle& other) const;
    bool operator!=(const ResolvedStateStyle& other) const;
};

// Complete resolved style snapshot supporting combined StateSets, on-demand resolution, and layered derivation.
struct ResolvedStyleV2 {
    StateSet supportedStates;
    QVariantMap baseProperties;
    QMap<StateSet, ResolvedStateStyle> states;
    DerivationCoefficients effectiveCoefficients;
    std::optional<RendererRef> renderer;
    QVector<EffectStyleData> effects;
    ResolvedGlass glass;
    ResolvedShadowV2 shadow;
    QVector<ResolvedEffect> resolvedEffects;
    // Present for default (unrestricted) resolutions to evaluate arbitrary valid state combinations on demand.
    QSharedPointer<const ResolvedStatePlan> statePlan;

    static StateSet normalizeStates(StateSet rawStates, StateSet supportedStates = {});

    // Returns true when stateSet is available (either via on-demand plan or explicit pre-resolved states).
    bool isStateResolved(StateSet stateSet) const;
    const ResolvedStateStyle* findState(StateSet stateSet) const;
    // Number of states currently populated in the on-demand cache (0 in explicit mode or cold cache).
    int cachedStateCount() const;
    // Sparse state keys explicitly declared for `name` across active layers (no powerset enumeration).
    QVector<StateSet> declaredStatesForProperty(const QString& name) const;

    bool hasProperty(const QString& name, StateSet stateSet = {}) const;
    QVariant property(const QString& name, StateSet stateSet = {}) const;
    // Returns the state selector that matched the winning rule for `(name, stateSet)` in on-demand plans.
    StateSet matchedStatesForProperty(const QString& name, StateSet stateSet = {}) const;

    SurfaceFill fill(const QString& name, StateSet stateSet = {}) const;
    SurfaceFill backgroundFill(StateSet stateSet = {}) const;
    QColor borderColor(StateSet stateSet = {}) const;
    QColor dividerColor(StateSet stateSet = {}) const;
    QColor textColor(StateSet stateSet = {}) const;
    QColor checkedIconColor(StateSet stateSet = {}) const;
    QColor uncheckedIconColor(StateSet stateSet = {}) const;
    QColor partiallyCheckedIconColor(StateSet stateSet = {}) const;
    qreal borderWidth(StateSet stateSet = {}, qreal fallback = 1.0) const;
    int cornerRadius(int fallback = 6) const;
    int animationDuration(int fallback = 300) const;
    QEasingCurve::Type easingCurve(QEasingCurve::Type fallback = QEasingCurve::OutCubic) const;
    bool iconHint(bool fallback = false) const;
    int iconSpacing(int fallback = 6) const;
    int contentPadding(int fallback = 10) const;

    const ResolvedEffect* findResolvedEffect(const QString& effectId) const;
    int indexOfResolvedEffect(const QString& effectId) const;

    bool operator==(const ResolvedStyleV2& other) const;
    bool operator!=(const ResolvedStyleV2& other) const;
};

// Closed-loop difference between two ResolvedStyleV2 snapshots; applying it reproduces the target snapshot.
struct StyleDiffV2 {
    StyleChangeCategories categories = StyleChangeCategory::None;

    QVariantMap updatedBaseProperties;
    QStringList removedBaseProperties;
    bool replaceStates = false;
    QMap<StateSet, ResolvedStateStyle> replacementStates;
    QMap<StateSet, QVariantMap> updatedStateProperties;
    QMap<StateSet, QStringList> removedStateProperties;
    QVector<StateSet> removedStates;

    bool supportedStatesChanged = false;
    StateSet supportedStates;

    bool coefficientsChanged = false;
    DerivationCoefficients effectiveCoefficients;

    bool rendererChanged = false;
    std::optional<RendererRef> renderer;

    bool effectsChanged = false;
    QVector<EffectStyleData> effects;

    bool glassChanged = false;
    ResolvedGlass glass;

    bool shadowChanged = false;
    ResolvedShadowV2 shadow;

    bool resolvedEffectsChanged = false;
    QVector<ResolvedEffect> resolvedEffects;

    bool statePlanChanged = false;
    QSharedPointer<const ResolvedStatePlan> statePlan;

    bool isEmpty() const;
    static StyleDiffV2 compute(const ResolvedStyleV2& previous, const ResolvedStyleV2& next);
    void applyTo(ResolvedStyleV2& target) const;
};

} // namespace animatedwidgets
