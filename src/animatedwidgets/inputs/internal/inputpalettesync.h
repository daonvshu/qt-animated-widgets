#pragma once

#include "animatedwidgets/style/styleprimitives.h"

#include <QColor>
#include <QPalette>
#include <QPointer>

#include <functional>

class QWidget;

namespace animatedwidgets {

struct ResolvedStyleV2;

// Synchronizes transparent Base and Active/Inactive/Disabled Text palette roles for input widgets.
// Preserves unrelated QPalette roles, coalesces synchronous PaletteChange reentrancy within a bounded
// pass limit, and caps consecutive deferred retries so persistent external oscillation settles idle.
class InputPaletteSync final {
public:
    enum class TargetMode {
        PrimaryOnly,
        PrimaryAndSecondary
    };

    struct Targets {
        QColor activeText;
        QColor disabledText;
    };

    using TargetResolver = std::function<Targets()>;
    using WidgetProvider = std::function<QWidget*()>;

    explicit InputPaletteSync(QWidget* primary,
                              TargetMode mode = TargetMode::PrimaryOnly,
                              WidgetProvider secondaryProvider = {});

    bool isUpdating() const;
    void sync(const TargetResolver& resolver);

    static Targets resolveFromStyle(const ResolvedStyleV2& style,
                                    StateSet currentStates,
                                    const QColor& defaultNormalText,
                                    const QColor& defaultDisabledText);
    static bool paletteMatchesTargets(const QPalette& palette, const Targets& targets);

private:
    enum class Origin {
        External,
        Deferred
    };

    void syncInternal(Origin origin, const TargetResolver& resolver);
    bool allTargetsMatch(const Targets& targets) const;
    static void applyTargetsToPalette(QPalette& palette, const Targets& targets);

    QPointer<QWidget> m_primary;
    TargetMode m_mode = TargetMode::PrimaryOnly;
    WidgetProvider m_secondaryProvider;
    TargetResolver m_deferredResolver;
    bool m_updating = false;
    bool m_syncPending = false;
    bool m_deferredScheduled = false;
    int m_deferredPasses = 0;
};

} // namespace animatedwidgets
