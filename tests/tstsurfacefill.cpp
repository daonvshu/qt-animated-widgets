#include "animatedwidgets/buttons/borderedbutton.h"
#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/buttons/outlinebutton.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/inputs/compositelineedit.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/popups/defaultpopupmenustyle.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/scrollbars/overlayscrollbar.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider2.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/style/surfacefillpainter.h"
#include "animatedwidgets/style/surfacefilltransition.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/utils/imageblurutils.h"

#include <QHoverEvent>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QScrollArea>
#include <QtTest>

using namespace animatedwidgets;

class SurfaceFillTest : public QObject {
    Q_OBJECT

private slots:
    void cssRoundTrip();
    void painterMeshRadialAndNinePatch();
    void morphTransitionHandlesMeshAndRadial();
    void crossFadeHandlesReversalAndThirdState();
    void buttonIntegrationAndQssProperties();
    void otherWidgetsSurfaceFillIntegration();
    void auroraGradientAndGrain();
    void surfaceEffectSheenAndSpotlight();
    void controlsSurfaceFillIntegration();
    void surfacePipelineArchitecture();
    void surfacePipelineSafetyAndIntegration();
};

void SurfaceFillTest::cssRoundTrip() {
    bool ok = false;
    QVERIFY(SurfaceFill::fromCssString(QString(), &ok).isEmpty());
    QVERIFY(ok);
    QVERIFY(SurfaceFill::fromCssString(QStringLiteral("none"), &ok).isEmpty());
    QVERIFY(ok);

    const SurfaceFill solid = SurfaceFill::solid(QColor(30, 60, 90, 200), 0.75);
    const SurfaceFill parsedSolid = SurfaceFill::fromCssString(solid.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedSolid, solid);

    const SurfaceFill linear = SurfaceFill::linearGradient(
        135.0, {{0.0, QColor(QStringLiteral("#667eea"))}, {0.5, QColor(QStringLiteral("#6b5ce7"))}, {1.0, QColor(QStringLiteral("#764ba2"))}}, 0.9);
    QVERIFY(linear.isGradient());
    const SurfaceFill parsedLinear = SurfaceFill::fromCssString(linear.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedLinear, linear);

    const SurfaceFill keywordLinear = SurfaceFill::fromCssString(QStringLiteral("linear-gradient(to right, #ff0000, #0000ff)"), &ok);
    QVERIFY(ok);
    QCOMPARE(keywordLinear.type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(keywordLinear.angle(), 90.0);
    QCOMPARE(keywordLinear.stops().size(), 2);

    const SurfaceFill linearRepeat = SurfaceFill::linearGradient(
        90.0, {{0.0, QColor(Qt::red)}, {0.5, QColor(Qt::blue)}}, 1.0, QGradient::RepeatSpread);
    const SurfaceFill parsedLinearRepeat = SurfaceFill::fromCssString(linearRepeat.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedLinearRepeat, linearRepeat);
    QCOMPARE(parsedLinearRepeat.spread(), QGradient::RepeatSpread);

    const SurfaceFill mesh = SurfaceFill::meshGradient(
        {{QPointF(0.0, 0.0), QColor(QStringLiteral("#667eea"))},
         {QPointF(1.0, 0.0), QColor(240, 147, 251, 180)},
         {QPointF(0.5, 0.5), QColor(QStringLiteral("#4facfe"))},
         {QPointF(1.0, 1.0), QColor(QStringLiteral("#764ba2"))}},
        0.9);
    QVERIFY(mesh.isGradient());
    QVERIFY(!mesh.isOpaque());
    const SurfaceFill parsedMesh = SurfaceFill::fromCssString(mesh.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedMesh, mesh);
    QCOMPARE(parsedMesh.meshPoints().size(), 4);

    const SurfaceFill opaqueMesh = SurfaceFill::meshGradient(
        {{QPointF(0.0, 0.0), QColor(Qt::red)}, {QPointF(1.0, 1.0), QColor(Qt::blue)}});
    QVERIFY(opaqueMesh.isOpaque());
    const SurfaceFill darkenedMesh = opaqueMesh.adjusted(120, 0.5);
    QCOMPARE(darkenedMesh.type(), SurfaceFill::Type::MeshGradient);
    QVERIFY(qFuzzyCompare(darkenedMesh.opacity() + 1.0, 1.5));
    QVERIFY(darkenedMesh.meshPoints().at(0).color.red() < 255);

    // Invalid mesh-gradient expressions must be rejected.
    SurfaceFill::fromCssString(QStringLiteral("mesh-gradient(#ff0000 0% 0%)"), &ok);
    QVERIFY(!ok);
    SurfaceFill::fromCssString(QStringLiteral("mesh-gradient(#ff0000 0%, #0000ff 100%)"), &ok);
    QVERIFY(!ok);

    const SurfaceFill radial = SurfaceFill::radialGradient(
        QColor(QStringLiteral("#ffffff")), QColor(QStringLiteral("#3478f6")), QPointF(0.25, 0.75), 0.8, 0.85, QGradient::ReflectSpread);
    const SurfaceFill parsedRadial = SurfaceFill::fromCssString(radial.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedRadial, radial);
    QCOMPARE(parsedRadial.spread(), QGradient::ReflectSpread);

    const SurfaceFill conical = SurfaceFill::conicalGradient(
        {{0.0, QColor(Qt::red)}, {0.5, QColor(Qt::green)}, {1.0, QColor(Qt::blue)}}, QPointF(0.25, 0.75), 45.0, 0.85);
    QVERIFY(conical.isGradient());
    QVERIFY(!conical.isOpaque());
    const SurfaceFill parsedConical = SurfaceFill::fromCssString(conical.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedConical, conical);

    const SurfaceFill conicAlias = SurfaceFill::fromCssString(
        QStringLiteral("conic-gradient(from 90deg at 30% 60%, #ff0000 0%, #0000ff 100%)"), &ok);
    QVERIFY(ok);
    QCOMPARE(conicAlias.type(), SurfaceFill::Type::ConicalGradient);
    QVERIFY(conicAlias.isOpaque());
    QCOMPARE(conicAlias.angle(), 90.0);
    QCOMPARE(conicAlias.center(), QPointF(0.3, 0.6));
    QCOMPARE(conicAlias.stops().size(), 2);

    const SurfaceFill defaultConical = SurfaceFill::conicalGradient(QColor(Qt::red), QColor(Qt::blue));
    const SurfaceFill parsedDefaultConical = SurfaceFill::fromCssString(defaultConical.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedDefaultConical, defaultConical);

    const SurfaceFill ninePatch = SurfaceFill::fromImage(
        QStringLiteral(":/icons/frame.png"), SurfaceFill::ImageFillMode::NinePatch, QMargins(6, 8, 10, 12), 0.8);
    const SurfaceFill parsedImage = SurfaceFill::fromCssString(ninePatch.toCssString(), &ok);
    QVERIFY(ok);
    QCOMPARE(parsedImage, ninePatch);

    const SurfaceFill urlImage = SurfaceFill::fromCssString(QStringLiteral("url(\":/icons/bg.png\") contain"), &ok);
    QVERIFY(ok);
    QCOMPARE(urlImage.type(), SurfaceFill::Type::Image);
    QCOMPARE(urlImage.imageSource(), QStringLiteral(":/icons/bg.png"));
    QCOMPARE(urlImage.imageFillMode(), SurfaceFill::ImageFillMode::Contain);
}

void SurfaceFillTest::painterMeshRadialAndNinePatch() {
    QImage canvas(100, 60, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);

    const SurfaceFill linear = SurfaceFill::linearGradient(90.0, QColor(Qt::red), QColor(Qt::blue));
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), linear, 0.0);
    }
    QVERIFY(canvas.pixelColor(2, 30).red() > 220);
    QVERIFY(canvas.pixelColor(97, 30).blue() > 220);
    QVERIFY(canvas.pixelColor(50, 30).red() > 80 && canvas.pixelColor(50, 30).blue() > 80);

    const SurfaceFill repeatLinear = SurfaceFill::linearGradient(
        90.0, {{0.0, QColor(Qt::red)}, {0.5, QColor(Qt::blue)}}, 1.0, QGradient::RepeatSpread);
    canvas.fill(Qt::transparent);
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), repeatLinear, 0.0);
    }
    QVERIFY(canvas.pixelColor(52, 30).red() > 200);
    QVERIFY(canvas.pixelColor(98, 30).blue() > 200);

    const SurfaceFill reflectLinear = SurfaceFill::linearGradient(
        90.0, {{0.0, QColor(Qt::red)}, {0.5, QColor(Qt::blue)}}, 1.0, QGradient::ReflectSpread);
    canvas.fill(Qt::transparent);
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), reflectLinear, 0.0);
    }
    QVERIFY(canvas.pixelColor(50, 30).blue() > 200);
    QVERIFY(canvas.pixelColor(98, 30).red() > 200);

    canvas.fill(Qt::transparent);
    const QVector<SurfaceFill::MeshPoint> corners = {
        {QPointF(0.0, 0.0), QColor(255, 0, 0)},
        {QPointF(1.0, 0.0), QColor(0, 255, 0)},
        {QPointF(0.0, 1.0), QColor(0, 0, 255)},
        {QPointF(1.0, 1.0), QColor(255, 255, 0)}
    };
    const SurfaceFill mesh = SurfaceFill::meshGradient(corners);
    SurfaceFillPainter::Cache meshCache;
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), mesh, 0.0, false, &meshCache);
    }
    QVERIFY(!meshCache.rendered.isNull());
    QCOMPARE(meshCache.cachedType, SurfaceFill::Type::MeshGradient);
    QVERIFY(canvas.pixelColor(1, 1).red() > 220 && canvas.pixelColor(1, 1).green() < 40);
    QVERIFY(canvas.pixelColor(98, 1).green() > 220 && canvas.pixelColor(98, 1).red() < 40);
    QVERIFY(canvas.pixelColor(1, 58).blue() > 220 && canvas.pixelColor(1, 58).red() < 40);
    QVERIFY(canvas.pixelColor(98, 58).red() > 220 && canvas.pixelColor(98, 58).green() > 220 && canvas.pixelColor(98, 58).blue() < 40);

    const QColor centerSample = SurfaceFillPainter::sampleMeshColor(corners, QPointF(0.5, 0.5));
    QVERIFY(centerSample.red() > 100 && centerSample.green() > 100 && centerSample.blue() > 40);

    // Premultiplied blending with a transparent mesh point preserves hue without dark fringes.
    const QColor alphaMid = SurfaceFillPainter::sampleMeshColor(
        {{QPointF(0.0, 0.5), QColor(255, 0, 0, 255)}, {QPointF(1.0, 0.5), QColor(255, 0, 0, 0)}},
        QPointF(0.5, 0.5));
    QVERIFY(alphaMid.red() > 240);
    QVERIFY(alphaMid.alpha() > 100 && alphaMid.alpha() < 160);

    // Radial gradient with ReflectSpread renders center and outer ring colors cleanly.
    const SurfaceFill radial = SurfaceFill::radialGradient(
        {{0.0, QColor(Qt::red)}, {1.0, QColor(Qt::blue)}}, QPointF(0.5, 0.5), 0.25, 1.0, QGradient::ReflectSpread);
    canvas.fill(Qt::transparent);
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), radial, 0.0);
    }
    QVERIFY(canvas.pixelColor(50, 30).red() > 220);
    QVERIFY(canvas.pixelColor(75, 30).blue() > 200);
    QVERIFY(canvas.pixelColor(99, 30).red() > 180);

    // Conical gradient sweeps counter-clockwise from angle=0 (right): 0% red -> 50% green (left) -> 100% blue (just below right).
    const SurfaceFill conical = SurfaceFill::conicalGradient(
        {{0.0, QColor(Qt::red)}, {0.5, QColor(Qt::green)}, {1.0, QColor(Qt::blue)}}, QPointF(0.5, 0.5), 0.0);
    canvas.fill(Qt::transparent);
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), conical, 0.0);
    }
    QVERIFY(canvas.pixelColor(90, 27).red() > 200);
    QVERIFY(canvas.pixelColor(10, 30).green() > 200);
    QVERIFY(canvas.pixelColor(90, 33).blue() > 200);

    // Build a 12x12 nine-patch image: red 4px corners, green center.
    QImage patchSrc(12, 12, QImage::Format_ARGB32_Premultiplied);
    patchSrc.fill(Qt::green);
    {
        QPainter p(&patchSrc);
        p.fillRect(0, 0, 4, 4, Qt::red);
        p.fillRect(8, 0, 4, 4, Qt::red);
        p.fillRect(0, 8, 4, 4, Qt::red);
        p.fillRect(8, 8, 4, 4, Qt::red);
    }
    const SurfaceFill ninePatch = SurfaceFill::fromImage(
        QPixmap::fromImage(patchSrc), SurfaceFill::ImageFillMode::NinePatch, QMargins(4, 4, 4, 4));
    SurfaceFillPainter::Cache cache;
    canvas.fill(Qt::transparent);
    {
        QPainter painter(&canvas);
        SurfaceFillPainter::paint(painter, QRectF(0, 0, 100, 60), ninePatch, 0.0, false, &cache);
    }
    QCOMPARE(canvas.pixelColor(1, 1), QColor(Qt::red));
    QCOMPARE(canvas.pixelColor(98, 58), QColor(Qt::red));
    QCOMPARE(canvas.pixelColor(50, 30), QColor(Qt::green));
    QVERIFY(!cache.rendered.isNull());
}

