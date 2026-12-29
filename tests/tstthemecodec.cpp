#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/styleresolver.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themecodec.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <limits>

using namespace animatedwidgets;

namespace {

EffectSchemaTable makeTestEffectSchemas() {
    EffectSchemaTable table;

    EffectSchema sheen;
    sheen.effectId = QStringLiteral("animatedwidgets.sheen");
    sheen.defaultZOrder = 10;
    sheen.properties = {
        EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 110)),
        EffectPropertySchema::integer(QStringLiteral("duration"), 650, 0, 5000),
        EffectPropertySchema::real(QStringLiteral("angle"), 24.0, -90.0, 90.0),
        EffectPropertySchema::enumeration(QStringLiteral("trigger"), QStringLiteral("OnHover"),
                                          {QStringLiteral("Manual"), QStringLiteral("OnHover"),
                                           QStringLiteral("Periodic")},
                                          {0, 1, 2}),
    };
    table.registerSchema(sheen);

    EffectSchema spotlight;
    spotlight.effectId = QStringLiteral("animatedwidgets.spotlight");
    spotlight.defaultZOrder = 20;
    spotlight.properties = {
        EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 42)),
        EffectPropertySchema::real(QStringLiteral("radius"), 120.0, 10.0, 600.0),
        EffectPropertySchema::boolean(QStringLiteral("borderHighlight"), true),
        EffectPropertySchema::pointF(QStringLiteral("anchor"), QPointF(0.5, 0.5)),
    };
    table.registerSchema(spotlight);

    return table;
}

} // namespace

class ThemeCodecTest : public QObject {
    Q_OBJECT

private slots:
    void roundTripBuiltInThemes();
    void roundTripRichCustomThemeAndResolveMatch();
    void roundTripThemePatch();
    void losslessNumericTypesAndReservedKeyMaps();
    void validationErrorsLocateExactFields();
    void rejectsNonSerializableRuntimeEntities();
    void rejectsV2SparseAndMixedThemesInV1Codec();
};

void ThemeCodecTest::roundTripBuiltInThemes() {
    for (const Theme& original : {LegacyThemeBridge::makeLight(), LegacyThemeBridge::makeDark()}) {
        QVERIFY(original.isValid());
        QVector<StyleValidationError> encodeErrors;
        const QByteArray json = ThemeCodec::themeToJson(original, QJsonDocument::Indented, &encodeErrors);
        QVERIFY2(!json.isEmpty(), "Encoded JSON should not be empty");
        QVERIFY(encodeErrors.isEmpty());

        QVector<StyleValidationError> decodeErrors;
        const Theme decoded = ThemeCodec::themeFromJson(json, nullptr, &decodeErrors);
        QVERIFY2(decoded.isValid(), decodeErrors.isEmpty() ? "Decode failed" : qPrintable(decodeErrors.first().message));
        QVERIFY(decodeErrors.isEmpty());
        QCOMPARE(decoded, original);
    }
}

