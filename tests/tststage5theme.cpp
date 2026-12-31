#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/labels/tagrenderer.h"
#include "animatedwidgets/labels/tagwidget.h"
#include "animatedwidgets/progressbars/progressbar2.h"
#include "animatedwidgets/progressbars/progressbarrenderer.h"
#include "animatedwidgets/scrollbars/overlayscrollbar.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/scrollbars/scrollbarrenderer.h"
#include "animatedwidgets/sliders/rangeslider.h"
#include "animatedwidgets/sliders/slider2.h"
#include "animatedwidgets/sliders/sliderrenderer.h"
#include "animatedwidgets/style/theme.h"
#include "themefixtures.h"
#include "animatedwidgets/style/themecodec.h"
#include "animatedwidgets/switches/switch.h"
#include "animatedwidgets/switches/switchrenderer.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include "../styleeditor/plugins/stylepluginregistry.h"
#include "../styleeditor/preview/stylepreviewcanvas.h"
#include "../styleeditor/preview/stylepreviewworker.h"

#include <QApplication>
#include <QJsonDocument>
#include <QMainWindow>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QPluginLoader>
#include <QScrollArea>
#include <QtTest>

#include <functional>
#include <memory>

using namespace animatedwidgets;
using namespace animatedwidgets::testsupport;

namespace {

class CustomTagRenderer : public TagRenderer {
public:
    QMarginsF contentInsets(const TagLayoutOption&) const override {
        return QMarginsF(4.0, 2.0, 4.0, 2.0);
    }
};

class CustomSwitchRenderer : public SwitchRenderer {
public:
    QMarginsF contentInsets(const SwitchLayoutOption&) const override {
        return QMarginsF(3.0, 1.0, 3.0, 1.0);
    }
};

class CustomProgressBarRenderer : public ProgressBarRenderer {
public:
    QMarginsF contentInsets(const ProgressBarLayoutOption&) const override {
        return QMarginsF(2.0, 2.0, 2.0, 2.0);
    }
};

class CustomSliderRenderer : public SliderRenderer {
public:
    QMarginsF contentInsets(const SliderLayoutOption&) const override {
        return QMarginsF(5.0, 3.0, 5.0, 3.0);
    }
};

class CustomScrollBarRenderer : public ScrollBarRenderer {
};

void showOffscreen(QWidget* widget) {
    widget->setAttribute(Qt::WA_DontShowOnScreen, true);
    widget->show();
    QCoreApplication::processEvents();
}

} // namespace

class Stage5DetachRelay : public QObject {
    Q_OBJECT

public:
    std::function<void()> callback;

public slots:
    void onDetached() {
        if (callback)
            callback();
    }
};

class Stage5ThemeTest : public QObject {
    Q_OBJECT

private slots:
    void tagWidgetThemeLockStyleObjectGlassRendererEffects();
    void switchThemeLockGlassRendererEffects();
    void progressBar2ThemeLockStyleObjectGlassRendererEffects();
    void slidersThemeVariantsStyleObjectGlassRendererEffects();
    void scrollBarAndOverlayScrollBarThemeAndRenderer();
    void overlayScrollBarInheritsLibraryScrollBarWithoutLockingTheme();
    void layeredDirectVsStyleObjectOverridesImmediateMerge();
    void lazyGlassInitializationPreservesThemeFields();
    void overlayScrollBarDanglingThemeContextOnSecondAxis();
    void dualContextAndPreviewCanvasStrictIsolation();
    void previewCanvasThemeProtocolAndDiagnostics();
    void previewWorkerCommitFailureDiagnostics();
    void legacyPluginAbiAndWindowTeardownOrder();
    void crossPluginSharedThemeContextAndDeferredUnload();
    void crossPluginMultiRendererUnloadFailureAndQssOwner();
    void reentrantPluginUnloadDuringDetachKeepsModuleAliveUntilUnwind();
    void previewCanvasDestroyingSiblingBindingDuringSyncContinuesCleanly();
    void clearRendererAndStyleObjectDestructionSafety();
    void overlayScrollBarDualAxisForwardingSafety();
    void stage5WidgetsResetThemeOverridesHandlesEffectOnlyOverrides();
    void previewWorkerEffectDefaultsAndResetPreserveThemeInheritance();
};

void Stage5ThemeTest::tagWidgetThemeLockStyleObjectGlassRendererEffects() {
    ThemeContext ctx;
    auto customRenderer = QSharedPointer<const TagRenderer>(new CustomTagRenderer);
    QVERIFY(ctx.rendererRegistry().registerTagRenderer(
        QStringLiteral("tag.custom"), [customRenderer](const QVariantMap&) { return customRenderer; }));

    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark()
        .edit(QStringLiteral("Tag"), [](WidgetStyleData& r) {
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(10.0).styleData());
            r.setRenderer(RendererRef::byId(QStringLiteral("tag.custom")));
            r.setEffect(SheenStyle().setDuration(420).styleData());
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark.isValid());

    ctx.themeManager().setTheme(light);

    TagWidget tag;
    tag.setThemeContext(&ctx);
    tag.setText(QStringLiteral("Alpha"));
    showOffscreen(&tag);

    const QColor lightBg = light.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor();
    QCOMPARE(tag.backgroundColor(), lightBg);
    QCOMPARE(tag.content(), light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    // Same-value locking on borderWidth
    const int lockedBorderWidth = tag.borderWidth();
    tag.setBorderWidth(lockedBorderWidth);

    // Style-object replacement tracks contributed fields and revokes cleared ones
    TagAppearance customStyle;
    customStyle.background = QColor(QStringLiteral("#fef08a"));
    tag.setTagStyle(customStyle);
    QCOMPARE(tag.backgroundColor(), QColor(QStringLiteral("#fef08a")));

    ctx.themeManager().setTheme(dark);
    QCOMPARE(tag.backgroundColor(), QColor(QStringLiteral("#fef08a")));
    QCOMPARE(tag.borderWidth(), lockedBorderWidth);
    QCOMPARE(tag.content(), dark.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());
    QVERIFY(tag.effects()->isGlassEnabled());
    QCOMPARE(tag.effects()->glassStyle().blurRadius, 10.0);
    QCOMPARE(tag.tagRenderer(), customRenderer);
    QVERIFY(tag.effects()->effect(SheenEffect::staticEffectId()) != nullptr);

    // Replacing TagAppearance with defaults revokes background override back to theme while keeping direct borderWidth lock
    tag.setTagStyle(TagAppearance{});
    QCOMPARE(tag.backgroundColor(), dark.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor());
    QCOMPARE(tag.borderWidth(), lockedBorderWidth);

    // Single-field glass lock must not lock other glass fields
    tag.effects()->setGlass([](GlassStyle& g) { g.blurRadius = 14.0; });
    const Theme dark2 = ThemeFixture::from(dark, QStringLiteral("dark2"))
        .edit(QStringLiteral("Tag"), [](WidgetStyleData& r) {
            r.setEffect(GlassStyle().setBlurRadius(8.0)
                .setEdgeHighlight(true).styleData());
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark2.isValid());
    ctx.themeManager().setTheme(dark2);
    QCOMPARE(tag.effects()->glassStyle().blurRadius, 14.0);
    QVERIFY(tag.effects()->glassStyle().edgeHighlight);

    tag.resetThemeOverrides();
    QCOMPARE(tag.effects()->glassStyle().blurRadius, 8.0);
}

void Stage5ThemeTest::switchThemeLockGlassRendererEffects() {
    ThemeContext ctx;
    auto customRenderer = QSharedPointer<const SwitchRenderer>(new CustomSwitchRenderer);
    QVERIFY(ctx.rendererRegistry().registerSwitchRenderer(
        QStringLiteral("switch.custom"), [customRenderer](const QVariantMap&) { return customRenderer; }));

    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark()
        .edit(QStringLiteral("Switch"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::animationDuration(), 180);
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(9.0).styleData());
            r.setRenderer(RendererRef::byId(QStringLiteral("switch.custom")));
            r.setEffect(SheenStyle().setDuration(500).styleData());
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark.isValid());

    ctx.themeManager().setTheme(light);

    Switch sw;
    sw.setThemeContext(&ctx);
    showOffscreen(&sw);

    QCOMPARE(sw.checkedTrackFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(sw.uncheckedTrackFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));

    // Same-value lock on checkedTrackColor
    sw.setCheckedTrackColor(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());

    ctx.themeManager().setTheme(dark);
    QCOMPARE(sw.checkedTrackFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(sw.uncheckedTrackFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
    QCOMPARE(sw.animationDuration(), 180);
    QVERIFY(sw.effects()->isGlassEnabled());
    QCOMPARE(sw.effects()->glassStyle().blurRadius, 9.0);
    QCOMPARE(sw.switchRenderer(), customRenderer);
    QVERIFY(sw.effects()->effect(SheenEffect::staticEffectId()) != nullptr);

    sw.resetThemeOverrides();
    QCOMPARE(sw.checkedTrackFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
}

void Stage5ThemeTest::progressBar2ThemeLockStyleObjectGlassRendererEffects() {
    ThemeContext ctx;
    auto customRenderer = QSharedPointer<const ProgressBarRenderer>(new CustomProgressBarRenderer);
    QVERIFY(ctx.rendererRegistry().registerProgressBarRenderer(
        QStringLiteral("progress.custom"), [customRenderer](const QVariantMap&) { return customRenderer; }));

    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark()
        .edit(QStringLiteral("ProgressBar"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 4);
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(7.0).styleData());
            r.setRenderer(RendererRef::byId(QStringLiteral("progress.custom")));
            r.setEffect(SheenStyle().setDuration(350).styleData());
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark.isValid());

    ctx.themeManager().setTheme(light);

    ProgressBar2 bar;
    bar.setThemeContext(&ctx);
    bar.setValue(50);
    showOffscreen(&bar);

    QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
    QCOMPARE(bar.fillNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(bar.textNormal(), light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    // Direct lock on textNormal + style-object lock on fillNormal
    bar.setTextNormal(light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());
    ProgressBarAppearance customStyle;
    customStyle.fill.setNormalFillValue(SurfaceFill::solid(QColor(QStringLiteral("#ec4899"))));
    bar.setProgressBarStyle(customStyle);

    ctx.themeManager().setTheme(dark);
    QCOMPARE(bar.textNormal(), light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());
    QCOMPARE(bar.fillNormalFill(), SurfaceFill::solid(QColor(QStringLiteral("#ec4899"))));
    QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
    QCOMPARE(bar.trackCornerRadius(), 4);
    QVERIFY(bar.effects()->isGlassEnabled());
    QCOMPARE(bar.effects()->glassStyle().blurRadius, 7.0);
    QCOMPARE(bar.progressBarRenderer(), customRenderer);
    QVERIFY(bar.effects()->effect(SheenEffect::staticEffectId()) != nullptr);

    // Replacing style object with defaults revokes fillNormal back to theme while keeping direct textNormal lock
    bar.setProgressBarStyle(ProgressBarAppearance{});
    QCOMPARE(bar.fillNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(bar.textNormal(), light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    bar.resetThemeOverrides();
    QCOMPARE(bar.textNormal(), dark.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());
}

void Stage5ThemeTest::slidersThemeVariantsStyleObjectGlassRendererEffects() {
    ThemeContext ctx;
    auto customRenderer = QSharedPointer<const SliderRenderer>(new CustomSliderRenderer);
    QVERIFY(ctx.rendererRegistry().registerSliderRenderer(
        QStringLiteral("slider.custom"), [customRenderer](const QVariantMap&) { return customRenderer; }));

    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark()
        .edit(QStringLiteral("Slider"), [](WidgetStyleData& r) {
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(8.0).styleData());
            r.setRenderer(RendererRef::byId(QStringLiteral("slider.custom")));
            r.setEffect(SheenStyle().setDuration(400).styleData());
        })
        .edit(QStringLiteral("Slider2"), [](WidgetStyleData& r) {
            r.setProperty(QStringLiteral("trackColor"), QColor(QStringLiteral("#10b981")));
        })
        .edit(QStringLiteral("RangeSlider"), [](WidgetStyleData& r) {
            r.setProperty(QStringLiteral("trackColor"), QColor(QStringLiteral("#f59e0b")));
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark.isValid());

    ctx.themeManager().setTheme(light);

    Slider2 single;
    single.setThemeContext(&ctx);
    RangeSlider range;
    range.setThemeContext(&ctx);
    showOffscreen(&single);
    showOffscreen(&range);

    QCOMPARE(single.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(range.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(single.railHoverFill(), single.railNormalFill());

    // Lock railNormal directly on single, style-object override handleBorderNormal on range
    single.setRailNormal(light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>());
    SliderAppearance rangeCustom;
    rangeCustom.handle.borderNormal = QColor(QStringLiteral("#a855f7"));
    range.setSliderStyle(rangeCustom);

    ctx.themeManager().setTheme(dark);

    QCOMPARE(single.trackNormalFill(), SurfaceFill::solid(QColor(QStringLiteral("#10b981"))));
    QCOMPARE(range.trackNormalFill(), SurfaceFill::solid(QColor(QStringLiteral("#f59e0b"))));
    QCOMPARE(single.railNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
    QCOMPARE(range.railNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
    QCOMPARE(range.handleBorderNormal(), QColor(QStringLiteral("#a855f7")));
    QVERIFY(single.effects()->isGlassEnabled());
    QVERIFY(range.effects()->isGlassEnabled());
    QCOMPARE(single.sliderRenderer(), customRenderer);
    QCOMPARE(range.sliderRenderer(), customRenderer);
    QVERIFY(single.effects()->effect(SheenEffect::staticEffectId()) != nullptr);
    QVERIFY(range.effects()->effect(SheenEffect::staticEffectId()) != nullptr);

    // Revoke range's style-object override
    range.setSliderStyle(SliderAppearance{});
    QCOMPARE(range.handleBorderNormal(), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());

    single.resetThemeOverrides();
    QCOMPARE(single.railNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
}

void Stage5ThemeTest::scrollBarAndOverlayScrollBarThemeAndRenderer() {
    ThemeContext ctx;
    auto customRenderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
    QVERIFY(ctx.rendererRegistry().registerScrollBarRenderer(
        QStringLiteral("scrollbar.custom"), [customRenderer](const QVariantMap&) { return customRenderer; }));

    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark()
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 5);
            r.setRenderer(RendererRef::byId(QStringLiteral("scrollbar.custom")));
            r.setEffect(SheenStyle().setDuration(300).styleData());
        })
        .build(&ctx.effectSchemas());
    QVERIFY(dark.isValid());

    ctx.themeManager().setTheme(light);

    ScrollBar bar(Qt::Vertical);
    bar.setThemeContext(&ctx);
    showOffscreen(&bar);

    QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0xcbd5e1)));
    QCOMPARE(bar.handleHoverFill(), bar.handleNormalFill());
    QCOMPARE(bar.handlePressedFill(), SurfaceFill::solid(QColor(0x2563eb)));

    QScrollArea area;
    auto* content = new QWidget(&area);
    content->setMinimumSize(400, 400);
    area.setWidget(content);
    area.resize(160, 120);
    auto* overlay = OverlayScrollBar::installOn(area, Qt::Vertical | Qt::Horizontal);
    QVERIFY(overlay);
    overlay->setThemeContext(&ctx);
    showOffscreen(&area);

    QVERIFY(overlay->verticalScrollBar());
    QCOMPARE(overlay->verticalScrollBar()->handleNormalFill(), SurfaceFill::solid(QColor(0xcbd5e1)));

    ctx.themeManager().setTheme(dark);

    QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0x475569)));
    QCOMPARE(bar.cornerRadius(), 5);
    QCOMPARE(bar.scrollBarRenderer(), customRenderer);
    QVERIFY(bar.effects()->effect(SheenEffect::staticEffectId()) != nullptr);

    QCOMPARE(overlay->verticalScrollBar()->handleNormalFill(), SurfaceFill::solid(QColor(0x475569)));
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 5);
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), customRenderer);
}

