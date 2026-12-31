#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/themecodec.h"
#include "animatedwidgets/style/themepresets.h"

#include <QTemporaryDir>
#include <QtTest>

#include <limits>

using namespace animatedwidgets;

class ThemeCodecTest : public QObject {
    Q_OBJECT

private slots:
    void roundTripBuiltInThemes();
    void decodePreservesSharedInput();
    void resourceFileAndMemoryPreserveEffectOrder();
    void roundTripRichCustomThemeAndResolveMatch();
    void losslessNumericTypesAndReservedKeyMaps();
    void validationErrorsLocateExactFields();
    void rejectsNonSerializableRuntimeEntities();
    void deferredExtensionsAndStrictMode();
};

void ThemeCodecTest::roundTripBuiltInThemes() {
    for (const auto& theme : {ThemePresets::light(), ThemePresets::dark(), Theme::create(QStringLiteral("empty"))}) {
        ThemeLoadError error;
        const auto bytes = theme.toJson(QJsonDocument::Compact, &error);
        QVERIFY2(!bytes.isEmpty(), qPrintable(error.message()));
        const auto loaded = Theme::fromJson(bytes, ThemeLoadMode::Strict, &error);
        QVERIFY2(loaded.isValid(), qPrintable(error.message()));
        QCOMPARE(loaded.toJson(QJsonDocument::Compact), bytes);
    }
}

void ThemeCodecTest::decodePreservesSharedInput() {
    const auto document = QJsonDocument::fromJson(R"({
        "version": 2, "name": "Ocean", "colorScheme": "dark", "nativeStyleSheet": "QLabel { color: blue; }",
        "widgets": {"FilledButton": {"roles": {"primary": {
            "effects": [{"type": "sheen", "enabled": true, "zOrder": 2, "duration": 500}],
            "renderer": null, "states": {"hover": {"backgroundColor": "#027abc"}}
        }}}}
    })");
    QVERIFY(document.isObject());
    const auto original = document.toJson(QJsonDocument::Compact);
    const auto shared = document.object();
    const auto theme = ThemeCodec::themeFromJsonObject(shared);
    QVERIFY(theme.isValid());
    QCOMPARE(QJsonDocument(shared).toJson(QJsonDocument::Compact), original);
    QCOMPARE(document.toJson(QJsonDocument::Compact), original);
}

void ThemeCodecTest::resourceFileAndMemoryPreserveEffectOrder() {
    const auto path = QStringLiteral(":/themes/layered.json");
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto memory = Theme::fromJson(file.readAll(), ThemeLoadMode::Strict);
    QVERIFY(memory.isValid());
    const auto resource = Theme::load(path);
    QCOMPARE(resource, memory);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto disk = dir.filePath(QStringLiteral("roundtrip.json"));
    QVERIFY(resource.save(disk));
    const auto loaded = Theme::load(disk);
    QCOMPARE(loaded, memory);
    StyleResolveInputV2 input;
    input.typeChain = QStringList{ButtonStyle::staticWidgetType()};
    input.globalTheme = loaded.snapshot();
    const auto result = StyleResolverV2::resolve(input);
    QVERIFY(result.ok);
    const auto& effects = result.style.resolvedEffects;
    QCOMPARE(effects.size(), 2);
    QCOMPARE(effects.at(0).effectId, QStringLiteral("spotlight"));
    QCOMPARE(effects.at(0).properties.value(QStringLiteral("radius")).toDouble(), 150.0);
    QCOMPARE(effects.at(1).effectId, QStringLiteral("sheen"));
    QCOMPARE(effects.at(0).zOrder, effects.at(1).zOrder);
}

