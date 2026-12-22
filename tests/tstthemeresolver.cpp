#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/effectspec.h"
#include "animatedwidgets/style/glasspatch.h"
#include "animatedwidgets/style/patchvalue.h"
#include "animatedwidgets/style/rendererspec.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/shadowpatch.h"
#include "animatedwidgets/style/styleresolver.h"
#include "animatedwidgets/style/stylerule.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/style/themetokens.h"

#include <QColor>
#include <QPoint>
#include <QtTest>

#include <limits>

using namespace animatedwidgets;

namespace {

class TestThemeFixtures {
public:
    static bool buildEffectSchemas(EffectSchemaTable* table, QString* error = nullptr) {
        if (!table)
            return false;

        EffectSchema sheen;
        sheen.effectId = QStringLiteral("sheen");
        sheen.defaultZOrder = 10;
        sheen.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 110)),
            EffectPropertySchema::real(QStringLiteral("angle"), 22.0, -180.0, 180.0),
            EffectPropertySchema::real(QStringLiteral("width"), 0.35, 0.05, 1.0),
            EffectPropertySchema::integer(QStringLiteral("duration"), 650, 50, 5000),
            EffectPropertySchema::integer(QStringLiteral("interval"), 2400, 0, 60000),
            EffectPropertySchema::enumeration(
                QStringLiteral("trigger"), QStringLiteral("OnHover"),
                {QStringLiteral("Manual"), QStringLiteral("OnHover"), QStringLiteral("Loop")},
                {0, 1, 2}),
        };
        if (!table->registerSchema(sheen, error))
            return false;

        EffectSchema spotlight;
        spotlight.effectId = QStringLiteral("spotlight");
        spotlight.defaultZOrder = 10;
        spotlight.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 56)),
            EffectPropertySchema::real(QStringLiteral("radius"), 120.0, 10.0, 600.0),
            EffectPropertySchema::boolean(QStringLiteral("borderHighlight"), false),
            EffectPropertySchema::color(QStringLiteral("borderColor"), QColor(255, 255, 255, 120)),
            EffectPropertySchema::integer(QStringLiteral("fadeDuration"), 240, 0, 3000),
        };
        if (!table->registerSchema(spotlight, error))
            return false;

        EffectSchema dropShadow;
        dropShadow.effectId = QStringLiteral("animatedwidgets.dropshadow");
        dropShadow.defaultZOrder = -10;
        dropShadow.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(0, 0, 0, 48)),
            EffectPropertySchema::real(QStringLiteral("blurRadius"), 12.0, 0.0, 128.0),
        };
        if (!table->registerSchema(dropShadow, error))
            return false;

        return true;
    }

    static ResolvedStyle buttonDefaults() {
        ResolvedStyle defaults;
        defaults.surface.background.normal = SurfaceFill::solid(QColor(QStringLiteral("#ffffff")));
        defaults.surface.background.hover = SurfaceFill::none();
        defaults.surface.background.pressed = SurfaceFill::none();
        defaults.surface.background.checked = SurfaceFill::none();
        defaults.surface.background.disabled = SurfaceFill::none();
        defaults.surface.border.normal = QColor(QStringLiteral("#cbd5e1"));
        defaults.surface.content.normal = QColor(QStringLiteral("#0f172a"));
        defaults.surface.cornerRadius = 6;
        defaults.surface.borderWidth = 1.0;
        defaults.surface.animationDuration = 300;
        defaults.shadow.visible = false;
        defaults.shadow.radius = 14;
        defaults.glass.enabled = false;
        defaults.glass.blurRadius = 6.0;
        return defaults;
    }

    static QString formatErrors(const QVector<StyleValidationError>& errors) {
        QStringList lines;
        for (const StyleValidationError& err : errors)
            lines.append(QStringLiteral("[%1 %2 %3] %4").arg(err.themeId, err.selector, err.field, err.message));
        return lines.join(QStringLiteral("; "));
    }
};

} // namespace

class TstThemeResolver : public QObject {
    Q_OBJECT

private slots:
    void noThemeFixedAndSameValueOverride();
    void snapshotIsolationAcrossBuilderMutations();
    void cloneAndModifyBuiltInAndCustomTokens();
    void validationMissingKeyTypeMismatchColorToFillAndBaseSwitch();
    void fixedAndTokenFieldConstraintsAndNarrowing();
    void threeStateCornerRadiusAndFiveStateHoverMatrix();
    void selectorCascadeRolesAndNestedScopes();
    void effectSchemaRegistrationAndMissingSchemaGate();
    void effectDefaultsOperationsAndOrdering();
    void patchSelfMergeAndOrderPreservation();
    void configComparisonAndChangeCategories();
    void pathIndependenceClosedLoop();
};

void TstThemeResolver::noThemeFixedAndSameValueOverride() {
    const ResolvedStyle defaults = TestThemeFixtures::buttonDefaults();

    StyleResolveInput noThemeInput;
    noThemeInput.target = StyleSelector::make(QStringLiteral("card"));
    noThemeInput.defaults = defaults;

    const StyleResolveResult noThemeResult = StyleResolver::resolve(noThemeInput);
    QVERIFY2(noThemeResult.ok, qPrintable(TestThemeFixtures::formatErrors(noThemeResult.errors)));
    QVERIFY(noThemeResult.effectiveThemeId.isEmpty());
    QCOMPARE(noThemeResult.style, defaults);
    QVERIFY(StyleDiff::compute(noThemeResult.style, noThemeResult.style).isEmpty());

    ThemePtr themeA = Theme::lightBuilder()
        .setId(QStringLiteral("theme-a"))
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.shadow().radius = 14;
            r.surface().cornerRadius = 8;
        })
        .build();
    ThemePtr themeB = Theme::darkBuilder()
        .setId(QStringLiteral("theme-b"))
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.shadow().radius = 22;
            r.surface().cornerRadius = 16;
        })
        .build();
    QVERIFY(themeA);
    QVERIFY(themeB);

    StyleResolveInput followInput;
    followInput.target = StyleSelector::make(QStringLiteral("card"));
    followInput.defaults = defaults;
    followInput.globalTheme = themeA;
    const StyleResolveResult resA = StyleResolver::resolve(followInput);
    QVERIFY2(resA.ok, qPrintable(TestThemeFixtures::formatErrors(resA.errors)));
    QCOMPARE(resA.style.shadow.radius, 14);
    QCOMPARE(resA.style.surface.cornerRadius, 8);

    followInput.globalTheme = themeB;
    const StyleResolveResult resB = StyleResolver::resolve(followInput);
    QVERIFY2(resB.ok, qPrintable(TestThemeFixtures::formatErrors(resB.errors)));
    QCOMPARE(resB.style.shadow.radius, 22);
    QCOMPARE(resB.style.surface.cornerRadius, 16);

    StyleResolveInput pinnedInput = followInput;
    pinnedInput.globalTheme = themeA;
    pinnedInput.explicitOverrides.shadow().radius = 14;
    const StyleResolveResult pinnedA = StyleResolver::resolve(pinnedInput);
    QVERIFY2(pinnedA.ok, qPrintable(TestThemeFixtures::formatErrors(pinnedA.errors)));
    QVERIFY(StyleDiff::compute(resA.style, pinnedA.style).isEmpty());

    pinnedInput.globalTheme = themeB;
    const StyleResolveResult pinnedB = StyleResolver::resolve(pinnedInput);
    QVERIFY2(pinnedB.ok, qPrintable(TestThemeFixtures::formatErrors(pinnedB.errors)));
    QCOMPARE(pinnedB.style.shadow.radius, 14);
    QCOMPARE(pinnedB.style.surface.cornerRadius, 16);

    pinnedInput.explicitOverrides.shadow().radius = StylePatchValue<int>::inherit();
    const StyleResolveResult unlockedB = StyleResolver::resolve(pinnedInput);
    QVERIFY2(unlockedB.ok, qPrintable(TestThemeFixtures::formatErrors(unlockedB.errors)));
    QCOMPARE(unlockedB.style.shadow.radius, 22);
}

