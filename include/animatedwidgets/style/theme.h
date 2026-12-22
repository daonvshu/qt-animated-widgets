#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/style/themetokens.h"

#include <QSharedPointer>
#include <QString>
#include <QVector>

#include <functional>

namespace animatedwidgets {

class Theme;
class ThemeBuilder;

using ThemePtr = QSharedPointer<const Theme>;

// Immutable validated theme snapshot holding design tokens, selector rules, and optional native QSS.
class Theme {
public:
    QString id() const;
    bool isDark() const;
    const ThemeTokens& tokens() const;
    const ThemePatch& rules() const;
    QString nativeStyleSheet() const;

    ThemeBuilder clone(const QString& newId = {}) const;

    static ThemePtr light();
    static ThemePtr dark();
    static ThemeBuilder lightBuilder();
    static ThemeBuilder darkBuilder();

    bool operator==(const Theme& other) const;
    bool operator!=(const Theme& other) const;

private:
    friend class ThemeBuilder;

    Theme(QString id, bool isDark, ThemeTokens tokens, ThemePatch rules, QString nativeStyleSheet);

    QString m_id;
    bool m_isDark = false;
    ThemeTokens m_tokens;
    ThemePatch m_rules;
    QString m_nativeStyleSheet;
};

class ThemeBuilder {
public:
    ThemeBuilder() = default;
    ThemeBuilder(QString id, bool isDark, ThemeTokens tokens, ThemePatch rules = {},
                 QString nativeStyleSheet = {});

    ThemeBuilder& setId(const QString& id);
    ThemeBuilder& setDark(bool dark);

    ThemeTokens& tokens();
    const ThemeTokens& tokens() const;
    ThemeBuilder& setTokens(const ThemeTokens& tokens);
    ThemeBuilder& setCustomToken(const QString& key, const QVariant& value);

    ThemeBuilder& setNativeStyleSheet(const QString& qss);
    ThemeBuilder& nativeStyleSheet(const QString& qss);

    StyleRulePatch& rule(const StyleSelector& selector);
    StyleRulePatch& rule(const QString& selectorText);
    ThemeBuilder& rule(const StyleSelector& selector, const std::function<void(StyleRulePatch&)>& fn);
    ThemeBuilder& rule(const QString& selectorText, const std::function<void(StyleRulePatch&)>& fn);
    ThemeBuilder& mergePatch(const ThemePatch& patch);

    // Validates all selectors, token references, and effect schemas; returns nullptr on any error.
    ThemePtr build(const EffectSchemaTable* effectSchemas = nullptr,
                   QVector<StyleValidationError>* errors = nullptr) const;

private:
    QString m_id;
    bool m_isDark = false;
    ThemeTokens m_tokens;
    ThemePatch m_rules;
    QString m_nativeStyleSheet;
};

} // namespace animatedwidgets
