#pragma once

#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/themepresets.h"

namespace animatedwidgets::testsupport {

inline Theme makeLightTheme(const QString& name = QStringLiteral("light")) {
    return Theme::create(name, ThemePresets::light());
}

inline Theme makeDarkTheme(const QString& name = QStringLiteral("dark")) {
    return Theme::create(name, ThemePresets::dark());
}

class ThemeFixture {
public:
    static ThemeFixture light(const QString& name = QStringLiteral("light")) {
        return ThemeFixture(makeLightTheme(name));
    }

    static ThemeFixture dark(const QString& name = QStringLiteral("dark")) {
        return ThemeFixture(makeDarkTheme(name));
    }

    static ThemeFixture from(const Theme& base, const QString& name) {
        return ThemeFixture(Theme::create(name, base));
    }

    WidgetStyleData& rule(const QString& type, const QString& role = {}) {
        const auto key = StyleTargetKey::make(type, role);
        if (!m_rules.contains(key)) {
            const auto snapshot = theme.snapshot();
            const auto* existing = snapshot->findWidgetStyle(key);
            m_rules.insert(key, existing ? *existing : WidgetStyleData(key));
        }
        return m_rules[key];
    }

    template <class Editor>
    ThemeFixture& edit(const QString& type, Editor editor, const QString& role = {}) {
        editor(rule(type, role));
        return *this;
    }

    template <class Editor>
    ThemeFixture& editRole(const QString& type, const QString& role, Editor editor) {
        return edit(type, editor, role);
    }

    ThemeFixture& setNativeStyleSheet(const QString& sheet) {
        theme.setNativeStyleSheet(sheet);
        return *this;
    }

    Theme build(const EffectSchemaTable* schemas = nullptr) const {
        Theme result = theme;
        for (const auto& rule : m_rules)
            result.addWidgetStyle(rule);
        if (!StyleResolverV2::validateSnapshot(*result.snapshot(), {}, schemas).isEmpty())
            return {};
        return result;
    }

    Theme theme;

private:
    explicit ThemeFixture(Theme base)
        : theme(std::move(base))
    {
    }

    QMap<StyleTargetKey, WidgetStyleData> m_rules;
};

} // namespace animatedwidgets::testsupport