void TstThemeResolver::snapshotIsolationAcrossBuilderMutations() {
    auto builder = Theme::lightBuilder();
    builder.setId(QStringLiteral("snap-v1"));
    QVariant& customRef = builder.tokens().customTokens[QStringLiteral("brandBorder")];
    customRef = QColor(QStringLiteral("#0ea5e9"));

    StyleRulePatch& ruleRef = builder.rule(QStringLiteral("button"));
    ruleRef.surface().cornerRadius = 8;
    ruleRef.surface().border.normal = TokenRef::custom(QStringLiteral("brandBorder"));

    const ThemePtr first = builder.build();
    QVERIFY(first);

    // Mutate previously captured mutable references after publishing first snapshot.
    ruleRef.surface().cornerRadius = 24;
    customRef = QColor(QStringLiteral("#ef4444"));
    const ThemePtr second = builder.build();
    QVERIFY(second);

    // Also mutate the old rule reference to an invalid token after both snapshots are built.
    ruleRef.surface().border.normal = TokenRef::custom(QStringLiteral("missingAfterBuild"));
    QVector<StyleValidationError> thirdErrors;
    QVERIFY(!builder.build(nullptr, &thirdErrors));
    QCOMPARE(thirdErrors.size(), 1);

    const StyleRulePatch* firstRule = first->rules().findRule(QStringLiteral("button"));
    QVERIFY(firstRule);
    QCOMPARE(firstRule->surface().cornerRadius.value().value(), 8);

    StyleResolveInput input;
    input.target = StyleSelector::make(QStringLiteral("button"));
    input.defaults = TestThemeFixtures::buttonDefaults();

    input.globalTheme = first;
    const StyleResolveResult firstRes = StyleResolver::resolve(input);
    QVERIFY2(firstRes.ok, qPrintable(TestThemeFixtures::formatErrors(firstRes.errors)));
    QCOMPARE(firstRes.style.surface.cornerRadius, 8);
    QCOMPARE(firstRes.style.surface.border.normal, QColor(QStringLiteral("#0ea5e9")));

    input.globalTheme = second;
    const StyleResolveResult secondRes = StyleResolver::resolve(input);
    QVERIFY2(secondRes.ok, qPrintable(TestThemeFixtures::formatErrors(secondRes.errors)));
    QCOMPARE(secondRes.style.surface.cornerRadius, 24);
    QCOMPARE(secondRes.style.surface.border.normal, QColor(QStringLiteral("#ef4444")));

    // Clone isolation: mutating a cloned builder must not alter the source snapshot.
    ThemeBuilder cloned = first->clone(QStringLiteral("snap-clone"));
    cloned.rule(QStringLiteral("button")).surface().cornerRadius = 18;
    cloned.tokens().customTokens[QStringLiteral("brandBorder")] = QColor(QStringLiteral("#22c55e"));
    const ThemePtr clonedTheme = cloned.build();
    QVERIFY(clonedTheme);

    input.globalTheme = first;
    const StyleResolveResult firstAgain = StyleResolver::resolve(input);
    QVERIFY2(firstAgain.ok, qPrintable(TestThemeFixtures::formatErrors(firstAgain.errors)));
    QCOMPARE(firstAgain.style, firstRes.style);

    // Nested implicit sharing isolation: RendererSpec::properties, customTokens maps/lists, and extras.
    RendererSpec renderer = RendererSpec::registered(QStringLiteral("badge"));
    QVariant& rendererRadiusRef = renderer.properties[QStringLiteral("radius")];
    rendererRadiusRef = 8;

    QVariantMap nestedTokenMap;
    QVariant& strengthRef = nestedTokenMap[QStringLiteral("strength")];
    strengthRef = 0.5;

    QVariantList nestedList;
    nestedList.append(QStringLiteral("initial"));
    QVariant& listItemRef = nestedList[0];

    QVariantMap nestedExtra;
    QVariant& extraFlagRef = nestedExtra[QStringLiteral("compact")];
    extraFlagRef = false;

    ThemeBuilder nestedBuilder = Theme::lightBuilder();
    nestedBuilder.setId(QStringLiteral("nested-snap"));
    nestedBuilder.setCustomToken(QStringLiteral("glassPreset"), nestedTokenMap);
    nestedBuilder.setCustomToken(QStringLiteral("tags"), nestedList);
    nestedBuilder.rule(QStringLiteral("button"))
        .setRenderer(renderer)
        .setExtraToken(QStringLiteral("preset"), TokenRef::custom(QStringLiteral("glassPreset")))
        .setExtraToken(QStringLiteral("tags"), TokenRef::custom(QStringLiteral("tags")))
        .setExtraValue(QStringLiteral("meta"), nestedExtra);

    const ThemePtr nestedTheme = nestedBuilder.build();
    QVERIFY(nestedTheme);

    // Mutate all captured nested container references after publication.
    rendererRadiusRef = 24;
    strengthRef = 0.9;
    listItemRef = QStringLiteral("mutated");
    extraFlagRef = true;

    input.globalTheme = nestedTheme;
    const StyleResolveResult nestedRes = StyleResolver::resolve(input);
    QVERIFY2(nestedRes.ok, qPrintable(TestThemeFixtures::formatErrors(nestedRes.errors)));
    QCOMPARE(nestedRes.style.renderer.properties.value(QStringLiteral("radius")).toInt(), 8);
    QCOMPARE(nestedRes.style.extras.value(QStringLiteral("preset")).toMap().value(QStringLiteral("strength")).toDouble(),
             0.5);
    QCOMPARE(nestedRes.style.extras.value(QStringLiteral("tags")).toList().first().toString(),
             QStringLiteral("initial"));
    QCOMPARE(nestedRes.style.extras.value(QStringLiteral("meta")).toMap().value(QStringLiteral("compact")).toBool(),
             false);
}

void TstThemeResolver::cloneAndModifyBuiltInAndCustomTokens() {
    ThemeBuilder baseBuilder = Theme::lightBuilder();
    baseBuilder.setId(QStringLiteral("brand-v1"));
    baseBuilder.tokens().accent = QColor(QStringLiteral("#3478f6"));
    baseBuilder.setCustomToken(QStringLiteral("brandHighlight"), QColor(QStringLiteral("#38bdf8")));
    baseBuilder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.surface().background.normal = TokenId::Accent;
        r.surface().border.normal = TokenRef::custom(QStringLiteral("brandHighlight"));
        r.surface().cornerRadius = 9;
    });

    ThemePtr v1 = baseBuilder.build();
    QVERIFY(v1);

    ThemeBuilder cloned = v1->clone(QStringLiteral("brand-v2"));
    cloned.tokens().accent = QColor(QStringLiteral("#ec4899"));
    cloned.setCustomToken(QStringLiteral("brandHighlight"), QColor(QStringLiteral("#f59e0b")));
    ThemePtr v2 = cloned.build();
    QVERIFY(v2);

    StyleResolveInput input;
    input.target = StyleSelector::make(QStringLiteral("button"));
    input.defaults = TestThemeFixtures::buttonDefaults();

    input.globalTheme = v1;
    const StyleResolveResult r1 = StyleResolver::resolve(input);
    QVERIFY2(r1.ok, qPrintable(TestThemeFixtures::formatErrors(r1.errors)));
    QCOMPARE(r1.style.surface.background.normal, SurfaceFill::solid(QColor(QStringLiteral("#3478f6"))));
    QCOMPARE(r1.style.surface.border.normal, QColor(QStringLiteral("#38bdf8")));
    QCOMPARE(r1.style.surface.cornerRadius, 9);

    input.globalTheme = v2;
    const StyleResolveResult r2 = StyleResolver::resolve(input);
    QVERIFY2(r2.ok, qPrintable(TestThemeFixtures::formatErrors(r2.errors)));
    QCOMPARE(r2.style.surface.background.normal, SurfaceFill::solid(QColor(QStringLiteral("#ec4899"))));
    QCOMPARE(r2.style.surface.border.normal, QColor(QStringLiteral("#f59e0b")));
    QCOMPARE(r2.style.surface.cornerRadius, 9);

    input.globalTheme = v1;
    const StyleResolveResult r1Again = StyleResolver::resolve(input);
    QVERIFY2(r1Again.ok, qPrintable(TestThemeFixtures::formatErrors(r1Again.errors)));
    QCOMPARE(r1Again.style, r1.style);
}