void ThemeCodecTest::roundTripRichCustomThemeAndResolveMatch() {
    const EffectSchemaTable schemas = makeTestEffectSchemas();

    Theme original = LegacyThemeBridge::makeDark(QStringLiteral("custom-aurora"));
    LegacyThemeBridge::editTokens(original).shadowOffset = QPoint(2, 6);
    LegacyThemeBridge::editTokens(original).easingCurve = QEasingCurve::InOutQuad;
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("brandTint"), QColor(56, 189, 248, 180));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("cardPadding"), 12);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("blurFactor"), 2.0);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("anchorPt"), QPointF(0.25, 0.75));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("offsetPt"), QPoint(3, -4));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("tags"), QStringList{QStringLiteral("alpha"), QStringLiteral("beta")});

    SurfaceFill imgFill = SurfaceFill::fromImage(QStringLiteral(":/textures/card.png"),
                                                 SurfaceFill::ImageFillMode::NinePatch,
                                                 QMargins(4, 5, 6, 7), 0.85);
    imgFill.setImageOverlay(QColor(15, 23, 42, 64));
    imgFill.setGrainStrength(0.15);
    imgFill.setGrainScale(1.5);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("heroTexture"), QVariant::fromValue(imgFill));

    original.setNativeStyleSheet(QStringLiteral("QLabel { color: #f8fafc; }"));

    LegacyThemeBridge::editRule(original, QStringLiteral("button:filled.primary"), [&](StyleRulePatch& r) {
        r.surface().background.normal = SurfaceFill::linearGradient(
            45.0, QColor(QStringLiteral("#3b82f6")), QColor(QStringLiteral("#8b5cf6")), 0.92,
            QGradient::ReflectSpread);
        r.surface().background.hover = StylePatchValue<SurfaceFill>::clear();
        r.surface().background.pressed = StyleValue<SurfaceFill>::customToken(QStringLiteral("heroTexture"));
        r.surface().background.checked = SurfaceFill::radialGradient(
            QColor(QStringLiteral("#38bdf8")), QColor(QStringLiteral("#0284c7")), QPointF(0.3, 0.4), 0.7);
        r.surface().background.disabled = SurfaceFill::none();

        r.surface().border.normal = TokenId::Border;
        r.surface().content.normal = QColor(QStringLiteral("#ffffff"));
        r.surface().cornerRadius = 10;
        r.surface().borderWidth = 1.5;
        r.surface().animationDuration = 220;

        r.glass().enabled = true;
        r.glass().blurRadius = 10.5;
        r.glass().downsampleRatio = 0.5;
        r.glass().tint = TokenRef::custom(QStringLiteral("brandTint"));
        r.glass().saturation = 1.25;
        r.glass().brightness = 1.05;
        r.glass().hueDegrees = -12.0;
        r.glass().edgeHighlight = true;
        r.glass().edgeHighlightColor = QColor(255, 255, 255, 96);
        r.glass().realtime = false;

        r.shadow().visible = true;
        r.shadow().color = TokenId::ShadowColor;
        r.shadow().radius = 16;
        r.shadow().offset = TokenId::ShadowOffset;

        QVariantMap rendererProps;
        rendererProps.insert(QStringLiteral("pill"), true);
        rendererProps.insert(QStringLiteral("inset"), 4);
        rendererProps.insert(QStringLiteral("accent"), QColor(QStringLiteral("#22d3ee")));
        r.setRenderer(RendererSpec::registered(QStringLiteral("custom.badge"), rendererProps));

        r.addEffect(EffectSpec::add(QStringLiteral("animatedwidgets.sheen"))
                        .setEnabled(true)
                        .setZOrder(12)
                        .setProperty(QStringLiteral("duration"), 480)
                        .setProperty(QStringLiteral("trigger"), QStringLiteral("OnHover"))
                        .setTokenProperty(QStringLiteral("color"), TokenRef::custom(QStringLiteral("brandTint"))));
        r.addEffect(EffectSpec::add(QStringLiteral("animatedwidgets.spotlight"))
                        .setProperty(QStringLiteral("radius"), 150.0)
                        .setProperty(QStringLiteral("anchor"), QPointF(0.4, 0.6)));
        r.patchEffect(EffectSpec::patch(QStringLiteral("animatedwidgets.spotlight"))
                          .setProperty(QStringLiteral("borderHighlight"), false));
        r.disableEffect(QStringLiteral("animatedwidgets.sheen"));

        r.setExtraValue(QStringLiteral("meshFill"),
                        QVariant::fromValue(SurfaceFill::meshGradient({
                            {QPointF(0.0, 0.0), QColor(QStringLiteral("#0ea5e9"))},
                            {QPointF(1.0, 1.0), QColor(QStringLiteral("#6366f1"))},
                        })));
        SurfaceFill::AuroraRibbon ribbon;
        ribbon.center = QPointF(0.4, 0.3);
        ribbon.radiusX = 0.7;
        ribbon.radiusY = 0.25;
        ribbon.angle = -15.0;
        ribbon.color = QColor(56, 189, 248, 120);
        r.setExtraValue(QStringLiteral("auroraFill"),
                        QVariant::fromValue(SurfaceFill::auroraGradient(QColor(QStringLiteral("#0f172a")), {ribbon})));
        r.setExtraToken(QStringLiteral("accentToken"), TokenRef::of(TokenId::Accent));
        r.clearExtra(QStringLiteral("clearedKey"));
    });

    const ThemeSnapshotPtr originalSnap = original.snapshot();
    QVERIFY(originalSnap);
    QVERIFY(LegacyThemeBridge::validate(*originalSnap, &schemas).isEmpty());

    QVector<StyleValidationError> encodeErrors;
    const QByteArray json = ThemeCodec::themeToJson(original, QJsonDocument::Compact, &encodeErrors);
    QVERIFY(!json.isEmpty());
    QVERIFY(encodeErrors.isEmpty());

    QVector<StyleValidationError> decodeErrors;
    const Theme decoded = ThemeCodec::themeFromJson(json, &schemas, &decodeErrors);
    QVERIFY2(decoded.isValid(), decodeErrors.isEmpty() ? "Decode failed" : qPrintable(decodeErrors.first().message));
    QVERIFY(decodeErrors.isEmpty());
    QCOMPARE(decoded, original);

    StyleResolveInput origInput;
    origInput.target = StyleSelector::parse(QStringLiteral("button:filled.primary"));
    origInput.globalTheme = originalSnap;
    origInput.effectSchemas = &schemas;
    origInput.supportsShadowPatch = true;

    StyleResolveInput decInput = origInput;
    decInput.globalTheme = decoded.snapshot();

    const StyleResolveResult origRes = StyleResolver::resolve(origInput);
    const StyleResolveResult decRes = StyleResolver::resolve(decInput);
    QVERIFY(origRes.ok);
    QVERIFY(decRes.ok);
    QCOMPARE(decRes.style, origRes.style);
}

