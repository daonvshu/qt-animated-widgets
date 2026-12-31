#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/utils/buttonstatecolors.h"
#include "animatedwidgets/utils/colortransitionutils.h"

#include <QtTest>

using namespace animatedwidgets;

class ButtonStateColorsTest : public QObject {
    Q_OBJECT

private slots:
    void defaultFallbacks();
    void explicitHoverFallbacks();
    void hoverOnlyFill();
    void premultipliedColorInterpolation();
    void resolverV2ButtonDerivationParityAndHoverSemantics();
};

void ButtonStateColorsTest::defaultFallbacks() {
    QCOMPARE(ButtonStateColorUtils::defaultActiveFill(), QColor(QStringLiteral("#3478f6")));
    const QColor normal("#808080");
    const ButtonStateColors colors{normal, {}, {}, {}, {}};

    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Normal, 15), normal);
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Hover, 15), normal.darker(115));
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Pressed, 15), normal.darker(130));
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Checked, 15), normal.darker(130));
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Disabled, 15), normal);
}

void ButtonStateColorsTest::explicitHoverFallbacks() {
    const QColor normal("#808080");
    const QColor hover("#3478f6");
    const QColor pressed("#123456");
    const ButtonStateColors colors{normal, hover, {}, {}, {}};

    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Hover, 15), hover);
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Pressed, 15), hover.darker(115));
    QCOMPARE(ButtonStateColorUtils::resolve(colors, ButtonState::Checked, 15), hover.darker(115));

    const ButtonStateColors withPressed{normal, hover, pressed, {}, {}};
    QCOMPARE(ButtonStateColorUtils::resolve(withPressed, ButtonState::Checked, 15), pressed);
}

void ButtonStateColorsTest::hoverOnlyFill() {
    const QColor active("#3478f6");
    const ButtonStateColors colors{active, {}, {}, {}, {}};
    QColor transparentActive = active;
    transparentActive.setAlpha(0);

    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(colors, ButtonState::Normal, 15), transparentActive);
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(colors, ButtonState::Hover, 15), active);
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(colors, ButtonState::Pressed, 15), active.darker(130));
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(colors, ButtonState::Checked, 15), active.darker(130));
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(colors, ButtonState::Disabled, 15), transparentActive);

    const QColor hover("#e9effb");
    const ButtonStateColors withHover{active, hover, {}, {}, QColor(Qt::transparent)};
    QColor transparentHover = hover;
    transparentHover.setAlpha(0);
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(withHover, ButtonState::Normal, 15), transparentHover);
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(withHover, ButtonState::Hover, 15), hover);
    QCOMPARE(ButtonStateColorUtils::resolveHoverOnly(withHover, ButtonState::Disabled, 15), transparentHover);
}

void ButtonStateColorsTest::premultipliedColorInterpolation() {
    const auto expectRgba = [](const QColor& actual, int r, int g, int b, int a) {
        QCOMPARE(actual.red(), r);
        QCOMPARE(actual.green(), g);
        QCOMPARE(actual.blue(), b);
        QCOMPARE(actual.alpha(), a);
    };

    const QColor opaqueRed(255, 0, 0, 255);
    const QColor opaqueBlue(0, 0, 255, 255);
    expectRgba(ColorTransitionUtils::interpolate(opaqueRed, opaqueBlue, 0.5), 128, 0, 128, 255);

    const QColor transparentBlue(52, 120, 246, 0);
    const QColor hoverGray(217, 217, 217, 255);
    expectRgba(ColorTransitionUtils::interpolate(transparentBlue, hoverGray, 0.5), 217, 217, 217, 128);
    expectRgba(ColorTransitionUtils::interpolate(hoverGray, transparentBlue, 0.5), 217, 217, 217, 128);

    const QColor semiRed(255, 0, 0, 102);
    const QColor semiBlue(0, 0, 255, 204);
    expectRgba(ColorTransitionUtils::interpolate(semiRed, semiBlue, 0.5), 85, 0, 170, 153);

    expectRgba(ColorTransitionUtils::interpolate(QColor(255, 0, 0, 0), transparentBlue, 0.5), 0, 0, 0, 0);
    expectRgba(ColorTransitionUtils::interpolate(QColor(), hoverGray, 0.5), 217, 217, 217, 128);
    expectRgba(ColorTransitionUtils::interpolate(hoverGray, QColor(), 0.5), 217, 217, 217, 128);

    expectRgba(ColorTransitionUtils::interpolate(transparentBlue, hoverGray, -0.25), 0, 0, 0, 0);
    expectRgba(ColorTransitionUtils::interpolate(transparentBlue, hoverGray, 1.25), 217, 217, 217, 255);

    ValueTransition transition;
    transition.setDuration(120);
    ColorTransitionUtils::configure(transition);
    ColorTransitionUtils::setTarget(transition, QColor(255, 0, 0, 0), true);
    ColorTransitionUtils::setTarget(transition, transparentBlue);
    QVERIFY(!transition.isRunning());
    QCOMPARE(transition.current().value<QColor>(), transparentBlue);
}