void SurfaceFillTest::morphTransitionHandlesMeshAndRadial() {
    SurfaceFillTransition transition;
    transition.setDuration(200);

    const SurfaceFill linearA = SurfaceFill::linearGradient(350.0, QColor(Qt::red), QColor(Qt::blue));
    const SurfaceFill linearB = SurfaceFill::linearGradient(
        10.0, {{0.0, QColor(Qt::green)}, {0.5, QColor(Qt::yellow)}, {1.0, QColor(Qt::cyan)}});
    transition.setTarget(linearA, true);
    transition.setTarget(linearB, false);
    QTest::qWait(80);
    const SurfaceFill linearMid = transition.currentFill();
    QCOMPARE(linearMid.type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(linearMid.stops().size(), 3);
    QVERIFY(linearMid.angle() >= 350.0 || linearMid.angle() <= 10.0);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), linearB);

    const SurfaceFill meshA = SurfaceFill::meshGradient(
        {{QPointF(0.0, 0.0), QColor(Qt::red)}, {QPointF(1.0, 1.0), QColor(Qt::blue)}});
    const SurfaceFill meshB = SurfaceFill::meshGradient(
        {{QPointF(0.2, 0.8), QColor(Qt::green)}, {QPointF(0.8, 0.2), QColor(Qt::yellow)}});

    transition.setTarget(meshA, true);
    QCOMPARE(transition.currentFill(), meshA);

    transition.setTarget(meshB, false);
    QVERIFY(transition.isRunning());
    QTest::qWait(80);

    const SurfaceFill mid = transition.currentFill();
    QCOMPARE(mid.type(), SurfaceFill::Type::MeshGradient);
    QCOMPARE(mid.meshPoints().size(), 2);
    QVERIFY(mid.meshPoints().at(0).position.x() > 0.0 && mid.meshPoints().at(0).position.x() < 0.2);

    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), meshB);

    // Solid -> MeshGradient promotes Solid to a matching mesh for direct morphing.
    const SurfaceFill solid = SurfaceFill::solid(QColor(Qt::black));
    transition.setTarget(solid, true);
    transition.setTarget(meshA, false);
    QVERIFY(transition.isRunning());
    QTest::qWait(70);
    const SurfaceFill solidToMeshMid = transition.currentFill();
    QCOMPARE(solidToMeshMid.type(), SurfaceFill::Type::MeshGradient);
    QCOMPARE(solidToMeshMid.meshPoints().size(), 2);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), meshA);

    // Mismatched point counts cross-fade cleanly to the target mesh.
    const SurfaceFill meshFour = SurfaceFill::meshGradient(
        {{QPointF(0.0, 0.0), QColor(Qt::red)},
         {QPointF(1.0, 0.0), QColor(Qt::green)},
         {QPointF(0.0, 1.0), QColor(Qt::blue)},
         {QPointF(1.0, 1.0), QColor(Qt::white)}});
    transition.setTarget(meshFour, false);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), meshFour);

    // RadialGradient -> RadialGradient aligns stop counts and morphs center/radius.
    const SurfaceFill radialA = SurfaceFill::radialGradient(QColor(Qt::red), QColor(Qt::blue), QPointF(0.2, 0.2), 0.4);
    const SurfaceFill radialB = SurfaceFill::radialGradient(
        {{0.0, QColor(Qt::green)}, {0.5, QColor(Qt::yellow)}, {1.0, QColor(Qt::cyan)}}, QPointF(0.8, 0.8), 0.7);
    transition.setTarget(radialA, true);
    transition.setTarget(radialB, false);
    QTest::qWait(80);
    const SurfaceFill radialMid = transition.currentFill();
    QCOMPARE(radialMid.type(), SurfaceFill::Type::RadialGradient);
    QCOMPARE(radialMid.stops().size(), 3);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), radialB);

    // ConicalGradient -> ConicalGradient aligns stops, morphs center, and takes shortest angle path across 0 deg.
    const SurfaceFill conicalA = SurfaceFill::conicalGradient(QColor(Qt::red), QColor(Qt::blue), QPointF(0.2, 0.2), 350.0);
    const SurfaceFill conicalB = SurfaceFill::conicalGradient(
        {{0.0, QColor(Qt::green)}, {0.5, QColor(Qt::yellow)}, {1.0, QColor(Qt::cyan)}}, QPointF(0.8, 0.8), 10.0);
    transition.setTarget(conicalA, true);
    transition.setTarget(conicalB, false);
    QTest::qWait(80);
    const SurfaceFill conicalMid = transition.currentFill();
    QCOMPARE(conicalMid.type(), SurfaceFill::Type::ConicalGradient);
    QCOMPARE(conicalMid.stops().size(), 3);
    QVERIFY(conicalMid.angle() >= 350.0 || conicalMid.angle() <= 10.0);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), conicalB);

    // Solid -> ConicalGradient morphs directly, while Conical -> Radial cross-fades cleanly.
    transition.setTarget(solid, true);
    transition.setTarget(conicalA, false);
    QTest::qWait(70);
    QCOMPARE(transition.currentFill().type(), SurfaceFill::Type::ConicalGradient);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), conicalA);

    transition.setTarget(radialA, false);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.currentFill(), radialA);
}

void SurfaceFillTest::crossFadeHandlesReversalAndThirdState() {
    QPixmap imgA(24, 24);
    imgA.fill(Qt::red);
    QPixmap imgB(24, 24);
    imgB.fill(Qt::blue);
    QPixmap imgC(24, 24);
    imgC.fill(Qt::green);

    const SurfaceFill fillA = SurfaceFill::fromImage(imgA, SurfaceFill::ImageFillMode::Stretch);
    const SurfaceFill fillB = SurfaceFill::fromImage(imgB, SurfaceFill::ImageFillMode::Stretch);
    const SurfaceFill fillC = SurfaceFill::fromImage(imgC, SurfaceFill::ImageFillMode::Stretch);

    SurfaceFillTransition transition;
    transition.setDuration(240);
    transition.setTarget(fillA, true);
    transition.setTarget(fillB, false);
    QVERIFY(transition.isRunning());
    QTest::qWait(70);

    // Reverse back to A mid-flight.
    transition.setTarget(fillA, false);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.target(), fillA);

    // Start A -> B, interrupt with C mid-flight, and verify clean completion to C.
    transition.setTarget(fillB, false);
    QTest::qWait(60);
    transition.setTarget(fillC, false, QSizeF(48, 24), 1.0);
    QVERIFY(QTest::qWaitFor([&] { return !transition.isRunning(); }, 1000));
    QCOMPARE(transition.target(), fillC);

    QImage rendered(48, 24, QImage::Format_ARGB32_Premultiplied);
    rendered.fill(Qt::transparent);
    {
        QPainter painter(&rendered);
        transition.paint(painter, QRectF(0, 0, 48, 24), 0.0);
    }
    QCOMPARE(rendered.pixelColor(24, 12), QColor(Qt::green));
}