void Stage5ThemeTest::overlayScrollBarInheritsLibraryScrollBarWithoutLockingTheme() {
    ThemeContext ctx1;
    ThemeContext ctx2;
    auto baseRenderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
    auto roleRenderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
    auto ctx2Renderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
    auto srcExplicitRenderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
    auto overlayExplicitRenderer = QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);

    QVERIFY(ctx1.rendererRegistry().registerScrollBarRenderer(
        QStringLiteral("sb.base"), [baseRenderer](const QVariantMap&) { return baseRenderer; }));
    QVERIFY(ctx1.rendererRegistry().registerScrollBarRenderer(
        QStringLiteral("sb.accent"), [roleRenderer](const QVariantMap&) { return roleRenderer; }));
    QVERIFY(ctx2.rendererRegistry().registerScrollBarRenderer(
        QStringLiteral("sb.ctx2"), [ctx2Renderer](const QVariantMap&) { return ctx2Renderer; }));

    const Theme theme1 = ThemeFixture::dark(QStringLiteral("s5-12-t1"))
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 8);
            r.setRenderer(RendererRef::byId(QStringLiteral("sb.base")));
        })
        .editRole(QStringLiteral("ScrollBar"), QStringLiteral("accent"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 11);
            r.setRenderer(RendererRef::byId(QStringLiteral("sb.accent")));
        })
        .build();
    const Theme theme2 = ThemeFixture::light(QStringLiteral("s5-12-t2"))
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 14);
            r.setRenderer(RendererRef::byId(QStringLiteral("sb.ctx2")));
        })
        .build();
    QVERIFY(theme1.isValid() && theme2.isValid());

    // 1. Unthemed source ScrollBar with explicit renderer/radius -> overlay inherits as base fallback,
    //    NOT an explicit lock, so applying a theme later overrides both cleanly.
    QScrollArea area;
    auto* content = new QWidget(&area);
    content->setMinimumSize(400, 400);
    area.setWidget(content);
    area.resize(160, 120);

    auto* sourceBar = new ScrollBar(Qt::Vertical, &area);
    sourceBar->setScrollBarRenderer(srcExplicitRenderer);
    area.setVerticalScrollBar(sourceBar);

    auto* overlay = OverlayScrollBar::installOn(area, Qt::Vertical);
    QVERIFY(overlay && overlay->verticalScrollBar());
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), srcExplicitRenderer);

    // 2. Apply theme1 on shared context -> overlay resolves theme1's baseRenderer and cornerRadius=8.
    ThemeScope::create(&area, &ctx1);
    ctx1.themeManager().setTheme(theme1);
    showOffscreen(&area);
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), baseRenderer);
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 8);

    // 3. Assign distinct styleRole to overlay -> resolves roleRenderer & cornerRadius=11, unaffected by sourceBar.
    overlay->setStyleRole(QStringLiteral("accent"));
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), roleRenderer);
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 11);

    // Mutating a non-themeable field on sourceBar triggers scrollBarStyleChanged; overlay must keep its role!
    sourceBar->setExtent(16);
    QCoreApplication::processEvents();
    QCOMPARE(overlay->verticalScrollBar()->extent(), 16);
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), roleRenderer);
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 11);

    // 4. Assign distinct ThemeContext to overlay -> resolves ctx2Renderer & cornerRadius=14 independently.
    ctx2.themeManager().setTheme(theme2);
    overlay->setThemeContext(&ctx2);
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), ctx2Renderer);
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 14);

    // 5. Explicit business renderer on OverlayScrollBar still locks over theme, and resetThemeOverrides reverts it.
    overlay->setScrollBarRenderer(overlayExplicitRenderer);
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), overlayExplicitRenderer);
    overlay->resetThemeOverrides();
    QCOMPARE(overlay->verticalScrollBar()->scrollBarRenderer(), ctx2Renderer);
}

void Stage5ThemeTest::layeredDirectVsStyleObjectOverridesImmediateMerge() {
    ThemeContext ctx;
    const Theme light = ThemeFixture::light(QStringLiteral("s5-05-light"))
        .edit(QStringLiteral("Tag"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 6); })
        .edit(QStringLiteral("ProgressBar"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 4); })
        .edit(QStringLiteral("Slider"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::animationDuration(), 120); })
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 3); })
        .build();
    const Theme dark = ThemeFixture::dark(QStringLiteral("s5-05-dark"))
        .edit(QStringLiteral("Tag"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 9); })
        .edit(QStringLiteral("ProgressBar"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 8); })
        .edit(QStringLiteral("Slider"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::animationDuration(), 260); })
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 7); })
        .build();
    QVERIFY(light.isValid() && dark.isValid());
    ctx.themeManager().setTheme(dark);

    // 1. TagWidget: direct lock (17) -> style-object override (23) -> default style restores direct lock (17)
    //    while unrelated theme field (background) stays immediately at dark theme value.
    {
        TagWidget tag;
        tag.setThemeContext(&ctx);
        showOffscreen(&tag);
        QCOMPARE(tag.backgroundColor(), dark.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor());
        QCOMPARE(tag.cornerRadius(), 9);

        tag.setCornerRadius(17);
        TagAppearance style23;
        style23.cornerRadius = 23;
        tag.setTagStyle(style23);
        QCOMPARE(tag.cornerRadius(), 23);
        QCOMPARE(tag.backgroundColor(), dark.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor());

        tag.setTagStyle(TagAppearance{});
        QCOMPARE(tag.cornerRadius(), 17);
        QCOMPARE(tag.backgroundColor(), dark.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor());

        ctx.themeManager().setTheme(light);
        QCOMPARE(tag.cornerRadius(), 17);
        QCOMPARE(tag.backgroundColor(), light.snapshot()->globalProperty(StylePropertyNames::surfaceColor()).value<SurfaceFill>().solidColor());

        tag.clearCornerRadiusOverride();
        QCOMPARE(tag.cornerRadius(), 6);
        ctx.themeManager().setTheme(dark);
    }

    // 2. ProgressBar2
    {
        ProgressBar2 bar;
        bar.setThemeContext(&ctx);
        showOffscreen(&bar);
        QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));
        QCOMPARE(bar.trackCornerRadius(), 8);

        bar.setTrackCornerRadius(17);
        ProgressBarAppearance style23;
        style23.track.cornerRadius = 23;
        bar.setProgressBarStyle(style23);
        QCOMPARE(bar.trackCornerRadius(), 23);
        QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));

        bar.setProgressBarStyle(ProgressBarAppearance{});
        QCOMPARE(bar.trackCornerRadius(), 17);
        QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));

        ctx.themeManager().setTheme(light);
        QCOMPARE(bar.trackCornerRadius(), 17);
        QCOMPARE(bar.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>()));

        bar.clearTrackCornerRadiusOverride();
        QCOMPARE(bar.trackCornerRadius(), 4);
        ctx.themeManager().setTheme(dark);
    }

    // 3. Slider2 & RangeSlider
    {
        Slider2 single;
        single.setThemeContext(&ctx);
        RangeSlider range;
        range.setThemeContext(&ctx);
        showOffscreen(&single);
        showOffscreen(&range);
        QCOMPARE(single.stateAnimationDuration(), 260);
        QCOMPARE(range.stateAnimationDuration(), 260);

        single.setStateAnimationDuration(175);
        range.setStateAnimationDuration(175);

        SliderAppearance style230;
        style230.stateAnimationDuration = 230;
        single.setSliderStyle(style230);
        range.setSliderStyle(style230);
        QCOMPARE(single.stateAnimationDuration(), 230);
        QCOMPARE(range.stateAnimationDuration(), 230);
        QCOMPARE(single.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
        QCOMPARE(range.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));

        single.setSliderStyle(SliderAppearance{});
        range.setSliderStyle(SliderAppearance{});
        QCOMPARE(single.stateAnimationDuration(), 175);
        QCOMPARE(range.stateAnimationDuration(), 175);
        QCOMPARE(single.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
        QCOMPARE(range.trackNormalFill(), SurfaceFill::solid(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));

        ctx.themeManager().setTheme(light);
        QCOMPARE(single.stateAnimationDuration(), 175);
        QCOMPARE(range.stateAnimationDuration(), 175);
        QCOMPARE(single.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
        QCOMPARE(range.trackNormalFill(), SurfaceFill::solid(light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));

        single.clearStateAnimationDurationOverride();
        range.clearStateAnimationDurationOverride();
        QCOMPARE(single.stateAnimationDuration(), 120);
        QCOMPARE(range.stateAnimationDuration(), 120);
        ctx.themeManager().setTheme(dark);
    }

    // 4. ScrollBar
    {
        ScrollBar bar(Qt::Vertical);
        bar.setThemeContext(&ctx);
        showOffscreen(&bar);
        QCOMPARE(bar.cornerRadius(), 7);
        QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0x475569)));

        bar.setCornerRadius(11);
        ScrollBarAppearance style15;
        style15.cornerRadius = 15;
        bar.setScrollBarStyle(style15);
        QCOMPARE(bar.cornerRadius(), 15);
        QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0x475569)));

        bar.setScrollBarStyle(ScrollBarAppearance{});
        QCOMPARE(bar.cornerRadius(), 11);
        QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0x475569)));

        ctx.themeManager().setTheme(light);
        QCOMPARE(bar.cornerRadius(), 11);
        QCOMPARE(bar.handleNormalFill(), SurfaceFill::solid(QColor(0xcbd5e1)));

        bar.clearCornerRadiusOverride();
        QCOMPARE(bar.cornerRadius(), 3);
    }
}