void ThemeCodecTest::roundTripRichCustomThemeAndResolveMatch() {
    Theme original = Theme::create(QStringLiteral("custom-aurora"), ThemePresets::dark());
    SurfaceFill imgFill = SurfaceFill::fromImage(QStringLiteral(":/textures/card.png"),
                                                 SurfaceFill::ImageFillMode::NinePatch,
                                                 QMargins(4, 5, 6, 7), 0.85);
    imgFill.setImageOverlay(QColor(15, 23, 42, 64));
    imgFill.setGrainStrength(0.15);
    imgFill.setGrainScale(1.5);
    original.setNativeStyleSheet(QStringLiteral("QLabel { color: #f8fafc; }"));
    original.setEasingCurve(QEasingCurve::InOutQuad).setHoverIntensity(-0.3);
    original.add(ShadowStyle().setOffset(QPointF(1.25, 2.5)).setBlurRadius(18));
    FilledButtonStyle button(QStringLiteral("hero"));
    button.setBackgroundColor(imgFill);
    button.hover().checked().setBackgroundColor(QColor(30, 45, 60));
    button.add(SheenStyle().setDuration(750).setColor(QColor(56, 189, 248, 180)));
    button.add(GlassStyle().setEnabled(true).setBlurRadius(9.0));
    original.add(button);
    ThemeLoadError error;
    const auto bytes = original.toJson(QJsonDocument::Compact, &error);
    QVERIFY2(!bytes.isEmpty(), qPrintable(error.message()));
    const auto loaded = Theme::fromJson(bytes, ThemeLoadMode::Strict, &error);
    QVERIFY2(loaded.isValid(), qPrintable(error.message()));
    QCOMPARE(loaded.nativeStyleSheet(), original.nativeStyleSheet());
    QCOMPARE(loaded.toJson(QJsonDocument::Compact), bytes);
    StyleResolveInputV2 input;
    input.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
    input.role = QStringLiteral("hero");
    input.globalTheme = original.snapshot();
    const auto expected = StyleResolverV2::resolve(input);
    input.globalTheme = loaded.snapshot();
    const auto actual = StyleResolverV2::resolve(input);
    QVERIFY(expected.ok && actual.ok);
    QCOMPARE(actual.style.backgroundFill({}), expected.style.backgroundFill({}));
    QCOMPARE(actual.style.glass.blurRadius, 9.0);
    QVERIFY(actual.style.findResolvedEffect(SheenStyle::staticEffectId()));
    QVERIFY(StyleDiffV2::compute(expected.style, actual.style).isEmpty());
}

void ThemeCodecTest::losslessNumericTypesAndReservedKeyMaps() {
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

    QVariantMap properties;
    properties.insert(QStringLiteral("i64"), QVariant::fromValue(kBigSigned));
    properties.insert(QStringLiteral("u64"), QVariant::fromValue(kBigUnsigned));
    properties.insert(QStringLiteral("u32"), QVariant::fromValue(kMaxUInt));
    properties.insert(QStringLiteral("i16"), QVariant::fromValue(kShortVal));
    properties.insert(QStringLiteral("u16"), QVariant::fromValue(kUShortVal));
    properties.insert(QStringLiteral("f32"), QVariant::fromValue(kFloatVal));
    properties.insert(QStringLiteral("f32Max"), QVariant::fromValue(kFloatMax));
    properties.insert(QStringLiteral("f32Lowest"), QVariant::fromValue(kFloatLowest));
    properties.insert(QStringLiteral("f64"), QVariant::fromValue(kDoubleVal));
    properties.insert(QStringLiteral("literalTokenMap"), tokenLookalike);
    properties.insert(QStringLiteral("literalCustomTokenMap"), customTokenLookalike);
    properties.insert(QStringLiteral("literalTypeTagMap"), typeTagLookalike);
    properties.insert(QStringLiteral("nested"), nestedMap);
    const auto key = StyleTargetKey::make(FilledButtonStyle::staticWidgetType());
    WidgetStyleData button(key);
    button.setRenderer(RendererRef::byId(QStringLiteral("custom.typed"), properties));
    Theme original = Theme::create(QStringLiteral("lossless-variants"));
    original.addWidgetStyle(button);
    const auto decoded = Theme::fromJson(original.toJson()).snapshot();
    QVERIFY(decoded);
    const auto* rule = decoded->findWidgetStyle(key);
    QVERIFY(rule && rule->renderer());
    const QVariantMap custom = rule->renderer()->properties();
    QCOMPARE(custom, properties);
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

    for (const auto& invalid : {R"({"$type":"int64","value":"999999999999999999999999999"})",
                                R"({"$type":"uint","value":"-1"})", R"({"$type":"float","value":1e100})",
                                R"({"$type":"float","value":-1e100})"}) {
        const QByteArray bytes = QByteArray(R"({"version":2,"name":"bad","widgets":{"Button":{"renderer":{
            "type":"typed","properties":{"number":)") + invalid + "}}}}}";
        ThemeLoadError issue;
        QVERIFY(!Theme::fromJson(bytes, &issue).isValid());
        QCOMPARE(issue.path, QStringLiteral("widgets.Button.renderer.properties.number"));
    }
}