void TstThemeResolver::validationMissingKeyTypeMismatchColorToFillAndBaseSwitch() {
    QVector<StyleValidationError> errors;
    ThemePtr missingKeyTheme = Theme::lightBuilder()
        .setId(QStringLiteral("bad-missing"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().border.normal = TokenRef::custom(QStringLiteral("nonexistentKey"));
        })
        .build(nullptr, &errors);
    QVERIFY(!missingKeyTheme);
    QCOMPARE(errors.size(), 1);
    QCOMPARE(errors.first().themeId, QStringLiteral("bad-missing"));
    QCOMPARE(errors.first().selector, QStringLiteral("button:filled.primary"));
    QCOMPARE(errors.first().field, QStringLiteral("surface.border.normal"));
    QCOMPARE(errors.first().tokenKey, QStringLiteral("nonexistentKey"));

    errors.clear();
    ThemePtr badTypeTheme = Theme::lightBuilder()
        .setId(QStringLiteral("bad-type"))
        .setCustomToken(QStringLiteral("labelText"), QStringLiteral("not-a-color"))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = TokenRef::custom(QStringLiteral("labelText"));
            r.surface().background.normal = TokenRef::custom(QStringLiteral("labelText"));
        })
        .build(nullptr, &errors);
    QVERIFY(!badTypeTheme);
    QCOMPARE(errors.size(), 2);
    QCOMPARE(errors.at(0).selector, QStringLiteral("button"));
    QCOMPARE(errors.at(0).tokenKey, QStringLiteral("labelText"));
    QCOMPARE(errors.at(1).tokenKey, QStringLiteral("labelText"));

    // Invalid selector rejected in build(), validatePatch(), and resolve().
    errors.clear();
    ThemePtr badSelectorTheme = Theme::lightBuilder()
        .setId(QStringLiteral("bad-selector"))
        .rule(QStringLiteral("button.primary:filled"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 8;
        })
        .build(nullptr, &errors);
    QVERIFY(!badSelectorTheme);
    QCOMPARE(errors.size(), 1);
    QCOMPARE(errors.first().selector, QStringLiteral("button.primary:filled"));
    QCOMPARE(errors.first().field, QStringLiteral("selector"));

    ThemePatch badSelectorPatch;
    badSelectorPatch.rule(QStringLiteral("button::filled")).surface().cornerRadius = 8;
    const QVector<StyleValidationError> patchSelectorErrors =
        StyleResolver::validatePatch(badSelectorPatch, nullptr, nullptr, QStringLiteral("light"));
    QCOMPARE(patchSelectorErrors.size(), 1);
    QCOMPARE(patchSelectorErrors.first().selector, QStringLiteral("button::filled"));

    ThemePtr darkTheme = Theme::darkBuilder()
        .setId(QStringLiteral("dark"))
        .setCustomToken(QStringLiteral("brandAccent"), QColor(QStringLiteral("#7c3aed")))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().background.normal = TokenId::Accent;
        })
        .build(nullptr, &errors);
    QVERIFY2(darkTheme != nullptr, qPrintable(TestThemeFixtures::formatErrors(errors)));
    QVERIFY(errors.isEmpty());

    ThemePtr lightTheme = Theme::lightBuilder()
        .setId(QStringLiteral("light"))
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 12;
        })
        .build();
    QVERIFY(lightTheme);

    ThemePatch badActiveEdit;
    badActiveEdit.rule(QStringLiteral("button")).surface().background.normal =
        TokenRef::custom(QStringLiteral("brandAccent"));
    const QVector<StyleValidationError> lightCheck = StyleResolver::validatePatch(
        badActiveEdit, &lightTheme->tokens(), nullptr, lightTheme->id());
    QCOMPARE(lightCheck.size(), 1);
    QCOMPARE(lightCheck.first().tokenKey, QStringLiteral("brandAccent"));

    const QVector<StyleValidationError> structuralCheck = StyleResolver::validatePatch(
        badActiveEdit, nullptr, nullptr, QStringLiteral("dark"));
    QVERIFY(structuralCheck.isEmpty());

    ScopeLayer pageScope;
    pageScope.fixedPatch.rule(QStringLiteral("button")).surface().background.normal =
        TokenRef::custom(QStringLiteral("brandAccent"));

    StyleResolveInput btnInput;
    btnInput.target = StyleSelector::make(QStringLiteral("button"));
    btnInput.defaults = TestThemeFixtures::buttonDefaults();
    btnInput.scopes = {pageScope};
    btnInput.globalTheme = darkTheme;

    const StyleResolveResult darkOk = StyleResolver::resolve(btnInput);
    QVERIFY2(darkOk.ok, qPrintable(TestThemeFixtures::formatErrors(darkOk.errors)));
    QCOMPARE(darkOk.style.surface.background.normal, SurfaceFill::solid(QColor(QStringLiteral("#7c3aed"))));

    btnInput.globalTheme = lightTheme;
    const StyleResolveResult lightFail = StyleResolver::resolve(btnInput);
    QVERIFY(!lightFail.ok);
    QCOMPARE(lightFail.effectiveThemeId, QStringLiteral("light"));
    QCOMPARE(lightFail.errors.size(), 1);
    QCOMPARE(lightFail.errors.first().themeId, QStringLiteral("light"));
    QCOMPARE(lightFail.errors.first().selector, QStringLiteral("button"));
    QCOMPARE(lightFail.errors.first().field, QStringLiteral("surface.background.normal"));
    QCOMPARE(lightFail.errors.first().tokenKey, QStringLiteral("brandAccent"));
    QCOMPARE(lightFail.style, ResolvedStyle{});

    StyleResolveInput cardInput = btnInput;
    cardInput.target = StyleSelector::make(QStringLiteral("card"));
    const StyleResolveResult cardLightOk = StyleResolver::resolve(cardInput);
    QVERIFY2(cardLightOk.ok, qPrintable(TestThemeFixtures::formatErrors(cardLightOk.errors)));
    QCOMPARE(cardLightOk.style.surface.cornerRadius, 12);

    btnInput.globalTheme = darkTheme;
    const StyleResolveResult recovered = StyleResolver::resolve(btnInput);
    QVERIFY2(recovered.ok, qPrintable(TestThemeFixtures::formatErrors(recovered.errors)));
    QCOMPARE(recovered.style, darkOk.style);
}

void TstThemeResolver::fixedAndTokenFieldConstraintsAndNarrowing() {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    // Fixed invalid values rejected at build time (same constraints as tokens).
    QVector<StyleValidationError> errors;
    ThemePtr badFixedTheme = Theme::lightBuilder()
        .setId(QStringLiteral("bad-fixed"))
        .rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
            r.surface().cornerRadius = -2;
            r.surface().borderWidth = nanVal;
            r.surface().animationDuration = -50;
            r.glass().blurRadius = infVal;
            r.glass().downsampleRatio = 0.0;
            r.glass().saturation = -0.1;
            r.glass().brightness = -1.0;
            r.glass().hueDegrees = nanVal;
            r.shadow().radius = -4;
        })
        .build(nullptr, &errors);
    QVERIFY(!badFixedTheme);
    QCOMPARE(errors.size(), 9);

    // Fixed invalid value in explicit override also rejected at resolve time.
    StyleResolveInput explicitBadInput;
    explicitBadInput.target = StyleSelector::make(QStringLiteral("button"));
    explicitBadInput.defaults = TestThemeFixtures::buttonDefaults();
    explicitBadInput.explicitOverrides.surface().borderWidth = nanVal;
    const StyleResolveResult explicitBadRes = StyleResolver::resolve(explicitBadInput);
    QVERIFY(!explicitBadRes.ok);
    QCOMPARE(explicitBadRes.errors.size(), 1);
    QCOMPARE(explicitBadRes.errors.first().field, QStringLiteral("surface.borderWidth"));

    // 64-bit / unsigned integer narrowing checks on Token conversion (S1-05).
    const qint64 overIntMax = qint64(std::numeric_limits<int>::max()) + 1;
    const qint64 underIntMin = qint64(std::numeric_limits<int>::min()) - 1;
    const quint64 truncatesTo100 = quint64(4294967396ULL); // Low 32 bits == 100.
    const quint64 maxU64 = std::numeric_limits<quint64>::max();

    errors.clear();
    ThemePtr badNarrowTokens = Theme::lightBuilder()
        .setId(QStringLiteral("bad-narrow"))
        .setCustomToken(QStringLiteral("over"), QVariant::fromValue(overIntMax))
        .setCustomToken(QStringLiteral("under"), QVariant::fromValue(underIntMin))
        .setCustomToken(QStringLiteral("trunc"), QVariant::fromValue(truncatesTo100))
        .setCustomToken(QStringLiteral("umax"), QVariant::fromValue(maxU64))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = TokenRef::custom(QStringLiteral("over"));
            r.surface().animationDuration = TokenRef::custom(QStringLiteral("trunc"));
            r.shadow().radius = TokenRef::custom(QStringLiteral("umax"));
        })
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = TokenRef::custom(QStringLiteral("under"));
        })
        .build(nullptr, &errors);
    QVERIFY(!badNarrowTokens);
    QCOMPARE(errors.size(), 4);

    // GlassConstraints upper/lower bounds enforced identically for fixed values and tokens.
    errors.clear();
    ThemePtr badGlassFixed = Theme::lightBuilder()
        .setId(QStringLiteral("bad-glass-fixed"))
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.glass().blurRadius = 100.0;
            r.glass().downsampleRatio = 0.1;
            r.glass().saturation = 3.1;
            r.glass().brightness = 5.0;
            r.glass().hueDegrees = 361.0;
        })
        .build(nullptr, &errors);
    QVERIFY(!badGlassFixed);
    QCOMPARE(errors.size(), 5);

    errors.clear();
    ThemePtr badGlassTokens = Theme::lightBuilder()
        .setId(QStringLiteral("bad-glass-tokens"))
        .setCustomToken(QStringLiteral("blurTooHigh"), 48.1)
        .setCustomToken(QStringLiteral("dsTooLow"), 0.124)
        .setCustomToken(QStringLiteral("satTooHigh"), 3.5)
        .setCustomToken(QStringLiteral("briTooHigh"), 4.0)
        .setCustomToken(QStringLiteral("hueTooLow"), -361.0)
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.glass().blurRadius = TokenRef::custom(QStringLiteral("blurTooHigh"));
            r.glass().downsampleRatio = TokenRef::custom(QStringLiteral("dsTooLow"));
            r.glass().saturation = TokenRef::custom(QStringLiteral("satTooHigh"));
            r.glass().brightness = TokenRef::custom(QStringLiteral("briTooHigh"));
            r.glass().hueDegrees = TokenRef::custom(QStringLiteral("hueTooLow"));
        })
        .build(nullptr, &errors);
    QVERIFY(!badGlassTokens);
    QCOMPARE(errors.size(), 5);

    // Valid int boundary values, GlassConstraints exact bounds, and fallback sentinels pass.
    errors.clear();
    ThemePtr boundaryTheme = Theme::lightBuilder()
        .setId(QStringLiteral("boundary-ok"))
        .setCustomToken(QStringLiteral("maxRadius"), QVariant::fromValue(qint64(std::numeric_limits<int>::max())))
        .setCustomToken(QStringLiteral("zeroDur"), QVariant::fromValue(quint64(0)))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = TokenRef::custom(QStringLiteral("maxRadius"));
            r.surface().animationDuration = TokenRef::custom(QStringLiteral("zeroDur"));
            r.surface().border.hover = QColor(); // Invalid QColor fallback sentinel preserved.
            r.surface().background.hover = SurfaceFill::none();
            r.surface().background.pressed = SurfaceFill::solid(Qt::transparent);
            r.glass().blurRadius = GlassConstraints::maxBlurRadius;
            r.glass().downsampleRatio = GlassConstraints::minDownsampleRatio;
            r.glass().saturation = GlassConstraints::maxSaturation;
            r.glass().brightness = GlassConstraints::maxBrightness;
            r.glass().hueDegrees = GlassConstraints::minHueDegrees;
        })
        .build(nullptr, &errors);
    QVERIFY2(boundaryTheme != nullptr, qPrintable(TestThemeFixtures::formatErrors(errors)));

    StyleResolveInput okInput;
    okInput.target = StyleSelector::make(QStringLiteral("button"));
    okInput.defaults = TestThemeFixtures::buttonDefaults();
    okInput.globalTheme = boundaryTheme;
    const StyleResolveResult okRes = StyleResolver::resolve(okInput);
    QVERIFY2(okRes.ok, qPrintable(TestThemeFixtures::formatErrors(okRes.errors)));
    QCOMPARE(okRes.style.surface.cornerRadius, std::numeric_limits<int>::max());
    QCOMPARE(okRes.style.surface.animationDuration, 0);
    QCOMPARE(okRes.style.glass.blurRadius, GlassConstraints::maxBlurRadius);
    QCOMPARE(okRes.style.glass.downsampleRatio, GlassConstraints::minDownsampleRatio);
    QCOMPARE(okRes.style.glass.saturation, GlassConstraints::maxSaturation);
    QCOMPARE(okRes.style.glass.brightness, GlassConstraints::maxBrightness);
    QCOMPARE(okRes.style.glass.hueDegrees, GlassConstraints::minHueDegrees);
    QVERIFY(!okRes.style.surface.border.hover.isValid());
    QVERIFY(StyleDiff::compute(okRes.style, okRes.style).isEmpty());
}