void Stage5ThemeTest::lazyGlassInitializationPreservesThemeFields() {
    ThemeContext ctx;
    const QColor themeTint(12, 34, 56, 180);
    const QColor themeTint2(90, 20, 140, 160);

    const auto configureGlassRule = [&](WidgetStyleData& r, qreal blur, const QColor& tint) {
        r.setEffect(GlassStyle().setEnabled(false)
            .setBlurRadius(blur)
            .setTint(tint).styleData());
    };

    const Theme theme1 = ThemeFixture::dark(QStringLiteral("s5-06-t1"))
        .edit(QStringLiteral("Tag"), [&](WidgetStyleData& r) { configureGlassRule(r, 22.0, themeTint); })
        .edit(QStringLiteral("Switch"), [&](WidgetStyleData& r) { configureGlassRule(r, 22.0, themeTint); })
        .edit(QStringLiteral("ProgressBar"), [&](WidgetStyleData& r) { configureGlassRule(r, 22.0, themeTint); })
        .edit(QStringLiteral("Slider"), [&](WidgetStyleData& r) { configureGlassRule(r, 22.0, themeTint); })
        .build();
    const Theme theme2 = ThemeFixture::light(QStringLiteral("s5-06-t2"))
        .edit(QStringLiteral("Tag"), [&](WidgetStyleData& r) { configureGlassRule(r, 18.0, themeTint2); })
        .edit(QStringLiteral("Switch"), [&](WidgetStyleData& r) { configureGlassRule(r, 18.0, themeTint2); })
        .edit(QStringLiteral("ProgressBar"), [&](WidgetStyleData& r) { configureGlassRule(r, 18.0, themeTint2); })
        .edit(QStringLiteral("Slider"), [&](WidgetStyleData& r) { configureGlassRule(r, 18.0, themeTint2); })
        .build();
    QVERIFY(theme1.isValid() && theme2.isValid());

    ctx.themeManager().setTheme(theme1);

    // Case A: Visible themed widget has glass.enabled=false (so GlassSurface wasn't created yet).
    // Calling setGlassEnabled(true) must materialize theme's blurRadius (22.0) and tint!
    TagWidget tag;
    Switch sw;
    ProgressBar2 bar;
    Slider2 slider;
    RangeSlider range;
    for (QWidget* w : std::initializer_list<QWidget*>{&tag, &sw, &bar, &slider, &range})
        showOffscreen(w);
    tag.setThemeContext(&ctx);
    sw.setThemeContext(&ctx);
    bar.setThemeContext(&ctx);
    slider.setThemeContext(&ctx);
    range.setThemeContext(&ctx);

    QVERIFY(!tag.effects()->isGlassEnabled());
    QVERIFY(!sw.effects()->isGlassEnabled());
    QVERIFY(!bar.effects()->isGlassEnabled());
    QVERIFY(!slider.effects()->isGlassEnabled());
    QVERIFY(!range.effects()->isGlassEnabled());

    tag.effects()->setGlassEnabled(true);
    sw.effects()->setGlassEnabled(true);
    bar.effects()->setGlassEnabled(true);
    slider.effects()->setGlassEnabled(true);
    range.effects()->setGlassEnabled(true);

    QCOMPARE(tag.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(tag.effects()->glassStyle().tint, themeTint);
    QCOMPARE(sw.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(sw.effects()->glassStyle().tint, themeTint);
    QCOMPARE(bar.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(bar.effects()->glassStyle().tint, themeTint);
    QCOMPARE(slider.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(slider.effects()->glassStyle().tint, themeTint);
    QCOMPARE(range.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(range.effects()->glassStyle().tint, themeTint);

    // Case B: S5-13 lazy allocation: calling setGlassEnabled(false) and locking default blurRadius (6.0)
    // must keep effects()->hasGlass() == false until glass is actually enabled!
    {
        TagWidget lazyTag;
        Switch lazySw;
        ProgressBar2 lazyBar;
        Slider2 lazySlider;
        RangeSlider lazyRange;

        lazyTag.setThemeContext(&ctx);
        lazySw.setThemeContext(&ctx);
        lazyBar.setThemeContext(&ctx);
        lazySlider.setThemeContext(&ctx);
        lazyRange.setThemeContext(&ctx);

        const auto lockDefaultGlass = [](SurfaceEffects* fx) {
            fx->setGlassEnabled(false);
            fx->setGlass([](GlassStyle& g) { g.setBlurRadius(6.0); });
        };
        lockDefaultGlass(lazyTag.effects());
        lockDefaultGlass(lazySw.effects());
        lockDefaultGlass(lazyBar.effects());
        lockDefaultGlass(lazySlider.effects());
        lockDefaultGlass(lazyRange.effects());

        QVERIFY(!lazyTag.effects()->hasGlass());
        QVERIFY(!lazySw.effects()->hasGlass());
        QVERIFY(!lazyBar.effects()->hasGlass());
        QVERIFY(!lazySlider.effects()->hasGlass());
        QVERIFY(!lazyRange.effects()->hasGlass());

        lazyTag.effects()->setGlassEnabled(true);
        lazySw.effects()->setGlassEnabled(true);
        lazyBar.effects()->setGlassEnabled(true);
        lazySlider.effects()->setGlassEnabled(true);
        lazyRange.effects()->setGlassEnabled(true);

        QVERIFY(lazyTag.effects()->hasGlass());
        QCOMPARE(lazyTag.effects()->glassStyle().blurRadius, 6.0);
        QCOMPARE(lazyTag.effects()->glassStyle().tint, themeTint);
        QCOMPARE(lazySw.effects()->glassStyle().blurRadius, 6.0);
        QCOMPARE(lazySw.effects()->glassStyle().tint, themeTint);
        QCOMPARE(lazyBar.effects()->glassStyle().blurRadius, 6.0);
        QCOMPARE(lazyBar.effects()->glassStyle().tint, themeTint);
        QCOMPARE(lazySlider.effects()->glassStyle().blurRadius, 6.0);
        QCOMPARE(lazySlider.effects()->glassStyle().tint, themeTint);
        QCOMPARE(lazyRange.effects()->glassStyle().blurRadius, 6.0);
        QCOMPARE(lazyRange.effects()->glassStyle().tint, themeTint);
    }

    // Case C: Hidden widget synced under theme1, theme switches to theme2 while hidden,
    // user locks default blurRadius (6.0) -> still lazy until setGlassEnabled(true), then keeps 6.0 + picks up themeTint2!
    TagWidget hiddenTag;
    hiddenTag.setThemeContext(&ctx);
    showOffscreen(&hiddenTag);
    hiddenTag.hide();
    ctx.themeManager().setTheme(theme2);
    hiddenTag.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(6.0); });
    QVERIFY(!hiddenTag.effects()->hasGlass());
    hiddenTag.effects()->setGlassEnabled(true);
    QVERIFY(hiddenTag.effects()->hasGlass());
    QCOMPARE(hiddenTag.effects()->glassStyle().blurRadius, 6.0);
    QCOMPARE(hiddenTag.effects()->glassStyle().tint, themeTint2);
}

void Stage5ThemeTest::overlayScrollBarDanglingThemeContextOnSecondAxis() {
    ThemeContext fallbackCtx;
    const Theme light = makeLightTheme();
    const Theme dark = ThemeFixture::dark(QStringLiteral("s5-07-dark"))
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) { r.setProperty(StylePropertyNames::cornerRadius(), 9); })
        .build();
    QVERIFY(dark.isValid());
    fallbackCtx.themeManager().setTheme(light);

    QScrollArea area;
    ThemeScope::create(&area, &fallbackCtx);
    auto* content = new QWidget(&area);
    content->setMinimumSize(400, 400);
    area.setWidget(content);
    area.resize(160, 120);

    auto* overlay = OverlayScrollBar::installOn(area, Qt::Vertical);
    QVERIFY(overlay);
    QVERIFY(overlay->verticalScrollBar());
    QVERIFY(!overlay->horizontalScrollBar());

    {
        ThemeContext localCtx;
        localCtx.themeManager().setTheme(dark);
        overlay->setThemeContext(&localCtx);
        showOffscreen(&area);
        QCOMPARE(overlay->themeContext(), &localCtx);
        QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 9);
    }

    // localCtx is now destroyed. Lazily enabling the second axis must NOT dereference a dangling pointer.
    OverlayScrollBar* reused = OverlayScrollBar::installOn(area, Qt::Vertical | Qt::Horizontal);
    QCOMPARE(reused, overlay);
    QVERIFY(overlay->horizontalScrollBar());
    QCOMPARE(overlay->themeContext(), &fallbackCtx);

    fallbackCtx.themeManager().setTheme(dark);
    QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 9);
    QCOMPARE(overlay->horizontalScrollBar()->cornerRadius(), 9);
}