void ThemeCodecTest::roundTripThemePatch() {
    const EffectSchemaTable schemas = makeTestEffectSchemas();
    const ThemeTokens tokens = ThemeTokens::dark();

    ThemePatch patch;
    patch.rule(QStringLiteral("card")).glass().blurRadius = 14.0;
    patch.rule(QStringLiteral("card")).shadow().radius = 22;
    patch.rule(QStringLiteral("card")).patchEffect(
        QStringLiteral("animatedwidgets.spotlight"),
        {{QStringLiteral("radius"), 180.0}});
    patch.rule(QStringLiteral("card")).removeEffect(QStringLiteral("animatedwidgets.sheen"));

    QVector<StyleValidationError> encodeErrors;
    const QByteArray json = ThemeCodec::patchToJson(patch, QJsonDocument::Indented, &encodeErrors);
    QVERIFY(!json.isEmpty());
    QVERIFY(encodeErrors.isEmpty());

    bool ok = false;
    QVector<StyleValidationError> decodeErrors;
    const ThemePatch decoded = ThemeCodec::patchFromJson(json, &schemas, &tokens, &ok, &decodeErrors);
    QVERIFY2(ok, decodeErrors.isEmpty() ? "Patch decode failed" : qPrintable(decodeErrors.first().message));
    QVERIFY(decodeErrors.isEmpty());
    QCOMPARE(decoded, patch);
}