void TstThemeResolver::threeStateCornerRadiusAndFiveStateHoverMatrix() {
    const ResolvedStyle defaults = TestThemeFixtures::buttonDefaults();
    QCOMPARE(defaults.surface.cornerRadius, 6);
    QVERIFY(defaults.surface.background.hover.isEmpty());

    const QColor themeHoverColor(QStringLiteral("#eef2ff"));
    ThemePtr theme = Theme::lightBuilder()
        .rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
            r.surface().cornerRadius = 12;
            r.surface().background.hover = SurfaceFill::solid(themeHoverColor);
            r.surface().background.normal = SurfaceFill::solid(QColor(QStringLiteral("#ffffff")));
            r.surface().background.pressed = SurfaceFill::solid(QColor(QStringLiteral("#cbd5e1")));
            r.surface().background.checked = SurfaceFill::solid(QColor(QStringLiteral("#dbeafe")));
            r.surface().background.disabled = SurfaceFill::solid(QColor(QStringLiteral("#f1f5f9")));
        })
        .build();
    QVERIFY(theme);

    auto resolveRadius = [&](StylePatchValue<int> scopeRadius, StylePatchValue<int> explicitRadius) {
        StyleResolveInput input;
        input.target = StyleSelector::make(QStringLiteral("button"));
        input.defaults = defaults;
        input.globalTheme = theme;
        ScopeLayer scope;
        scope.fixedPatch.rule(QStringLiteral("button")).surface().cornerRadius = scopeRadius;
        input.scopes = {scope};
        input.explicitOverrides.surface().cornerRadius = explicitRadius;
        return StyleResolver::resolve(input);
    };

    const struct RadiusCase {
        StylePatchValue<int> scope;
        StylePatchValue<int> explicitVal;
        int expected;
    } radiusCases[] = {
        {StylePatchValue<int>::inherit(), StylePatchValue<int>::inherit(), 12},
        {StylePatchValue<int>::inherit(), StylePatchValue<int>::set(10), 10},
        {StylePatchValue<int>::set(0), StylePatchValue<int>::inherit(), 0},
        {StylePatchValue<int>::set(0), StylePatchValue<int>::set(10), 10},
        {StylePatchValue<int>::clear(), StylePatchValue<int>::inherit(), 6},
        {StylePatchValue<int>::clear(), StylePatchValue<int>::set(8), 8},
        {StylePatchValue<int>::clear(), StylePatchValue<int>::inherit(), 6},
    };
    for (const RadiusCase& c : radiusCases) {
        const StyleResolveResult r = resolveRadius(c.scope, c.explicitVal);
        QVERIFY2(r.ok, qPrintable(TestThemeFixtures::formatErrors(r.errors)));
        QCOMPARE(r.style.surface.cornerRadius, c.expected);
    }

    auto resolveHover = [&](StylePatchValue<SurfaceFill> scopeHover) {
        StyleResolveInput input;
        input.target = StyleSelector::make(QStringLiteral("button"));
        input.defaults = defaults;
        input.globalTheme = theme;
        ScopeLayer scope;
        scope.fixedPatch.rule(QStringLiteral("button")).surface().background.hover = scopeHover;
        input.scopes = {scope};
        return StyleResolver::resolve(input);
    };

    const StyleResolveResult hInherit = resolveHover(StylePatchValue<SurfaceFill>::inherit());
    QVERIFY2(hInherit.ok, qPrintable(TestThemeFixtures::formatErrors(hInherit.errors)));
    QCOMPARE(hInherit.style.surface.background.hover, SurfaceFill::solid(themeHoverColor));

    const StyleResolveResult hClear = resolveHover(StylePatchValue<SurfaceFill>::clear());
    QVERIFY2(hClear.ok, qPrintable(TestThemeFixtures::formatErrors(hClear.errors)));
    QVERIFY(hClear.style.surface.background.hover.isEmpty());
    QCOMPARE(hClear.style.surface.background.hover, SurfaceFill::none());

    const StyleResolveResult hSetNone = resolveHover(StylePatchValue<SurfaceFill>::set(SurfaceFill::none()));
    QVERIFY2(hSetNone.ok, qPrintable(TestThemeFixtures::formatErrors(hSetNone.errors)));
    QVERIFY(hSetNone.style.surface.background.hover.isEmpty());

    const StyleResolveResult hSetTransparent =
        resolveHover(StylePatchValue<SurfaceFill>::set(SurfaceFill::solid(Qt::transparent)));
    QVERIFY2(hSetTransparent.ok, qPrintable(TestThemeFixtures::formatErrors(hSetTransparent.errors)));
    QCOMPARE(hSetTransparent.style.surface.background.hover.type(), SurfaceFill::Type::Solid);
    QCOMPARE(hSetTransparent.style.surface.background.hover.solidColor(), QColor(Qt::transparent));
    QVERIFY(!ResolvedSurface::fillsEqual(hSetTransparent.style.surface.background.hover, SurfaceFill::none()));

    StyleResolveInput singleSlotInput;
    singleSlotInput.target = StyleSelector::make(QStringLiteral("button"));
    singleSlotInput.defaults = defaults;
    singleSlotInput.globalTheme = theme;
    singleSlotInput.explicitOverrides.surface().background.pressed =
        SurfaceFill::solid(QColor(QStringLiteral("#991b1b")));
    const StyleResolveResult singleSlotRes = StyleResolver::resolve(singleSlotInput);
    QVERIFY2(singleSlotRes.ok, qPrintable(TestThemeFixtures::formatErrors(singleSlotRes.errors)));
    QCOMPARE(singleSlotRes.style.surface.background.normal, hInherit.style.surface.background.normal);
    QCOMPARE(singleSlotRes.style.surface.background.hover, hInherit.style.surface.background.hover);
    QCOMPARE(singleSlotRes.style.surface.background.pressed, SurfaceFill::solid(QColor(QStringLiteral("#991b1b"))));
    QCOMPARE(singleSlotRes.style.surface.background.checked, hInherit.style.surface.background.checked);
    QCOMPARE(singleSlotRes.style.surface.background.disabled, hInherit.style.surface.background.disabled);
}