void SurfaceFillTest::buttonIntegrationAndQssProperties() {
    FilledButton filled;
    filled.resize(120, 36);
    QVERIFY(filled.hasBackgroundFill());
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).type(), SurfaceFill::Type::Solid);
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).solidColor(), QColor(QStringLiteral("#3478f6")));
    QCOMPARE(filled.backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#3478f6")));
    QCOMPARE(filled.backgroundNormal(), QStringLiteral("#3478f6"));

    // QColor overload stays synchronized with SurfaceFill.
    filled.setBackgroundNormal(QColor(QStringLiteral("#12ab34")));
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).solidColor(), QColor(QStringLiteral("#12ab34")));
    QCOMPARE(filled.backgroundNormal(), QStringLiteral("#12ab34"));

    // Legacy unquoted hex color in QSS continues to work with QString Q_PROPERTY.
    filled.setStyleSheet(QStringLiteral(
        "animatedwidgets--FilledButton {"
        "    qproperty-backgroundNormal: #7180f5;"
        "}"));
    filled.ensurePolished();
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).solidColor(), QColor(QStringLiteral("#7180f5")));

    // Quoted CSS mesh-gradient in QSS.
    filled.setStyleSheet(QStringLiteral(
        "animatedwidgets--FilledButton {"
        "    qproperty-backgroundNormal: \"mesh-gradient(#ff0000 0% 50%, #0000ff 100% 50%)\";"
        "}"));
    filled.ensurePolished();

    QVERIFY(filled.hasBackgroundFill());
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).type(), SurfaceFill::Type::MeshGradient);
    QCOMPARE(filled.backgroundFill(ButtonState::Normal).meshPoints().size(), 2);

    QImage shot(filled.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    filled.render(&shot);
    QVERIFY(shot.pixelColor(6, 18).red() > 200);
    QVERIFY(shot.pixelColor(113, 18).blue() > 200);

    // Clearing Normal to None genuinely removes the normal fill instead of reverting to default blue.
    filled.setStyleSheet(QString());
    filled.setBackgroundNormal(QStringLiteral("none"));
    QVERIFY(filled.backgroundFill(ButtonState::Normal).isEmpty());
    shot.fill(Qt::transparent);
    filled.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QCOMPARE(shot.pixelColor(60, 18).alpha(), 0);

    filled.clearBackgroundFills();
    QVERIFY(!filled.hasBackgroundFill());

    // HoverButton & OutlineButton default to no explicit fill and accept background fills cleanly.
    HoverButton hoverBtn;
    QVERIFY(!hoverBtn.hasBackgroundFill());
    QCOMPARE(hoverBtn.backgroundDisabled(), QString());
    hoverBtn.setBackgroundFill(
        ButtonState::Hover,
        SurfaceFill::meshGradient({{QPointF(0.0, 0.0), Qt::red}, {QPointF(1.0, 1.0), Qt::yellow}}));
    QVERIFY(hoverBtn.hasBackgroundFill());
    hoverBtn.setBackgroundPressed(QStringLiteral("linear-gradient(135deg, #6366f1 0%, #ec4899 100%)"));
    QCOMPARE(hoverBtn.backgroundFill(ButtonState::Pressed).type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(hoverBtn.backgroundFill(ButtonState::Pressed).angle(), 135.0);

    OutlineButton outlineBtn;
    QVERIFY(!outlineBtn.hasBackgroundFill());
    outlineBtn.setBackgroundFill(SurfaceFill::radialGradient(Qt::white, Qt::blue));
    QVERIFY(outlineBtn.hasBackgroundFill());
    outlineBtn.setBackgroundNormal(QStringLiteral("conical-gradient(from 45deg at 40% 60%, #ff0000 0%, #0000ff 100%)"));
    QCOMPARE(outlineBtn.backgroundFill(ButtonState::Normal).type(), SurfaceFill::Type::ConicalGradient);
    QCOMPARE(outlineBtn.backgroundFill(ButtonState::Normal).angle(), 45.0);
}

void SurfaceFillTest::otherWidgetsSurfaceFillIntegration() {
    const QString linearCss = QStringLiteral("linear-gradient(90deg, #ff0000 0%, #0000ff 100%)");
    const QString meshCss = QStringLiteral("mesh-gradient(#ff0000 0% 50%, #0000ff 100% 50%)");

    // CardBox renders gradient fills cleanly via QSS and API.
    CardBox card;
    card.setShadowVisible(false);
    card.setBorderVisible(false);
    card.setCornerRadius(0);
    card.resize(120, 40);
    card.setBackgroundColor(linearCss);
    QCOMPARE(card.backgroundFill().type(), SurfaceFill::Type::LinearGradient);
    QImage shot(card.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    card.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 20).red() > 200);
    QVERIFY(shot.pixelColor(115, 20).blue() > 200);

    // LineEdit, SpinBox, PlainTextEdit, CompositeLineEdit, ComboBox accept CSS gradients & legacy QColor.
    LineEdit lineEdit;
    lineEdit.setBorderVisible(false);
    lineEdit.setCornerRadius(0);
    lineEdit.setAnimationDuration(0);
    lineEdit.resize(120, 32);
    lineEdit.setBackgroundNormal(linearCss);
    QCOMPARE(lineEdit.backgroundNormal(), linearCss);
    shot = QImage(lineEdit.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    lineEdit.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 16).red() > 200);
    QVERIFY(shot.pixelColor(115, 16).blue() > 200);

    LineEdit qssLineEdit;
    qssLineEdit.setBorderVisible(false);
    qssLineEdit.setCornerRadius(0);
    qssLineEdit.setAnimationDuration(0);
    qssLineEdit.resize(120, 32);
    qssLineEdit.setStyleSheet(QStringLiteral(
        "animatedwidgets--LineEdit { background: transparent; qproperty-backgroundNormal: \"linear-gradient(90deg, #ff0000 0%, #0000ff 100%)\"; }"));
    qssLineEdit.ensurePolished();
    QCOMPARE(qssLineEdit.backgroundNormal(), linearCss);
    shot = QImage(qssLineEdit.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    qssLineEdit.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 16).red() > 200);
    QVERIFY(shot.pixelColor(115, 16).blue() > 200);

    SpinBox spinBox;
    spinBox.setAnimationDuration(0);
    spinBox.setBackgroundNormal(meshCss);
    QCOMPARE(spinBox.backgroundNormal(), meshCss);
    spinBox.setBackgroundFocus(QStringLiteral("none"));
    QCOMPARE(spinBox.backgroundFocus(), QString());

    PlainTextEdit plainText;
    plainText.setBorderVisible(false);
    plainText.setCornerRadius(0);
    plainText.setAnimationDuration(0);
    plainText.resize(120, 48);
    plainText.setBackgroundNormal(linearCss);
    QCOMPARE(plainText.backgroundNormal(), linearCss);
    shot = QImage(plainText.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    plainText.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 24).red() > 200);
    QVERIFY(shot.pixelColor(115, 24).blue() > 200);

    CompositeLineEdit composite;
    composite.setBackground(meshCss);
    QCOMPARE(composite.background(), meshCss);
    QCOMPARE(composite.backgroundNormal(), meshCss);

    ComboBox combo;
    combo.setBorderVisible(false);
    combo.setCornerRadius(0);
    combo.setAnimationDuration(0);
    combo.resize(120, 32);
    combo.setBackgroundNormal(linearCss);
    QCOMPARE(combo.backgroundNormal(), linearCss);
    shot = QImage(combo.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    combo.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 16).red() > 200);
    QVERIFY(shot.pixelColor(115, 16).blue() > 200);

    MultiSelectComboBox multi;
    multi.setBackgroundNormal(meshCss);
    multi.setTagBackground(linearCss);
    QCOMPARE(multi.backgroundNormal(), meshCss);
    QCOMPARE(multi.tagBackground(), linearCss);

    TagWidget tag;
    tag.setCornerRadius(0);
    tag.setBorderWidth(0);
    tag.resize(80, 28);
    tag.setBackground(linearCss);
    QCOMPARE(tag.backgroundFill().type(), SurfaceFill::Type::LinearGradient);
    shot = QImage(tag.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    tag.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 14).red() > 200);
    QVERIFY(shot.pixelColor(75, 14).blue() > 200);

    PopupMenu popup;
    popup.setPopupShadowVisible(false);
    popup.setPopupBorderVisible(false);
    popup.setPopupCornerRadius(0);
    popup.setPopupBackground(linearCss);
    QCOMPARE(popup.popupBackground(), linearCss);
    QCOMPARE(popup.popupBackgroundFill().type(), SurfaceFill::Type::LinearGradient);
    popup.resize(120, 60);
    shot = QImage(popup.size(), QImage::Format_ARGB32_Premultiplied);
    shot.fill(Qt::transparent);
    popup.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(shot.pixelColor(4, 30).red() > 200);
    QVERIFY(shot.pixelColor(115, 30).blue() > 200);
}