void ThemeCodecTest::losslessNumericTypesAndReservedKeyMaps() {
    const EffectSchemaTable schemas = makeTestEffectSchemas();

    constexpr qint64 kBigSigned = 9007199254740993LL; // 2^53 + 1, not representable exactly as IEEE 754 double
    constexpr quint64 kBigUnsigned = 18446744073709551615ULL;
    constexpr uint kMaxUInt = 4294967295U;
    constexpr short kShortVal = -12345;
    constexpr ushort kUShortVal = 54321;
    constexpr float kFloatVal = 1.25f;
    constexpr float kFloatMax = std::numeric_limits<float>::max();
    constexpr float kFloatLowest = std::numeric_limits<float>::lowest();
    constexpr double kDoubleVal = 3.141592653589793;

    QVariantMap tokenLookalike;
    tokenLookalike.insert(QStringLiteral("token"), QStringLiteral("accent"));

    QVariantMap customTokenLookalike;
    customTokenLookalike.insert(QStringLiteral("customToken"), QStringLiteral("brandTint"));

    QVariantMap typeTagLookalike;
    typeTagLookalike.insert(QStringLiteral("$type"), QStringLiteral("custom"));
    typeTagLookalike.insert(QStringLiteral("value"), 7);

    QVariantMap nestedMap;
    nestedMap.insert(QStringLiteral("tokenMap"), tokenLookalike);
    nestedMap.insert(QStringLiteral("typeTagMap"), typeTagLookalike);
    nestedMap.insert(QStringLiteral("bigSigned"), QVariant::fromValue(kBigSigned));

    Theme original = LegacyThemeBridge::makeLight(QStringLiteral("lossless-variants"));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("i64"), QVariant::fromValue(kBigSigned));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("u64"), QVariant::fromValue(kBigUnsigned));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("u32"), QVariant::fromValue(kMaxUInt));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("i16"), QVariant::fromValue(kShortVal));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("u16"), QVariant::fromValue(kUShortVal));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("f32"), QVariant::fromValue(kFloatVal));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("f32Max"), QVariant::fromValue(kFloatMax));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("f32Lowest"), QVariant::fromValue(kFloatLowest));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("f64"), QVariant::fromValue(kDoubleVal));
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("literalTokenMap"), tokenLookalike);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("literalCustomTokenMap"), customTokenLookalike);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("literalTypeTagMap"), typeTagLookalike);
    LegacyThemeBridge::setCustomToken(original, QStringLiteral("nested"), nestedMap);

    LegacyThemeBridge::editRule(original, QStringLiteral("button:filled"), [&](StyleRulePatch& r) {
        QVariantMap rendererProps;
        rendererProps.insert(QStringLiteral("id64"), QVariant::fromValue(kBigSigned));
        rendererProps.insert(QStringLiteral("u64"), QVariant::fromValue(kBigUnsigned));
        rendererProps.insert(QStringLiteral("u32"), QVariant::fromValue(kMaxUInt));
        rendererProps.insert(QStringLiteral("literalToken"), tokenLookalike);
        rendererProps.insert(QStringLiteral("literalTypeTag"), typeTagLookalike);
        r.setRenderer(RendererSpec::registered(QStringLiteral("custom.typed"), rendererProps));

        r.setExtraValue(QStringLiteral("extraI64"), QVariant::fromValue(kBigSigned));
        r.setExtraValue(QStringLiteral("extraLiteralToken"), tokenLookalike);
        r.setExtraValue(QStringLiteral("extraLiteralTypeTag"), typeTagLookalike);

        // Top-level effect property token shorthand must continue to decode as TokenRef.
        r.addEffect(EffectSpec::add(QStringLiteral("animatedwidgets.sheen"))
                        .setTokenProperty(QStringLiteral("color"), TokenRef::of(TokenId::Accent)));
    });

    const ThemeSnapshotPtr originalSnap = original.snapshot();
    QVERIFY(originalSnap);
    QVERIFY(LegacyThemeBridge::validate(*originalSnap, &schemas).isEmpty());

    QVector<StyleValidationError> encodeErrors;
    const QByteArray json = ThemeCodec::themeToJson(original, QJsonDocument::Compact, &encodeErrors);
    QVERIFY(!json.isEmpty());
    QVERIFY(encodeErrors.isEmpty());

    QVector<StyleValidationError> decodeErrors;
    const Theme decoded = ThemeCodec::themeFromJson(json, &schemas, &decodeErrors);
    QVERIFY2(decoded.isValid(), decodeErrors.isEmpty() ? "Decode failed" : qPrintable(decodeErrors.first().message));
    QVERIFY(decodeErrors.isEmpty());
    QCOMPARE(decoded, original);

    const ThemeTokens* decodedTokens = LegacyThemeBridge::tokens(decoded);
    QVERIFY(decodedTokens);
    const auto& custom = decodedTokens->customTokens;
    QCOMPARE(custom.value(QStringLiteral("i64")).userType(), int(QMetaType::LongLong));
    QCOMPARE(custom.value(QStringLiteral("i64")).toLongLong(), kBigSigned);
    QCOMPARE(custom.value(QStringLiteral("u64")).userType(), int(QMetaType::ULongLong));
    QCOMPARE(custom.value(QStringLiteral("u64")).toULongLong(), kBigUnsigned);
    QCOMPARE(custom.value(QStringLiteral("u32")).userType(), int(QMetaType::UInt));
    QCOMPARE(custom.value(QStringLiteral("u32")).toUInt(), kMaxUInt);
    QCOMPARE(custom.value(QStringLiteral("i16")).userType(), int(QMetaType::Short));
    QCOMPARE(custom.value(QStringLiteral("i16")).value<short>(), kShortVal);
    QCOMPARE(custom.value(QStringLiteral("u16")).userType(), int(QMetaType::UShort));
    QCOMPARE(custom.value(QStringLiteral("u16")).value<ushort>(), kUShortVal);
    QCOMPARE(custom.value(QStringLiteral("f32")).userType(), int(QMetaType::Float));
    QCOMPARE(custom.value(QStringLiteral("f32")).toFloat(), kFloatVal);
    QCOMPARE(custom.value(QStringLiteral("f32Max")).userType(), int(QMetaType::Float));
    QCOMPARE(custom.value(QStringLiteral("f32Max")).toFloat(), kFloatMax);
    QCOMPARE(custom.value(QStringLiteral("f32Lowest")).userType(), int(QMetaType::Float));
    QCOMPARE(custom.value(QStringLiteral("f32Lowest")).toFloat(), kFloatLowest);
    QCOMPARE(custom.value(QStringLiteral("f64")).userType(), int(QMetaType::Double));
    QCOMPARE(custom.value(QStringLiteral("f64")).toDouble(), kDoubleVal);

    QCOMPARE(custom.value(QStringLiteral("literalTokenMap")).userType(), int(QMetaType::QVariantMap));
    QCOMPARE(custom.value(QStringLiteral("literalTokenMap")).toMap(), tokenLookalike);
    QCOMPARE(custom.value(QStringLiteral("literalCustomTokenMap")).userType(), int(QMetaType::QVariantMap));
    QCOMPARE(custom.value(QStringLiteral("literalCustomTokenMap")).toMap(), customTokenLookalike);
    QCOMPARE(custom.value(QStringLiteral("literalTypeTagMap")).userType(), int(QMetaType::QVariantMap));
    QCOMPARE(custom.value(QStringLiteral("literalTypeTagMap")).toMap(), typeTagLookalike);

    const QVariantMap decodedNested = custom.value(QStringLiteral("nested")).toMap();
    QCOMPARE(decodedNested.value(QStringLiteral("tokenMap")).toMap(), tokenLookalike);
    QCOMPARE(decodedNested.value(QStringLiteral("typeTagMap")).toMap(), typeTagLookalike);
    QCOMPARE(decodedNested.value(QStringLiteral("bigSigned")).userType(), int(QMetaType::LongLong));
    QCOMPARE(decodedNested.value(QStringLiteral("bigSigned")).toLongLong(), kBigSigned);

    const ThemePatch* decodedRules = LegacyThemeBridge::rules(decoded);
    QVERIFY(decodedRules);
    const StyleRulePatch* buttonRule = decodedRules->findRule(StyleSelector::parse(QStringLiteral("button:filled")));
    QVERIFY(buttonRule);
    QVERIFY(buttonRule->renderer().isSet());
    const QVariantMap decodedRendererProps = buttonRule->renderer().value().properties;
    QCOMPARE(decodedRendererProps.value(QStringLiteral("id64")).userType(), int(QMetaType::LongLong));
    QCOMPARE(decodedRendererProps.value(QStringLiteral("id64")).toLongLong(), kBigSigned);
    QCOMPARE(decodedRendererProps.value(QStringLiteral("u64")).userType(), int(QMetaType::ULongLong));
    QCOMPARE(decodedRendererProps.value(QStringLiteral("u64")).toULongLong(), kBigUnsigned);
    QCOMPARE(decodedRendererProps.value(QStringLiteral("u32")).userType(), int(QMetaType::UInt));
    QCOMPARE(decodedRendererProps.value(QStringLiteral("u32")).toUInt(), kMaxUInt);
    QCOMPARE(decodedRendererProps.value(QStringLiteral("literalToken")).userType(), int(QMetaType::QVariantMap));
    QCOMPARE(decodedRendererProps.value(QStringLiteral("literalToken")).toMap(), tokenLookalike);
    QCOMPARE(decodedRendererProps.value(QStringLiteral("literalTypeTag")).userType(), int(QMetaType::QVariantMap));
    QCOMPARE(decodedRendererProps.value(QStringLiteral("literalTypeTag")).toMap(), typeTagLookalike);

    const auto& extras = buttonRule->extras();
    QVERIFY(extras.value(QStringLiteral("extraI64")).isSet());
    QCOMPARE(extras.value(QStringLiteral("extraI64")).value().value().userType(), int(QMetaType::LongLong));
    QCOMPARE(extras.value(QStringLiteral("extraI64")).value().value().toLongLong(), kBigSigned);
    QCOMPARE(extras.value(QStringLiteral("extraLiteralToken")).value().value().userType(), int(QMetaType::QVariantMap));
    QCOMPARE(extras.value(QStringLiteral("extraLiteralToken")).value().value().toMap(), tokenLookalike);
    QCOMPARE(extras.value(QStringLiteral("extraLiteralTypeTag")).value().value().userType(), int(QMetaType::QVariantMap));
    QCOMPARE(extras.value(QStringLiteral("extraLiteralTypeTag")).value().value().toMap(), typeTagLookalike);

    QCOMPARE(int(buttonRule->effects().size()), 1);
    const QVariant effectColorProp = buttonRule->effects().first().properties.value(QStringLiteral("color"));
    QCOMPARE(effectColorProp.userType(), qMetaTypeId<TokenRef>());
    QCOMPARE(effectColorProp.value<TokenRef>(), TokenRef::of(TokenId::Accent));

    // Invalid tagged integer and out-of-range float payloads must fail with exact field diagnostics.
    const QByteArray invalidNumJson = R"({
        "version": 1,
        "id": "bad-num",
        "tokens": {
            "custom": {
                "overflowI64": { "$type": "int64", "value": "999999999999999999999999999" },
                "negUInt": { "$type": "uint", "value": "-1" },
                "overflowFloat": { "$type": "float", "value": 1e100 },
                "underflowFloat": { "$type": "float", "value": -1e100 }
            }
        }
    })";
    QVector<StyleValidationError> numErrors;
    QVERIFY(!ThemeCodec::themeFromJson(invalidNumJson, &schemas, &numErrors).isValid());
    bool sawI64Err = false;
    bool sawUIntErr = false;
    bool sawOverflowFloat = false;
    bool sawUnderflowFloat = false;
    for (const StyleValidationError& err : numErrors) {
        if (err.field == QLatin1String("tokens.custom.overflowI64"))
            sawI64Err = true;
        if (err.field == QLatin1String("tokens.custom.negUInt"))
            sawUIntErr = true;
        if (err.field == QLatin1String("tokens.custom.overflowFloat"))
            sawOverflowFloat = true;
        if (err.field == QLatin1String("tokens.custom.underflowFloat"))
            sawUnderflowFloat = true;
    }
    QVERIFY(sawI64Err);
    QVERIFY(sawUIntErr);
    QVERIFY(sawOverflowFloat);
    QVERIFY(sawUnderflowFloat);
}