void TstThemeResolver::selectorCascadeRolesAndNestedScopes() {
    bool ok = false;
    QVERIFY(!StyleSelector::parse(QString(), &ok).isValid() && !ok);
    QVERIFY(!StyleSelector::parse(QStringLiteral("button.primary:filled"), &ok).isValid() && !ok);
    QVERIFY(!StyleSelector::parse(QStringLiteral("button::filled"), &ok).isValid() && !ok);
    QVERIFY(!StyleSelector::parse(QStringLiteral("button."), &ok).isValid() && !ok);

    const StyleSelector full = StyleSelector::parse(QStringLiteral("button:filled.primary"), &ok);
    QVERIFY(ok && full.isValid());
    QCOMPARE(full.family, QStringLiteral("button"));
    QCOMPARE(full.variant, QStringLiteral("filled"));
    QCOMPARE(full.role, QStringLiteral("primary"));
    QCOMPARE(full.toString(), QStringLiteral("button:filled.primary"));
    QCOMPARE(full.specificity(), 3);

    ThemePtr globalDark = Theme::darkBuilder()
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 4;
            r.surface().borderWidth = 1.0;
            r.setRenderer(RendererSpec::registered(QStringLiteral("dark-btn")));
        })
        .rule(QStringLiteral("button:filled"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 12;
        })
        .rule(QStringLiteral("button.primary"), [](StyleRulePatch& r) {
            r.surface().borderWidth = 2.5;
        })
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 20;
        })
        .build();
    ThemePtr previewLight = Theme::lightBuilder()
        .setId(QStringLiteral("preview-light"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 14;
        })
        .build();
    ThemePtr innerContrast = Theme::darkBuilder()
        .setId(QStringLiteral("inner-contrast"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().cornerRadius = 2;
        })
        .build();
    QVERIFY(globalDark && previewLight && innerContrast);

    StyleResolveInput input;
    input.target = full;
    input.defaults = TestThemeFixtures::buttonDefaults();
    input.globalTheme = globalDark;

    StyleResolveResult res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.style.surface.cornerRadius, 20);
    QCOMPARE(res.style.surface.borderWidth, 2.5);
    QCOMPARE(res.style.renderer, RendererSpec::registered(QStringLiteral("dark-btn")));

    // Clearing renderer restores widget default renderer.
    StyleResolveInput clearRendererInput = input;
    clearRendererInput.explicitOverrides.clearRenderer();
    const StyleResolveResult clearedRendererRes = StyleResolver::resolve(clearRendererInput);
    QVERIFY2(clearedRendererRes.ok, qPrintable(TestThemeFixtures::formatErrors(clearedRendererRes.errors)));
    QVERIFY(clearedRendererRes.style.renderer.isDefault());

    // D3 cascade: 20 -> 8 -> 10.
    ScopeLayer pageScope;
    pageScope.fixedPatch.rule(QStringLiteral("button")).surface().cornerRadius = 8;
    input.scopes = {pageScope};
    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.style.surface.cornerRadius, 8);

    pageScope.fixedPatch.rule(QStringLiteral("button.primary")).surface().cornerRadius = 10;
    input.scopes = {pageScope};
    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.style.surface.cornerRadius, 10);

    // Role change removes old role-specific borderWidth and cornerRadius.
    input.target = StyleSelector::make(QStringLiteral("button"), QStringLiteral("filled"));
    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.style.surface.cornerRadius, 8);
    QCOMPARE(res.style.surface.borderWidth, 1.0);

    // Conditional themePatches and customizer apply in order.
    input.target = full;
    pageScope.themePatches[QStringLiteral("dark")].rule(QStringLiteral("button")).surface().animationDuration = 450;
    pageScope.customizer = [](const Theme& base, ThemePatch& out) {
        if (base.isDark())
            out.rule(QStringLiteral("button")).glass().blurRadius = 11.0;
    };

    ScopeLayer childScope;
    childScope.fixedPatch.rule(QStringLiteral("button")).surface().borderWidth = 3.0;
    input.scopes = {pageScope, childScope};

    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.style.surface.cornerRadius, 10);
    QCOMPARE(res.style.surface.borderWidth, 3.0);
    QCOMPARE(res.style.surface.animationDuration, 450);
    QCOMPARE(res.style.glass.blurRadius, 11.0);

    // First Replace scope isolates globalTheme and ancestor Inherit scopes while keeping its own patches.
    ScopeLayer outerReplace;
    outerReplace.mode = ScopeMode::Replace;
    outerReplace.theme = previewLight;
    outerReplace.fixedPatch.rule(QStringLiteral("button")).surface().borderWidth = 1.5;
    outerReplace.themePatches[QStringLiteral("preview-light")].rule(QStringLiteral("button")).glass().blurRadius = 5.0;

    input.scopes = {pageScope, childScope, outerReplace};
    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.effectiveThemeId, QStringLiteral("preview-light"));
    QCOMPARE(res.style.surface.cornerRadius, 14);
    QCOMPARE(res.style.surface.borderWidth, 1.5);
    QCOMPARE(res.style.surface.animationDuration, 300);
    QCOMPARE(res.style.glass.blurRadius, 5.0);

    // Two-level Replace isolation: nearest Replace wins and isolates outerReplace too.
    ScopeLayer innerReplace;
    innerReplace.mode = ScopeMode::Replace;
    innerReplace.theme = innerContrast;
    innerReplace.fixedPatch.rule(QStringLiteral("button")).surface().animationDuration = 120;

    input.scopes = {pageScope, outerReplace, innerReplace};
    res = StyleResolver::resolve(input);
    QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));
    QCOMPARE(res.effectiveThemeId, QStringLiteral("inner-contrast"));
    QCOMPARE(res.style.surface.cornerRadius, 2);
    QCOMPARE(res.style.surface.borderWidth, 1.0); // outerReplace's 1.5 isolated.
    QCOMPARE(res.style.glass.blurRadius, 6.0);    // outerReplace's 5.0 isolated.
    QCOMPARE(res.style.surface.animationDuration, 120);
}