void SurfaceFillTest::auroraGradientAndGrain() {
    const QVector<SurfaceFill::AuroraRibbon> ribbons = {
        {QPointF(0.50, 0.50), 0.60, 0.22, -20.0, QColor(186, 230, 253, 220)},
        {QPointF(0.65, 0.40), 0.55, 0.20, -24.0, QColor(56, 189, 248, 160)}
    };
    const SurfaceFill aurora = SurfaceFill::auroraGradient(QColor(QStringLiteral("#1b2238")), ribbons, 0.9)
                                   .withGrain(0.45, 1.5);
    QCOMPARE(aurora.type(), SurfaceFill::Type::AuroraGradient);
    QVERIFY(aurora.isGradient());
    QVERIFY(qFuzzyCompare(aurora.grainStrength() + 1.0, 1.45));
    QVERIFY(qFuzzyCompare(aurora.grainScale() + 1.0, 2.5));

    bool ok = false;
    const QString css = aurora.toCssString();
    QVERIFY(css.startsWith(QStringLiteral("aurora-gradient(")));
    QVERIFY(css.contains(QStringLiteral("grain(45% 1.5x)")));
    QVERIFY(css.contains(QStringLiteral("opacity(0.9)")));
    const SurfaceFill parsed = SurfaceFill::fromCssString(css, &ok);
    QVERIFY(ok);
    QCOMPARE(parsed, aurora);

    // Modifier order invariance: opacity before grain parses identically.
    const SurfaceFill reordered = SurfaceFill::fromCssString(
        QStringLiteral("linear-gradient(90deg, #ff0000 0%, #0000ff 100%) opacity(0.8) grain(35%)"), &ok);
    QVERIFY(ok);
    QCOMPARE(reordered.type(), SurfaceFill::Type::LinearGradient);
    QVERIFY(qFuzzyCompare(reordered.opacity() + 1.0, 1.8));
    QVERIFY(qFuzzyCompare(reordered.grainStrength() + 1.0, 1.35));

    // Render aurora: center glows much brighter than dark corner.
    const SurfaceFill plainAurora = SurfaceFill::auroraGradient(QColor(QStringLiteral("#1b2238")), ribbons);
    QImage auroraImage(160, 80, QImage::Format_ARGB32_Premultiplied);
    auroraImage.fill(Qt::transparent);
    {
        QPainter painter(&auroraImage);
        SurfaceFillPainter::paint(painter, QRectF(auroraImage.rect()), plainAurora);
    }
    const QColor corner = auroraImage.pixelColor(4, 4);
    const QColor center = auroraImage.pixelColor(80, 40);
    QVERIFY(center.lightness() > corner.lightness() + 60);

    // Render grain overlay on flat gray: introduces deterministic non-uniform texture without flicker.
    const SurfaceFill grained = SurfaceFill::solid(QColor(128, 128, 128)).withGrain(0.8);
    auto renderGrained = [&]() {
        QImage image(64, 64, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        SurfaceFillPainter::paint(painter, QRectF(image.rect()), grained);
        return image;
    };
    const QImage grainA = renderGrained();
    const QImage grainB = renderGrained();
    QCOMPARE(grainA, grainB);

    int minLuma = 255;
    int maxLuma = 0;
    for (int y = 4; y < 60; ++y) {
        for (int x = 4; x < 60; ++x) {
            const int luma = grainA.pixelColor(x, y).red();
            minLuma = qMin(minLuma, luma);
            maxLuma = qMax(maxLuma, luma);
        }
    }
    QVERIFY(maxLuma - minLuma > 30);

    // Morph transition interpolates aurora ribbons and grain strength smoothly.
    SurfaceFillTransition transition;
    transition.setDuration(200);
    const SurfaceFill targetAurora = SurfaceFill::auroraGradient(
        QColor(QStringLiteral("#0f172a")),
        {
            {QPointF(0.30, 0.60), 0.70, 0.25, -10.0, QColor(167, 139, 250, 200)},
            {QPointF(0.75, 0.30), 0.50, 0.20, -15.0, QColor(52, 211, 153, 180)}
        })
        .withGrain(0.6);
    transition.setTarget(plainAurora, true);
    transition.setTarget(targetAurora, false);
    QVERIFY(transition.isRunning());
    transition.setTarget(targetAurora, true);
    QCOMPARE(transition.currentFill(), targetAurora);
}

void SurfaceFillTest::surfaceEffectSheenAndSpotlight() {
    CardBox card;
    card.setShadowVisible(false);
    card.setBorderVisible(true);
    card.setBorderColor(QColor(QStringLiteral("#232b42")));
    card.setBorderWidth(2);
    card.setCornerRadius(0);
    card.setBackgroundColor(QColor(QStringLiteral("#181e30")));
    card.resize(160, 80);

    // Configure effects via unified widget->effects() API.
    auto* cardSheen = card.effects()->add<SheenEffect>([](SheenEffect& s) {
        s.setEnabled(true);
        s.setTrigger(SheenEffect::Trigger::Manual);
        s.setAngle(20.0);
        s.setWidth(0.35);
    });
    auto* cardSpot = card.effects()->add<SpotlightEffect>([](SpotlightEffect& sp) {
        sp.setEnabled(true);
        sp.setRadius(60.0);
        sp.setBorderHighlight(true);
    });
    QVERIFY(card.effects()->isEnabled<SheenEffect>());
    QCOMPARE(cardSheen->trigger(), SheenEffect::Trigger::Manual);
    QVERIFY(card.effects()->isEnabled<SpotlightEffect>());
    QVERIFY(qFuzzyCompare(cardSpot->radius() + 1.0, 61.0));
    QVERIFY(cardSpot->borderHighlight());

    // Render spotlight centered at (30, 20): nearby interior & top-left border brighten while far corner stays dark.
    cardSpot->setColor(QColor(180, 220, 255, 190));
    cardSpot->setBorderColor(QColor(220, 240, 255, 240));
    cardSpot->setState(QPointF(30.0, 20.0), 1.0);
    QImage spotShot(card.size(), QImage::Format_ARGB32_Premultiplied);
    spotShot.fill(Qt::transparent);
    card.render(&spotShot, QPoint(), QRegion(), QWidget::RenderFlags());
    const QColor nearSpot = spotShot.pixelColor(30, 20);
    const QColor farCorner = spotShot.pixelColor(150, 70);
    const QColor nearBorder = spotShot.pixelColor(30, 0);
    const QColor farBorder = spotShot.pixelColor(150, 79);
    QVERIFY(nearSpot.blue() > farCorner.blue() + 50);
    QVERIFY(nearBorder.blue() > farBorder.blue() + 50);

    // Disable spotlight and render sheen at midpoint (0.5): center band brightens while corners remain dark.
    cardSpot->setEnabled(false);
    cardSheen->setColor(QColor(255, 255, 255, 200));
    cardSheen->setProgress(0.5);
    QImage sheenShot(card.size(), QImage::Format_ARGB32_Premultiplied);
    sheenShot.fill(Qt::transparent);
    card.render(&sheenShot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(sheenShot.pixelColor(80, 40).lightness() > sheenShot.pixelColor(6, 6).lightness() + 50);

    // FilledButton shares the exact same SurfaceEffects SheenEffect API and play / stop lifecycle.
    FilledButton button;
    button.setAnimationDuration(0);
    button.setCornerRadius(0);
    button.setBackgroundNormal(QColor(QStringLiteral("#1e293b")));
    auto* buttonSheen = button.effects()->add<SheenEffect>([](SheenEffect& s) {
        s.setEnabled(true);
        s.setTrigger(SheenEffect::Trigger::Manual);
        s.setDuration(60);
    });
    QVERIFY(buttonSheen != nullptr);
    buttonSheen->play();
    QVERIFY(buttonSheen->isRunning());
    QTRY_VERIFY_WITH_TIMEOUT(!buttonSheen->isRunning(), 1000);

    // Loop mode automatically restarts after sheenInterval once a sweep finishes.
    button.show();
    buttonSheen->setInterval(30);
    buttonSheen->setTrigger(SheenEffect::Trigger::Loop);
    QTRY_VERIFY_WITH_TIMEOUT(buttonSheen->isRunning(), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(!buttonSheen->isRunning(), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(buttonSheen->isRunning(), 1000);
    buttonSheen->stop();
    QVERIFY(!buttonSheen->isRunning());
    button.hide();

    // Adaptive hover/press derivation for translucent and very dark fills.
    const SurfaceFill frostedWhite = SurfaceFill::solid(QColor(255, 255, 255, 45));
    const SurfaceFill frostedHover = frostedWhite.adjusted(115);
    const SurfaceFill frostedPress = frostedWhite.adjusted(130);
    QVERIFY(frostedHover.solidColor().alpha() > frostedWhite.solidColor().alpha() + 25);
    QVERIFY(frostedPress.solidColor().alpha() > frostedHover.solidColor().alpha() + 20);
    QVERIFY(frostedHover.solidColor().red() >= 245);

    const SurfaceFill translucentGrad = SurfaceFill::linearGradient(
        90.0, QColor(QStringLiteral("#3478f6")), QColor(QStringLiteral("#764ba2")), 0.25);
    const SurfaceFill gradHover = translucentGrad.adjusted(115);
    const SurfaceFill gradPress = translucentGrad.adjusted(130);
    QVERIFY(gradHover.opacity() > translucentGrad.opacity() + 0.10);
    QVERIFY(gradPress.opacity() > gradHover.opacity() + 0.10);

    // Alpha-fade edge stop (alpha == 0) remains fully transparent while opaque stop darkens normally.
    const SurfaceFill alphaFade = SurfaceFill::linearGradient(
        90.0, QColor(139, 92, 246, 255), QColor(139, 92, 246, 0));
    const SurfaceFill alphaFadeHover = alphaFade.adjusted(115);
    QCOMPARE(alphaFadeHover.stops().at(1).second.alpha(), 0);
    QCOMPARE(alphaFadeHover.stops().at(0).second, QColor(139, 92, 246, 255).darker(115));

    // Very dark opaque fill lifts gently instead of crushing into pure black.
    const SurfaceFill darkSolid = SurfaceFill::solid(QColor(QStringLiteral("#141923")));
    const SurfaceFill darkHover = darkSolid.adjusted(115);
    QVERIFY(darkHover.solidColor().lightness() > darkSolid.solidColor().lightness());

    // Disabled state (opacityMultiplier < 1) still reduces opacity rather than boosting it.
    const SurfaceFill disabledGrad = translucentGrad.adjusted(100, 0.45);
    QVERIFY(disabledGrad.opacity() < translucentGrad.opacity());

    // Inputs and ComboBoxes with auto (empty) Hover derive an adaptive hover fill from Normal.
    LineEdit translucentInput;
    translucentInput.setAnimationDuration(0);
    translucentInput.setBackgroundNormal(QColor(255, 255, 255, 50));
    translucentInput.setBackgroundHover(QString());
    QCOMPARE(translucentInput.backgroundHover(), QString());
    QEvent enterEvent(QEvent::Enter);
    QCoreApplication::sendEvent(&translucentInput, &enterEvent);
    QImage hoverShot(80, 30, QImage::Format_ARGB32_Premultiplied);
    hoverShot.fill(Qt::transparent);
    translucentInput.setBorderVisible(false);
    translucentInput.setCornerRadius(0);
    translucentInput.resize(80, 30);
    translucentInput.render(&hoverShot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(hoverShot.pixelColor(40, 15).alpha() > 65);
}

void SurfaceFillTest::controlsSurfaceFillIntegration() {
    const QString redToBlue = QStringLiteral("linear-gradient(90deg, #ff0000 0%, #0000ff 100%)");
    const QString greenToYellow = QStringLiteral("linear-gradient(90deg, #00ff00 0%, #ffff00 100%)");

    // Repeated or retargeted setTarget() on the same tick (currentT == 0) must preserve start fill.
    SurfaceFillTransition sameTickTransition;
    sameTickTransition.setDuration(300);
    const SurfaceFill fillA = SurfaceFill::solid(QColor(255, 0, 0));
    const SurfaceFill fillB = SurfaceFill::solid(QColor(0, 0, 255));
    const SurfaceFill fillC = SurfaceFill::solid(QColor(0, 255, 0));
    sameTickTransition.setTarget(fillA, true);
    sameTickTransition.setTarget(fillB, false);
    sameTickTransition.setTarget(fillB, false);
    QVERIFY(sameTickTransition.isRunning());
    QCOMPARE(sameTickTransition.currentFill(), fillA);
    sameTickTransition.setTarget(fillC, false);
    QVERIFY(sameTickTransition.isRunning());
    QCOMPARE(sameTickTransition.currentFill(), fillA);
    QCOMPARE(sameTickTransition.target(), fillC);

    // Switch: gradient track & thumb + auto disabled derivation + pixel rendering.
    Switch sw;
    sw.setAnimationDuration(0);
    sw.setChecked(true);
    sw.setCheckedTrackColor(redToBlue);
    sw.setCheckedThumbColor(greenToYellow);
    sw.setDisabledTrackColor(QString());
    QCOMPARE(sw.checkedTrackFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(sw.checkedThumbFill().type(), SurfaceFill::Type::LinearGradient);
    QVERIFY(sw.disabledTrackFill().isEmpty());
    sw.resize(60, 32);
    QImage swImg(sw.size(), QImage::Format_ARGB32_Premultiplied);
    swImg.fill(Qt::transparent);
    sw.render(&swImg, QPoint(), QRegion(), QWidget::RenderFlags());
    // Left half of checked track is reddish while thumb on right has green/yellow tones.
    const QColor swLeft = swImg.pixelColor(14, 16);
    QVERIFY(swLeft.red() > swLeft.blue() + 60);

    // ScrollBar: default Hover/Pressed are Auto (empty) and adaptively derive from Normal.
    ScrollBar scrollBar(Qt::Horizontal);
    QVERIFY(scrollBar.handleHoverFill().isEmpty());
    QVERIFY(scrollBar.handlePressedFill().isEmpty());
    ScrollBarAppearance sbStyle = scrollBar.scrollBarStyle();
    sbStyle.animationDuration = 0;
    sbStyle.autoHideEnabled = false;
    sbStyle.extent = 16;
    sbStyle.handleThickness = 14;
    sbStyle.cornerRadius = 0;
    sbStyle.endInset = 0;
    sbStyle.setHandleNormalCss(redToBlue);
    sbStyle.setHandleHoverCss(QString());
    sbStyle.setHandlePressedCss(QString());
    sbStyle.setHandleDisabledCss(QString());
    QVERIFY(sbStyle.usesSurfaceFill());
    scrollBar.setScrollBarStyle(sbStyle);
    scrollBar.setRange(0, 100);
    scrollBar.setPageStep(100);
    scrollBar.setValue(0);
    scrollBar.resize(120, 16);
    QImage sbImg(scrollBar.size(), QImage::Format_ARGB32_Premultiplied);
    sbImg.fill(Qt::transparent);
    scrollBar.render(&sbImg, QPoint(), QRegion(), QWidget::RenderFlags());
    const QColor sbLeft = sbImg.pixelColor(10, 8);
    const QColor sbRight = sbImg.pixelColor(50, 8);
    QVERIFY(sbLeft.red() > sbLeft.blue() + 60);
    QVERIFY(sbRight.blue() > sbRight.red() + 40);

    // PlainTextEdit forwards scrollBarHandleNormal as SurfaceFill CSS.
    PlainTextEdit editor;
    editor.setScrollBarHandleNormal(redToBlue);
    QCOMPARE(editor.scrollBarStyle().resolvedHandleNormalFill().type(), SurfaceFill::Type::LinearGradient);

    // ProgressBar2: SurfaceFill on track, fill, buffer + auto disabled + pixel rendering.
    ProgressBar2 pb;
    pb.setAnimationEnabled(false);
    pb.setTextVisible(false);
    pb.setRange(0, 100);
    pb.setRealValue(100.0);
    pb.setSecondaryValueVisible(true);
    pb.setSecondaryValue(100.0);
    pb.setTrackThickness(20);
    pb.setTrackCornerRadius(0);
    pb.setFillNormal(redToBlue);
    pb.setFillBuffer(QStringLiteral("linear-gradient(90deg, rgba(0, 255, 0, 128) 0%, rgba(0, 0, 255, 128) 100%)"));
    pb.setFillDisabled(QString());
    QCOMPARE(pb.fillNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(pb.fillBufferFill().type(), SurfaceFill::Type::LinearGradient);
    QVERIFY(pb.fillDisabledFill().isEmpty());
    pb.resize(120, 20);
    QImage pbImg(pb.size(), QImage::Format_ARGB32_Premultiplied);
    pbImg.fill(Qt::transparent);
    pb.render(&pbImg, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(pbImg.pixelColor(10, 10).red() > pbImg.pixelColor(10, 10).blue() + 80);
    QVERIFY(pbImg.pixelColor(110, 10).blue() > pbImg.pixelColor(110, 10).red() + 80);

    // Slider2: default Hover/Pressed are Auto (empty) and adaptively derive from Normal.
    Slider2 slider(Qt::Horizontal);
    QVERIFY(slider.railHoverFill().isEmpty());
    QVERIFY(slider.trackHoverFill().isEmpty());
    QVERIFY(slider.trackPressedFill().isEmpty());
    QVERIFY(slider.handleHoverFill().isEmpty());
    QVERIFY(slider.handlePressedFill().isEmpty());
    QVERIFY(!slider.handleBorderHover().isValid());
    QVERIFY(!slider.handleBorderPressed().isValid());
    QVERIFY(slider.sliderStyle().handle.resolveBorderColor(true, true, false).isValid());
    QVERIFY(slider.sliderStyle().handle.resolveBorderColor(true, false, true).isValid());
    slider.setAnimationEnabled(false);
    slider.setRange(0, 100);
    slider.setValue(100);
    slider.setRailThickness(8);
    slider.setTrackThickness(8);
    slider.setRailCornerRadius(0);
    slider.setTrackCornerRadius(0);
    slider.setTrackNormal(redToBlue);
    slider.setTrackHover(QString());
    slider.setTrackPressed(QString());
    slider.setTrackDisabled(QString());
    slider.setHandleNormal(greenToYellow);
    slider.setTooltipBackground(redToBlue);
    QCOMPARE(slider.trackNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(slider.handleNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(slider.tooltipBackgroundFill().type(), SurfaceFill::Type::LinearGradient);
    QVERIFY(!slider.sliderStyle().track.resolveStateFill(true, true, false).isEmpty());
    QVERIFY(!slider.sliderStyle().track.resolveStateFill(true, false, true).isEmpty());
    QVERIFY(slider.sliderStyle().track.resolveStateFill(false, false, false).opacity() < 1.0);
    slider.resize(140, 30);
    QImage slImg(slider.size(), QImage::Format_ARGB32_Premultiplied);
    slImg.fill(Qt::transparent);
    slider.render(&slImg, QPoint(), QRegion(), QWidget::RenderFlags());
    const QColor slLeft = slImg.pixelColor(24, 15);
    const QColor slRight = slImg.pixelColor(110, 15);
    QVERIFY(slLeft.red() > slLeft.blue() + 60);
    QVERIFY(slRight.blue() > slRight.red() + 40);

    // RangeSlider: rail, track, handle, tooltip background SurfaceFill + pixel rendering.
    RangeSlider range(Qt::Horizontal);
    range.setAnimationEnabled(false);
    range.setRange(0, 100);
    range.setValues({0, 100});
    range.setTrackThickness(8);
    range.setTrackCornerRadius(0);
    range.setTrackNormal(redToBlue);
    range.setHandleNormal(greenToYellow);
    range.setTooltipBackground(redToBlue);
    QCOMPARE(range.trackNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(range.handleNormalFill().type(), SurfaceFill::Type::LinearGradient);
    QCOMPARE(range.tooltipBackgroundFill().type(), SurfaceFill::Type::LinearGradient);
    range.resize(140, 30);
    QImage rsImg(range.size(), QImage::Format_ARGB32_Premultiplied);
    rsImg.fill(Qt::transparent);
    range.render(&rsImg, QPoint(), QRegion(), QWidget::RenderFlags());
    const QColor rsLeft = rsImg.pixelColor(28, 15);
    const QColor rsRight = rsImg.pixelColor(110, 15);
    QVERIFY(rsLeft.red() > rsLeft.blue() + 40);
    QVERIFY(rsRight.blue() > rsRight.red() + 40);

    // Glass on Switch, ProgressBar2, Slider2, and RangeSlider tracks (disabled by default, independent Glass group).
    QVERIFY(!sw.effects()->isGlassEnabled());
    QVERIFY(!pb.effects()->isGlassEnabled());
    QVERIFY(!slider.effects()->isGlassEnabled());
    QVERIFY(!range.effects()->isGlassEnabled());

    QImage backdrop(160, 40, QImage::Format_ARGB32_Premultiplied);
    backdrop.fill(QColor(220, 40, 40));

    auto verifyTrackGlass = [&](auto& widget, const QPoint& samplePoint) {
        widget.effects()->setGlass([](GlassStyle& g) {
            g.enabled = true;
            g.blurRadius = 6.0;
            g.tint = QColor(255, 255, 255, 30);
        });
        QVERIFY(widget.effects()->isGlassEnabled());
        QVERIFY(widget.effects()->glassSurface() != nullptr);
        widget.effects()->glassSurface()->setBackdropMode(GlassStyle::BackdropMode::Image);
        widget.effects()->glassSurface()->setImageAnchor(&widget);
        widget.effects()->glassSurface()->setBackgroundImage(backdrop);
        widget.effects()->glassSurface()->refreshBackdropNow();
        QImage shot(widget.size(), QImage::Format_ARGB32_Premultiplied);
        shot.fill(Qt::transparent);
        widget.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());
        const QColor pixel = shot.pixelColor(samplePoint);
        QVERIFY(pixel.red() > 120);
        QVERIFY(pixel.red() > pixel.blue() + 80);
    };

    sw.setChecked(false);
    sw.setUncheckedTrackColor(QColor(255, 255, 255, 40));
    verifyTrackGlass(sw, QPoint(42, 16));

    pb.setRealValue(0.0);
    pb.setSecondaryValueVisible(false);
    pb.setTrackNormal(QColor(255, 255, 255, 40));
    verifyTrackGlass(pb, QPoint(60, 10));

    slider.setValue(0);
    slider.setRailNormal(QColor(255, 255, 255, 40));
    verifyTrackGlass(slider, QPoint(90, 15));

    range.setValues({0, 0});
    range.setRailNormal(QColor(255, 255, 255, 40));
    verifyTrackGlass(range, QPoint(90, 15));
}

namespace {

class RecordingEffect final : public VisualEffect {
public:
    RecordingEffect(QString id, RenderPasses passes, int order, QStringList* log, int* eventCount = nullptr)
        : m_id(std::move(id))
        , m_passes(passes)
        , m_log(log)
        , m_eventCount(eventCount)
    {
        setZOrder(order);
    }

    QString effectId() const override {
        return m_id;
    }

    RenderPasses renderPasses() const override {
        return m_passes;
    }

    bool wantsHoverEvents() const override {
        return true;
    }

    void handleHostEvent(QWidget*, QEvent* event) override {
        if (m_eventCount && event->type() == QEvent::HoverMove)
            ++(*m_eventCount);
    }

    void paint(QPainter&, RenderPass pass, const SurfaceGeometry&) const override {
        if (m_log)
            m_log->push_back(QStringLiteral("%1:%2").arg(m_id).arg(static_cast<unsigned int>(pass)));
    }

private:
    QString m_id;
    RenderPasses m_passes;
    QStringList* m_log = nullptr;
    int* m_eventCount = nullptr;
};

} // namespace

void SurfaceFillTest::surfacePipelineArchitecture() {
    // FilledButton keeps GlassSurface and VisualEffects lazy until actually configured or accessed.
    FilledButton button;
    button.setAnimationDuration(0);
    button.resize(120, 36);
    QVERIFY(button.effects() != nullptr);
    QVERIFY(!button.effects()->hasGlass());
    QVERIFY(button.effects()->all().isEmpty());

    QImage btnShot(button.size(), QImage::Format_ARGB32_Premultiplied);
    btnShot.fill(Qt::transparent);
    button.render(&btnShot, QPoint(), QRegion(), QWidget::RenderFlags());
    QVERIFY(!button.effects()->hasGlass());
    QVERIFY(button.effects()->all().isEmpty());

    // Setting default values does not eagerly allocate GlassSurface; enabling glass does.
    button.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(GlassStyle{}.blurRadius); });
    QVERIFY(!button.effects()->hasGlass());
    button.effects()->setGlassEnabled(true);
    QVERIFY(button.effects()->hasGlass());
    QVERIFY(button.effects()->isGlassEnabled());

    // CardBox properties and SurfaceEffects stay synchronized directly.
    CardBox card;
    QVERIFY(card.effects() != nullptr);
    auto* shadow = card.effects()->effect<DropShadowEffect>();
    QVERIFY(shadow != nullptr);
    QCOMPARE(shadow, card.dropShadowEffect());
    QVERIFY(shadow->isEnabled());
    QCOMPARE(qRound(shadow->blurRadius()), card.shadowRadius());
    shadow->setBlurRadius(18.0);
    QCOMPARE(card.shadowRadius(), 18);
    QVERIFY(card.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(card.effects()->effect<SpotlightEffect>() == nullptr);
    card.effects()->setEnabled<SheenEffect>(true);
    auto* sheen = card.effects()->effect<SheenEffect>();
    QVERIFY(sheen != nullptr);
    QVERIFY(sheen->isEnabled());
    sheen->setAngle(42.0);
    QCOMPARE(card.effects()->property<SheenEffect>(QStringLiteral("angle")).toDouble(), 42.0);

    // ShadowSurfaceRenderer insets expand CardBox contentsMargins and restore on reset.
    class InsetSurfaceRenderer final : public ShadowSurfaceRenderer {
    public:
        QMarginsF contentInsets(const ShadowSurfaceLayoutOption&) const override {
            return QMarginsF(4, 10, 6, 8);
        }
    };
    const QMargins baseCardMargins = card.contentsMargins();
    card.setSurfaceRenderer(QSharedPointer<InsetSurfaceRenderer>::create());
    QCOMPARE(card.contentsMargins(), baseCardMargins + QMargins(4, 10, 6, 8));
    card.resetSurfaceRenderer();
    QCOMPARE(card.contentsMargins(), baseCardMargins);

    // Custom VisualEffects execute in strict pass order and zOrder within a pass, with single eventFilter dispatch.
    QWidget host;
    host.resize(100, 40);
    SurfacePipeline pipeline(&host);
    QStringList paintLog;
    int hoverEvents = 0;

    auto* lateOverlay = pipeline.addEffect(std::make_unique<RecordingEffect>(
        QStringLiteral("late"), VisualEffect::RenderPass::FillOverlay, 25, &paintLog, &hoverEvents));
    auto* earlyOverlay = pipeline.addEffect(std::make_unique<RecordingEffect>(
        QStringLiteral("early"), VisualEffect::RenderPass::FillOverlay, 5, &paintLog));
    auto* multiPass = pipeline.addEffect(std::make_unique<RecordingEffect>(
        QStringLiteral("multi"),
        VisualEffect::RenderPass::BehindSurface | VisualEffect::RenderPass::Backdrop
            | VisualEffect::RenderPass::InnerOverlay | VisualEffect::RenderPass::Border
            | VisualEffect::RenderPass::Foreground,
        10, &paintLog));

    // Disabled effects receive no events and paint nothing.
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
    QHoverEvent hoverMove(QEvent::HoverMove, QPointF(20, 20), QPointF(20, 20), QPointF(10, 10));
#else
    QHoverEvent hoverMove(QEvent::HoverMove, QPointF(20, 20), QPointF(10, 10));
#endif
    QCoreApplication::sendEvent(&host, &hoverMove);
    QCOMPARE(hoverEvents, 0);

    lateOverlay->setEnabled(true);
    earlyOverlay->setEnabled(true);
    multiPass->setEnabled(true);
    QVERIFY(host.testAttribute(Qt::WA_Hover));

    QCoreApplication::sendEvent(&host, &hoverMove);
    QCOMPARE(hoverEvents, 1);

    QImage canvas(100, 40, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    const SurfaceGeometry geometry = SurfaceGeometry::fromRect(QRectF(0, 0, 100, 40), 6.0, false, 1.0);
    pipeline.paintBeforeContent(
        painter, geometry,
        [&paintLog](QPainter&) { paintLog.push_back(QStringLiteral("fill")); },
        [&paintLog](QPainter&) { paintLog.push_back(QStringLiteral("border")); });
    pipeline.paintAfterContent(painter, geometry);

    const QStringList expected = {
        QStringLiteral("multi:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::BehindSurface)),
        QStringLiteral("multi:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::Backdrop)),
        QStringLiteral("fill"),
        QStringLiteral("early:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::FillOverlay)),
        QStringLiteral("late:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::FillOverlay)),
        QStringLiteral("multi:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::InnerOverlay)),
        QStringLiteral("border"),
        QStringLiteral("multi:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::Border)),
        QStringLiteral("multi:%1").arg(static_cast<unsigned int>(VisualEffect::RenderPass::Foreground)),
    };
    QCOMPARE(paintLog, expected);

    // Removing an effect detaches it and stops further event delivery.
    QVERIFY(pipeline.removeEffect(QStringLiteral("late")));
    QCoreApplication::sendEvent(&host, &hoverMove);
    QCOMPARE(hoverEvents, 1);

    // Shared ImageBlurUtils produces blurred pixels spreading outside a crisp rectangle.
    QImage sharp(40, 40, QImage::Format_ARGB32_Premultiplied);
    sharp.fill(Qt::black);
    {
        QPainter p(&sharp);
        p.fillRect(14, 14, 12, 12, Qt::white);
    }
    const QImage blurred = ImageBlurUtils::blur(sharp, 6.0, 1.0);
    QCOMPARE(blurred.size(), sharp.size());
    QVERIFY(blurred.pixelColor(11, 20).red() > 15);
    QVERIFY(blurred.pixelColor(20, 20).red() > blurred.pixelColor(11, 20).red());
}

namespace {

class CallbackEffect final : public VisualEffect {
public:
    CallbackEffect(QString id, RenderPasses passes, int order = 0)
        : m_id(std::move(id))
        , m_passes(passes)
    {
        setZOrder(order);
    }

    QString effectId() const override {
        return m_id;
    }

    RenderPasses renderPasses() const override {
        return m_passes;
    }

    bool wantsHoverEvents() const override {
        return m_wantsHover;
    }

    bool isActive() const override {
        return isEnabled() && m_active;
    }

    void setActiveFlag(bool active) {
        m_active = active;
    }

    void handleHostEvent(QWidget* host, QEvent* event) override {
        if (onEvent)
            onEvent(host, event);
    }

    void paint(QPainter& painter, RenderPass pass, const SurfaceGeometry& geometry) const override {
        if (onPaint)
            onPaint(painter, pass, geometry);
    }

    bool m_wantsHover = false;
    bool m_active = true;
    std::function<void(QWidget*, QEvent*)> onEvent;
    std::function<void(QPainter&, RenderPass, const SurfaceGeometry&)> onPaint;

private:
    QString m_id;
    RenderPasses m_passes;
};

} // namespace

void SurfaceFillTest::surfacePipelineSafetyAndIntegration() {
    QWidget host;
    host.resize(120, 48);

    // 1. Synchronous removal during effectsChanged() from setEnabled/setZOrder/addEffect does not UAF.
    {
        SurfacePipeline safePipe(&host);
        auto* ephemeral = safePipe.addEffect(std::make_unique<CallbackEffect>(
            QStringLiteral("ephemeral"), VisualEffect::RenderPass::FillOverlay, 10));
        QPointer<VisualEffect> ephemeralGuard(ephemeral);

        QMetaObject::Connection conn = QObject::connect(&safePipe, &SurfacePipeline::effectsChanged, [&] {
            safePipe.removeEffect(QStringLiteral("ephemeral"));
        });
        ephemeral->setEnabled(true);
        QObject::disconnect(conn);
        QVERIFY(ephemeralGuard.isNull());
        QVERIFY(safePipe.effect(QStringLiteral("ephemeral")) == nullptr);

        // Removing an effect inside addEffect()'s effectsChanged() must return nullptr.
        conn = QObject::connect(&safePipe, &SurfacePipeline::effectsChanged, [&] {
            safePipe.removeEffect(QStringLiteral("ephemeral2"));
        });
        auto added = std::make_unique<CallbackEffect>(QStringLiteral("ephemeral2"), VisualEffect::RenderPass::FillOverlay, 10);
        added->setEnabled(true);
        VisualEffect* returned = safePipe.addEffect(std::move(added));
        QObject::disconnect(conn);
        QCOMPARE(returned, nullptr);
        QVERIFY(safePipe.effect(QStringLiteral("ephemeral2")) == nullptr);

        // Replacing an effect inside addEffect()'s effectsChanged() must also return nullptr for the superseded instance.
        bool replacedOnce = false;
        conn = QObject::connect(&safePipe, &SurfacePipeline::effectsChanged, [&] {
            if (replacedOnce)
                return;
            replacedOnce = true;
            auto replacement = std::make_unique<CallbackEffect>(QStringLiteral("replaceable"), VisualEffect::RenderPass::FillOverlay, 15);
            replacement->setEnabled(true);
            safePipe.addEffect(std::move(replacement));
        });
        auto original = std::make_unique<CallbackEffect>(QStringLiteral("replaceable"), VisualEffect::RenderPass::FillOverlay, 5);
        original->setEnabled(true);
        VisualEffect* firstReturned = safePipe.addEffect(std::move(original));
        QObject::disconnect(conn);
        QCOMPARE(firstReturned, nullptr);
        QVERIFY(safePipe.effect(QStringLiteral("replaceable")) != nullptr);
        QCOMPARE(safePipe.effect(QStringLiteral("replaceable"))->zOrder(), 15);
    }

    // 3. Removing subsequent effects or clearing during paintPass() skips removed effects and isolates painter state.
    {
        SurfacePipeline paintPipe(&host);
        QStringList painted;
        qreal observedOpacity = -1.0;
        bool observedIdentity = false;

        auto first = std::make_unique<CallbackEffect>(QStringLiteral("first"), VisualEffect::RenderPass::FillOverlay, 1);
        first->setEnabled(true);
        first->onPaint = [&](QPainter& p, VisualEffect::RenderPass, const SurfaceGeometry&) {
            painted.push_back(QStringLiteral("first"));
            p.setOpacity(0.15);
            p.translate(20.0, 20.0);
            paintPipe.removeEffect(QStringLiteral("second"));
        };

        auto second = std::make_unique<CallbackEffect>(QStringLiteral("second"), VisualEffect::RenderPass::FillOverlay, 2);
        second->setEnabled(true);
        second->onPaint = [&](QPainter&, VisualEffect::RenderPass, const SurfaceGeometry&) {
            painted.push_back(QStringLiteral("second"));
        };

        auto third = std::make_unique<CallbackEffect>(QStringLiteral("third"), VisualEffect::RenderPass::FillOverlay, 3);
        third->setEnabled(true);
        third->onPaint = [&](QPainter& p, VisualEffect::RenderPass, const SurfaceGeometry&) {
            painted.push_back(QStringLiteral("third"));
            observedOpacity = p.opacity();
            observedIdentity = p.transform().isIdentity();
            paintPipe.clearEffects();
        };

        auto fourth = std::make_unique<CallbackEffect>(QStringLiteral("fourth"), VisualEffect::RenderPass::FillOverlay, 4);
        fourth->setEnabled(true);
        fourth->onPaint = [&](QPainter&, VisualEffect::RenderPass, const SurfaceGeometry&) {
            painted.push_back(QStringLiteral("fourth"));
        };

        paintPipe.addEffect(std::move(first));
        paintPipe.addEffect(std::move(second));
        paintPipe.addEffect(std::move(third));
        paintPipe.addEffect(std::move(fourth));

        QImage canvas(120, 48, QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        paintPipe.paintPass(painter, VisualEffect::RenderPass::FillOverlay,
                            SurfaceGeometry::fromRect(QRectF(0, 0, 120, 48)));
        QCOMPARE(painted, QStringList({QStringLiteral("first"), QStringLiteral("third")}));
        QVERIFY(qFuzzyCompare(observedOpacity, 1.0));
        QVERIFY(observedIdentity);
        QVERIFY(paintPipe.effects().isEmpty());
    }

    // 4. Adding and replacing a pre-enabled static effect triggers updated() immediately.
    {
        SurfacePipeline refreshPipe(&host);
        int updatedCount = 0;
        QObject::connect(&refreshPipe, &SurfacePipeline::updated, [&] { ++updatedCount; });

        auto preEnabled = std::make_unique<CallbackEffect>(QStringLiteral("static"), VisualEffect::RenderPass::FillOverlay, 1);
        preEnabled->setEnabled(true);
        refreshPipe.addEffect(std::move(preEnabled));
        QCOMPARE(updatedCount, 1);

        auto replacement = std::make_unique<CallbackEffect>(QStringLiteral("static"), VisualEffect::RenderPass::FillOverlay, 2);
        replacement->setEnabled(true);
        refreshPipe.addEffect(std::move(replacement));
        QCOMPARE(updatedCount, 2);
    }

    // 5. isEnabled() governs event dispatch while isActive() governs current-frame painting.
    {
        SurfacePipeline activePipe(&host);
        int hoverCount = 0;
        int paintCount = 0;

        auto triggerable = std::make_unique<CallbackEffect>(QStringLiteral("trigger"), VisualEffect::RenderPass::FillOverlay, 1);
        triggerable->m_wantsHover = true;
        triggerable->setActiveFlag(false);
        CallbackEffect* rawTrigger = triggerable.get();
        triggerable->onEvent = [&](QWidget*, QEvent* event) {
            if (event->type() == QEvent::HoverEnter) {
                ++hoverCount;
                rawTrigger->setActiveFlag(true);
            }
        };
        triggerable->onPaint = [&](QPainter&, VisualEffect::RenderPass, const SurfaceGeometry&) {
            ++paintCount;
        };
        triggerable->setEnabled(true);
        activePipe.addEffect(std::move(triggerable));

        QVERIFY(!activePipe.hasActiveEffects());
        QVERIFY(!activePipe.hasEffectInPass(VisualEffect::RenderPass::FillOverlay));

        QImage canvas(120, 48, QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        const SurfaceGeometry geo = SurfaceGeometry::fromRect(QRectF(0, 0, 120, 48));
        activePipe.paintPass(painter, VisualEffect::RenderPass::FillOverlay, geo);
        QCOMPARE(paintCount, 0);

#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
        QHoverEvent hoverEnter(QEvent::HoverEnter, QPointF(10, 10), QPointF(10, 10), QPointF(0, 0));
#else
        QHoverEvent hoverEnter(QEvent::HoverEnter, QPointF(10, 10), QPointF(0, 0));
#endif
        QCoreApplication::sendEvent(&host, &hoverEnter);
        QCOMPARE(hoverCount, 1);
        QVERIFY(activePipe.hasActiveEffects());
        QVERIFY(activePipe.hasEffectInPass(VisualEffect::RenderPass::FillOverlay));
        activePipe.paintPass(painter, VisualEffect::RenderPass::FillOverlay, geo);
        QCOMPARE(paintCount, 1);

        rawTrigger->setActiveFlag(false);
        QVERIFY(!activePipe.hasActiveEffects());
        activePipe.paintPass(painter, VisualEffect::RenderPass::FillOverlay, geo);
        QCOMPARE(paintCount, 1);

        // Built-in SheenEffect and SpotlightEffect follow the same enabled-vs-active rule.
        auto* sheen = activePipe.ensureEffect<SheenEffect>();
        sheen->setTrigger(SheenEffect::Trigger::Manual);
        sheen->setEnabled(true);
        QVERIFY(!sheen->isActive());
        sheen->setProgress(0.5);
        QVERIFY(sheen->isActive());
        sheen->stop();
        QVERIFY(!sheen->isActive());

        auto* spotlight = activePipe.ensureEffect<SpotlightEffect>();
        spotlight->setEnabled(true);
        QVERIFY(!spotlight->isActive());
        spotlight->setState(QPointF(20, 20), 0.8);
        QVERIFY(spotlight->isActive());
        spotlight->setState(QPointF(20, 20), 0.0);
        QVERIFY(!spotlight->isActive());
    }

    // 6. CardBox and ShadowWidget share a single GlassSurface and execute the unified pipeline order once.
    {
        CardBox card;
        card.setShadowVisible(true);
        card.setShadowRadius(10);
        card.setShadowOffset(QPoint(0, 0));
        card.setCornerRadius(0);
        card.setBorderVisible(true);
        card.setBorderWidth(2);
        card.setBorderColor(QColor(20, 20, 20, 255));
        card.setBackgroundColor(QColor(255, 255, 255, 30));
        card.resize(140, 80);

        QVERIFY(!card.effects()->hasGlass());
        card.effects()->setGlass([](GlassStyle& g) {
            g.enabled = true;
            g.edgeHighlight = true;
            g.edgeHighlightColor = QColor(0, 255, 0, 230);
        });
        QVERIFY(card.effects()->hasGlass());
        QVERIFY(card.effects()->isGlassEnabled());
        QVERIFY(card.effects()->glassSurface() != nullptr);

        card.effects()->glassSurface()->setBlurRadius(10.0);
        QCOMPARE(card.effects()->glassStyle().blurRadius, 10.0);

        QImage backdrop(140, 80, QImage::Format_ARGB32_Premultiplied);
        backdrop.fill(QColor(210, 30, 30));
        card.effects()->glassSurface()->setBackdropMode(GlassStyle::BackdropMode::Image);
        card.effects()->glassSurface()->setImageAnchor(&card);
        card.effects()->glassSurface()->setBackgroundImage(backdrop);
        card.effects()->glassSurface()->refreshBackdropNow();
        QVERIFY(card.effects()->glassSurface()->backdropGlobalRect().contains(
            QRect(card.mapToGlobal(card.contentRect().topLeft()), card.contentRect().size())));

        QImage cardShot(card.size(), QImage::Format_ARGB32_Premultiplied);
        cardShot.fill(Qt::transparent);

        QVector<VisualEffect::RenderPass> passes;
        QColor pixelAtBehind;
        QColor pixelAtBackdrop;
        QColor edgeAtBorder;
        QColor edgeAtForeground;
        auto probe = std::make_unique<CallbackEffect>(
            QStringLiteral("card-probe"),
            VisualEffect::RenderPass::BehindSurface | VisualEffect::RenderPass::Backdrop
                | VisualEffect::RenderPass::FillOverlay | VisualEffect::RenderPass::Border
                | VisualEffect::RenderPass::Foreground,
            10);
        probe->setEnabled(true);
        probe->onPaint = [&](QPainter&, VisualEffect::RenderPass pass, const SurfaceGeometry&) {
            passes.push_back(pass);
            if (pass == VisualEffect::RenderPass::BehindSurface)
                pixelAtBehind = cardShot.pixelColor(70, 40);
            else if (pass == VisualEffect::RenderPass::Backdrop)
                pixelAtBackdrop = cardShot.pixelColor(70, 40);
            else if (pass == VisualEffect::RenderPass::Border)
                edgeAtBorder = cardShot.pixelColor(70, 10);
            else if (pass == VisualEffect::RenderPass::Foreground)
                edgeAtForeground = cardShot.pixelColor(70, 10);
        };
        card.effects()->add(std::move(probe));

        card.render(&cardShot, QPoint(), QRegion(), QWidget::RenderFlags());

        QCOMPARE(passes, QVector<VisualEffect::RenderPass>({
            VisualEffect::RenderPass::BehindSurface,
            VisualEffect::RenderPass::Backdrop,
            VisualEffect::RenderPass::FillOverlay,
            VisualEffect::RenderPass::Border,
            VisualEffect::RenderPass::Foreground,
        }));
        // BehindSurface runs before glass backdrop, while Backdrop runs after glass backdrop.
        QVERIFY(pixelAtBehind.red() < 50);
        QVERIFY(pixelAtBackdrop.red() > 140);
        QVERIFY(pixelAtBackdrop.red() > pixelAtBackdrop.blue() + 100);
        // Border runs before glass edge highlight, while Foreground runs after glass edge highlight.
        QVERIFY(edgeAtForeground.green() > edgeAtBorder.green() + 80);
        // DropShadowEffect renders blurred shadow pixels outside contentRect in BehindSurface.
        QVERIFY(cardShot.pixelColor(5, 40).alpha() > 0);
    }

    // 7. BorderedButton passes the exact same SurfaceGeometry to FillOverlay and Foreground.
    {
        BorderedButton button;
        button.setAnimationDuration(0);
        button.setBorderWidth(4.0);
        button.setCornerRadius(8);
        button.resize(120, 44);

        SurfaceGeometry fillOverlayGeo;
        SurfaceGeometry foregroundGeo;
        auto geoProbe = std::make_unique<CallbackEffect>(
            QStringLiteral("geo-probe"),
            VisualEffect::RenderPass::FillOverlay | VisualEffect::RenderPass::Foreground,
            10);
        geoProbe->setEnabled(true);
        geoProbe->onPaint = [&](QPainter&, VisualEffect::RenderPass pass, const SurfaceGeometry& geo) {
            if (pass == VisualEffect::RenderPass::FillOverlay)
                fillOverlayGeo = geo;
            else if (pass == VisualEffect::RenderPass::Foreground)
                foregroundGeo = geo;
        };
        button.effects()->add(std::move(geoProbe));

        QImage btnShot(button.size(), QImage::Format_ARGB32_Premultiplied);
        btnShot.fill(Qt::transparent);
        button.render(&btnShot, QPoint(), QRegion(), QWidget::RenderFlags());

        QCOMPARE(foregroundGeo.outerRect(), fillOverlayGeo.outerRect());
        QCOMPARE(foregroundGeo.effectiveFillRect(), fillOverlayGeo.effectiveFillRect());
        QCOMPARE(foregroundGeo.borderWidth, 4.0);
        QCOMPARE(fillOverlayGeo.borderWidth, 4.0);
        QCOMPARE(foregroundGeo.cornerRadius, fillOverlayGeo.cornerRadius);
        QCOMPARE(foregroundGeo.fillClipPath(), fillOverlayGeo.fillClipPath());
        QVERIFY(foregroundGeo.effectiveFillRect().width() < foregroundGeo.outerRect().width());
    }

    // 8. Migrated box-model widgets (LineEdit, CompositeLineEdit, SpinBox, PlainTextEdit, ComboBox, TagWidget, PopupMenu)
    // keep GlassSurface lazy and run unified FillOverlay + Border + Foreground SurfacePipeline passes.
    {
        auto verifyWidgetPipeline = [](auto& widget, int expectedBorderWidth, bool checkForegroundGeometry) {
            QVERIFY(widget.effects() != nullptr);
            QVERIFY(!widget.effects()->hasGlass());

            SurfaceGeometry fillGeo;
            SurfaceGeometry fgGeo;
            QVector<VisualEffect::RenderPass> passes;
            auto probe = std::make_unique<CallbackEffect>(
                QStringLiteral("widget-probe"),
                VisualEffect::RenderPass::FillOverlay | VisualEffect::RenderPass::Border
                    | VisualEffect::RenderPass::Foreground,
                10);
            probe->setEnabled(true);
            probe->onPaint = [&](QPainter&, VisualEffect::RenderPass pass, const SurfaceGeometry& geo) {
                passes.push_back(pass);
                if (pass == VisualEffect::RenderPass::FillOverlay)
                    fillGeo = geo;
                else if (pass == VisualEffect::RenderPass::Foreground)
                    fgGeo = geo;
            };
            widget.effects()->add(std::move(probe));

            QImage shot(widget.size(), QImage::Format_ARGB32_Premultiplied);
            shot.fill(Qt::transparent);
            widget.render(&shot, QPoint(), QRegion(), QWidget::RenderFlags());

            QVERIFY(!widget.effects()->hasGlass());
            QCOMPARE(passes, QVector<VisualEffect::RenderPass>({
                VisualEffect::RenderPass::FillOverlay,
                VisualEffect::RenderPass::Border,
                VisualEffect::RenderPass::Foreground,
            }));
            QCOMPARE(fillGeo.borderWidth, qreal(expectedBorderWidth));
            if (checkForegroundGeometry) {
                QCOMPARE(fgGeo.outerRect(), fillGeo.outerRect());
                QCOMPARE(fgGeo.effectiveFillRect(), fillGeo.effectiveFillRect());
                QCOMPARE(fgGeo.borderWidth, fillGeo.borderWidth);
                QCOMPARE(fgGeo.fillClipPath(), fillGeo.fillClipPath());
            }

            widget.effects()->setGlassEnabled(true);
            QVERIFY(widget.effects()->hasGlass());
            QVERIFY(widget.effects()->isGlassEnabled());
            QVERIFY(widget.effects()->glassSurface() != nullptr);
        };

        LineEdit lineEdit;
        lineEdit.setAnimationDuration(0);
        lineEdit.setBorderWidth(3);
        lineEdit.resize(140, 34);
        verifyWidgetPipeline(lineEdit, 3, true);

        CompositeLineEdit compositeEdit;
        compositeEdit.setAnimationDuration(0);
        compositeEdit.setBorderWidth(2);
        compositeEdit.resize(160, 36);
        verifyWidgetPipeline(compositeEdit, 2, true);

        SpinBox spinBox;
        spinBox.setAnimationDuration(0);
        spinBox.setBorderWidth(2);
        spinBox.resize(140, 34);
        verifyWidgetPipeline(spinBox, 2, true);

        PlainTextEdit plainText;
        plainText.setAnimationDuration(0);
        plainText.setBorderWidth(2);
        plainText.resize(160, 80);
        verifyWidgetPipeline(plainText, 2, true);

        ComboBox comboBox;
        comboBox.setAnimationDuration(0);
        comboBox.setBorderWidth(3);
        comboBox.addItem(QStringLiteral("Item A"));
        comboBox.resize(150, 34);
        verifyWidgetPipeline(comboBox, 3, true);

        TagWidget tag;
        tag.setText(QStringLiteral("Tag"));
        tag.setBorderWidth(2);
        tag.resize(100, 28);
        verifyWidgetPipeline(tag, 2, true);

        PopupMenu menu;
        auto* menuStyle = new DefaultPopupMenuStyle;
        menuStyle->borderVisible = true;
        menuStyle->popupBorderWidth = 2;
        menu.setPopupStyle(menuStyle);
        menu.setShadowVisible(false);
        menu.resize(140, 80);
        verifyWidgetPipeline(menu, 2, true);

        Switch toggle;
        toggle.setAnimationDuration(0);
        toggle.setText(QStringLiteral("Switch"));
        toggle.resize(120, 32);
        verifyWidgetPipeline(toggle, 1, true);

        ProgressBar2 progressBar;
        progressBar.setAnimationEnabled(false);
        progressBar.setTrackBorder(QColor(QStringLiteral("#334155")));
        progressBar.setTrackBorderWidth(2);
        progressBar.setValue(45);
        progressBar.resize(180, 24);
        verifyWidgetPipeline(progressBar, 2, true);

        Slider2 slider2(Qt::Horizontal);
        slider2.setAnimationEnabled(false);
        slider2.setValue(40);
        slider2.resize(160, 28);
        verifyWidgetPipeline(slider2, 1, true);

        RangeSlider rangeSlider(Qt::Horizontal);
        rangeSlider.setAnimationEnabled(false);
        rangeSlider.setValues({25, 75});
        rangeSlider.resize(160, 28);
        verifyWidgetPipeline(rangeSlider, 1, true);

        ScrollBar scrollBar(Qt::Horizontal);
        ScrollBarAppearance sbStyle = scrollBar.scrollBarStyle();
        sbStyle.animationDuration = 0;
        sbStyle.autoHideEnabled = false;
        sbStyle.extent = 16;
        sbStyle.handleThickness = 12;
        sbStyle.setHandleNormalFillValue(SurfaceFill::solid(QColor(QStringLiteral("#3b82f6"))));
        sbStyle.setHandleHoverFillValue(SurfaceFill::solid(QColor(QStringLiteral("#2563eb"))));
        sbStyle.setHandlePressedFillValue(SurfaceFill::solid(QColor(QStringLiteral("#1d4ed8"))));
        sbStyle.setHandleDisabledFillValue(SurfaceFill::solid(QColor(QStringLiteral("#94a3b8"))));
        scrollBar.setScrollBarStyle(sbStyle);
        scrollBar.setRange(0, 100);
        scrollBar.setPageStep(50);
        scrollBar.setValue(25);
        scrollBar.resize(140, 16);

        QVERIFY(scrollBar.effects() != nullptr);
        SurfaceGeometry sbFillGeo;
        SurfaceGeometry sbFgGeo;
        QVector<VisualEffect::RenderPass> sbPasses;
        auto sbProbe = std::make_unique<CallbackEffect>(
            QStringLiteral("scrollbar-probe"),
            VisualEffect::RenderPass::FillOverlay | VisualEffect::RenderPass::Border
                | VisualEffect::RenderPass::Foreground,
            10);
        sbProbe->setEnabled(true);
        sbProbe->onPaint = [&](QPainter&, VisualEffect::RenderPass pass, const SurfaceGeometry& geo) {
            sbPasses.push_back(pass);
            if (pass == VisualEffect::RenderPass::FillOverlay)
                sbFillGeo = geo;
            else if (pass == VisualEffect::RenderPass::Foreground)
                sbFgGeo = geo;
        };
        scrollBar.effects()->add(std::move(sbProbe));

        QImage sbShot(scrollBar.size(), QImage::Format_ARGB32_Premultiplied);
        sbShot.fill(Qt::transparent);
        scrollBar.render(&sbShot, QPoint(), QRegion(), QWidget::RenderFlags());
        QCOMPARE(sbPasses, QVector<VisualEffect::RenderPass>({
            VisualEffect::RenderPass::FillOverlay,
            VisualEffect::RenderPass::Border,
            VisualEffect::RenderPass::Foreground,
        }));
        QCOMPARE(sbFillGeo.borderWidth, qreal(1));
        QCOMPARE(sbFgGeo.outerRect(), sbFillGeo.outerRect());
        QCOMPARE(sbFgGeo.fillClipPath(), sbFillGeo.fillClipPath());

        class TrackingScrollBarRenderer final : public ScrollBarRenderer {
        public:
            mutable int trackCalls = 0;
            mutable int handleCalls = 0;
            mutable int borderCalls = 0;
            mutable int overlayCalls = 0;

            void drawTrack(const ScrollBarPaintContext& ctx) const override {
                ++trackCalls;
                ctx.paintDefaultTrack();
            }

            void drawHandle(const ScrollBarPaintContext& ctx) const override {
                ++handleCalls;
                ctx.paintDefaultHandleFill();
            }

            void drawHandleBorder(const ScrollBarPaintContext&) const override {
                ++borderCalls;
            }

            void drawOverlay(const ScrollBarPaintContext&) const override {
                ++overlayCalls;
            }
        };

        const auto defaultScrollRenderer = scrollBar.scrollBarRenderer();
        auto customScrollRenderer = QSharedPointer<TrackingScrollBarRenderer>::create();
        scrollBar.setScrollBarRenderer(customScrollRenderer);
        QCOMPARE(scrollBar.scrollBarRenderer(), customScrollRenderer);
        sbShot.fill(Qt::transparent);
        scrollBar.render(&sbShot, QPoint(), QRegion(), QWidget::RenderFlags());
        QCOMPARE(customScrollRenderer->trackCalls, 1);
        QCOMPARE(customScrollRenderer->handleCalls, 1);
        QCOMPARE(customScrollRenderer->borderCalls, 1);
        QCOMPARE(customScrollRenderer->overlayCalls, 1);
        scrollBar.resetScrollBarRenderer();
        QCOMPARE(scrollBar.scrollBarRenderer(), defaultScrollRenderer);

        QScrollArea scrollArea;
        auto* overlay = OverlayScrollBar::installOn(scrollArea);
        QVERIFY(overlay != nullptr);
        overlay->setScrollBarRenderer(customScrollRenderer);
        QCOMPARE(overlay->scrollBarRenderer(), customScrollRenderer);
        QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), customScrollRenderer);
        QCOMPARE(overlay->horizontalScrollBar()->scrollBarRenderer(), customScrollRenderer);
        overlay->resetScrollBarRenderer();
        QCOMPARE(overlay->scrollBarRenderer(), defaultScrollRenderer);
    }
}

QTEST_MAIN(SurfaceFillTest)

#include "tstsurfacefill.moc"
