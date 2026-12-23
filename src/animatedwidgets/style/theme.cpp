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

namespace {

class BuiltInThemeRules {
public:
    static void populateButtons(ThemeBuilder& builder) {
        builder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = TokenId::CornerRadius;
            r.surface().borderWidth = TokenId::BorderWidth;
            r.surface().animationDuration = TokenId::AnimationDuration;
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
        });

        const auto configureBordered = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Surface;
            r.surface().background.hover = TokenId::SurfaceHover;
            r.surface().background.pressed = TokenId::SurfacePressed;
            r.surface().background.disabled = TokenId::Canvas;
            r.surface().border.normal = TokenId::Border;
            r.surface().border.hover = TokenId::BorderHover;
            r.surface().border.disabled = TokenId::Border;
        };
        builder.rule(QStringLiteral("button:bordered"), configureBordered);
        builder.rule(QStringLiteral("button:bordered-icon"), configureBordered);

        const auto configureFilled = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Accent;
            r.surface().background.hover = TokenId::AccentHover;
            r.surface().background.pressed = TokenId::AccentPressed;
            r.surface().background.disabled = TokenId::SurfacePressed;
            r.surface().content.normal = QColor(QStringLiteral("#ffffff"));
            r.surface().content.disabled = TokenId::TextDisabled;
        };
        builder.rule(QStringLiteral("button:filled"), configureFilled);
        builder.rule(QStringLiteral("button:filled-icon"), configureFilled);

        const auto configureOutline = [](StyleRulePatch& r) {
            r.surface().border.normal = TokenId::Accent;
            r.surface().border.hover = TokenId::AccentHover;
            r.surface().border.pressed = TokenId::AccentPressed;
            r.surface().border.disabled = TokenId::Border;
            r.surface().content.normal = TokenId::Accent;
            r.surface().content.hover = TokenId::AccentHover;
            r.surface().content.pressed = TokenId::AccentPressed;
            r.surface().content.disabled = TokenId::TextDisabled;
        };
        builder.rule(QStringLiteral("button:outline"), configureOutline);
        builder.rule(QStringLiteral("button:outline-icon"), configureOutline);

        const auto configureHover = [](StyleRulePatch& r) {
            r.surface().background.hover = TokenId::SurfaceHover;
            r.surface().background.pressed = TokenId::SurfacePressed;
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
        };
        builder.rule(QStringLiteral("button:hover"), configureHover);
        builder.rule(QStringLiteral("button:hover-icon"), configureHover);

        const auto configureFilledPrimary = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Accent;
            r.surface().background.hover = TokenId::AccentHover;
            r.surface().background.pressed = TokenId::AccentPressed;
        };
        builder.rule(QStringLiteral("button:filled.primary"), configureFilledPrimary);
        builder.rule(QStringLiteral("button:filled-icon.primary"), configureFilledPrimary);

        const auto configureFilledDanger = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Error;
            r.surface().background.hover = StylePatchValue<SurfaceFill>::clear();
            r.surface().background.pressed = StylePatchValue<SurfaceFill>::clear();
        };
        builder.rule(QStringLiteral("button:filled.danger"), configureFilledDanger);
        builder.rule(QStringLiteral("button:filled-icon.danger"), configureFilledDanger);

        const auto configureFilledSuccess = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Success;
            r.surface().background.hover = StylePatchValue<SurfaceFill>::clear();
            r.surface().background.pressed = StylePatchValue<SurfaceFill>::clear();
        };
        builder.rule(QStringLiteral("button:filled.success"), configureFilledSuccess);
        builder.rule(QStringLiteral("button:filled-icon.success"), configureFilledSuccess);

        const auto configureOutlineDanger = [](StyleRulePatch& r) {
            r.surface().border.normal = TokenId::Error;
            r.surface().border.hover = StylePatchValue<QColor>::clear();
            r.surface().border.pressed = StylePatchValue<QColor>::clear();
            r.surface().content.normal = TokenId::Error;
            r.surface().content.hover = StylePatchValue<QColor>::clear();
            r.surface().content.pressed = StylePatchValue<QColor>::clear();
        };
        builder.rule(QStringLiteral("button:outline.danger"), configureOutlineDanger);
        builder.rule(QStringLiteral("button:outline-icon.danger"), configureOutlineDanger);
    }

    static void populateStage4Controls(ThemeBuilder& builder) {
        builder.rule(QStringLiteral("shadow"), [](StyleRulePatch& r) {
            r.shadow().color = TokenId::ShadowColor;
            r.shadow().radius = TokenId::ShadowRadius;
            r.shadow().offset = TokenId::ShadowOffset;
        });

        builder.rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Surface;
            r.surface().border.normal = TokenId::Border;
            r.surface().borderWidth = TokenId::BorderWidth;
            r.surface().cornerRadius = TokenId::CornerRadius;
            r.shadow().color = TokenId::ShadowColor;
            r.shadow().radius = TokenId::ShadowRadius;
            r.shadow().offset = TokenId::ShadowOffset;
        });

        builder.rule(QStringLiteral("popup"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::SurfaceRaised;
            r.surface().background.hover = TokenId::SurfaceHover;
            r.surface().background.checked = TokenId::SurfacePressed;
            r.surface().border.normal = TokenId::Border;
            r.surface().borderWidth = TokenId::BorderWidth;
            r.surface().cornerRadius = TokenId::CornerRadius;
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.hover = TokenId::TextPrimary;
            r.surface().content.checked = TokenId::Accent;
            r.surface().content.disabled = TokenId::TextDisabled;
            r.shadow().color = TokenId::ShadowColor;
            r.shadow().radius = TokenId::ShadowRadius;
            r.shadow().offset = TokenId::ShadowOffset;
        });

        const auto configureInputSurface = [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Surface;
            r.surface().background.hover = TokenId::Surface;
            r.surface().background.pressed = TokenId::Surface;
            r.surface().background.checked = TokenId::Surface;
            r.surface().background.disabled = TokenId::Canvas;
            r.surface().border.normal = TokenId::Border;
            r.surface().border.hover = TokenId::BorderHover;
            r.surface().border.pressed = TokenId::FocusRing;
            r.surface().border.checked = TokenId::Error;
            r.surface().border.disabled = TokenId::Border;
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
            r.surface().cornerRadius = TokenId::CornerRadius;
            r.surface().borderWidth = TokenId::BorderWidth;
            r.surface().animationDuration = TokenId::AnimationDuration;
        };
        builder.rule(QStringLiteral("input"), configureInputSurface);
        builder.rule(QStringLiteral("combobox"), configureInputSurface);
    }

    static void populateStage5Controls(ThemeBuilder& builder, bool isDark) {
        builder.rule(QStringLiteral("tag"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::SurfaceHover;
            r.surface().border.normal = TokenId::Border;
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
            r.surface().borderWidth = TokenId::BorderWidth;
            r.surface().cornerRadius = TokenId::CornerRadius;
        });

        builder.rule(QStringLiteral("switch"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Border;
            r.surface().background.checked = TokenId::Accent;
            r.surface().background.disabled = TokenId::SurfacePressed;
            r.surface().animationDuration = TokenId::AnimationDuration;
            r.setExtraValue(QStringLiteral("thumbNormal"), QColor(QStringLiteral("#ffffff")));
            r.setExtraValue(QStringLiteral("thumbChecked"), QColor(QStringLiteral("#ffffff")));
            r.setExtraToken(QStringLiteral("thumbDisabled"), TokenRef::of(TokenId::TextDisabled));
        });

        builder.rule(QStringLiteral("progressbar"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::SurfaceHover;
            r.surface().background.disabled = TokenId::Canvas;
            r.surface().border.normal = QColor(Qt::transparent);
            r.surface().border.disabled = QColor(Qt::transparent);
            r.surface().content.normal = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
            r.surface().animationDuration = TokenId::AnimationDuration;
            r.setExtraToken(QStringLiteral("fillNormal"), TokenRef::of(TokenId::Accent));
            r.setExtraToken(QStringLiteral("fillSuccess"), TokenRef::of(TokenId::Success));
            r.setExtraToken(QStringLiteral("fillWarning"), TokenRef::of(TokenId::Warning));
            r.setExtraToken(QStringLiteral("fillError"), TokenRef::of(TokenId::Error));
            r.setExtraToken(QStringLiteral("fillDisabled"), TokenRef::of(TokenId::Border));
            r.setExtraToken(QStringLiteral("fillBuffer"), TokenRef::of(TokenId::FocusRing));
            r.setExtraValue(QStringLiteral("textInside"), QColor(QStringLiteral("#ffffff")));
        });

        builder.rule(QStringLiteral("slider"), [isDark](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::SurfacePressed;
            r.surface().background.hover = StylePatchValue<SurfaceFill>::clear();
            r.surface().background.disabled = TokenId::SurfaceHover;
            r.surface().border.normal = TokenId::Accent;
            r.surface().border.hover = StylePatchValue<QColor>::clear();
            r.surface().border.pressed = StylePatchValue<QColor>::clear();
            r.surface().border.disabled = TokenId::Border;
            r.surface().content.normal = TokenId::TextSecondary;
            r.surface().content.checked = TokenId::TextPrimary;
            r.surface().content.disabled = TokenId::TextDisabled;
            r.surface().animationDuration = TokenId::AnimationDuration;
            r.setExtraToken(QStringLiteral("trackNormal"), TokenRef::of(TokenId::Accent));
            r.setExtraToken(QStringLiteral("trackDisabled"), TokenRef::of(TokenId::Border));
            r.setExtraToken(QStringLiteral("handleNormal"), TokenRef::of(TokenId::SurfaceRaised));
            r.setExtraToken(QStringLiteral("handleDisabled"), TokenRef::of(TokenId::Canvas));
            r.setExtraToken(QStringLiteral("handleFocusRing"), TokenRef::of(TokenId::FocusRing));
            r.setExtraValue(QStringLiteral("tooltipBackground"),
                            isDark ? QColor(QStringLiteral("#0f172a")) : QColor(QStringLiteral("#1e293b")));
            r.setExtraValue(QStringLiteral("tooltipText"), QColor(QStringLiteral("#ffffff")));
        });

        builder.rule(QStringLiteral("scrollbar"), [isDark](StyleRulePatch& r) {
            r.surface().background.normal = SurfaceFill::solid(
                isDark ? QColor(148, 163, 184, 110) : QColor(100, 116, 139, 96));
            r.surface().background.hover = StylePatchValue<SurfaceFill>::clear();
            r.surface().background.pressed = StylePatchValue<SurfaceFill>::clear();
            r.surface().background.disabled = SurfaceFill::solid(
                isDark ? QColor(100, 116, 139, 90) : QColor(148, 163, 184, 80));
            r.surface().animationDuration = TokenId::AnimationDuration;
        });
    }
};

} // namespace

ThemeBuilder Theme::lightBuilder() {
    ThemeBuilder builder(QStringLiteral("light"), false, ThemeTokens::light());
    BuiltInThemeRules::populateButtons(builder);
    BuiltInThemeRules::populateStage4Controls(builder);
    BuiltInThemeRules::populateStage5Controls(builder, false);
    return builder;
}

ThemeBuilder Theme::darkBuilder() {
    ThemeBuilder builder(QStringLiteral("dark"), true, ThemeTokens::dark());
    BuiltInThemeRules::populateButtons(builder);
    BuiltInThemeRules::populateStage4Controls(builder);
    BuiltInThemeRules::populateStage5Controls(builder, true);
    return builder;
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