void TstThemeResolver::effectSchemaRegistrationAndMissingSchemaGate() {
    EffectSchemaTable schemas;
    QString schemaErr;
    QVERIFY2(TestThemeFixtures::buildEffectSchemas(&schemas, &schemaErr), qPrintable(schemaErr));

    // Reject duplicate ID and reserved property names.
    EffectSchema dup;
    dup.effectId = QStringLiteral("sheen");
    QVERIFY(!schemas.registerSchema(dup, &schemaErr));
    QVERIFY(!schemaErr.isEmpty());

    EffectSchema badReserved;
    badReserved.effectId = QStringLiteral("custom.bad");
    badReserved.properties = {EffectPropertySchema::boolean(QStringLiteral("enabled"), true)};
    QVERIFY(!schemas.registerSchema(badReserved, &schemaErr));
    QVERIFY(!schemas.contains(QStringLiteral("custom.bad")));

    // S1-04: Reject invalid range endpoints, out-of-range defaults, wrong-type defaults, invalid enums,
    // leave no residue on failure, and allow re-registering the same ID once corrected.
    EffectSchema badDefaultRange;
    badDefaultRange.effectId = QStringLiteral("custom.pulse");
    badDefaultRange.properties = {EffectPropertySchema::integer(QStringLiteral("duration"), -100, 50, 5000)};
    QVERIFY(!schemas.registerSchema(badDefaultRange, &schemaErr));
    QVERIFY(!schemas.contains(QStringLiteral("custom.pulse")));
    QVERIFY(!schemas.registeredIds().contains(QStringLiteral("custom.pulse")));

    EffectSchema badInvertedRange;
    badInvertedRange.effectId = QStringLiteral("custom.pulse");
    badInvertedRange.properties = {EffectPropertySchema::real(QStringLiteral("alpha"), 0.5, 1.0, 0.0)};
    QVERIFY(!schemas.registerSchema(badInvertedRange, &schemaErr));

    EffectSchema badEnumDefault;
    badEnumDefault.effectId = QStringLiteral("custom.pulse");
    badEnumDefault.properties = {EffectPropertySchema::enumeration(
        QStringLiteral("mode"), QStringLiteral("Missing"), {QStringLiteral("A"), QStringLiteral("B")}, {0, 1})};
    QVERIFY(!schemas.registerSchema(badEnumDefault, &schemaErr));

    EffectSchema badEnumCount;
    badEnumCount.effectId = QStringLiteral("custom.pulse");
    badEnumCount.properties = {EffectPropertySchema::enumeration(
        QStringLiteral("mode"), QStringLiteral("A"), {QStringLiteral("A"), QStringLiteral("B")}, {0})};
    QVERIFY(!schemas.registerSchema(badEnumCount, &schemaErr));

    EffectSchema fixedPulse;
    fixedPulse.effectId = QStringLiteral("custom.pulse");
    fixedPulse.properties = {EffectPropertySchema::integer(QStringLiteral("duration"), 300, 50, 5000)};
    QVERIFY2(schemas.registerSchema(fixedPulse, &schemaErr), qPrintable(schemaErr));
    QVERIFY(schemas.contains(QStringLiteral("custom.pulse")));

    // S1-05: Narrowing checks on effect integer properties and enum codes.
    QString propErr;
    QVariant normalized;
    QVERIFY(!schemas.validateProperty(QStringLiteral("sheen"), QStringLiteral("duration"),
                                      QVariant::fromValue(quint64(4294967396ULL)), &normalized, &propErr));
    QVERIFY(!schemas.validateProperty(QStringLiteral("sheen"), QStringLiteral("trigger"),
                                      QVariant::fromValue(quint64(4294967297ULL)), &normalized, &propErr));
    QVERIFY(schemas.validateProperty(QStringLiteral("sheen"), QStringLiteral("trigger"),
                                     1, &normalized, &propErr));
    QCOMPARE(normalized.toString(), QStringLiteral("OnHover"));

    // S1-02: Effects without EffectSchemaTable MUST fail in build(), validatePatch(), and resolve().
    QVector<StyleValidationError> errors;
    ThemePtr noSchemaTheme = Theme::darkBuilder()
        .setId(QStringLiteral("no-schema"))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("unknown.fx"))
                            .setProperty(QStringLiteral("raduis"), -100));
        })
        .build(nullptr, &errors);
    QVERIFY(!noSchemaTheme);
    QCOMPARE(errors.size(), 1);
    QCOMPARE(errors.first().selector, QStringLiteral("button"));
    QCOMPARE(errors.first().effectId, QStringLiteral("unknown.fx"));

    ThemePatch noSchemaPatch;
    noSchemaPatch.rule(QStringLiteral("button")).removeEffect(QStringLiteral("sheen"));
    const QVector<StyleValidationError> patchNoSchemaErrors =
        StyleResolver::validatePatch(noSchemaPatch, nullptr, nullptr, QStringLiteral("dark"));
    QCOMPARE(patchNoSchemaErrors.size(), 1);
    QCOMPARE(patchNoSchemaErrors.first().effectId, QStringLiteral("sheen"));

    // Unknown ID rejected across Add, Patch, Disable, and Remove even with schema present.
    ThemePatch unknownIdPatch;
    unknownIdPatch.rule(QStringLiteral("button"))
        .addEffect(EffectSpec::add(QStringLiteral("missing.a")))
        .patchEffect(QStringLiteral("missing.b"), {})
        .disableEffect(QStringLiteral("missing.c"))
        .removeEffect(QStringLiteral("missing.d"));
    const QVector<StyleValidationError> unknownIdErrors =
        StyleResolver::validatePatch(unknownIdPatch, nullptr, &schemas, QStringLiteral("dark"));
    QCOMPARE(unknownIdErrors.size(), 4);

    // Dormant conditional patch validates ID, reserved keys, and property whitelist while deferring tokens.
    ThemePatch dormantPatch;
    dormantPatch.rule(QStringLiteral("button")).patchEffect(
        EffectSpec::patch(QStringLiteral("sheen"))
            .setTokenProperty(QStringLiteral("color"), TokenRef::custom(QStringLiteral("darkSheenColor"))));
    QVERIFY(StyleResolver::validatePatch(dormantPatch, nullptr, &schemas, QStringLiteral("dark")).isEmpty());

    ThemePatch dormantBadProp;
    dormantBadProp.rule(QStringLiteral("button")).patchEffect(
        EffectSpec::patch(QStringLiteral("sheen"))
            .setTokenProperty(QStringLiteral("nonexistentProp"), TokenRef::custom(QStringLiteral("darkSheenColor"))));
    QCOMPARE(StyleResolver::validatePatch(dormantBadProp, nullptr, &schemas, QStringLiteral("dark")).size(), 1);

    // Theme built WITH schema but resolved WITHOUT schema fails cleanly instead of dropping defaults.
    ThemePtr validFxTheme = Theme::darkBuilder()
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("sheen")));
        })
        .build(&schemas, &errors);
    QVERIFY2(validFxTheme != nullptr, qPrintable(TestThemeFixtures::formatErrors(errors)));

    StyleResolveInput missingSchemaResolve;
    missingSchemaResolve.target = StyleSelector::make(QStringLiteral("button"));
    missingSchemaResolve.defaults = TestThemeFixtures::buttonDefaults();
    missingSchemaResolve.globalTheme = validFxTheme;
    missingSchemaResolve.effectSchemas = nullptr;
    const StyleResolveResult missingSchemaRes = StyleResolver::resolve(missingSchemaResolve);
    QVERIFY(!missingSchemaRes.ok);
    QCOMPARE(missingSchemaRes.errors.size(), 1);
    QCOMPARE(missingSchemaRes.errors.first().effectId, QStringLiteral("sheen"));
    QCOMPARE(missingSchemaRes.style, ResolvedStyle{});
}

