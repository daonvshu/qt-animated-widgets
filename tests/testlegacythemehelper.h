#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/style/themetokens.h"

#include <QString>
#include <QVariant>
#include <QVector>

#include <functional>

namespace animatedwidgets::testsupport {

// Test-only fluent wrapper over Theme + LegacyThemeBridge used by pre-S10 V1 test suites.
class LegacyThemeDraft {
public:
    static EffectSpec effect(const EffectStyleData& style, EffectOperation operation = EffectOperation::Add) {
        EffectSpec result = operation == EffectOperation::Patch
            ? EffectSpec::patch(style.effectId) : EffectSpec::add(style.effectId);
        result.properties = style.properties;
        result.zOrder = style.zOrder;
        return result;
    }

    static LegacyThemeDraft light(const QString& name = QStringLiteral("light")) {
        return LegacyThemeDraft(LegacyThemeBridge::makeLight(name));
    }

    static LegacyThemeDraft dark(const QString& name = QStringLiteral("dark")) {
        return LegacyThemeDraft(LegacyThemeBridge::makeDark(name));
    }

    static LegacyThemeDraft from(const Theme& base, const QString& newName = {}) {
        const QString targetName = newName.isEmpty() ? base.name() : newName;
        return LegacyThemeDraft(Theme::create(targetName, base));
    }

    static LegacyThemeDraft from(const ThemeSnapshotPtr& base, const QString& newName = {}) {
        if (!base || !base->isValid())
            return LegacyThemeDraft(Theme{});
        return from(Theme::fromSnapshot(base), newName);
    }

    LegacyThemeDraft& setId(const QString& id) {
        m_name = id;
        return *this;
    }

    LegacyThemeDraft& setDark(bool dark) {
        m_theme.setColorScheme(dark ? ColorScheme::Dark : ColorScheme::Light);
        return *this;
    }

    ThemeTokens& tokens() {
        return LegacyThemeBridge::editTokens(m_theme);
    }

    const ThemeTokens& tokens() const {
        const ThemeTokens* ptr = LegacyThemeBridge::tokens(m_theme);
        if (ptr)
            return *ptr;
        static const ThemeTokens kFallback = ThemeTokens::light();
        return kFallback;
    }

    LegacyThemeDraft& setTokens(const ThemeTokens& value) {
        LegacyThemeBridge::editTokens(m_theme) = value.detachedCopy();
        return *this;
    }

    LegacyThemeDraft& setCustomToken(const QString& key, const QVariant& value) {
        LegacyThemeBridge::setCustomToken(m_theme, key, value);
        return *this;
    }

    LegacyThemeDraft& setNativeStyleSheet(const QString& qss) {
        m_nativeStyleSheet = qss;
        m_hasNativeStyleSheet = true;
        return *this;
    }

    LegacyThemeDraft& nativeStyleSheet(const QString& qss) {
        return setNativeStyleSheet(qss);
    }

    StyleRulePatch& rule(const StyleSelector& selector) {
        return LegacyThemeBridge::editRule(m_theme, selector);
    }

    StyleRulePatch& rule(const QString& selectorText) {
        return LegacyThemeBridge::editRule(m_theme, selectorText);
    }

    LegacyThemeDraft& rule(const StyleSelector& selector, const std::function<void(StyleRulePatch&)>& fn) {
        LegacyThemeBridge::editRule(m_theme, selector, fn);
        return *this;
    }

    LegacyThemeDraft& rule(const QString& selectorText, const std::function<void(StyleRulePatch&)>& fn) {
        LegacyThemeBridge::editRule(m_theme, selectorText, fn);
        return *this;
    }

    LegacyThemeDraft& mergePatch(const ThemePatch& patch) {
        LegacyThemeBridge::mergePatch(m_theme, patch);
        return *this;
    }

    Theme build(const EffectSchemaTable* effectSchemas = nullptr,
                QVector<StyleValidationError>* errors = nullptr) const {
        QVector<StyleValidationError> validationErrors;
        if (m_name.trimmed().isEmpty()) {
            StyleValidationError err;
            err.field = QStringLiteral("id");
            err.message = QStringLiteral("Theme id must not be empty");
            validationErrors.append(std::move(err));
        }

        Theme result = Theme::create(m_name, m_theme);
        if (result.isValid() && m_hasNativeStyleSheet)
            result.setNativeStyleSheet(m_nativeStyleSheet);

        const ThemeSnapshotPtr snap = result.snapshot();
        const QVector<StyleValidationError> legacyErrors =
            snap ? LegacyThemeBridge::validate(*snap, effectSchemas) : QVector<StyleValidationError>{};
        for (const StyleValidationError& err : legacyErrors)
            validationErrors.append(err);

        if (!validationErrors.isEmpty()) {
            if (errors)
                *errors = std::move(validationErrors);
            return {};
        }

        if (errors)
            errors->clear();
        return result;
    }

    ThemeSnapshotPtr buildSnapshot(const EffectSchemaTable* effectSchemas = nullptr,
                                   QVector<StyleValidationError>* errors = nullptr) const {
        const Theme built = build(effectSchemas, errors);
        return built.isValid() ? built.snapshot() : ThemeSnapshotPtr{};
    }

private:
    explicit LegacyThemeDraft(Theme theme)
        : m_theme(std::move(theme))
        , m_name(m_theme.name())
        , m_nativeStyleSheet(m_theme.nativeStyleSheet())
        , m_hasNativeStyleSheet(m_theme.hasNativeStyleSheet())
    {
    }

    Theme m_theme;
    QString m_name;
    QString m_nativeStyleSheet;
    bool m_hasNativeStyleSheet = false;
};

inline Theme makeLightTheme(const QString& name = QStringLiteral("light")) {
    return LegacyThemeBridge::makeLight(name);
}

inline Theme makeDarkTheme(const QString& name = QStringLiteral("dark")) {
    return LegacyThemeBridge::makeDark(name);
}

inline const ThemeTokens& legacyTokens(const Theme& theme) {
    const ThemeTokens* ptr = LegacyThemeBridge::tokens(theme);
    if (ptr)
        return *ptr;
    static const ThemeTokens kFallback = ThemeTokens::light();
    return kFallback;
}

inline const ThemeTokens& legacyTokens(const ThemeSnapshotPtr& snapshot) {
    const ThemeTokens* ptr = snapshot ? LegacyThemeBridge::tokens(*snapshot) : nullptr;
    if (ptr)
        return *ptr;
    static const ThemeTokens kFallback = ThemeTokens::light();
    return kFallback;
}

inline const ThemePatch& legacyRules(const Theme& theme) {
    const ThemePatch* ptr = LegacyThemeBridge::rules(theme);
    if (ptr)
        return *ptr;
    static const ThemePatch kEmpty;
    return kEmpty;
}

inline const ThemePatch& legacyRules(const ThemeSnapshotPtr& snapshot) {
    const ThemePatch* ptr = snapshot ? LegacyThemeBridge::rules(*snapshot) : nullptr;
    if (ptr)
        return *ptr;
    static const ThemePatch kEmpty;
    return kEmpty;
}

} // namespace animatedwidgets::testsupport
