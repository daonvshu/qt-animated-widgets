#include "animatedwidgets/core/valuetransition.h"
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
};

void ButtonStateColorsTest::defaultFallbacks() {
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

QTEST_APPLESS_MAIN(ButtonStateColorsTest)

#include "tstbuttonstatecolors.moc"