void TstThemeResolver::effectDefaultsOperationsAndOrdering() {
    EffectSchemaTable schemas;
    QString schemaErr;
    QVERIFY2(TestThemeFixtures::buildEffectSchemas(&schemas, &schemaErr), qPrintable(schemaErr));

    QVector<StyleValidationError> errors;
    ThemePtr badEffectsTheme = Theme::darkBuilder()
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("unknown.fx")));
            r.addEffect(EffectSpec::add(QStringLiteral("sheen"))
                            .setProperty(QStringLiteral("widht"), 0.5)
                            .setProperty(QStringLiteral("zOrder"), 99)
                            .setProperty(QStringLiteral("duration"), 99999)
                            .setProperty(QStringLiteral("trigger"), QStringLiteral("InvalidTrigger")));
        })
        .build(&schemas, &errors);
    QVERIFY(!badEffectsTheme);
    QVERIFY(errors.size() >= 5);

    ThemePtr shadowConflictTheme = Theme::darkBuilder()
        .rule(QStringLiteral("card"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("animatedwidgets.dropshadow")));
        })
        .build(&schemas, &errors);
    QVERIFY2(shadowConflictTheme != nullptr, qPrintable(TestThemeFixtures::formatErrors(errors)));

    StyleResolveInput cardInput;
    cardInput.target = StyleSelector::make(QStringLiteral("card"));
    cardInput.defaults = TestThemeFixtures::buttonDefaults();
    cardInput.globalTheme = shadowConflictTheme;
    cardInput.effectSchemas = &schemas;
    cardInput.supportsShadowPatch = true;
    const StyleResolveResult rejectedShadow = StyleResolver::resolve(cardInput);
    QVERIFY(!rejectedShadow.ok);
    QCOMPARE(rejectedShadow.errors.first().effectId, QStringLiteral("animatedwidgets.dropshadow"));

    cardInput.supportsShadowPatch = false;
    const StyleResolveResult allowedShadow = StyleResolver::resolve(cardInput);
    QVERIFY2(allowedShadow.ok, qPrintable(TestThemeFixtures::formatErrors(allowedShadow.errors)));

    // Missing-field fallback: Theme A sets red + 800ms; Theme B sets only radius 80.0.
    ThemePtr themeA = Theme::darkBuilder()
        .setId(QStringLiteral("theme-a"))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("spotlight"))
                            .setProperty(QStringLiteral("color"), QColor(QStringLiteral("#ef4444")))
                            .setProperty(QStringLiteral("fadeDuration"), 800));
        })
        .build(&schemas);
    ThemePtr themeB = Theme::lightBuilder()
        .setId(QStringLiteral("theme-b"))
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("spotlight"))
                            .setProperty(QStringLiteral("radius"), 80.0));
        })
        .build(&schemas);
    QVERIFY(themeA && themeB);

    StyleResolveInput btnInput;
    btnInput.target = StyleSelector::make(QStringLiteral("button"));
    btnInput.defaults = TestThemeFixtures::buttonDefaults();
    btnInput.effectSchemas = &schemas;

    btnInput.globalTheme = themeA;
    const StyleResolveResult resA = StyleResolver::resolve(btnInput);
    QVERIFY2(resA.ok, qPrintable(TestThemeFixtures::formatErrors(resA.errors)));
    QCOMPARE(resA.style.effects.size(), 1);
    QCOMPARE(resA.style.effects.first().properties.value(QStringLiteral("color")).value<QColor>(),
             QColor(QStringLiteral("#ef4444")));
    QCOMPARE(resA.style.effects.first().properties.value(QStringLiteral("fadeDuration")).toInt(), 800);
    QCOMPARE(resA.style.effects.first().properties.value(QStringLiteral("radius")).toDouble(), 120.0);

    btnInput.globalTheme = themeB;
    const StyleResolveResult resB = StyleResolver::resolve(btnInput);
    QVERIFY2(resB.ok, qPrintable(TestThemeFixtures::formatErrors(resB.errors)));
    QCOMPARE(resB.style.effects.size(), 1);
    QCOMPARE(resB.style.effects.first().properties.value(QStringLiteral("color")).value<QColor>(),
             QColor(255, 255, 255, 56));
    QCOMPARE(resB.style.effects.first().properties.value(QStringLiteral("fadeDuration")).toInt(), 240);
    QCOMPARE(resB.style.effects.first().properties.value(QStringLiteral("radius")).toDouble(), 80.0);

    // D4 operations table and ordering: initial [sheen, spotlight] at same zOrder (10).
    ThemePtr pairTheme = Theme::darkBuilder()
        .rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(EffectSpec::add(QStringLiteral("sheen"))
                            .setProperty(QStringLiteral("duration"), 900)
                            .setProperty(QStringLiteral("trigger"), QStringLiteral("Loop")));
            r.addEffect(EffectSpec::add(QStringLiteral("spotlight"))
                            .setProperty(QStringLiteral("radius"), 150.0));
        })
        .build(&schemas);
    QVERIFY(pairTheme);

    btnInput.globalTheme = pairTheme;
    const StyleResolveResult basePair = StyleResolver::resolve(btnInput);
    QVERIFY2(basePair.ok, qPrintable(TestThemeFixtures::formatErrors(basePair.errors)));
    QCOMPARE(basePair.style.effects.size(), 2);
    QCOMPARE(basePair.style.effects.at(0).effectId, QStringLiteral("sheen"));
    QCOMPARE(basePair.style.effects.at(1).effectId, QStringLiteral("spotlight"));

    ScopeLayer patchScope;
    patchScope.fixedPatch.rule(QStringLiteral("button"))
        .patchEffect(QStringLiteral("sheen"), {{QStringLiteral("width"), 0.6}})
        .patchEffect(QStringLiteral("animatedwidgets.dropshadow"), {{QStringLiteral("blurRadius"), 20.0}});
    btnInput.scopes = {patchScope};
    const StyleResolveResult patchedRes = StyleResolver::resolve(btnInput);
    QVERIFY2(patchedRes.ok, qPrintable(TestThemeFixtures::formatErrors(patchedRes.errors)));
    QCOMPARE(patchedRes.style.effects.size(), 2);
    QCOMPARE(patchedRes.style.effects.at(0).effectId, QStringLiteral("sheen"));
    QCOMPARE(patchedRes.style.effects.at(1).effectId, QStringLiteral("spotlight"));
    QCOMPARE(patchedRes.style.effects.at(0).properties.value(QStringLiteral("duration")).toInt(), 900);
    QCOMPARE(patchedRes.style.effects.at(0).properties.value(QStringLiteral("width")).toDouble(), 0.6);

    ScopeLayer disableScope;
    disableScope.fixedPatch.rule(QStringLiteral("button"))
        .disableEffect(QStringLiteral("sheen"))
        .disableEffect(QStringLiteral("animatedwidgets.dropshadow"));
    btnInput.scopes = {disableScope};
    const StyleResolveResult disabledRes = StyleResolver::resolve(btnInput);
    QVERIFY2(disabledRes.ok, qPrintable(TestThemeFixtures::formatErrors(disabledRes.errors)));
    QCOMPARE(disabledRes.style.effects.size(), 2);
    QCOMPARE(disabledRes.style.effects.at(0).effectId, QStringLiteral("sheen"));
    QVERIFY(!disabledRes.style.effects.at(0).enabled);
    QCOMPARE(disabledRes.style.effects.at(0).properties.value(QStringLiteral("duration")).toInt(), 900);

    ScopeLayer reAddScope;
    reAddScope.fixedPatch.rule(QStringLiteral("button"))
        .addEffect(EffectSpec::add(QStringLiteral("sheen")));
    btnInput.scopes = {disableScope, reAddScope};
    const StyleResolveResult reAddedRes = StyleResolver::resolve(btnInput);
    QVERIFY2(reAddedRes.ok, qPrintable(TestThemeFixtures::formatErrors(reAddedRes.errors)));
    QCOMPARE(reAddedRes.style.effects.size(), 2);
    QCOMPARE(reAddedRes.style.effects.at(0).effectId, QStringLiteral("spotlight"));
    QCOMPARE(reAddedRes.style.effects.at(1).effectId, QStringLiteral("sheen"));
    QVERIFY(reAddedRes.style.effects.at(1).enabled);
    QCOMPARE(reAddedRes.style.effects.at(1).properties.value(QStringLiteral("duration")).toInt(), 650);

    ScopeLayer removeThenAddScope;
    removeThenAddScope.fixedPatch.rule(QStringLiteral("button"))
        .removeEffect(QStringLiteral("sheen"))
        .addEffect(EffectSpec::add(QStringLiteral("sheen")));
    btnInput.scopes = {removeThenAddScope};
    const StyleResolveResult removeAddRes = StyleResolver::resolve(btnInput);
    QVERIFY2(removeAddRes.ok, qPrintable(TestThemeFixtures::formatErrors(removeAddRes.errors)));
    QCOMPARE(removeAddRes.style, reAddedRes.style);

    // Order-only swap [sheen, spotlight] -> [spotlight, sheen] produces effectOrderChanged diff.
    ResolvedStyle orderAB = basePair.style;
    ResolvedStyle orderBA = basePair.style;
    std::swap(orderBA.effects[0], orderBA.effects[1]);
    const StyleDiff orderDiff = StyleDiff::compute(orderAB, orderBA);
    QVERIFY(!orderDiff.isEmpty());
    QVERIFY(orderDiff.categories.testFlag(StyleChangeCategory::Effects));
    QVERIFY(orderDiff.effectOrderChanged);
    QVERIFY(orderDiff.addedEffects.isEmpty());
    QVERIFY(orderDiff.removedEffects.isEmpty());
    QVERIFY(orderDiff.updatedEffects.isEmpty());

    ResolvedStyle appliedOrder = orderAB;
    orderDiff.applyTo(appliedOrder);
    QCOMPARE(appliedOrder, orderBA);

    // Effect property removal replays cleanly via StyleDiff::applyTo().
    ResolvedStyle propRemoved = basePair.style;
    propRemoved.effects[0].properties.remove(QStringLiteral("interval"));
    const StyleDiff propRemovedDiff = StyleDiff::compute(basePair.style, propRemoved);
    QCOMPARE(propRemovedDiff.updatedEffects.size(), 1);
    QCOMPARE(propRemovedDiff.updatedEffects.first().removedProperties, QStringList{QStringLiteral("interval")});
    ResolvedStyle replayedPropRemoval = basePair.style;
    propRemovedDiff.applyTo(replayedPropRemoval);
    QCOMPARE(replayedPropRemoval, propRemoved);
}

void TstThemeResolver::patchSelfMergeAndOrderPreservation() {
    // S1-07: Self-merge on StyleRulePatch and ThemePatch is a safe no-op.
    StyleRulePatch rule;
    rule.surface().cornerRadius = 10;
    rule.addEffect(EffectSpec::add(QStringLiteral("sheen")))
        .patchEffect(QStringLiteral("sheen"), {{QStringLiteral("duration"), 500}})
        .addEffect(EffectSpec::add(QStringLiteral("spotlight")));
    const StyleRulePatch ruleSnapshot = rule.detachedCopy();

    rule.mergeFrom(rule);
    QCOMPARE(rule, ruleSnapshot);
    QCOMPARE(rule.effects().size(), 3);

    ThemePatch patch;
    patch.rule(QStringLiteral("button")).mergeFrom(rule);
    patch.rule(QStringLiteral("bad::selector")).surface().cornerRadius = 4;
    const ThemePatch patchSnapshot = patch.detachedCopy();

    patch.mergeFrom(patch);
    QCOMPARE(patch, patchSnapshot);

    // Distinct patches merge sequentially and preserve effect operation order.
    ThemePatch extra;
    extra.rule(QStringLiteral("button")).disableEffect(QStringLiteral("spotlight"));
    patch.mergeFrom(extra);
    QCOMPARE(patch.findRule(QStringLiteral("button"))->effects().size(), 4);
    QCOMPARE(patch.findRule(QStringLiteral("button"))->effects().last().operation, EffectOperation::Disable);
}

