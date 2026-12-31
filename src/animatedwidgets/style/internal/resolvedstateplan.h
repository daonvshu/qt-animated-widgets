#pragma once

#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/stylederivation.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QMap>
#include <QMutex>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <map>

namespace animatedwidgets {

// Self-contained compiled layer entry owned by an immutable ResolvedStatePlan.
// Holds either an immutable ThemeSnapshotPtr or a detached local WidgetStyleData copy so
// on-demand queries remain completely isolated from caller mutations and input lifetimes.
struct CompiledCandidateLayer {
    enum class Kind {
        OwnedWidgetRule,
        SnapshotWidgetRule,
        SnapshotGlobal
    };

    Kind kind = Kind::OwnedWidgetRule;
    StyleSourceLayer layer = StyleSourceLayer::WidgetDefault;
    int scopeIndex = -1;
    WidgetStyleData ownedRule;
    ThemeSnapshotPtr snapshotOwner;
    const WidgetStyleData* snapshotRule = nullptr;

    const WidgetStyleData* widgetRule() const {
        if (kind == Kind::OwnedWidgetRule)
            return &ownedRule;
        if (kind == Kind::SnapshotWidgetRule)
            return snapshotRule;
        return nullptr;
    }

    const ThemeSnapshot* globalSnapshot() const {
        return kind == Kind::SnapshotGlobal ? snapshotOwner.data() : nullptr;
    }

    bool structurallyEquals(const CompiledCandidateLayer& other) const;
};

struct CachedStateEntry {
    ResolvedStateStyle style;
    QMap<QString, StateSet> matchedStates;
    QMap<QString, PropertyResolveTrace> traces;
    bool hasTraces = false;
};

// Immutable per-resolution evaluation plan backing on-demand combined-state queries and tracing.
// Because a ResolvedStatePlan never mutates after construction, cached entries remain valid for
// the entire lifetime of the plan and are automatically replaced when a new resolution is applied.
// std::map guarantees pointer stability across cache insertions on both Qt 5 and Qt 6.
struct ResolvedStatePlan {
    StateSet supportedStates;
    DerivationCoefficients effectiveCoefficients;
    AutoDerivationConfig autoDerivation;
    QVector<SemanticPropertyBinding> semanticBindings;
    QMap<QString, QString> propertyFallbacks;
    QSet<QString> derivableProperties;
    QStringList statePropertyNames;
    QVector<CompiledCandidateLayer> candidates;
    bool collectTrace = false;

    mutable QMutex cacheMutex;
    mutable std::map<quint16, CachedStateEntry> cache;

    const CachedStateEntry& resolveState(StateSet normalizedStates, bool requireTraces) const;
    bool structurallyEquals(const ResolvedStatePlan& other) const;

    // Thread-safe snapshots of already-cached active states (never evaluates unvisited states).
    int cachedStateCount() const;
    QVector<StateSet> cachedStateKeys() const;
    bool copyCachedState(StateSet normalizedStates, ResolvedStateStyle& out) const;
    // Collects property names present in any state bag or derivable inputs for structural invalidation.
    QSet<QString> collectDeclaredStateProperties() const;
    // Collects normalized sparse state keys explicitly declaring `propName` across compiled layers.
    QVector<StateSet> collectDeclaredStatesForProperty(const QString& propName) const;
};

} // namespace animatedwidgets