void ThemeCodecTest::validationErrorsLocateExactFields() {
    const EffectSchemaTable schemas = makeTestEffectSchemas();

    // 1. Malformed JSON
    {
        QVector<StyleValidationError> errors;
        const Theme result = ThemeCodec::themeFromJson(QByteArrayLiteral("{not json"), &schemas, &errors);
        QVERIFY(!result.isValid());
        QVERIFY(!errors.isEmpty());
        QCOMPARE(errors.first().field, QStringLiteral("$"));
    }

    // 2. Unsupported schema version & unknown top-level key
    {
        const QByteArray json = R"({
            "version": 99,
            "id": "bad-ver",
            "extraTopLevel": true
        })";
        QVector<StyleValidationError> errors;
        const Theme result = ThemeCodec::themeFromJson(json, &schemas, &errors);
        QVERIFY(!result.isValid());
        bool sawVersion = false;
        bool sawExtra = false;
        for (const StyleValidationError& err : errors) {
            if (err.field == QLatin1String("version")) sawVersion = true;
            if (err.field == QLatin1String("extraTopLevel")) sawExtra = true;
        }
        QVERIFY(sawVersion);
        QVERIFY(sawExtra);
    }

    // 3. Unknown effect ID, misspelled property, invalid enum, out-of-range value, missing custom token
    {
        const QByteArray json = R"({
            "version": 1,
            "id": "bad-effects",
            "rules": {
                "button:filled": {
                    "surface": {
                        "background": {
                            "normal": { "customToken": "doesNotExist" }
                        }
                    },
                    "effects": [
                        {
                            "operation": "add",
                            "effectId": "animatedwidgets.unknown"
                        },
                        {
                            "operation": "add",
                            "effectId": "animatedwidgets.sheen",
                            "properties": {
                                "typoProp": 123,
                                "duration": 99999,
                                "trigger": "InvalidEnumName"
                            }
                        }
                    ]
                }
            }
        })";
        QVector<StyleValidationError> errors;
        const Theme result = ThemeCodec::themeFromJson(json, &schemas, &errors);
        QVERIFY(!result.isValid());

        bool sawMissingToken = false;
        bool sawUnknownEffect = false;
        bool sawTypoProp = false;
        bool sawRangeErr = false;
        bool sawEnumErr = false;
        for (const StyleValidationError& err : errors) {
            QCOMPARE(err.themeId, QStringLiteral("bad-effects"));
            if (err.selector == QLatin1String("button:filled") && err.tokenKey == QLatin1String("doesNotExist"))
                sawMissingToken = true;
            if (err.effectId == QLatin1String("animatedwidgets.unknown"))
                sawUnknownEffect = true;
            if (err.field == QLatin1String("effects.animatedwidgets.sheen.typoProp"))
                sawTypoProp = true;
            if (err.field == QLatin1String("effects.animatedwidgets.sheen.duration"))
                sawRangeErr = true;
            if (err.field == QLatin1String("effects.animatedwidgets.sheen.trigger"))
                sawEnumErr = true;
        }
        QVERIFY(sawMissingToken);
        QVERIFY(sawUnknownEffect);
        QVERIFY(sawTypoProp);
        QVERIFY(sawRangeErr);
        QVERIFY(sawEnumErr);
    }
}