void Stage5ThemeTest::dualContextAndPreviewCanvasStrictIsolation() {
    const QString originalAppQss = qApp->styleSheet();
    const QString hostBaseline = QStringLiteral("QWidget { letter-spacing: 0px; }");
    qApp->setStyleSheet(hostBaseline);

    ThemeContext mainCtx;
    ThemeContext::setApplicationStyleSheetOwner(&mainCtx);
    mainCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);

    const Theme mainTheme = ThemeFixture::light(QStringLiteral("main-host"))
        .setNativeStyleSheet(QStringLiteral("QPushButton { color: #112233; }"))
        .build();
    QVERIFY(mainTheme.isValid());
    mainCtx.themeManager().setTheme(mainTheme);
    QCOMPARE(qApp->styleSheet(), QStringLiteral("QPushButton { color: #112233; }"));

    {
        StylePreviewCanvas canvas;
        auto* previewBtn = new FilledButton(&canvas);
        canvas.addPreview(previewBtn);
        showOffscreen(&canvas);

        const Theme previewDark = ThemeFixture::dark(QStringLiteral("preview-dark"))
            .setNativeStyleSheet(QStringLiteral("QLabel { color: #ff00ff; }"))
            .build();
        QVERIFY(previewDark.isValid());

        canvas.setPreviewTheme(previewDark);
        // Preview canvas updates its own isolated context and local stylesheet without polluting qApp!
        QCOMPARE(previewBtn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(previewDark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
        QCOMPARE(qApp->styleSheet(), QStringLiteral("QPushButton { color: #112233; }"));
        QVERIFY(canvas.styleSheet().contains(QStringLiteral("#ff00ff")));
    }

    // Destroying StylePreviewCanvas must leave main context's qApp QSS untouched
    QCOMPARE(qApp->styleSheet(), QStringLiteral("QPushButton { color: #112233; }"));

    mainCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    QCOMPARE(qApp->styleSheet(), hostBaseline);

    ThemeContext::setApplicationStyleSheetOwner(&ThemeContext::defaultContext());
    qApp->setStyleSheet(originalAppQss);
}

void Stage5ThemeTest::previewCanvasThemeProtocolAndDiagnostics() {
    const QString originalAppQss = qApp->styleSheet();
    const QString hostBaseline = QStringLiteral("QPushButton { color: #123456; }");
    qApp->setStyleSheet(hostBaseline);

    StylePreviewCanvas canvas;
    auto* btn = new FilledButton(&canvas);
    canvas.addPreview(btn);
    showOffscreen(&canvas);

    // 1. Built-in string themes ("dark" and "light")
    QString err;
    QVERIFY(canvas.applyThemeValue(QStringLiteral("dark"), &err));
    QVERIFY(err.isEmpty());
    QCOMPARE(btn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QCOMPARE(qApp->styleSheet(), hostBaseline);

    QVERIFY(canvas.applyThemeValue(QStringLiteral("light"), &err));
    QCOMPARE(btn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(makeLightTheme().snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));

    // 2. Full custom ThemeCodec JSON object
    const Theme customTheme = ThemeFixture::dark(QStringLiteral("preview-custom"))
        .setNativeStyleSheet(QStringLiteral("QLabel { color: #00ffcc; }"))
        .edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#e11d48")))));
        })
        .build();
    QVERIFY(customTheme.isValid());
    const QJsonObject themeObj = ThemeCodec::themeToJsonObject(customTheme);
    QVERIFY(!themeObj.isEmpty());
    QVERIFY(canvas.applyThemeValue(themeObj, &err));
    QCOMPARE(btn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(QColor(QStringLiteral("#e11d48"))));
    QVERIFY(canvas.styleSheet().contains(QStringLiteral("#00ffcc")));
    QCOMPARE(qApp->styleSheet(), hostBaseline);

    // 3. Invalid JSON theme object must fail with field diagnostic and keep prior theme intact
    QJsonObject badObj;
    badObj.insert(QStringLiteral("version"), 99);
    badObj.insert(QStringLiteral("id"), QStringLiteral("broken"));
    err.clear();
    QVERIFY(!canvas.applyThemeValue(badObj, &err));
    QVERIFY(err.contains(QStringLiteral("version")));
    QCOMPARE(btn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(QColor(QStringLiteral("#e11d48"))));

    // 4. Unknown theme string must fail with 'theme' diagnostic
    err.clear();
    QVERIFY(!canvas.applyThemeValue(QStringLiteral("neon"), &err));
    QVERIFY(err.contains(QStringLiteral("theme")));
    QCOMPARE(btn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(QColor(QStringLiteral("#e11d48"))));

    // 5. Invalid JSON value type must fail with 'theme' diagnostic
    err.clear();
    QVERIFY(!canvas.applyThemeValue(QJsonValue(12345), &err));
    QVERIFY(err.contains(QStringLiteral("theme")));

    // 6. Explicit null clears preview theme cleanly
    err.clear();
    QVERIFY(canvas.applyThemeValue(QJsonValue(QJsonValue::Null), &err));
    QVERIFY(!canvas.previewThemeContext().themeManager().currentTheme().has_value());
    QCOMPARE(qApp->styleSheet(), hostBaseline);

    qApp->setStyleSheet(originalAppQss);
}

void Stage5ThemeTest::previewWorkerCommitFailureDiagnostics() {
    const auto makeButtonRequest = [](const QString& revision, const QJsonValue& themeVal) {
        QJsonObject item;
        item.insert(QStringLiteral("id"), QStringLiteral("btn1"));
        item.insert(QStringLiteral("typeId"), QStringLiteral("filledbutton"));
        item.insert(QStringLiteral("name"), QStringLiteral("Primary"));
        QJsonObject req;
        req.insert(QStringLiteral("type"), QStringLiteral("preview"));
        req.insert(QStringLiteral("revision"), revision);
        req.insert(QStringLiteral("item"), item);
        if (!themeVal.isUndefined())
            req.insert(QStringLiteral("theme"), themeVal);
        return req;
    };

    const QJsonObject missingRendererTheme = QJsonDocument::fromJson(R"({
        "version": 2,
        "name": "invalid-renderer",
        "widgets": {
            "FilledButton": { "renderer": { "type": "missing.renderer" } }
        }
    })").object();

    // 1. Existing preview widget: valid theme succeeds, then registered failing renderer returns error + rolls back.
    {
        StylePreviewWorker worker;
        QVERIFY(worker.previewCanvas()->previewThemeContext().rendererRegistry().registerButtonRenderer(
            QStringLiteral("missing.renderer"), [](const QVariantMap&) { return QSharedPointer<const ButtonRenderer>{}; }));
        const QJsonObject okReply = worker.processPreviewRequest(makeButtonRequest(QStringLiteral("1"), QStringLiteral("light")));
        QCOMPARE(okReply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        QCOMPARE(okReply.value(QStringLiteral("revision")).toString(), QStringLiteral("1"));
        QVERIFY(worker.previewWidget() != nullptr);

        const QJsonObject failReply = worker.processPreviewRequest(makeButtonRequest(QStringLiteral("2"), missingRendererTheme));
        QCOMPARE(failReply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(failReply.value(QStringLiteral("revision")).toString(), QStringLiteral("2"));
        const QString msg = failReply.value(QStringLiteral("message")).toString();
        QVERIFY2(msg.contains(QStringLiteral("FilledButton")), qPrintable(msg));
        QVERIFY2(msg.contains(QStringLiteral("missing.renderer")), qPrintable(msg));
        // Previous valid light theme must remain active after rollback.
        const std::optional<Theme> activeAfterRollback = worker.previewCanvas()->previewThemeContext().themeManager().currentTheme();
        QVERIFY(activeAfterRollback.has_value());
        QCOMPARE(*activeAfterRollback, ThemePresets::light());

        // 2. Registered renderer factory returning nullptr must also report error with selector & reason.
        QVERIFY(worker.previewCanvas()->previewThemeContext().rendererRegistry().registerButtonRenderer(
            QStringLiteral("failing.factory"), [](const QVariantMap&) { return QSharedPointer<const ButtonRenderer>{}; }));
        const QJsonObject failingFactoryTheme = QJsonDocument::fromJson(R"({
            "version": 2,
            "name": "failing-factory",
            "widgets": {
                "FilledButton": { "renderer": { "type": "failing.factory" } }
            }
        })").object();
        const QJsonObject factoryFailReply = worker.processPreviewRequest(
            makeButtonRequest(QStringLiteral("3"), failingFactoryTheme));
        QCOMPARE(factoryFailReply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(factoryFailReply.value(QStringLiteral("revision")).toString(), QStringLiteral("3"));
        const QString factoryMsg = factoryFailReply.value(QStringLiteral("message")).toString();
        QVERIFY2(factoryMsg.contains(QStringLiteral("FilledButton")), qPrintable(factoryMsg));
        QVERIFY2(factoryMsg.contains(QStringLiteral("failing.factory")), qPrintable(factoryMsg));
    }

    // 3. First creation (theme applied before widget exists): syncPreviewBindings catches registered failing renderer.
    {
        StylePreviewWorker freshWorker;
        QVERIFY(freshWorker.previewCanvas()->previewThemeContext().rendererRegistry().registerButtonRenderer(
            QStringLiteral("missing.renderer"), [](const QVariantMap&) { return QSharedPointer<const ButtonRenderer>{}; }));
        const QJsonObject firstFailReply = freshWorker.processPreviewRequest(
            makeButtonRequest(QStringLiteral("10"), missingRendererTheme));
        QCOMPARE(firstFailReply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(firstFailReply.value(QStringLiteral("revision")).toString(), QStringLiteral("10"));
        const QString msg = firstFailReply.value(QStringLiteral("message")).toString();
        QVERIFY2(msg.contains(QStringLiteral("FilledButton")), qPrintable(msg));
        QVERIFY2(msg.contains(QStringLiteral("missing.renderer")), qPrintable(msg));
    }

    // 4. Adapter rejection (PrecheckFailed) propagates selector, field, and custom reason through Canvas.
    {
        struct RejectingAdapter final : IThemeStyleAdapter {
            ThemeWidgetDefaults captureThemeDefaults() const override { return {}; }
            AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2&, const StyleDiffV2&, const StyleApplyOptions&,
                                                  QString* errorOut) override {
                if (errorOut)
                    *errorOut = QStringLiteral("custom adapter rejected style");
                return AdapterApplyResult::PrecheckFailed;
            }
        };

        StylePreviewCanvas canvas;
        auto* dummy = new QWidget(&canvas);
        RejectingAdapter adapter;
        WidgetThemeSpec spec;
        spec.typeChain = QStringList{QStringLiteral("customwidget")};
        ThemeBinding binding(dummy, spec, &adapter);
        canvas.addPreview(dummy);
        showOffscreen(&canvas);

        QString err;
        QVERIFY(!canvas.setPreviewTheme(makeDarkTheme(), &err));
        QVERIFY2(err.contains(QStringLiteral("customwidget")), qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("adapter")), qPrintable(err));
        QVERIFY2(err.contains(QStringLiteral("custom adapter rejected style")), qPrintable(err));
    }
}

