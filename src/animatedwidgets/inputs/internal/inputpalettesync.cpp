#include "animatedwidgets/inputs/internal/inputpalettesync.h"

#include "animatedwidgets/style/resolvedstylev2.h"

#include <QScopeGuard>
#include <QTimer>
#include <QWidget>

#include <utility>

namespace animatedwidgets {

InputPaletteSync::InputPaletteSync(QWidget* primary, TargetMode mode, WidgetProvider secondaryProvider)
    : m_primary(primary)
    , m_mode(mode)
    , m_secondaryProvider(std::move(secondaryProvider))
{
}

bool InputPaletteSync::isUpdating() const {
    return m_updating;
}

void InputPaletteSync::sync(const TargetResolver& resolver) {
    if (!resolver)
        return;
    m_deferredResolver = resolver;
    syncInternal(Origin::External, resolver);
}

InputPaletteSync::Targets InputPaletteSync::resolveFromStyle(const ResolvedStyleV2& style,
                                                             StateSet currentStates,
                                                             const QColor& defaultNormalText,
                                                             const QColor& defaultDisabledText) {
    const StateSet enabledStates = currentStates.without(StyleState::Disabled);
    const StateSet disabledStates = ResolvedStyleV2::normalizeStates(currentStates | StyleState::Disabled);

    Targets targets;
    targets.activeText = style.textColor(enabledStates);
    if (!targets.activeText.isValid())
        targets.activeText = defaultNormalText;
    targets.disabledText = style.textColor(disabledStates);
    if (!targets.disabledText.isValid())
        targets.disabledText = defaultDisabledText;
    return targets;
}

bool InputPaletteSync::paletteMatchesTargets(const QPalette& palette, const Targets& targets) {
    const QColor transparent(0, 0, 0, 0);
    return palette.color(QPalette::Active, QPalette::Base) == transparent
        && palette.color(QPalette::Inactive, QPalette::Base) == transparent
        && palette.color(QPalette::Disabled, QPalette::Base) == transparent
        && palette.color(QPalette::Active, QPalette::Text) == targets.activeText
        && palette.color(QPalette::Inactive, QPalette::Text) == targets.activeText
        && palette.color(QPalette::Disabled, QPalette::Text) == targets.disabledText;
}

void InputPaletteSync::applyTargetsToPalette(QPalette& palette, const Targets& targets) {
    const QColor transparent(0, 0, 0, 0);
    palette.setColor(QPalette::Active, QPalette::Base, transparent);
    palette.setColor(QPalette::Inactive, QPalette::Base, transparent);
    palette.setColor(QPalette::Disabled, QPalette::Base, transparent);
    palette.setColor(QPalette::Active, QPalette::Text, targets.activeText);
    palette.setColor(QPalette::Inactive, QPalette::Text, targets.activeText);
    palette.setColor(QPalette::Disabled, QPalette::Text, targets.disabledText);
}

bool InputPaletteSync::allTargetsMatch(const Targets& targets) const {
    if (!m_primary || !paletteMatchesTargets(m_primary->palette(), targets))
        return false;
    if (m_mode == TargetMode::PrimaryAndSecondary && m_secondaryProvider) {
        if (QWidget* secondary = m_secondaryProvider()) {
            if (secondary != m_primary.data() && !paletteMatchesTargets(secondary->palette(), targets))
                return false;
        }
    }
    return true;
}

void InputPaletteSync::syncInternal(Origin origin, const TargetResolver& resolver) {
    if (!m_primary || !resolver)
        return;

    if (m_updating) {
        m_syncPending = true;
        return;
    }

    if (origin == Origin::External)
        m_deferredPasses = 0;
    else
        ++m_deferredPasses;

    QPointer<QWidget> primaryGuard(m_primary);
    m_updating = true;
    const auto resetFlag = qScopeGuard([this, primaryGuard] {
        if (primaryGuard) {
            m_updating = false;
            m_syncPending = false;
        }
    });

    // Coalesce reentrant text-color or state changes triggered synchronously during PaletteChange.
    constexpr int kMaxPalettePasses = 4;
    constexpr int kMaxDeferredPalettePasses = 2;
    for (int pass = 0; pass < kMaxPalettePasses; ++pass) {
        m_syncPending = false;

        const Targets targets = resolver();
        if (!primaryGuard)
            return;

        QPalette primaryPalette = m_primary->palette();
        const bool primaryNeedsUpdate = !paletteMatchesTargets(primaryPalette, targets);
        if (primaryNeedsUpdate) {
            applyTargetsToPalette(primaryPalette, targets);
            m_primary->setPalette(primaryPalette);
            if (!primaryGuard)
                return;
            if (m_syncPending)
                continue;
        }

        if (m_mode == TargetMode::PrimaryAndSecondary && m_secondaryProvider) {
            // Re-query the secondary widget after primary->setPalette() in case a callback replaced it.
            if (QWidget* secondary = m_secondaryProvider(); secondary && secondary != m_primary.data()) {
                QPalette secondaryPalette = secondary->palette();
                if (!paletteMatchesTargets(secondaryPalette, targets)) {
                    applyTargetsToPalette(secondaryPalette, targets);
                    secondary->setPalette(secondaryPalette);
                    if (!primaryGuard)
                        return;
                }
            }
        }

        if (!m_syncPending) {
            m_deferredPasses = 0;
            return;
        }
    }

    // Bound consecutive deferred retries per external update so persistent oscillation settles idle.
    if (m_syncPending
        && !m_deferredScheduled
        && m_deferredPasses < kMaxDeferredPalettePasses
        && !allTargetsMatch(resolver())) {
        if (!primaryGuard)
            return;
        m_deferredScheduled = true;
        QTimer::singleShot(0, m_primary.data(), [this] {
            m_deferredScheduled = false;
            if (m_deferredResolver)
                syncInternal(Origin::Deferred, m_deferredResolver);
        });
    }
}

} // namespace animatedwidgets