void TstThemeResolver::configComparisonAndChangeCategories() {
    const ResolvedStyle base = TestThemeFixtures::buttonDefaults();
    QVERIFY(StyleDiff::compute(base, base).isEmpty());

    ResolvedStyle geom = base;
    geom.surface.cornerRadius = 14;
    QCOMPARE(StyleDiff::compute(base, geom).categories, StyleChangeCategories(StyleChangeCategory::Geometry));

    ResolvedStyle color = base;
    color.surface.border.hover = QColor(QStringLiteral("#2563eb"));
    QCOMPARE(StyleDiff::compute(base, color).categories, StyleChangeCategories(StyleChangeCategory::Color));

    ResolvedStyle imgA = base;
    imgA.surface.background.normal = SurfaceFill::fromImage(
        QStringLiteral(":/textures/card.png"), SurfaceFill::ImageFillMode::NinePatch, QMargins(4, 4, 4, 4), 0.9);
    ResolvedStyle imgB = base;
    imgB.surface.background.normal = SurfaceFill::fromImage(
        QStringLiteral(":/textures/card.png"), SurfaceFill::ImageFillMode::NinePatch, QMargins(4, 4, 4, 4), 0.9);
    QVERIFY(StyleDiff::compute(imgA, imgB).isEmpty());

    imgB.surface.background.normal = SurfaceFill::fromImage(
        QStringLiteral(":/textures/card_dark.png"), SurfaceFill::ImageFillMode::NinePatch, QMargins(4, 4, 4, 4), 0.9);
    QCOMPARE(StyleDiff::compute(imgA, imgB).categories, StyleChangeCategories(StyleChangeCategory::Fill));

    ResolvedStyle shadowColor = base;
    shadowColor.shadow.color = QColor(0, 0, 0, 120);
    QCOMPARE(StyleDiff::compute(base, shadowColor).categories, StyleChangeCategories(StyleChangeCategory::Shadow));

    ResolvedStyle shadowRadius = base;
    shadowRadius.shadow.radius = 24;
    QCOMPARE(StyleDiff::compute(base, shadowRadius).categories,
             StyleChangeCategories(StyleChangeCategory::Shadow | StyleChangeCategory::Geometry));

    ResolvedStyle glass = base;
    glass.glass.blurRadius = 12.0;
    QCOMPARE(StyleDiff::compute(base, glass).categories, StyleChangeCategories(StyleChangeCategory::Glass));

    ResolvedStyle renderer = base;
    renderer.renderer = RendererSpec::registered(QStringLiteral("pill"));
    QCOMPARE(StyleDiff::compute(base, renderer).categories, StyleChangeCategories(StyleChangeCategory::Renderer));

    ResolvedStyle anim = base;
    anim.surface.animationDuration = 180;
    QCOMPARE(StyleDiff::compute(base, anim).categories, StyleChangeCategories(StyleChangeCategory::Animation));

    ResolvedStyle withExtra = base;
    withExtra.extras.insert(QStringLiteral("trackHeight"), 8);
    QCOMPARE(StyleDiff::compute(base, withExtra).categories, StyleChangeCategories(StyleChangeCategory::Extras));
    const StyleDiff removeExtraDiff = StyleDiff::compute(withExtra, base);
    QCOMPARE(removeExtraDiff.categories, StyleChangeCategories(StyleChangeCategory::Extras));
    QCOMPARE(removeExtraDiff.removedExtras, QStringList{QStringLiteral("trackHeight")});

    ResolvedStyle withEffect = base;
    ResolvedEffect fx;
    fx.effectId = QStringLiteral("sheen");
    withEffect.effects.append(fx);
    const StyleDiff removeFxDiff = StyleDiff::compute(withEffect, base);
    QCOMPARE(removeFxDiff.categories, StyleChangeCategories(StyleChangeCategory::Effects));
    QCOMPARE(removeFxDiff.removedEffects, QStringList{QStringLiteral("sheen")});
}

void TstThemeResolver::pathIndependenceClosedLoop() {
    EffectSchemaTable schemas;
    QString schemaErr;
    QVERIFY2(TestThemeFixtures::buildEffectSchemas(&schemas, &schemaErr), qPrintable(schemaErr));
    const ResolvedStyle defaults = TestThemeFixtures::buttonDefaults();

    ThemePtr themeA = Theme::lightBuilder()
        .setId(QStringLiteral("theme-a"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().background.normal = SurfaceFill::solid(QColor(QStringLiteral("#3478f6")));
            r.surface().background.hover = SurfaceFill::solid(QColor(QStringLiteral("#2563eb")));
            r.surface().border.normal = QColor(QStringLiteral("#1d4ed8"));
            r.surface().content.normal = QColor(QStringLiteral("#ffffff"));
            r.surface().cornerRadius = 8;
            r.surface().borderWidth = 1.5;
            r.surface().animationDuration = 220;
            r.glass().enabled = true;
            r.glass().blurRadius = 6.0;
            r.shadow().visible = true;
            r.shadow().radius = 16;
            r.setRenderer(RendererSpec::registered(QStringLiteral("filled")));
            r.addEffect(EffectSpec::add(QStringLiteral("sheen"))
                            .setProperty(QStringLiteral("duration"), 700));
            r.addEffect(EffectSpec::add(QStringLiteral("spotlight"))
                            .setProperty(QStringLiteral("radius"), 130.0)
                            .setProperty(QStringLiteral("borderHighlight"), true));
            r.setExtraValue(QStringLiteral("badgeGap"), 6);
        })
        .build(&schemas);

    ThemePtr themeB = Theme::darkBuilder()
        .setId(QStringLiteral("theme-b"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().background.normal = SurfaceFill::linearGradient(
                45.0, QColor(QStringLiteral("#6366f1")), QColor(QStringLiteral("#8b5cf6")));
            r.surface().content.normal = QColor(QStringLiteral("#f8fafc"));
            r.surface().cornerRadius = 14;
            r.surface().animationDuration = 350;
            r.glass().enabled = false;
            r.shadow().visible = false;
            r.setRenderer(RendererSpec::registered(QStringLiteral("pill")));
            r.addEffect(EffectSpec::add(QStringLiteral("spotlight"))
                            .setProperty(QStringLiteral("radius"), 90.0));
            r.addEffect(EffectSpec::add(QStringLiteral("sheen"))
                            .setEnabled(false)
                            .setProperty(QStringLiteral("width"), 0.5));
            r.setExtraValue(QStringLiteral("elevation"), 2);
        })
        .build(&schemas);

    ThemePtr themeC = Theme::lightBuilder()
        .setId(QStringLiteral("theme-c"))
        .rule(QStringLiteral("button:filled.primary"), [](StyleRulePatch& r) {
            r.surface().background.normal = SurfaceFill::fromImage(
                QStringLiteral(":/textures/accent.png"), SurfaceFill::ImageFillMode::Cover);
            r.surface().cornerRadius = 2;
            r.surface().borderWidth = 2.0;
            r.shadow().visible = true;
            r.shadow().radius = 24;
            r.shadow().offset = QPoint(0, 4);
            r.setExtraValue(QStringLiteral("badgeGap"), 12);
            r.setExtraValue(QStringLiteral("compact"), true);
        })
        .build(&schemas);

    QVERIFY(themeA && themeB && themeC);

    auto resolveFor = [&](const ThemePtr& theme) {
        StyleResolveInput input;
        input.target = StyleSelector::parse(QStringLiteral("button:filled.primary"));
        input.defaults = defaults;
        input.globalTheme = theme;
        input.effectSchemas = &schemas;
        return StyleResolver::resolve(input);
    };

    const StyleResolveResult resA = resolveFor(themeA);
    const StyleResolveResult resB = resolveFor(themeB);
    const StyleResolveResult resC = resolveFor(themeC);
    QVERIFY2(resA.ok, qPrintable(TestThemeFixtures::formatErrors(resA.errors)));
    QVERIFY2(resB.ok, qPrintable(TestThemeFixtures::formatErrors(resB.errors)));
    QVERIFY2(resC.ok, qPrintable(TestThemeFixtures::formatErrors(resC.errors)));

    const ResolvedStyle& directA = resA.style;
    const ResolvedStyle& directB = resB.style;
    const ResolvedStyle& directC = resC.style;

    // Path 1: A -> B equals direct B.
    ResolvedStyle stateAB = directA;
    StyleDiff::compute(stateAB, directB).applyTo(stateAB);
    QCOMPARE(stateAB, directB);

    // Path 2: A -> C -> B equals direct B (and intermediate equals direct C).
    ResolvedStyle stateACB = directA;
    StyleDiff::compute(stateACB, directC).applyTo(stateACB);
    QCOMPARE(stateACB, directC);
    StyleDiff::compute(stateACB, directB).applyTo(stateACB);
    QCOMPARE(stateACB, directB);

    // Path 3: A -> B -> A equals direct A.
    ResolvedStyle stateABA = directA;
    StyleDiff::compute(stateABA, directB).applyTo(stateABA);
    QCOMPARE(stateABA, directB);
    StyleDiff::compute(stateABA, directA).applyTo(stateABA);
    QCOMPARE(stateABA, directA);
}

QTEST_APPLESS_MAIN(TstThemeResolver)
#include "tstthemeresolver.moc"