void ThemeCodecTest::validationErrorsLocateExactFields() {
    const QMap<QString, QByteArray> cases{
        {QStringLiteral("version"), R"({"version":1,"id":"legacy"})"},
        {QStringLiteral("iconSpacing"), R"({"version":2,"name":"bad","iconSpacing":4})"},
        {QStringLiteral("states.hover.cornerRadius"), R"({"version":2,"name":"bad","states":{"hover":{"cornerRadius":4}}})"},
        {QStringLiteral("widgets.Button.visible"), R"({"version":2,"name":"bad","widgets":{"Button":{"visible":true}}})"},
        {QStringLiteral("widgets.Button.roles.danger.states.hover.textColor"),
            R"({"version":2,"name":"bad","widgets":{"Button":{"roles":{"danger":{"states":{"hover":{"textColor":"#xyz"}}}}}}})"},
        {QStringLiteral("effects[0].duration"), R"({"version":2,"name":"bad","effects":[{"type":"sheen","duration":1}]})"}
    };
    for (auto it = cases.cbegin(); it != cases.cend(); ++it) {
        ThemeLoadError issue;
        QVERIFY(!Theme::fromJson(it.value(), &issue).isValid());
        QCOMPARE(issue.path, it.key());
        QVERIFY(!issue.value.isUndefined());
        QVERIFY(issue.message().contains(issue.path));
    }
    ThemeCodecContext empty;
    QVERIFY(Theme::fromJson(R"({"version":2,"name":"minimal","textColor":"#223344"})", empty).isValid());
}

void ThemeCodecTest::rejectsNonSerializableRuntimeEntities() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = dir.filePath(QStringLiteral("theme.json"));
    Theme good = ThemePresets::light();
    QVERIFY(good.save(path));
    ThemeLoadError issue;
    Theme invalid = Theme::create(QStringLiteral("bad"));
    WidgetStyleData rule(StyleTargetKey::make(ButtonStyle::staticWidgetType()));
    rule.setRenderer(RendererRef::runtimeHandle(0x1234));
    invalid.addWidgetStyle(rule);
    QVERIFY(!invalid.save(path, &issue));
    QCOMPARE(issue.path, QStringLiteral("widgets.Button.renderer"));
    rule.setRenderer(RendererRef::none());
    rule.setProperty(QStringLiteral("visible"), true);
    invalid.addWidgetStyle(rule);
    QVERIFY(!invalid.save(path, &issue));
    QCOMPARE(issue.path, QStringLiteral("widgets.Button.visible"));
    invalid = Theme::create(QStringLiteral("bad"));
    invalid.setGlobalProperty(QStringLiteral("version"), 1);
    QVERIFY(!invalid.save(path, &issue));
    QCOMPARE(issue.path, QStringLiteral("version"));
    invalid = Theme::create(QStringLiteral("image"));
    invalid.setBackgroundColor(SurfaceFill::fromImage(QString()));
    QVERIFY(!invalid.save(path, &issue));
    QCOMPARE(issue.path, QStringLiteral("backgroundColor"));
    QCOMPARE(Theme::load(path).toJson(), good.toJson());
}

void ThemeCodecTest::deferredExtensionsAndStrictMode() {
    const QByteArray json = R"({"version":2,"name":"late","widgets":{"Badge":{"level":7,"effects":[
        {"type":"spark","strength":3,"color":"#aa3344"}],"renderer":{"type":"custom"}}}})";
    ThemeLoadError issue;
    QVERIFY(!Theme::fromJson(json, ThemeLoadMode::Strict, &issue).isValid());
    QCOMPARE(issue.path, QStringLiteral("widgets.Badge"));
    const Theme loaded = Theme::fromJson(json, &issue);
    QVERIFY2(loaded.isValid(), qPrintable(issue.message()));
    QCOMPARE(QJsonDocument::fromJson(loaded.toJson()), QJsonDocument::fromJson(json));
    EffectSchema schema;
    schema.effectId = QStringLiteral("spark");
    schema.properties = {EffectPropertySchema::integer(QStringLiteral("strength"), 1, 0, 9),
                         EffectPropertySchema::color(QStringLiteral("color"), Qt::white)};
    EffectSchemaTable table;
    QVERIFY(table.registerSchema(schema));
    StyleResolveInputV2 input;
    input.typeChain = QStringList{QStringLiteral("Badge")};
    input.globalTheme = loaded.snapshot();
    input.effectSchemas = &table;
    const auto result = StyleResolverV2::resolve(input);
    QVERIFY(result.ok);
    const auto* effect = result.style.findResolvedEffect(schema.effectId);
    QVERIFY(effect);
    QCOMPARE(effect->properties.value(QStringLiteral("strength")).toInt(), 3);
    QCOMPARE(effect->properties.value(QStringLiteral("color")).value<QColor>(), QColor(0xaa3344));
}

QTEST_GUILESS_MAIN(ThemeCodecTest)
#include "tstthemecodec.moc"
