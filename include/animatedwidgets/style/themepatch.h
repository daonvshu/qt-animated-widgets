#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/stylerule.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themetokens.h"

#include <QMap>
#include <QPair>
#include <QString>
#include <QVariant>
#include <QVector>

#include <functional>

namespace animatedwidgets {

// Collection of selector-keyed StyleRulePatch entries used by transitional V1 Themes and Scopes.
class ThemePatch {
public:
    StyleRulePatch& rule(const StyleSelector& selector);
    StyleRulePatch& rule(const QString& selectorText);

    const StyleRulePatch* findRule(const StyleSelector& selector) const;
    const StyleRulePatch* findRule(const QString& selectorText) const;
    bool contains(const StyleSelector& selector) const;

    const QMap<StyleSelector, StyleRulePatch>& rules() const;
    QVector<QString> invalidSelectors() const;
    bool hasInvalidSelectors() const;

    bool isEmpty() const;
    void clear();
    void mergeFrom(const ThemePatch& other);
    ThemePatch detachedCopy() const;

    bool operator==(const ThemePatch& other) const;
    bool operator!=(const ThemePatch& other) const;

private:
    QMap<StyleSelector, StyleRulePatch> m_rules;
    QVector<QPair<QString, StyleRulePatch>> m_invalidRules;
};

// Transitional V1 payload bridge kept until S10 removes ThemeTokens, ThemePatch, and V1 ThemeCodec.
class LegacyThemeBridge final {
public:
    static Theme makeLight(const QString& name = QStringLiteral("light"));
    static Theme makeDark(const QString& name = QStringLiteral("dark"));
    static Theme make(const QString& name, bool isDark, const ThemeTokens& tokens,
                      const ThemePatch& rules = {}, const QString& nativeStyleSheet = {});

    static bool hasPayload(const Theme& theme);
    static bool hasPayload(const ThemeSnapshot& snapshot);

    static const ThemeTokens* tokens(const Theme& theme);
    static const ThemeTokens* tokens(const ThemeSnapshot& snapshot);
    static const ThemePatch* rules(const Theme& theme);
    static const ThemePatch* rules(const ThemeSnapshot& snapshot);

    static ThemeTokens& editTokens(Theme& theme);
    static ThemePatch& editRules(Theme& theme);
    static StyleRulePatch& editRule(Theme& theme, const StyleSelector& selector);
    static StyleRulePatch& editRule(Theme& theme, const QString& selectorText);
    static Theme& editRule(Theme& theme, const StyleSelector& selector,
                           const std::function<void(StyleRulePatch&)>& fn);
    static Theme& editRule(Theme& theme, const QString& selectorText,
                           const std::function<void(StyleRulePatch&)>& fn);
    static Theme& setCustomToken(Theme& theme, const QString& key, const QVariant& value);
    static Theme& mergePatch(Theme& theme, const ThemePatch& patch);

    static QVector<StyleValidationError> validate(const ThemeSnapshot& snapshot,
                                                  const EffectSchemaTable* effectSchemas = nullptr);
};

} // namespace animatedwidgets