void Stage5ThemeTest::legacyPluginAbiAndWindowTeardownOrder() {
    // S5-01: Load real legacy 6.0 plugins alongside the versioned StyleEditorThemePlugin/1.0 test plugin.
    // Query findType() AFTER all plugins are loaded and sorted so the returned element pointer cannot be invalidated.
    {
        ThemeContext hostContext;
        StylePluginRegistry registry;
        registry.setThemeContext(&hostContext);

        const QString legacyDir = QString::fromUtf8(STYLE_PLUGIN_DIRECTORY);
        registry.load(legacyDir);
        const QString themePluginPath = QString::fromUtf8(STAGE5_TEST_PLUGIN_PATH);
        QVERIFY(registry.loadFile(themePluginPath));

        QVERIFY(registry.loadedPluginIds().contains(QStringLiteral("animatedwidgets.buttons")));
        QVERIFY(hostContext.rendererRegistry().hasButtonRenderer(QStringLiteral("testplugin.button")));

        const auto* legacyBtnType = registry.findType(QStringLiteral("filledbutton"));
        QVERIFY(legacyBtnType);
        std::unique_ptr<QWidget> legacyWidget(legacyBtnType->create(nullptr));
        QVERIFY(legacyWidget != nullptr);
        QCOMPARE(QString::fromLatin1(legacyWidget->metaObject()->className()),
                 QStringLiteral("animatedwidgets::FilledButton"));
        legacyWidget.reset();

        QVERIFY(registry.unloadPlugin(QStringLiteral("animatedwidgets.buttons")));
        QVERIFY(registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    }

    // S5-02 & S5-10: Mirror StyleEditorWindow's child order (ContextOwner created FIRST, StylePluginRegistry SECOND)
    // and derived destructor calling unloadAll() before QObject tears down children. Capture registry by value
    // (never [this]) so firing themeContextAboutToDestroy after derived destruction is completely safe.
    struct ContextOwner : QObject {
        explicit ContextOwner(QObject* parent = nullptr)
            : QObject(parent)
        {
        }
        ~ContextOwner() override {
            if (onAboutToDestroy)
                onAboutToDestroy();
        }
        ThemeContext context;
        std::function<void()> onAboutToDestroy;
    };

    struct TestEditorWindow : QMainWindow {
        explicit TestEditorWindow(const QString& pluginPath) {
            ctxOwner = new ContextOwner(this);
            registry = new StylePluginRegistry(this);
            ctxOwner->onAboutToDestroy = [reg = QPointer<StylePluginRegistry>(registry)] {
                if (!reg)
                    return;
                reg->unloadAll();
                reg->setThemeContext(nullptr);
            };
            registry->setThemeContext(&ctxOwner->context);
            loaded = registry->loadFile(pluginPath);
        }
        ~TestEditorWindow() override {
            if (registry) {
                registry->unloadAll();
                registry->setThemeContext(nullptr);
            }
            // Poison member pointer to prove base QObject teardown callback never touches destroyed derived members.
            registry = nullptr;
        }
        ContextOwner* ctxOwner = nullptr;
        StylePluginRegistry* registry = nullptr;
        bool loaded = false;
    };

    const QString themePluginPath = QString::fromUtf8(STAGE5_TEST_PLUGIN_PATH);
    QPluginLoader inspector(themePluginPath);
    QObject* pluginObj = inspector.instance();
    QVERIFY(pluginObj != nullptr);
    QSignalSpy detachSpy(pluginObj, SIGNAL(themeContextDetached()));

    // Case 1: Normal window close/destruction (derived destructor runs first, then base ~QObject destroys ctxOwner).
    {
        TestEditorWindow window(themePluginPath);
        QVERIFY(window.loaded);
        QVERIFY(window.ctxOwner->context.rendererRegistry().hasButtonRenderer(QStringLiteral("testplugin.button")));
    }
    QCOMPARE(detachSpy.count(), 1);

    // Case 2: ThemeManager/ContextOwner destroyed early while window and registry are still alive.
    {
        TestEditorWindow window(themePluginPath);
        QVERIFY(window.loaded);
        QVERIFY(window.ctxOwner->context.rendererRegistry().hasButtonRenderer(QStringLiteral("testplugin.button")));
        delete window.ctxOwner;
        window.ctxOwner = nullptr;
        QCOMPARE(detachSpy.count(), 2);
        QVERIFY(window.registry->themeContext() == nullptr);
    }
    // Subsequent window destruction must not detach again.
    QCOMPARE(detachSpy.count(), 2);

    QVERIFY(inspector.unload());
}

void Stage5ThemeTest::crossPluginSharedThemeContextAndDeferredUnload() {
    ThemeContext hostContext;
    StylePluginRegistry registry;
    registry.setThemeContext(&hostContext);

    const QString pluginPath = QString::fromUtf8(STAGE5_TEST_PLUGIN_PATH);
    QVERIFY2(registry.loadFile(pluginPath), qPrintable(QStringLiteral("Failed to load plugin: ") + pluginPath));
    QVERIFY(registry.loadedPluginIds().contains(QStringLiteral("test.stage5.theme")));
    QVERIFY(hostContext.rendererRegistry().hasButtonRenderer(QStringLiteral("testplugin.button")));
    QVERIFY(hostContext.effectRegistry().contains(QStringLiteral("testplugin.badge")));

    const auto* type = registry.findType(QStringLiteral("testplugin.filledbutton"));
    QVERIFY(type);

    QWidget hostContainer;
    auto* scope = ThemeScope::create(&hostContainer, &hostContext);
    QVERIFY(scope);

    // Create widget inside the dynamically loaded plugin DLL under the host's ThemeScope
    QWidget* pluginWidget = type->create(&hostContainer);
    QVERIFY(pluginWidget);
    QCOMPARE(QString::fromLatin1(pluginWidget->metaObject()->className()),
             QStringLiteral("animatedwidgets::FilledButton"));
    showOffscreen(&hostContainer);

    // Verify plugin-created widget discovered the host ThemeScope and bound to the EXACT hostContext
    const QVector<ThemeBinding*> subtreeBindings = ThemeBinding::collectSubtreeBindings(&hostContainer);
    QCOMPARE(int(subtreeBindings.size()), 1);
    QCOMPARE(subtreeBindings.first()->context(), &hostContext);

    const Theme pluginTheme = ThemeFixture::dark(QStringLiteral("with-plugin-assets"))
        .edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
            r.setRenderer(RendererRef::byId(QStringLiteral("testplugin.button")));
            auto badge = EffectStyleData::enabled(QStringLiteral("testplugin.badge"));
            badge.setProperty(QStringLiteral("intensity"), 0.75);
            r.setEffect(badge);
        })
        .build(&hostContext.effectSchemas());
    QVERIFY(pluginTheme.isValid());

    const ThemeCommitReport commitReport = hostContext.themeManager().setTheme(pluginTheme);
    QVERIFY(!commitReport.partialFailure);
    QCOMPARE(commitReport.syncedCount, 1);

    // Verify plugin-created widget received theme updates from hostContext via QMetaObject properties
    QCOMPARE(pluginWidget->property("backgroundNormal").toString(),
             SurfaceFill::solid(pluginTheme.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()).toCssString());

    // Also verify a host-created widget can use the plugin-registered renderer and effect
    auto* hostBtn = new FilledButton(&hostContainer);
    showOffscreen(hostBtn);
    QCOMPARE(hostBtn->themeContext(), &hostContext);
    QCOMPARE(hostBtn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(pluginTheme.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QVERIFY(hostBtn->effects()->effect(QStringLiteral("testplugin.badge")) != nullptr);
    QCOMPARE(hostBtn->effects()->effect(QStringLiteral("testplugin.badge"))->property("intensity").toDouble(), 0.75);

    // Attempting unload while plugin widget, renderer, and effect are live:
    // 1) stops new widget creation, 2) detaches factories from hostContext, 3) defers actual module unload!
    QVERIFY(!registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    QVERIFY(!registry.findType(QStringLiteral("testplugin.filledbutton")));
    QVERIFY(!hostContext.rendererRegistry().hasButtonRenderer(QStringLiteral("testplugin.button")));
    QVERIFY(!hostContext.effectRegistry().contains(QStringLiteral("testplugin.badge")));
    QVERIFY(registry.pendingUnloadPluginIds().contains(QStringLiteral("test.stage5.theme")));

    // Release active theme references & destroy plugin-created widget
    const Theme plainLight = makeLightTheme();
    hostContext.themeManager().setTheme(plainLight);
    delete pluginWidget;
    pluginWidget = nullptr;

    // Now deferred unload completes cleanly!
    QVERIFY(registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    QVERIFY(registry.pendingUnloadPluginIds().isEmpty());
    QVERIFY(registry.loadedPluginIds().isEmpty());

    // Host context and host widget remain completely healthy after plugin unload
    QCOMPARE(hostBtn->backgroundFill(ButtonState::Normal), SurfaceFill::solid(plainLight.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()));
    QVERIFY(hostBtn->effects()->effect(QStringLiteral("testplugin.badge")) == nullptr);
}

void Stage5ThemeTest::crossPluginMultiRendererUnloadFailureAndQssOwner() {
    const QString originalAppQss = qApp->styleSheet();
    const QString hostBaseline = QStringLiteral("QWidget { margin: 0px; }");
    qApp->setStyleSheet(hostBaseline);

    ThemeContext hostContext;
    ThemeContext::setApplicationStyleSheetOwner(&hostContext);
    hostContext.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    const Theme hostTheme = ThemeFixture::light(QStringLiteral("s5-09-host"))
        .setNativeStyleSheet(QStringLiteral("QPushButton { color: #224466; }"))
        .build();
    QVERIFY(hostTheme.isValid());
    hostContext.themeManager().setTheme(hostTheme);
    QCOMPARE(qApp->styleSheet(), QStringLiteral("QPushButton { color: #224466; }"));

    StylePluginRegistry registry;
    registry.setThemeContext(&hostContext);
    const QString pluginPath = QString::fromUtf8(STAGE5_TEST_PLUGIN_PATH);
    QVERIFY(registry.loadFile(pluginPath));

    // S5-09: Verify plugin DLL sees the exact same process-wide applicationStyleSheetOwner
    // and cannot hijack qApp->styleSheet() via its own static ThemeContext::defaultContext().
    {
        QPluginLoader probe(pluginPath);
        QObject* pluginObj = probe.instance();
        QVERIFY(pluginObj != nullptr);

        quintptr observedOwner = 0;
        QVERIFY(QMetaObject::invokeMethod(pluginObj, "pluginObservedQssOwner", Qt::DirectConnection,
                                          Q_RETURN_ARG(quintptr, observedOwner)));
        QCOMPARE(observedOwner, reinterpret_cast<quintptr>(&hostContext));

        QVERIFY(QMetaObject::invokeMethod(pluginObj, "tryOverwriteQAppQssFromPluginDefaultContext",
                                          Qt::DirectConnection));
        QCOMPARE(qApp->styleSheet(), QStringLiteral("QPushButton { color: #224466; }"));
        // registry still holds a reference to the same DLL, so probe.unload() decrements its ref without unloading.
        QVERIFY(!probe.unload());
    }

    // S5-08 (part 1): Create TWO distinct renderers from the plugin; releasing only the SECOND
    // must keep canUnload() == false because the FIRST renderer is still tracked.
    bool ok1 = false;
    bool ok2 = false;
    auto renderer1 = hostContext.rendererRegistry().createButtonRenderer(
        RendererRef::byId(QStringLiteral("testplugin.button")), &ok1);
    auto renderer2 = hostContext.rendererRegistry().createButtonRenderer(
        RendererRef::byId(QStringLiteral("testplugin.button")), &ok2);
    QVERIFY(ok1 && renderer1);
    QVERIFY(ok2 && renderer2);
    QVERIFY(renderer1 != renderer2);

    renderer2.clear();
    QVERIFY(!registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    QVERIFY(registry.pendingUnloadPluginIds().contains(QStringLiteral("test.stage5.theme")));
    QVERIFY(!registry.lastUnloadError(QStringLiteral("test.stage5.theme")).isEmpty());

    // S5-08 (part 2): Even after all plugin renderers are released, if another QPluginLoader holds
    // the module, unloadPlugin() must return false, retain pending state + error, and succeed once released.
    renderer1.clear();
    QPluginLoader blocker(pluginPath);
    QVERIFY(blocker.load());
    QVERIFY(!registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    QVERIFY(registry.pendingUnloadPluginIds().contains(QStringLiteral("test.stage5.theme")));
    QVERIFY(!registry.lastUnloadError(QStringLiteral("test.stage5.theme")).isEmpty());

    QVERIFY(blocker.unload());
    QVERIFY(registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
    QVERIFY(registry.pendingUnloadPluginIds().isEmpty());
    QVERIFY(registry.loadedPluginIds().isEmpty());

    hostContext.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    QCOMPARE(qApp->styleSheet(), hostBaseline);
    ThemeContext::setApplicationStyleSheetOwner(&ThemeContext::defaultContext());
    qApp->setStyleSheet(originalAppQss);
}

void Stage5ThemeTest::reentrantPluginUnloadDuringDetachKeepsModuleAliveUntilUnwind() {
    const QString pluginPath = QString::fromUtf8(STAGE5_TEST_PLUGIN_PATH);

    // Case 1: Reentrant unloadPlugin() inside unloadPlugin()'s detachThemeContext() signal.
    {
        ThemeContext ctx;
        StylePluginRegistry registry;
        registry.setThemeContext(&ctx);
        QVERIFY(registry.loadFile(pluginPath));

        int detachSignalCalls = 0;
        bool nestedUnloadReturned = true;
        bool invokeSucceeded = false;
        int observedDetachCountDuringSignal = 0;

        Stage5DetachRelay relay;
        {
            QPluginLoader probe(pluginPath);
            QPointer<QObject> pluginGuard(probe.instance());
            QVERIFY(!pluginGuard.isNull());

            relay.callback = [&, pluginGuard]() {
                ++detachSignalCalls;
                nestedUnloadReturned = registry.unloadPlugin(QStringLiteral("test.stage5.theme"));
                if (!pluginGuard.isNull()) {
                    invokeSucceeded = QMetaObject::invokeMethod(
                        pluginGuard.data(), "detachCount", Qt::DirectConnection,
                        Q_RETURN_ARG(int, observedDetachCountDuringSignal));
                }
            };
            QVERIFY(QObject::connect(pluginGuard.data(), SIGNAL(themeContextDetached()),
                                     &relay, SLOT(onDetached()), Qt::DirectConnection));
            // Drop probe's extra reference while registry still owns the loaded plugin.
            QVERIFY(!probe.unload());
        }

        QVERIFY(registry.unloadPlugin(QStringLiteral("test.stage5.theme")));
        QCOMPARE(detachSignalCalls, 1);
        QCOMPARE(nestedUnloadReturned, false);
        QVERIFY(invokeSucceeded);
        QCOMPARE(observedDetachCountDuringSignal, 1);
        QVERIFY(registry.loadedPluginIds().isEmpty());
        QVERIFY(registry.pendingUnloadPluginIds().isEmpty());
    }

    // Case 2: Reentrant unloadPlugin() inside setThemeContext(nullptr) defers actual unload until detach unwinds.
    {
        ThemeContext ctx;
        StylePluginRegistry registry;
        registry.setThemeContext(&ctx);
        QVERIFY(registry.loadFile(pluginPath));

        int detachSignalCalls = 0;
        bool nestedUnloadReturned = true;
        bool invokeSucceeded = false;
        int observedDetachCountDuringSignal = 0;

        Stage5DetachRelay relay;
        {
            QPluginLoader probe(pluginPath);
            QPointer<QObject> pluginGuard(probe.instance());
            QVERIFY(!pluginGuard.isNull());

            relay.callback = [&, pluginGuard]() {
                ++detachSignalCalls;
                nestedUnloadReturned = registry.unloadPlugin(QStringLiteral("test.stage5.theme"));
                if (!pluginGuard.isNull()) {
                    invokeSucceeded = QMetaObject::invokeMethod(
                        pluginGuard.data(), "detachCount", Qt::DirectConnection,
                        Q_RETURN_ARG(int, observedDetachCountDuringSignal));
                }
            };
            QVERIFY(QObject::connect(pluginGuard.data(), SIGNAL(themeContextDetached()),
                                     &relay, SLOT(onDetached()), Qt::DirectConnection));
            QVERIFY(!probe.unload());
        }

        registry.setThemeContext(nullptr);
        QCOMPARE(detachSignalCalls, 1);
        QCOMPARE(nestedUnloadReturned, false);
        QVERIFY(invokeSucceeded);
        QCOMPARE(observedDetachCountDuringSignal, 1);
        QVERIFY(registry.loadedPluginIds().isEmpty());
        QVERIFY(registry.pendingUnloadPluginIds().isEmpty());
    }
}

void Stage5ThemeTest::previewCanvasDestroyingSiblingBindingDuringSyncContinuesCleanly() {
    StylePreviewCanvas canvas;
    ThemeContext& ctx = canvas.previewThemeContext();

    QPointer<FilledButton> siblingB;
    bool deleteBOnSync = false;
    bool failCOnSync = false;
    bool siblingAliveAfterThemeManagerCommit = false;

    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("lr05.killB"),
        [&](const QVariantMap&) {
            if (deleteBOnSync && siblingB) {
                deleteBOnSync = false;
                delete siblingB.data();
            }
            return QSharedPointer<const ButtonRenderer>(new ButtonRenderer);
        }));
    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("lr05.failC"),
        [&](const QVariantMap&) -> QSharedPointer<const ButtonRenderer> {
            if (failCOnSync)
                return {};
            return QSharedPointer<const ButtonRenderer>(new ButtonRenderer);
        }));

    auto* container = new QWidget();
    auto* btnA = new FilledButton(container);
    auto* btnB = new FilledButton(container);
    auto* btnC = new FilledButton(container);
    btnA->setStyleRole(QStringLiteral("roleA"));
    btnB->setStyleRole(QStringLiteral("roleB"));
    btnC->setStyleRole(QStringLiteral("roleC"));
    siblingB = btnB;
    canvas.addPreview(container);
    // Keep canvas hidden so themeManager().setTheme() and scope->setTheme() defer all bindings,
    // guaranteeing deletion occurs strictly inside StylePreviewCanvas::syncPreviewBindings().
    QVERIFY(!canvas.isVisible());

    QString expectedCommitThemeId;
    QObject::connect(&ctx.themeManager(), &ThemeManager::commitCompleted, this,
                     [&](const ThemeCommitReport& report) {
                         if (report.themeName == expectedCommitThemeId)
                             siblingAliveAfterThemeManagerCommit = !siblingB.isNull();
                     },
                     Qt::DirectConnection);

    const QColor expectedC(QStringLiteral("#0f766e"));
    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr05-ok"));
    builder.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleA"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr05.killB")));
    });
    builder.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleC"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(expectedC)));
        r.setRenderer(RendererRef::byId(QStringLiteral("lr05.failC")));
    });
    const Theme themeOk = builder.build(&ctx.effectSchemas());
    QVERIFY(themeOk.isValid());

    // 1. A deletes B strictly inside syncPreviewBindings(); canvas skips destroyed B and syncs C.
    deleteBOnSync = true;
    failCOnSync = false;
    expectedCommitThemeId = QStringLiteral("lr05-ok");
    siblingAliveAfterThemeManagerCommit = false;
    QString err;
    QVERIFY2(canvas.setPreviewTheme(themeOk, &err), qPrintable(err));
    QVERIFY(siblingAliveAfterThemeManagerCommit);
    QVERIFY(siblingB.isNull());
    QCOMPARE(btnC->backgroundColor(ButtonState::Normal), expectedC);

    // 2. When another sibling is deleted inside syncPreviewBindings() while C fails, diagnostics report cleanly.
    auto* btnB2 = new FilledButton(container);
    btnB2->setStyleRole(QStringLiteral("roleB"));
    siblingB = btnB2;

    ThemeFixture builderFail = ThemeFixture::dark(QStringLiteral("lr05-fail"));
    builderFail.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleA"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr05.killB"),
                                               {{QStringLiteral("step"), 2}}));
    });
    builderFail.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleC"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr05.failC"),
                                               {{QStringLiteral("step"), 2}}));
    });
    const Theme themeFail = builderFail.build(&ctx.effectSchemas());
    QVERIFY(themeFail.isValid());

    deleteBOnSync = true;
    failCOnSync = true;
    expectedCommitThemeId = QStringLiteral("lr05-fail");
    siblingAliveAfterThemeManagerCommit = false;
    err.clear();
    QVERIFY(!canvas.setPreviewTheme(themeFail, &err));
    QVERIFY(siblingAliveAfterThemeManagerCommit);
    QVERIFY(siblingB.isNull());
    QVERIFY(!err.isEmpty());
}

