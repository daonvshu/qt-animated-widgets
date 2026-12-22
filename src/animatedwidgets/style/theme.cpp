#include "animatedwidgets/style/theme.h"

#include "animatedwidgets/style/styleresolver.h"

#include <utility>

namespace animatedwidgets {

Theme::Theme(QString id, bool isDark, ThemeTokens tokens, ThemePatch rules, QString nativeStyleSheet)
    : m_id(std::move(id))
    , m_isDark(isDark)
    , m_tokens(std::move(tokens))
    , m_rules(std::move(rules))
    , m_nativeStyleSheet(std::move(nativeStyleSheet))
{
}

QString Theme::id() const {
    return m_id;
}

bool Theme::isDark() const {
    return m_isDark;
}

const ThemeTokens& Theme::tokens() const {
    return m_tokens;
}

const ThemePatch& Theme::rules() const {
    return m_rules;
}

QString Theme::nativeStyleSheet() const {
    return m_nativeStyleSheet;
}

ThemeBuilder Theme::clone(const QString& newId) const {
    return ThemeBuilder(newId.isEmpty() ? m_id : newId, m_isDark, m_tokens.detachedCopy(),
                        m_rules.detachedCopy(), m_nativeStyleSheet);
}

ThemePtr Theme::light() {
    return lightBuilder().build();
}

ThemePtr Theme::dark() {
    return darkBuilder().build();
}

ThemeBuilder Theme::lightBuilder() {
    return ThemeBuilder(QStringLiteral("light"), false, ThemeTokens::light());
}

ThemeBuilder Theme::darkBuilder() {
    return ThemeBuilder(QStringLiteral("dark"), true, ThemeTokens::dark());
}

bool Theme::operator==(const Theme& other) const {
    return m_id == other.m_id && m_isDark == other.m_isDark && m_tokens == other.m_tokens
        && m_rules == other.m_rules && m_nativeStyleSheet == other.m_nativeStyleSheet;
}

bool Theme::operator!=(const Theme& other) const {
    return !(*this == other);
}

ThemeBuilder::ThemeBuilder(QString id, bool isDark, ThemeTokens tokens, ThemePatch rules,
                           QString nativeStyleSheet)
    : m_id(std::move(id))
    , m_isDark(isDark)
    , m_tokens(std::move(tokens))
    , m_rules(std::move(rules))
    , m_nativeStyleSheet(std::move(nativeStyleSheet))
{
}

ThemeBuilder& ThemeBuilder::setId(const QString& id) {
    m_id = id;
    return *this;
}

ThemeBuilder& ThemeBuilder::setDark(bool dark) {
    m_isDark = dark;
    return *this;
}

ThemeTokens& ThemeBuilder::tokens() {
    return m_tokens;
}

const ThemeTokens& ThemeBuilder::tokens() const {
    return m_tokens;
}

ThemeBuilder& ThemeBuilder::setTokens(const ThemeTokens& tokens) {
    m_tokens = tokens;
    return *this;
}

ThemeBuilder& ThemeBuilder::setCustomToken(const QString& key, const QVariant& value) {
    m_tokens.setCustom(key, value);
    return *this;
}

ThemeBuilder& ThemeBuilder::setNativeStyleSheet(const QString& qss) {
    m_nativeStyleSheet = qss;
    return *this;
}

ThemeBuilder& ThemeBuilder::nativeStyleSheet(const QString& qss) {
    return setNativeStyleSheet(qss);
}

StyleRulePatch& ThemeBuilder::rule(const StyleSelector& selector) {
    return m_rules.rule(selector);
}

StyleRulePatch& ThemeBuilder::rule(const QString& selectorText) {
    return m_rules.rule(selectorText);
}

ThemeBuilder& ThemeBuilder::rule(const StyleSelector& selector,
                                 const std::function<void(StyleRulePatch&)>& fn) {
    if (fn)
        fn(m_rules.rule(selector));
    return *this;
}

ThemeBuilder& ThemeBuilder::rule(const QString& selectorText,
                                 const std::function<void(StyleRulePatch&)>& fn) {
    if (fn)
        fn(m_rules.rule(selectorText));
    return *this;
}

ThemeBuilder& ThemeBuilder::mergePatch(const ThemePatch& patch) {
    m_rules.mergeFrom(patch);
    return *this;
}

ThemePtr ThemeBuilder::build(const EffectSchemaTable* effectSchemas,
                             QVector<StyleValidationError>* errors) const {
    QVector<StyleValidationError> validationErrors;
    if (m_id.trimmed().isEmpty()) {
        StyleValidationError err;
        err.field = QStringLiteral("id");
        err.message = QStringLiteral("Theme id must not be empty");
        validationErrors.append(std::move(err));
    }

    const QVector<StyleValidationError> patchErrors =
        StyleResolver::validatePatch(m_rules, &m_tokens, effectSchemas, m_id, false);
    for (const StyleValidationError& err : patchErrors)
        validationErrors.append(err);

    if (!validationErrors.isEmpty()) {
        if (errors)
            *errors = std::move(validationErrors);
        return {};
    }

    if (errors)
        errors->clear();

    // Detach containers at the publication boundary so mutable references held on the builder
    // cannot mutate an already-published immutable Theme snapshot.
    return ThemePtr(new Theme(m_id, m_isDark, m_tokens.detachedCopy(), m_rules.detachedCopy(),
                              m_nativeStyleSheet));
}

} // namespace animatedwidgets
