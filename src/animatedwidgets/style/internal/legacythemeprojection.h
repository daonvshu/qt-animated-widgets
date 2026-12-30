#pragma once

#include "animatedwidgets/style/theme.h"

namespace animatedwidgets {

// Transitional S05-S09 helper projecting legacy V1 ThemeTokens/ThemePatch payloads onto a V2 ThemeSnapshot
// so ThemeBinding resolves both V2 sparse themes and transitional V1 themes through StyleResolverV2 alone.
// Removed together with LegacyThemeBridge and V1 patch types in S10.
class LegacyThemeProjection final {
public:
    static ThemeSnapshotPtr projectToV2Snapshot(const ThemeSnapshotPtr& snapshot);
    static QString mapLegacySelectorType(const QString& family, const QString& variant);
};

} // namespace animatedwidgets