void Stage5ThemeTest::clearRendererAndStyleObjectDestructionSafety() {
    ThemeContext ctx;
    QPointer<QWidget> doomed;
    bool destroyNext = false;
    bool failNext = false;

    auto handleFactory = [&]() {
        if (destroyNext && doomed) {
            destroyNext = false;
            delete doomed.data();
        }
    };

    QVERIFY(ctx.rendererRegistry().registerTagRenderer(
        QStringLiteral("lr03.tag"),
        [&](const QVariantMap&) -> QSharedPointer<const TagRenderer> {
            handleFactory();
            if (failNext)
                return {};
            return QSharedPointer<const TagRenderer>(new CustomTagRenderer);
        }));
    QVERIFY(ctx.rendererRegistry().registerSwitchRenderer(
        QStringLiteral("lr03.switch"),
        [&](const QVariantMap&) -> QSharedPointer<const SwitchRenderer> {
            handleFactory();
            if (failNext)
                return {};
            return QSharedPointer<const SwitchRenderer>(new CustomSwitchRenderer);
        }));
    QVERIFY(ctx.rendererRegistry().registerProgressBarRenderer(
        QStringLiteral("lr03.progress"),
        [&](const QVariantMap&) -> QSharedPointer<const ProgressBarRenderer> {
            handleFactory();
            if (failNext)
                return {};
            return QSharedPointer<const ProgressBarRenderer>(new CustomProgressBarRenderer);
        }));
    QVERIFY(ctx.rendererRegistry().registerSliderRenderer(
        QStringLiteral("lr03.slider"),
        [&](const QVariantMap&) -> QSharedPointer<const SliderRenderer> {
            handleFactory();
            if (failNext)
                return {};
            return QSharedPointer<const SliderRenderer>(new CustomSliderRenderer);
        }));
    QVERIFY(ctx.rendererRegistry().registerScrollBarRenderer(
        QStringLiteral("lr03.scrollbar"),
        [&](const QVariantMap&) -> QSharedPointer<const ScrollBarRenderer> {
            handleFactory();
            if (failNext)
                return {};
            return QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer);
        }));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr03-s5"));
    builder.edit(QStringLiteral("Tag"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.tag")));
    });
    builder.edit(QStringLiteral("Switch"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.switch")));
    });
    builder.edit(QStringLiteral("ProgressBar"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.progress")));
    });
    builder.edit(QStringLiteral("Slider"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.slider")));
    });
    builder.edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.scrollbar")));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    // 1. clearRendererOverride() destroying host across TagWidget, Switch, ProgressBar2, Slider2, RangeSlider, ScrollBar.
    {
        auto* tag = new TagWidget();
        tag->setTagRenderer(QSharedPointer<const TagRenderer>(new CustomTagRenderer));
        tag->setThemeContext(&ctx);
        doomed = tag;
        destroyNext = true;
        tag->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }
    {
        auto* sw = new Switch();
        sw->setSwitchRenderer(QSharedPointer<const SwitchRenderer>(new CustomSwitchRenderer));
        sw->setThemeContext(&ctx);
        doomed = sw;
        destroyNext = true;
        sw->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }
    {
        auto* pb = new ProgressBar2();
        pb->setProgressBarRenderer(QSharedPointer<const ProgressBarRenderer>(new CustomProgressBarRenderer));
        pb->setThemeContext(&ctx);
        doomed = pb;
        destroyNext = true;
        pb->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }
    {
        auto* slider = new Slider2();
        slider->setSliderRenderer(QSharedPointer<const SliderRenderer>(new CustomSliderRenderer));
        slider->setThemeContext(&ctx);
        doomed = slider;
        destroyNext = true;
        slider->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }
    {
        auto* range = new RangeSlider();
        range->setSliderRenderer(QSharedPointer<const SliderRenderer>(new CustomSliderRenderer));
        range->setThemeContext(&ctx);
        doomed = range;
        destroyNext = true;
        range->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }
    {
        auto* bar = new ScrollBar();
        bar->setScrollBarRenderer(QSharedPointer<const ScrollBarRenderer>(new CustomScrollBarRenderer));
        bar->setThemeContext(&ctx);
        doomed = bar;
        destroyNext = true;
        bar->clearRendererOverride();
        QVERIFY(doomed.isNull());
    }

    // 2. Style-object replacement destroying host (TagWidget, ProgressBar2, Slider2, RangeSlider, ScrollBar).
    {
        auto* tag = new TagWidget();
        tag->setThemeContext(&ctx);
        doomed = tag;
        destroyNext = true;
        TagAppearance st;
        st.background = QColor(QStringLiteral("#fee2e2"));
        tag->setTagStyle(st);
        QVERIFY(doomed.isNull());
    }
    {
        auto* pb = new ProgressBar2();
        pb->setThemeContext(&ctx);
        doomed = pb;
        destroyNext = true;
        ProgressBarAppearance st;
        st.track.cornerRadius = 10;
        pb->setProgressBarStyle(st);
        QVERIFY(doomed.isNull());
    }
    {
        auto* slider = new Slider2();
        slider->setThemeContext(&ctx);
        doomed = slider;
        destroyNext = true;
        SliderAppearance st;
        st.stateAnimationDuration = 120;
        slider->setSliderStyle(st);
        QVERIFY(doomed.isNull());
    }
    {
        auto* range = new RangeSlider();
        range->setThemeContext(&ctx);
        doomed = range;
        destroyNext = true;
        SliderAppearance st;
        st.stateAnimationDuration = 120;
        range->setSliderStyle(st);
        QVERIFY(doomed.isNull());
    }
    {
        auto* bar = new ScrollBar();
        bar->setThemeContext(&ctx);
        doomed = bar;
        destroyNext = true;
        ScrollBarAppearance st;
        st.cornerRadius = 5;
        bar->setScrollBarStyle(st);
        QVERIFY(doomed.isNull());
    }

    // 3. OverlayScrollBar forwarding when inherited source style change destroys overlayBar.
    {
        QScrollArea area;
        auto* sourceBar = new ScrollBar(Qt::Vertical, &area);
        area.setVerticalScrollBar(sourceBar);
        area.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto* overlay = OverlayScrollBar::installOn(area, Qt::Vertical);
        QVERIFY(overlay != nullptr);
        QVERIFY(overlay->verticalScrollBar() != nullptr);

        overlay->setThemeContext(&ctx);
        QPointer<ScrollBar> overlayBarGuard(overlay->verticalScrollBar());
        doomed = overlayBarGuard;
        destroyNext = true;
        ScrollBarAppearance st;
        st.cornerRadius = 4;
        sourceBar->setScrollBarStyle(st);
        QVERIFY(overlayBarGuard.isNull());
    }

    // 4. Ordinary factory failure and success still update style objects and clearRendererOverride cleanly.
    {
        TagWidget tag;
        auto custom = QSharedPointer<const TagRenderer>(new CustomTagRenderer);
        tag.setTagRenderer(custom);
        tag.setThemeContext(&ctx);

        failNext = true;
        tag.clearRendererOverride();
        QVERIFY(tag.tagRenderer() != custom);
        QVERIFY(tag.themeBinding()->isFailedForCurrentTarget());

        failNext = false;
        tag.clearRendererOverride();
        QVERIFY(!tag.themeBinding()->isFailedForCurrentTarget());
        TagAppearance st;
        st.background = QColor(QStringLiteral("#dcfce7"));
        tag.setTagStyle(st);
        QCOMPARE(tag.backgroundColor(), QColor(QStringLiteral("#dcfce7")));
    }
}