void ButtonStateColorsTest::resolverV2ButtonDerivationParityAndHoverSemantics() {
    // 1. StyleResolverV2 with AutoDerivationConfig::forButton(15) matches ButtonStateColorUtils::resolve().
    {
        const QColor normal(QStringLiteral("#808080"));
        const QColor explicitHover(QStringLiteral("#3478f6"));
        const QColor explicitPressed(QStringLiteral("#123456"));

        auto makeInput = [](const WidgetStyleData& defaults, const WidgetStyleData& overrides = {}) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
            in.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
                | StyleState::Focus | StyleState::Disabled;
            in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(),
                                                 StylePropertyNames::borderColor(),
                                                 StylePropertyNames::textColor()};
            in.defaults = defaults;
            in.instanceOverrides = overrides;
            in.autoDerivation = AutoDerivationConfig::forButton(15);
            return in;
        };

        WidgetStyleData normalDefaults;
        normalDefaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(normal)));
        normalDefaults.setProperty(StylePropertyNames::borderColor(), normal);
        const StyleResolveResultV2 resNormal = StyleResolverV2::resolve(makeInput(normalDefaults));
        QVERIFY(resNormal.ok);

        const ButtonStateColors legacyNormal{normal, {}, {}, {}, {}};
        QCOMPARE(resNormal.style.backgroundFill().solidColor(),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Normal, 15));
        QCOMPARE(resNormal.style.backgroundFill(StyleState::Hover).solidColor(),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Hover, 15));
        QCOMPARE(resNormal.style.backgroundFill(StyleState::Pressed).solidColor(),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Pressed, 15));
        QCOMPARE(resNormal.style.backgroundFill(StyleState::Checked).solidColor(),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Checked, 15));
        QCOMPARE(resNormal.style.borderColor(StyleState::Hover),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Hover, 15));
        QCOMPARE(resNormal.style.borderColor(StyleState::Pressed),
                 ButtonStateColorUtils::resolve(legacyNormal, ButtonState::Pressed, 15));

        WidgetStyleData withHover = normalDefaults;
        withHover.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(SurfaceFill::solid(explicitHover)));
        const StyleResolveResultV2 resHover = StyleResolverV2::resolve(makeInput(withHover));
        QVERIFY(resHover.ok);
        const ButtonStateColors legacyHover{normal, explicitHover, {}, {}, {}};
        QCOMPARE(resHover.style.backgroundFill(StyleState::Hover).solidColor(),
                 ButtonStateColorUtils::resolve(legacyHover, ButtonState::Hover, 15));
        QCOMPARE(resHover.style.backgroundFill(StyleState::Pressed).solidColor(),
                 ButtonStateColorUtils::resolve(legacyHover, ButtonState::Pressed, 15));
        QCOMPARE(resHover.style.backgroundFill(StyleState::Checked).solidColor(),
                 ButtonStateColorUtils::resolve(legacyHover, ButtonState::Checked, 15));

        WidgetStyleData withPressed = withHover;
        withPressed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                     QVariant::fromValue(SurfaceFill::solid(explicitPressed)));
        const StyleResolveResultV2 resPressed = StyleResolverV2::resolve(makeInput(withPressed));
        QVERIFY(resPressed.ok);
        const ButtonStateColors legacyPressed{normal, explicitHover, explicitPressed, {}, {}};
        QCOMPARE(resPressed.style.backgroundFill(StyleState::Checked).solidColor(),
                 ButtonStateColorUtils::resolve(legacyPressed, ButtonState::Checked, 15));
    }

    // 2. HoverButton semantic binding keeps Normal/Focus/Disabled transparent while deriving Hover/Pressed/Checked.
    {
        const QColor lightBg(QStringLiteral("#ffffff"));
        const QColor darkBg(QStringLiteral("#1e293b"));
        const QColor darkText(QStringLiteral("#f8fafc"));

        auto makeHoverInput = [](const ThemeSnapshotPtr& globalTheme) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{HoverButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
            in.semanticBindings = StyleResolverV2::standardButtonBindings(HoverButtonStyle::staticWidgetType());
            in.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
                | StyleState::Focus | StyleState::Disabled;
            in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
            in.defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
            in.defaults.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#3478f6")))));
            in.defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::none()));
            in.defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#202124")));
            in.globalTheme = globalTheme;
            in.autoDerivation = AutoDerivationConfig::forButton(15);
            return in;
        };

        // Light theme with positive hover/pressed intensities (darkens subtle hover pill from white background).
        Theme light = Theme::create(QStringLiteral("HoverLight"))
            .setBackgroundColor(lightBg)
            .setHoverIntensity(0.08)
            .setPressedIntensity(0.16);
        const StyleResolveResultV2 lightRes = StyleResolverV2::resolve(makeHoverInput(light.snapshot()));
        QVERIFY(lightRes.ok);
        QVERIFY(lightRes.style.backgroundFill().isEmpty());
        QVERIFY(lightRes.style.backgroundFill(StyleState::Focus).isEmpty());
        QVERIFY(lightRes.style.backgroundFill(StyleState::Disabled).isEmpty());
        QVERIFY(lightRes.style.backgroundFill(StyleState::Disabled | StyleState::Checked).isEmpty());
        QCOMPARE(lightRes.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(lightBg).withIntensity(0.08));
        QCOMPARE(lightRes.style.backgroundFill(StyleState::Hover | StyleState::Focus),
                 SurfaceFill::solid(lightBg).withIntensity(0.08));
        QCOMPARE(lightRes.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(lightBg).withIntensity(0.16));

        // Dark theme with negative intensity (lightens hover pill from dark slate background).
        Theme dark = Theme::create(QStringLiteral("HoverDark"))
            .setBackgroundColor(darkBg)
            .setTextColor(darkText)
            .setHoverIntensity(-0.15)
            .setPressedIntensity(-0.25);
        const StyleResolveResultV2 darkRes = StyleResolverV2::resolve(makeHoverInput(dark.snapshot()));
        QVERIFY(darkRes.ok);
        QVERIFY(darkRes.style.backgroundFill().isEmpty());
        QCOMPARE(darkRes.style.textColor(), darkText);
        QCOMPARE(darkRes.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkBg).withIntensity(-0.15));
        QCOMPARE(darkRes.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(darkBg).withIntensity(-0.25));

        // Zero intensity keeps exact base color on hover without darkening.
        Theme zero = Theme::create(QStringLiteral("HoverZero"))
            .setBackgroundColor(darkBg)
            .setHoverIntensity(0.0);
        const StyleResolveResultV2 zeroRes = StyleResolverV2::resolve(makeHoverInput(zero.snapshot()));
        QVERIFY(zeroRes.ok);
        QCOMPARE(zeroRes.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkBg));
    }
}

QTEST_APPLESS_MAIN(ButtonStateColorsTest)

#include "tstbuttonstatecolors.moc"