void ThemeCodecTest::rejectsNonSerializableRuntimeEntities() {
    // 1. Runtime-only renderer handle cannot be serialized
    {
        Theme theme = LegacyThemeBridge::makeLight(QStringLiteral("runtime-renderer"));
        LegacyThemeBridge::editRule(theme, QStringLiteral("button:filled"))
            .setRenderer(RendererSpec::runtimeHandle(0x1234));
        QVERIFY(theme.isValid());

        QVector<StyleValidationError> errors;
        const QByteArray json = ThemeCodec::themeToJson(theme, QJsonDocument::Compact, &errors);
        QVERIFY(json.isEmpty());
        QVERIFY(!errors.isEmpty());
        QCOMPARE(errors.first().field, QStringLiteral("renderer"));
    }

    // 2. In-memory QPixmap image fill without imageSource cannot be serialized
    {
        QImage img(4, 4, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::red);
        SurfaceFill rawImg = SurfaceFill::fromImage(QString());
        rawImg.setImageSource(QString());
        // Build a ThemePatch directly containing an Image fill with empty source
        ThemePatch patch;
        patch.rule(QStringLiteral("card")).surface().background.normal = rawImg;

        QVector<StyleValidationError> errors;
        const QByteArray json = ThemeCodec::patchToJson(patch, QJsonDocument::Compact, &errors);
        QVERIFY(json.isEmpty());
        QVERIFY(!errors.isEmpty());
        QCOMPARE(errors.first().field, QStringLiteral("surface.background.normal"));
    }
}