void Stage5ThemeTest::overlayScrollBarDualAxisForwardingSafety() {
    // LR-10: OverlayScrollBar forwarding setThemeContext() and setStyleRole() across vertical and
    // horizontal axes must handle Context destruction, Overlay destruction, and reentrant updates.
    auto makeScrollBarTheme = [](const QString& id, int baseRadius,
                                 int accentRadius = -1, int finalRadius = -1) {
        ThemeFixture b = ThemeFixture::light(id);
        b.edit(QStringLiteral("ScrollBar"), [baseRadius](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), baseRadius);
        });
        if (accentRadius >= 0) {
            b.editRole(QStringLiteral("ScrollBar"), QStringLiteral("accent"), [accentRadius](WidgetStyleData& r) {
                r.setProperty(StylePropertyNames::cornerRadius(), accentRadius);
            });
        }
        if (finalRadius >= 0) {
            b.editRole(QStringLiteral("ScrollBar"), QStringLiteral("final"), [finalRadius](WidgetStyleData& r) {
                r.setProperty(StylePropertyNames::cornerRadius(), finalRadius);
            });
        }
        return b.build();
    };

    ThemeContext fallbackCtx;
    const Theme fallbackTheme = makeScrollBarTheme(QStringLiteral("lr10-fallback"), 3, 8, 12);
    const Theme ctx1Theme = makeScrollBarTheme(QStringLiteral("lr10-ctx1"), 9);
    const Theme ctx2Theme = makeScrollBarTheme(QStringLiteral("lr10-ctx2"), 11);
    QVERIFY(fallbackTheme.isValid() && ctx1Theme.isValid() && ctx2Theme.isValid());
    fallbackCtx.themeManager().setTheme(fallbackTheme);

    auto setupDualOverlay = [&](QScrollArea& area) -> OverlayScrollBar* {
        ThemeScope::create(&area, &fallbackCtx);
        auto* content = new QWidget(&area);
        content->setMinimumSize(400, 400);
        area.setWidget(content);
        area.resize(160, 120);
        auto* overlay = OverlayScrollBar::installOn(area, Qt::Vertical | Qt::Horizontal);
        showOffscreen(&area);
        return overlay;
    };

    // 1. Direct slot on vertical scrollBarStyleChanged deletes explicit ThemeContext during setThemeContext().
    {
        QScrollArea area;
        OverlayScrollBar* overlay = setupDualOverlay(area);
        QVERIFY(overlay && overlay->verticalScrollBar() && overlay->horizontalScrollBar());
        QVERIFY(overlay->verticalScrollBar()->isVisible());
        QVERIFY(overlay->horizontalScrollBar()->isVisible());
        QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 3);
        QCOMPARE(overlay->horizontalScrollBar()->cornerRadius(), 3);

        auto* doomedCtx = new ThemeContext();
        doomedCtx->themeManager().setTheme(ctx1Theme);

        bool deletedCtx = false;
        QObject::connect(overlay->verticalScrollBar(), &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!deletedCtx && doomedCtx) {
                                 deletedCtx = true;
                                 delete doomedCtx;
                                 doomedCtx = nullptr;
                             }
                         },
                         Qt::DirectConnection);

        overlay->setThemeContext(doomedCtx);
        QVERIFY(deletedCtx);
        QVERIFY(doomedCtx == nullptr);
        QCOMPARE(overlay->themeContext(), &fallbackCtx);
        QCOMPARE(overlay->verticalScrollBar()->themeContext(), &fallbackCtx);
        QCOMPARE(overlay->horizontalScrollBar()->themeContext(), &fallbackCtx);
        QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 3);
        QCOMPARE(overlay->horizontalScrollBar()->cornerRadius(), 3);
    }

    // 2. Direct slot on vertical scrollBarStyleChanged deletes OverlayScrollBar during setThemeContext().
    {
        QScrollArea area;
        OverlayScrollBar* overlay = setupDualOverlay(area);
        QPointer<OverlayScrollBar> overlayGuard(overlay);
        QPointer<ScrollBar> hBarGuard(overlay->horizontalScrollBar());
        QVERIFY(overlayGuard && hBarGuard);

        ThemeContext ctx1;
        ctx1.themeManager().setTheme(ctx1Theme);

        bool deletedOverlay = false;
        QObject::connect(overlay->verticalScrollBar(), &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!deletedOverlay && overlayGuard) {
                                 deletedOverlay = true;
                                 delete overlayGuard.data();
                             }
                         },
                         Qt::DirectConnection);

        overlay->setThemeContext(&ctx1);
        QVERIFY(deletedOverlay);
        QVERIFY(overlayGuard.isNull());
        QVERIFY(hBarGuard.isNull());
    }

    // 3. Direct slot reentrantly switches setThemeContext() to ctx2 while forwarding ctx1.
    {
        QScrollArea area;
        OverlayScrollBar* overlay = setupDualOverlay(area);
        QVERIFY(overlay && overlay->verticalScrollBar() && overlay->horizontalScrollBar());

        ThemeContext ctx1;
        ThemeContext ctx2;
        ctx1.themeManager().setTheme(ctx1Theme);
        ctx2.themeManager().setTheme(ctx2Theme);

        bool reentered = false;
        QObject::connect(overlay->verticalScrollBar(), &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!reentered) {
                                 reentered = true;
                                 overlay->setThemeContext(&ctx2);
                             }
                         },
                         Qt::DirectConnection);

        overlay->setThemeContext(&ctx1);
        QVERIFY(reentered);
        QCOMPARE(overlay->themeContext(), &ctx2);
        QCOMPARE(overlay->verticalScrollBar()->themeContext(), &ctx2);
        QCOMPARE(overlay->horizontalScrollBar()->themeContext(), &ctx2);
        QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 11);
        QCOMPARE(overlay->horizontalScrollBar()->cornerRadius(), 11);
    }

    // 4. Direct slot on vertical scrollBarStyleChanged deletes OverlayScrollBar during setStyleRole().
    {
        QScrollArea area;
        OverlayScrollBar* overlay = setupDualOverlay(area);
        QPointer<OverlayScrollBar> overlayGuard(overlay);
        QPointer<ScrollBar> hBarGuard(overlay->horizontalScrollBar());
        QVERIFY(overlayGuard && hBarGuard);

        bool deletedOverlay = false;
        QObject::connect(overlay->verticalScrollBar(), &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!deletedOverlay && overlayGuard) {
                                 deletedOverlay = true;
                                 delete overlayGuard.data();
                             }
                         },
                         Qt::DirectConnection);

        overlay->setStyleRole(QStringLiteral("accent"));
        QVERIFY(deletedOverlay);
        QVERIFY(overlayGuard.isNull());
        QVERIFY(hBarGuard.isNull());
    }

    // 5. Direct slot reentrantly switches setStyleRole() to "final" while forwarding "accent".
    {
        QScrollArea area;
        OverlayScrollBar* overlay = setupDualOverlay(area);
        QVERIFY(overlay && overlay->verticalScrollBar() && overlay->horizontalScrollBar());

        bool reentered = false;
        QObject::connect(overlay->verticalScrollBar(), &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!reentered) {
                                 reentered = true;
                                 overlay->setStyleRole(QStringLiteral("final"));
                             }
                         },
                         Qt::DirectConnection);

        overlay->setStyleRole(QStringLiteral("accent"));
        QVERIFY(reentered);
        QCOMPARE(overlay->styleRole(), QStringLiteral("final"));
        QCOMPARE(overlay->verticalScrollBar()->styleRole(), QStringLiteral("final"));
        QCOMPARE(overlay->horizontalScrollBar()->styleRole(), QStringLiteral("final"));
        QCOMPARE(overlay->verticalScrollBar()->cornerRadius(), 12);
        QCOMPARE(overlay->horizontalScrollBar()->cornerRadius(), 12);
    }
}

