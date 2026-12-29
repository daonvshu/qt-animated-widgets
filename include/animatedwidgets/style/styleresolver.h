#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/stylerule.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"

#include <QHash>
#include <QString>
#include <QVector>

#include <functional>

namespace animatedwidgets {

enum class ScopeMode {
    Inherit,
    Replace
};

struct ScopeLayer {
    ScopeMode mode = ScopeMode::Inherit;
    ThemeSnapshotPtr theme;
    ThemePatch fixedPatch;
    QHash<QString, ThemePatch> themePatches;
    std::function<void(const Theme&, ThemePatch&)> customizer;
};

struct StyleResolveInput {
    StyleSelector target;
    ResolvedStyle defaults;
    ThemeSnapshotPtr globalTheme;
    QVector<ScopeLayer> scopes;
    StyleRulePatch explicitOverrides;
    const EffectSchemaTable* effectSchemas = nullptr;
    bool supportsShadowPatch = false;
};

struct StyleResolveResult {
    bool ok = true;
    ResolvedStyle style;
    QString effectiveThemeId;
    QVector<StyleValidationError> errors;
};

// Pure-data cascade evaluator and validator without any dependency on QWidget or VisualEffect.
class StyleResolver {
public:
    static StyleResolveResult resolve(const StyleResolveInput& input);

    static QVector<StyleValidationError> validatePatch(const ThemePatch& patch,
                                                       const ThemeTokens* tokens,
                                                       const EffectSchemaTable* effectSchemas,
                                                       const QString& themeId = {},
                                                       bool rejectDropShadowEffect = false);

    static QVector<StyleValidationError> validateRule(const StyleRulePatch& rule,
                                                      const QString& selectorText,
                                                      const ThemeTokens* tokens,
                                                      const EffectSchemaTable* effectSchemas,
                                                      const QString& themeId = {},
                                                      bool rejectDropShadowEffect = false);
};

} // namespace animatedwidgets