void ThemeCodecTest::rejectsV2SparseAndMixedThemesInV1Codec() {
    // D-045: V1 ThemeCodec must reject pure V2 and mixed themes instead of silently dropping V2 fields.
    {
        const Theme blankV2 = Theme::create(QStringLiteral("BlankOcean"));
        QVector<StyleValidationError> errors;
        QVERIFY(ThemeCodec::themeToJsonObject(blankV2, &errors).isEmpty());
        QVERIFY(!errors.isEmpty());
        QCOMPARE(errors.first().field, QStringLiteral("version"));
        QVERIFY(ThemeCodec::themeToJson(blankV2, QJsonDocument::Compact, &errors).isEmpty());
        QVERIFY(!errors.isEmpty());
    }

    {
        Theme pureV2 = Theme::create(QStringLiteral("Ocean")).setCornerRadius(17);
        pureV2.add(GlassStyle().setBlurRadius(12.0));
        QVector<StyleValidationError> errors;
        QVERIFY(ThemeCodec::themeToJson(pureV2, QJsonDocument::Compact, &errors).isEmpty());
        bool sawGlobal = false;
        bool sawEffects = false;
        bool sawVersion = false;
        for (const StyleValidationError& err : errors) {
            if (err.field == QLatin1String("globalProperties"))
                sawGlobal = true;
            if (err.field == QLatin1String("effects"))
                sawEffects = true;
            if (err.field == QLatin1String("version"))
                sawVersion = true;
        }
        QVERIFY(sawGlobal);
        QVERIFY(sawEffects);
        QVERIFY(sawVersion);
    }

    {
        Theme mixed = LegacyThemeBridge::makeLight(QStringLiteral("MixedV1V2"));
        mixed.setCornerRadius(17);
        mixed.hover().setAccentColor(QColor(QStringLiteral("#38bdf8")));
        mixed.add(FilledButtonStyle().setCornerRadius(14));
        mixed.add(GlassStyle().setBlurRadius(10.0));

        QVector<StyleValidationError> errors;
        QVERIFY(ThemeCodec::themeToJsonObject(mixed, &errors).isEmpty());
        bool sawGlobal = false;
        bool sawGlobalStates = false;
        bool sawWidgets = false;
        bool sawEffects = false;
        for (const StyleValidationError& err : errors) {
            if (err.field == QLatin1String("globalProperties"))
                sawGlobal = true;
            if (err.field == QLatin1String("globalStateProperties"))
                sawGlobalStates = true;
            if (err.field == QLatin1String("widgets"))
                sawWidgets = true;
            if (err.field == QLatin1String("effects"))
                sawEffects = true;
        }
        QVERIFY(sawGlobal);
        QVERIFY(sawGlobalStates);
        QVERIFY(sawWidgets);
        QVERIFY(sawEffects);
    }

    // Legacy payload with ColorScheme::Unspecified cannot be represented losslessly by V1 boolean isDark.
    {
        Theme unspecifiedScheme = LegacyThemeBridge::makeLight(QStringLiteral("LegacyUnspecifiedScheme"));
        unspecifiedScheme.setColorScheme(Inherit);
        QCOMPARE(unspecifiedScheme.colorScheme(), ColorScheme::Unspecified);

        QVector<StyleValidationError> objErrors;
        QVERIFY(ThemeCodec::themeToJsonObject(unspecifiedScheme, &objErrors).isEmpty());
        QVERIFY(!objErrors.isEmpty());
        QCOMPARE(objErrors.first().field, QStringLiteral("colorScheme"));

        QVector<StyleValidationError> jsonErrors;
        QVERIFY(ThemeCodec::themeToJson(unspecifiedScheme, QJsonDocument::Compact, &jsonErrors).isEmpty());
        QVERIFY(!jsonErrors.isEmpty());
        QCOMPARE(jsonErrors.first().field, QStringLiteral("colorScheme"));
    }

    // Legacy payload with explicit empty nativeStyleSheet must preserve field presence across both entry points.
    {
        Theme explicitEmptyQss = LegacyThemeBridge::makeLight(QStringLiteral("LegacyExplicitEmptyQss"));
        explicitEmptyQss.setNativeStyleSheet(QString());
        QVERIFY(explicitEmptyQss.hasNativeStyleSheet());
        QVERIFY(explicitEmptyQss.nativeStyleSheet().isEmpty());

        QVector<StyleValidationError> objErrors;
        const QJsonObject encodedObj = ThemeCodec::themeToJsonObject(explicitEmptyQss, &objErrors);
        QVERIFY(!encodedObj.isEmpty());
        QVERIFY(objErrors.isEmpty());
        QVERIFY(encodedObj.contains(QStringLiteral("nativeStyleSheet")));
        QCOMPARE(encodedObj.value(QStringLiteral("nativeStyleSheet")).toString(), QString());

        QVector<StyleValidationError> decodeObjErrors;
        const Theme decodedFromObj = ThemeCodec::themeFromJsonObject(encodedObj, nullptr, &decodeObjErrors);
        QVERIFY(decodedFromObj.isValid());
        QVERIFY(decodeObjErrors.isEmpty());
        QVERIFY(decodedFromObj.hasNativeStyleSheet());
        QVERIFY(decodedFromObj.nativeStyleSheet().isEmpty());
        QCOMPARE(decodedFromObj, explicitEmptyQss);

        QVector<StyleValidationError> jsonErrors;
        const QByteArray encodedJson = ThemeCodec::themeToJson(explicitEmptyQss, QJsonDocument::Compact, &jsonErrors);
        QVERIFY(!encodedJson.isEmpty());
        QVERIFY(jsonErrors.isEmpty());

        QVector<StyleValidationError> decodeJsonErrors;
        const Theme decodedFromJson = ThemeCodec::themeFromJson(encodedJson, nullptr, &decodeJsonErrors);
        QVERIFY(decodedFromJson.isValid());
        QVERIFY(decodeJsonErrors.isEmpty());
        QVERIFY(decodedFromJson.hasNativeStyleSheet());
        QVERIFY(decodedFromJson.nativeStyleSheet().isEmpty());
        QCOMPARE(decodedFromJson, explicitEmptyQss);

        // Unset nativeStyleSheet remains omitted and decodes with hasNativeStyleSheet() == false.
        const Theme unsetQss = LegacyThemeBridge::makeLight(QStringLiteral("LegacyUnsetQss"));
        QVERIFY(!unsetQss.hasNativeStyleSheet());
        const QJsonObject unsetObj = ThemeCodec::themeToJsonObject(unsetQss, &objErrors);
        QVERIFY(!unsetObj.isEmpty());
        QVERIFY(!unsetObj.contains(QStringLiteral("nativeStyleSheet")));
        const Theme decodedUnset = ThemeCodec::themeFromJsonObject(unsetObj, nullptr, &decodeObjErrors);
        QVERIFY(decodedUnset.isValid());
        QVERIFY(!decodedUnset.hasNativeStyleSheet());
        QCOMPARE(decodedUnset, unsetQss);
    }
}

QTEST_GUILESS_MAIN(ThemeCodecTest)

#include "tstthemecodec.moc"