void Stage5ThemeTest::stage5WidgetsResetThemeOverridesHandlesEffectOnlyOverrides() {
    // FX-09: All Stage 5 widgets handle effect-only overrides in resetThemeOverrides(),
    // both with no active theme (clears theme-managed effects) and with an active theme (resyncs theme effects).
    const auto verifyNoTheme = [](auto& widget) {
        SurfaceEffects* fx = widget.effects();
        fx->setEnabled<SheenEffect>(true);
        QVERIFY(fx->has<SheenEffect>());
        QVERIFY(fx->isThemeManaged<SheenEffect>());

        widget.resetThemeOverrides();
        QVERIFY(!fx->has<SheenEffect>());
        QVERIFY(!fx->isEnabled<SheenEffect>());
    };

    {
        Switch sw;
        TagWidget tag;
        ScrollBar bar(Qt::Vertical);
        Slider2 slider;
        RangeSlider range;
        ProgressBar2 progress;
        verifyNoTheme(sw);
        verifyNoTheme(tag);
        verifyNoTheme(bar);
        verifyNoTheme(slider);
        verifyNoTheme(range);
        verifyNoTheme(progress);
    }

    ThemeContext ctx;
    const Theme theme = ThemeFixture::light(QStringLiteral("fx09-theme"))
        .edit(QStringLiteral("Switch"), [](WidgetStyleData& r) { r.setEffect(SheenStyle().setDuration(500).styleData()); })
        .edit(QStringLiteral("Tag"), [](WidgetStyleData& r) { r.setEffect(SheenStyle().setDuration(500).styleData()); })
        .edit(QStringLiteral("ScrollBar"), [](WidgetStyleData& r) { r.setEffect(SheenStyle().setDuration(500).styleData()); })
        .edit(QStringLiteral("Slider"), [](WidgetStyleData& r) { r.setEffect(SheenStyle().setDuration(500).styleData()); })
        .edit(QStringLiteral("ProgressBar"), [](WidgetStyleData& r) { r.setEffect(SheenStyle().setDuration(500).styleData()); })
        .build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    const auto verifyActiveTheme = [&](auto& widget) {
        SurfaceEffects* fx = widget.effects();
        widget.setThemeContext(&ctx);
        showOffscreen(&widget);
        QVERIFY(fx->has<SheenEffect>());
        QCOMPARE(fx->property<SheenEffect>(QStringLiteral("duration")).toInt(), 500);

        // Effect-only override (no regular surface/renderer explicit patch).
        QVERIFY(fx->setProperty<SheenEffect>(QStringLiteral("duration"), 1400));
        QCOMPARE(fx->property<SheenEffect>(QStringLiteral("duration")).toInt(), 1400);

        widget.resetThemeOverrides();
        QCOMPARE(fx->property<SheenEffect>(QStringLiteral("duration")).toInt(), 500);
    };

    Switch sw;
    TagWidget tag;
    ScrollBar bar(Qt::Vertical);
    Slider2 slider;
    RangeSlider range;
    ProgressBar2 progress;
    verifyActiveTheme(sw);
    verifyActiveTheme(tag);
    verifyActiveTheme(bar);
    verifyActiveTheme(slider);
    verifyActiveTheme(range);
    verifyActiveTheme(progress);
}

void Stage5ThemeTest::previewWorkerEffectDefaultsAndResetPreserveThemeInheritance() {
    // FX-04: First preview creation, field reset to default, and cancelled add-preview must NOT lock default
    // effect/glass fields against theme inheritance, matching exported C++ code semantics.
    ThemeContext schemaCtx;
    const QColor tintA(0x10, 0x80, 0x40, 0x90);
    const QColor tintB(0x20, 0x90, 0xc0, 0xa0);

    const Theme themeA = ThemeFixture::light(QStringLiteral("fx04-theme-a"))
        .edit(QStringLiteral("Button"), [&](WidgetStyleData& r) {
            r.setEffect(SheenStyle().setColor(QColor(Qt::blue)).setDuration(400).styleData());
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(14.0)
                .setTint(tintA).styleData());
        })
        .build(&schemaCtx.effectSchemas());
    const Theme themeB = ThemeFixture::light(QStringLiteral("fx04-theme-b"))
        .edit(QStringLiteral("Button"), [&](WidgetStyleData& r) {
            r.setEffect(SheenStyle().setColor(QColor(Qt::yellow)).setDuration(900).styleData());
            r.setEffect(GlassStyle().setEnabled(true)
                .setBlurRadius(10.0)
                .setTint(tintB).styleData());
        })
        .build(&schemaCtx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid());

    const QJsonObject themeAJson = ThemeCodec::themeToJsonObject(themeA);
    const QJsonObject themeBJson = ThemeCodec::themeToJsonObject(themeB);

    const auto makeRequest = [](const QString& revision, const QJsonObject& props, const QJsonValue& themeVal) {
        QJsonObject item;
        item.insert(QStringLiteral("id"), QStringLiteral("btn-fx04"));
        item.insert(QStringLiteral("typeId"), QStringLiteral("filledbutton"));
        item.insert(QStringLiteral("name"), QStringLiteral("Primary"));
        item.insert(QStringLiteral("properties"), props);

        QJsonObject req;
        req.insert(QStringLiteral("type"), QStringLiteral("preview"));
        req.insert(QStringLiteral("revision"), revision);
        req.insert(QStringLiteral("item"), item);
        if (!themeVal.isUndefined())
            req.insert(QStringLiteral("theme"), themeVal);
        return req;
    };

    StylePreviewWorker worker;

    // 1. First creation with NO theme and default Sheen/Glass (all disabled/default), then switch to Theme A.
    QJsonObject reply = worker.processPreviewRequest(makeRequest(QStringLiteral("1"), QJsonObject{}, QJsonValue::Null));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    auto* btn = qobject_cast<FilledButton*>(worker.previewWidget());
    QVERIFY(btn != nullptr);
    QVERIFY(!btn->effects()->isEnabled<SheenEffect>());
    QVERIFY(!btn->effects()->isGlassEnabled());

    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("2"), QJsonObject{}, themeAJson));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QVERIFY(btn->effects()->isEnabled<SheenEffect>());
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 400);
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::blue));
    QVERIFY(btn->effects()->isGlassEnabled());
    QCOMPARE(btn->effects()->glassStyle().blurRadius, 14.0);
    QCOMPARE(btn->effects()->glassStyle().tint, tintA);

    // 2. Edit ONLY sheenColor (red) and glassBlurRadius (22), then switch to Theme B.
    //    Preview keeps red & 22 while inheriting duration=900 & tint=tintB; exported C++ uses setProperty + GlassStyle callback.
    QJsonObject editedProps;
    editedProps.insert(QStringLiteral("sheenColor"), QColor(Qt::red).name(QColor::HexArgb));
    editedProps.insert(QStringLiteral("glassBlurRadius"), 22.0);
    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("3"), editedProps, themeAJson));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    const QString exportedCpp = reply.value(QStringLiteral("code")).toObject().value(QStringLiteral("cpp")).toString();
    QVERIFY(exportedCpp.contains(QStringLiteral("effects()->setProperty<animatedwidgets::SheenEffect>(QStringLiteral(\"color\")")));
    QVERIFY(!exportedCpp.contains(QStringLiteral("add<animatedwidgets::SheenEffect>")));
    QVERIFY(exportedCpp.contains(QStringLiteral("widget->effects()->setGlass([](animatedwidgets::GlassStyle& style) {")));
    QVERIFY(exportedCpp.contains(QStringLiteral("style.setBlurRadius(22);")));
    QVERIFY(!exportedCpp.contains(QStringLiteral("setTint")));

    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("4"), editedProps, themeBJson));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 900);
    QCOMPARE(btn->effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(btn->effects()->glassStyle().tint, tintB);

    // 3. Reset sheenColor and glassBlurRadius back to default -> explicit overrides clear and Theme B inherits!
    QJsonObject resetProps;
    resetProps.insert(QStringLiteral("sheenColor"), SheenEffect::defaultColor().name(QColor::HexArgb));
    resetProps.insert(QStringLiteral("glassBlurRadius"), GlassStyle{}.blurRadius);
    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("5"), resetProps, themeBJson));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::yellow));
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 900);
    QCOMPARE(btn->effects()->glassStyle().blurRadius, 10.0);
    QCOMPARE(btn->effects()->glassStyle().tint, tintB);

    // 4. Simulate temporary add-preview (sheenEnabled=true) under no theme, cancel back to default (false),
    //    then switch to Theme A -> Sheen must NOT stay locked disabled!
    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("6"), QJsonObject{{QStringLiteral("sheenEnabled"), true}}, QJsonValue::Null));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QVERIFY(btn->effects()->isEnabled<SheenEffect>());

    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("7"), QJsonObject{{QStringLiteral("sheenEnabled"), false}}, QJsonValue::Null));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QVERIFY(!btn->effects()->isEnabled<SheenEffect>());

    reply = worker.processPreviewRequest(makeRequest(QStringLiteral("8"), QJsonObject{{QStringLiteral("sheenEnabled"), false}}, themeAJson));
    QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
    QVERIFY(btn->effects()->isEnabled<SheenEffect>());
    QCOMPARE(btn->effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 400);

    // 5. Fresh unthemed preview worker: clearGlassOverrides() keeps unallocated glass lazy,
    //    cancelling glass preview turns glass off, and resetting blurRadius while keeping glass enabled restores default.
    {
        StylePreviewWorker unthemedWorker;
        QJsonObject r = unthemedWorker.processPreviewRequest(makeRequest(QStringLiteral("1"), QJsonObject{}, QJsonValue::Null));
        QCOMPARE(r.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        auto* unthemedBtn = qobject_cast<FilledButton*>(unthemedWorker.previewWidget());
        QVERIFY(unthemedBtn != nullptr);
        QVERIFY(!unthemedBtn->effects()->hasGlass());
        unthemedBtn->effects()->clearGlassOverrides();
        QVERIFY(!unthemedBtn->effects()->hasGlass());

        // Enable glass in add-preview, then cancel back to default false.
        r = unthemedWorker.processPreviewRequest(makeRequest(QStringLiteral("2"), QJsonObject{{QStringLiteral("glassEnabled"), true}}, QJsonValue::Null));
        QCOMPARE(r.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        QVERIFY(unthemedBtn->effects()->isGlassEnabled());

        r = unthemedWorker.processPreviewRequest(makeRequest(QStringLiteral("3"), QJsonObject{{QStringLiteral("glassEnabled"), false}}, QJsonValue::Null));
        QCOMPARE(r.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        QVERIFY(!unthemedBtn->effects()->isGlassEnabled());

        // Enable glass with custom blurRadius=22, then reset blurRadius to default while keeping glass enabled.
        QJsonObject glassCustom;
        glassCustom.insert(QStringLiteral("glassEnabled"), true);
        glassCustom.insert(QStringLiteral("glassBlurRadius"), 22.0);
        r = unthemedWorker.processPreviewRequest(makeRequest(QStringLiteral("4"), glassCustom, QJsonValue::Null));
        QCOMPARE(r.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        QVERIFY(unthemedBtn->effects()->isGlassEnabled());
        QCOMPARE(unthemedBtn->effects()->glassStyle().blurRadius, 22.0);

        QJsonObject glassDefaultBlur;
        glassDefaultBlur.insert(QStringLiteral("glassEnabled"), true);
        glassDefaultBlur.insert(QStringLiteral("glassBlurRadius"), GlassStyle{}.blurRadius);
        r = unthemedWorker.processPreviewRequest(makeRequest(QStringLiteral("5"), glassDefaultBlur, QJsonValue::Null));
        QCOMPARE(r.value(QStringLiteral("type")).toString(), QStringLiteral("updated"));
        QVERIFY(unthemedBtn->effects()->isGlassEnabled());
        QCOMPARE(unthemedBtn->effects()->glassStyle().blurRadius, GlassStyle{}.blurRadius);
    }
}

QTEST_MAIN(Stage5ThemeTest)

#include "tststage5theme.moc"
