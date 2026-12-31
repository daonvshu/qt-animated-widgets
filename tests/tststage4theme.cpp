#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/inputs/iconlineedit.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/plaintextedit.h"
#include "animatedwidgets/inputs/searchlineedit.h"
#include "animatedwidgets/inputs/textbrowser.h"
#include "animatedwidgets/inputs/textedit.h"
#include "animatedwidgets/popups/popupmenu.h"
#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/shadow/shadowwidget.h"
#include "animatedwidgets/style/theme.h"
#include "themefixtures.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/spotlightstyle.h"
#include "animatedwidgets/theme/nativestylesheetpolicy.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QImage>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalSpy>
#include <QtTest>

#include <functional>

namespace {

using namespace animatedwidgets;
using namespace animatedwidgets::testsupport;

void showOffscreen(QWidget* widget) {
    widget->setAttribute(Qt::WA_DontShowOnScreen, true);
    widget->show();
    QCoreApplication::processEvents();
}

struct DefaultContextQssGuard {
    QString initialQss;
    NativeStyleSheetPolicy initialPolicy;
    std::optional<Theme> initialTheme;

    DefaultContextQssGuard()
        : initialQss(qApp ? qApp->styleSheet() : QString())
        , initialPolicy(ThemeContext::defaultContext().themeManager().nativeStyleSheetPolicy())
        , initialTheme(ThemeContext::defaultContext().themeManager().currentTheme())
    {
    }

    ~DefaultContextQssGuard() {
        ThemeContext::setApplicationStyleSheetOwner(&ThemeContext::defaultContext());
        auto& manager = ThemeContext::defaultContext().themeManager();
        manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
        if (qApp)
            qApp->setStyleSheet(initialQss);
        if (initialTheme.has_value())
            manager.setTheme(*initialTheme);
        else
            manager.resetTheme();
        manager.setNativeStyleSheetPolicy(initialPolicy);
    }
};

class CustomShadowRenderer : public ShadowSurfaceRenderer {
public:
    explicit CustomShadowRenderer(int tag = 0)
        : m_tag(tag)
    {
    }

    int tag() const {
        return m_tag;
    }

private:
    int m_tag = 0;
};

class CustomInputRenderer : public InputRenderer {
public:
    explicit CustomInputRenderer(int tag = 0)
        : m_tag(tag)
    {
    }

    int tag() const {
        return m_tag;
    }

private:
    int m_tag = 0;
};

class CustomComboBoxRenderer : public ComboBoxRenderer {
public:
    explicit CustomComboBoxRenderer(int tag = 0)
        : m_tag(tag)
    {
    }

    int tag() const {
        return m_tag;
    }

private:
    int m_tag = 0;
};

class InspectablePopupMenu : public PopupMenu {
public:
    using PopupMenu::PopupMenu;

    QMargins currentShadowMargins() const {
        return shadowMargins();
    }

    Qt::Edge resolvedEdgeAlign() const {
        return arrowEdgeAlign;
    }
};

class InspectableComboBox : public ComboBox {
public:
    using ComboBox::ComboBox;

    ComboListPopup* activePopup() const {
        return currentPopup();
    }

protected:
    void configurePopup(ComboListPopup* popup) override {
        if (popup)
            popup->setAttribute(Qt::WA_DontShowOnScreen, true);
        ComboBox::configurePopup(popup);
    }
};

} // namespace

class TstStage4Theme : public QObject {
    Q_OBJECT

private slots:
    void nativeStyleSheetPolicyMatrixAndConflict();
    void isolatedPreviewContextNeverPollutesAppQss();
    void shadowWidgetAndCardBoxThemeAndSameValueLocking();
    void popupMenuPreMeasureSyncRepositioningAndAnchorFallback();
    void comboBoxThemePaletteAndPopupSync();
    void lineEditAndMultilineInputsThemeAndPalette();
    void soleApplicationStyleSheetOwnerAndHandoff();
    void nestedScopeNativeStyleSheetPropagation();
    void adaptivePopupRemeasuresBorderChangeAndPreservesEdgeAlignment();
    void comboBoxAndSearchLineEditPopupStyleObjectOverrides();
    void anchoredTopLevelPopupRebindsOnScopeContextAndAnchorChange();
    void popupInheritedGlassBaseRespectsThemeAndSingleFieldLock();
    void popupListItemBackgroundNoneClearsAndRejectsNonSolid();
    void nativeQssBackgroundChangeRefreshesGlassBackdrop();
    void scopeConflictSlotDestroyingScopeIsSafe();
    void nestedScopeSubtreeReparentingUpdatesPinnedChild();
    void themeDrivenHostGlassUpdatesActivePopupAndSubmenu();
    void managerDestroyedDuringStyleSheetConflictAndTopologyCallback();
    void popupAndComboBoxOuterSyncDestructionSafety();
    void multilineAndIconInputMeasureSafety();
    void searchLineEditPopupAboutToShowSafety();
    void popupStyleAndComboBoxForwardingDestructionSafety();
    void searchLineEditPopupStyleForwardingDestructionSafety();
};

void TstStage4Theme::nativeStyleSheetPolicyMatrixAndConflict() {
    DefaultContextQssGuard guard;

    auto& ctx = ThemeContext::defaultContext();
    auto& manager = ctx.themeManager();
    QVERIFY(ctx.allowsApplicationStyleSheet());

    const QString baseline = QStringLiteral("QLabel { color: #123456; }");
    const QString themeQss1 = QStringLiteral("QPushButton { color: #111111; }");
    const QString themeQss2 = QStringLiteral("QPushButton { color: #222222; }");

    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    qApp->setStyleSheet(baseline);

    Theme t1 = ThemeFixture::light(QStringLiteral("qss-t1"))
                      .setNativeStyleSheet(themeQss1)
                      .build(&ctx.effectSchemas());
    Theme t2 = ThemeFixture::dark(QStringLiteral("qss-t2"))
                      .setNativeStyleSheet(themeQss2)
                      .build(&ctx.effectSchemas());
    Theme tEmpty = ThemeFixture::light(QStringLiteral("qss-empty"))
                          .setNativeStyleSheet(QString())
                          .build(&ctx.effectSchemas());
    QVERIFY(t1.isValid() && t2.isValid() && tEmpty.isValid());

    // Preserve: switching theme never touches qApp->styleSheet().
    manager.setTheme(t1);
    QCOMPARE(qApp->styleSheet(), baseline);

    // Preserve -> Replace: takes over and applies Y1.
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(qApp->styleSheet(), themeQss1);

    // Replace with empty Y: writes empty stylesheet; releasing takeover restores baseline B.
    manager.setTheme(tEmpty);
    QCOMPARE(qApp->styleSheet(), QString());
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    QCOMPARE(qApp->styleSheet(), baseline);

    // Re-enter Replace with Y1.
    manager.setTheme(t1);
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(qApp->styleSheet(), themeQss1);

    // Replace -> Append: becomes B + "\n" + Y1 without duplication.
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);
    QCOMPARE(qApp->styleSheet(), baseline + QLatin1Char('\n') + themeQss1);

    // Append -> Append (theme switch): replaces Y1 with Y2 using baseline B without duplicating B or Y1.
    manager.setTheme(t2);
    QCOMPARE(qApp->styleSheet(), baseline + QLatin1Char('\n') + themeQss2);

    // Append with empty Y: restores baseline B.
    manager.setTheme(tEmpty);
    QCOMPARE(qApp->styleSheet(), baseline);

    // Append with Y1, then Append -> Replace: becomes Y1.
    manager.setTheme(t1);
    QCOMPARE(qApp->styleSheet(), baseline + QLatin1Char('\n') + themeQss1);
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(qApp->styleSheet(), themeQss1);

    // Replace -> Preserve: restores baseline B and ends takeover.
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    QCOMPARE(qApp->styleSheet(), baseline);

    // Preserve -> Append -> Preserve: also restores baseline B.
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);
    QCOMPARE(qApp->styleSheet(), baseline + QLatin1Char('\n') + themeQss1);
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    QCOMPARE(qApp->styleSheet(), baseline);

    // External modification conflict: preserves business QSS, emits signal, ends takeover.
    manager.setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(qApp->styleSheet(), themeQss1);

    QSignalSpy conflictSpy(&manager, &ThemeManager::nativeStyleSheetConflict);
    const QString businessOverride = QStringLiteral("QLabel { color: #abcdef; }");
    qApp->setStyleSheet(businessOverride);

    manager.setTheme(t2);
    QCOMPARE(conflictSpy.count(), 1);
    QCOMPARE(qApp->styleSheet(), businessOverride);

    // After conflict ended takeover, subsequent theme switches continue leaving business QSS untouched.
    manager.setTheme(t1);
    QCOMPARE(conflictSpy.count(), 1);
    QCOMPARE(qApp->styleSheet(), businessOverride);
}

void TstStage4Theme::isolatedPreviewContextNeverPollutesAppQss() {
    DefaultContextQssGuard guard;

    const QString appQss = QStringLiteral("QWidget { font-size: 13px; }");
    ThemeContext::defaultContext().themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    qApp->setStyleSheet(appQss);

    ThemeContext previewCtx;
    QVERIFY(!previewCtx.allowsApplicationStyleSheet());

    const QString previewQss1 = QStringLiteral("QLabel { color: #cc2244; }");
    const QString previewQss2 = QStringLiteral("QLabel { color: #2244cc; }");
    Theme pt1 = ThemeFixture::light(QStringLiteral("preview-1"))
                       .setNativeStyleSheet(previewQss1)
                       .build(&previewCtx.effectSchemas());
    Theme pt2 = ThemeFixture::dark(QStringLiteral("preview-2"))
                       .setNativeStyleSheet(previewQss2)
                       .build(&previewCtx.effectSchemas());
    QVERIFY(pt1.isValid() && pt2.isValid());

    // Even if Replace is requested on an isolated context, qApp->styleSheet() is NEVER modified.
    previewCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    previewCtx.themeManager().setTheme(pt1);
    QCOMPARE(qApp->styleSheet(), appQss);

    // A local ThemeScope on a preview container manages only that container's styleSheet().
    QWidget previewRoot;
    const QString localBaseline = QStringLiteral("QFrame { border: 1px solid #335577; }");
    previewRoot.setStyleSheet(localBaseline);

    ThemeScope* scope = ThemeScope::create(&previewRoot, &previewCtx);
    QVERIFY(scope != nullptr);
    scope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);
    QCOMPARE(previewRoot.styleSheet(), localBaseline + QLatin1Char('\n') + previewQss1);
    QCOMPARE(qApp->styleSheet(), appQss);

    // Switching the preview context's theme refreshes the Inherit scope's local QSS automatically.
    previewCtx.themeManager().setTheme(pt2);
    QCOMPARE(previewRoot.styleSheet(), localBaseline + QLatin1Char('\n') + previewQss2);
    QCOMPARE(qApp->styleSheet(), appQss);

    // External modification on previewRoot triggers local conflict and preserves business QSS.
    QSignalSpy scopeConflictSpy(scope, &ThemeScope::nativeStyleSheetConflict);
    const QString customLocalQss = QStringLiteral("QFrame { border: 2px solid #00aa55; }");
    previewRoot.setStyleSheet(customLocalQss);
    previewCtx.themeManager().setTheme(pt1);
    QCOMPARE(scopeConflictSpy.count(), 1);
    QCOMPARE(previewRoot.styleSheet(), customLocalQss);
    QCOMPARE(qApp->styleSheet(), appQss);

    // Destroying a ThemeScope restores its root widget's baseline styleSheet().
    QWidget scopedContainer;
    const QString containerBaseline = QStringLiteral("QWidget { color: #102030; }");
    scopedContainer.setStyleSheet(containerBaseline);
    {
        ThemeScope* tempScope = ThemeScope::create(&scopedContainer, pt2, &previewCtx);
        tempScope->apply();
        tempScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
        QCOMPARE(scopedContainer.styleSheet(), previewQss2);
        ThemeScope::remove(&scopedContainer);
    }
    QCOMPARE(scopedContainer.styleSheet(), containerBaseline);
    QCOMPARE(qApp->styleSheet(), appQss);
}

void TstStage4Theme::shadowWidgetAndCardBoxThemeAndSameValueLocking() {
    ThemeContext ctx;

    ctx.rendererRegistry().registerShadowSurfaceRenderer(
        QStringLiteral("test.shadow.renderer"),
        [](const QVariantMap& props) -> RendererRegistry::ShadowSurfaceRendererPtr {
            return QSharedPointer<const CustomShadowRenderer>::create(
                props.value(QStringLiteral("tag")).toInt());
        });

    auto builderA = ThemeFixture::light(QStringLiteral("shadow-a"));
    {
        auto& shadowRule = builderA.rule(QStringLiteral("ShadowWidget"));
        shadowRule.setEffect(ShadowStyle().setBlurRadius(20)
            .setColor(QColor(12, 34, 56, 90))
            .setOffset(QPoint(3, 5)).styleData());
        shadowRule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(11.0)
            .setTint(QColor(200, 210, 220, 40)).styleData());
        shadowRule.setRenderer(RendererRef::byId(
            QStringLiteral("test.shadow.renderer"),
            QVariantMap{{QStringLiteral("tag"), 7}}));
    }
    {
        auto& cardRule = builderA.rule(QStringLiteral("CardBox"));
        cardRule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#232732")))));
        cardRule.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#465066")));
        cardRule.setProperty(StylePropertyNames::borderWidth(), 2.0);
        cardRule.setProperty(StylePropertyNames::cornerRadius(), 16);
        cardRule.setEffect(ShadowStyle().setBlurRadius(22)
            .setColor(QColor(0, 0, 0, 120)).styleData());
        cardRule.setEffect(SheenStyle()
                               .setColor(QColor(255, 255, 255, 110))
                               .setDuration(750).styleData());
        cardRule.setEffect(SpotlightStyle()
                               .setColor(QColor(90, 150, 255, 70)).styleData());
    }
    Theme themeA = builderA.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid());

    // ShadowWidget receives ShadowStyle, GlassStyle, and ShadowSurfaceRenderer.
    ShadowWidget shadowWidget;
    shadowWidget.setThemeContext(&ctx);
    showOffscreen(&shadowWidget);

    const ThemeCommitReport reportA = ctx.themeManager().setTheme(themeA);
    QVERIFY(!reportA.partialFailure);
    QCOMPARE(shadowWidget.isShadowVisible(), true);
    QCOMPARE(shadowWidget.shadowRadius(), 20);
    QCOMPARE(shadowWidget.shadowColor(), QColor(12, 34, 56, 90));
    QCOMPARE(shadowWidget.shadowOffset(), QPoint(3, 5));
    QCOMPARE(shadowWidget.effects()->isGlassEnabled(), true);
    QCOMPARE(shadowWidget.effects()->glassStyle().blurRadius, 11.0);
    QCOMPARE(shadowWidget.effects()->glassStyle().tint, QColor(200, 210, 220, 40));

    auto customRenderer = shadowWidget.surfaceRenderer().dynamicCast<const CustomShadowRenderer>();
    QVERIFY(customRenderer != nullptr);
    QCOMPARE(customRenderer->tag(), 7);

    // Individual glass field lock; clearGlassOverrides() restores theme.
    shadowWidget.effects()->setGlass([](GlassStyle& g) { g.blurRadius = 18.0; });
    QCOMPARE(shadowWidget.effects()->glassStyle().blurRadius, 18.0);
    QCOMPARE(shadowWidget.effects()->glassStyle().tint, QColor(200, 210, 220, 40));
    shadowWidget.effects()->clearGlassOverrides();
    QCOMPARE(shadowWidget.effects()->glassStyle().blurRadius, 11.0);

    // The built-in shadow host consumes one whole effect, including a replacement of the preset.
    auto shadowBuilder = ThemeFixture::light(QStringLiteral("shadow-replacement"));
    shadowBuilder.rule(QStringLiteral("ShadowWidget")).setEffect(ShadowStyle().setBlurRadius(10).styleData());
    const Theme replacement = shadowBuilder.build(&ctx.effectSchemas());
    QVERIFY(replacement.isValid());
    const auto replaced = ctx.themeManager().setTheme(replacement);
    QVERIFY(replaced.ok);
    QVERIFY(!replaced.partialFailure);
    QCOMPARE(shadowWidget.shadowRadius(), 10);

    // Restore valid themeA before testing CardBox.
    ctx.themeManager().setTheme(themeA);

    // CardBox default shadowRadius == 14; same-value locking preserves 14 against themeA's 22.
    CardBox lockedCard;
    QCOMPARE(lockedCard.shadowRadius(), 14);
    lockedCard.setShadowRadius(14);
    lockedCard.setThemeContext(&ctx);
    showOffscreen(&lockedCard);

    QCOMPARE(lockedCard.shadowRadius(), 14);
    QCOMPARE(lockedCard.cornerRadius(), 16);
    QCOMPARE(lockedCard.borderWidth(), 2);
    QCOMPARE(lockedCard.borderColor(), QColor(QStringLiteral("#465066")));
    QCOMPARE(lockedCard.backgroundColorValue(), QColor(QStringLiteral("#232732")));
    QCOMPARE(lockedCard.effects()->isEnabled<SheenEffect>(), true);
    QCOMPARE(lockedCard.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 750);
    QCOMPARE(lockedCard.effects()->isEnabled<SpotlightEffect>(), true);
    QCOMPARE(lockedCard.effects()->property<SpotlightEffect>(QStringLiteral("color")).value<QColor>(), QColor(90, 150, 255, 70));

    // Clearing shadow override restores themeA's shadowRadius (22).
    lockedCard.clearShadowOverride();
    QCOMPARE(lockedCard.shadowRadius(), 22);

    // R1 override on CardBox spotlight color + resetOverride restores themeA.
    lockedCard.effects()->setProperty<SpotlightEffect>(QStringLiteral("color"), QColor(255, 80, 120, 100));
    QCOMPARE(lockedCard.effects()->property<SpotlightEffect>(QStringLiteral("color")).value<QColor>(), QColor(255, 80, 120, 100));
    lockedCard.effects()->resetOverride<SpotlightEffect>();
    QCOMPARE(lockedCard.effects()->property<SpotlightEffect>(QStringLiteral("color")).value<QColor>(), QColor(90, 150, 255, 70));
}

void TstStage4Theme::popupMenuPreMeasureSyncRepositioningAndAnchorFallback() {
    ThemeContext ctx;

    auto builderSmall = ThemeFixture::light(QStringLiteral("popup-small"));
    {
        auto& rule = builderSmall.rule(QStringLiteral("Popup"));
        rule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#ffffff")))));
        rule.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#d0d5dd")));
        rule.setProperty(StylePropertyNames::borderWidth(), 1.0);
        rule.setProperty(StylePropertyNames::cornerRadius(), 6);
        rule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#1f242d")));
        rule.setEffect(ShadowStyle().setBlurRadius(6)
            .setOffset(QPoint(0, 2)).styleData());
    }
    Theme smallTheme = builderSmall.build(&ctx.effectSchemas());

    auto builderLarge = ThemeFixture::dark(QStringLiteral("popup-large"));
    {
        auto& rule = builderLarge.rule(QStringLiteral("Popup"));
        rule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#1d222b")))));
        rule.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#3a4252")));
        rule.setProperty(StylePropertyNames::borderWidth(), 2.0);
        rule.setProperty(StylePropertyNames::cornerRadius(), 12);
        rule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#eef2f7")));
        rule.setEffect(ShadowStyle().setBlurRadius(24)
            .setOffset(QPoint(0, 8)).styleData());
    }
    Theme largeTheme = builderLarge.build(&ctx.effectSchemas());
    QVERIFY(smallTheme.isValid() && largeTheme.isValid());

    ctx.themeManager().setTheme(smallTheme);

    // Host window with a ThemeScope that replaces the theme for the anchor's subtree.
    QWidget hostWindow;
    hostWindow.setAttribute(Qt::WA_DontShowOnScreen, true);
    hostWindow.resize(360, 260);
    hostWindow.move(100, 100);
    hostWindow.show();

    auto* anchor = new QWidget(&hostWindow);
    anchor->setGeometry(20, 210, 120, 32);
    anchor->show();

    ThemeScope* scope = ThemeScope::create(&hostWindow, smallTheme, &ctx);
    scope->apply();

    // Top-level PopupMenu with no parent, synced via anchor BEFORE measurement/display.
    InspectablePopupMenu popup;
    popup.setAttribute(Qt::WA_DontShowOnScreen, true);
    popup.setKeepInsideHostWindow(true);
    popup.setThemeContext(&ctx);
    popup.setStrings({QStringLiteral("First"), QStringLiteral("Second"), QStringLiteral("Third")});

    QVERIFY(ThemeBinding::ensureCurrent(&popup, anchor, true));
    QCOMPARE(popup.shadowRadius(), 6);
    QCOMPARE(popup.popupCornerRadius(), 6);
    QCOMPARE(popup.itemText(), QColor(QStringLiteral("#1f242d")));

    popup.setAdaptiveHeight(180);
    popup.moveToTargetBottom(anchor);
    showOffscreen(&popup);

    const QSize sizeBefore = popup.size();
    const QMargins shadowBefore = popup.currentShadowMargins();

    // Switching scoped theme while popup is visible changes shadow margins and triggers re-positioning.
    ThemeScope::create(&hostWindow, largeTheme, &ctx)->apply();
    QCOMPARE(popup.shadowRadius(), 24);
    QCOMPARE(popup.popupCornerRadius(), 12);
    QCOMPARE(popup.itemText(), QColor(QStringLiteral("#eef2f7")));
    QVERIFY(popup.currentShadowMargins().left() > shadowBefore.left());
    QVERIFY(popup.size().width() > sizeBefore.width());
    QVERIFY(popup.size().height() > sizeBefore.height());

    // Anchor placed near bottom of hostWindow: popup body stays clamped/flipped inside hostWindow bounds.
    const QRect hostGlobal(hostWindow.mapToGlobal(QPoint(0, 0)), hostWindow.size());
    const QRect bodyGlobal = popup.frameGeometry().marginsRemoved(popup.currentShadowMargins());
    QVERIFY(bodyGlobal.bottom() <= hostGlobal.bottom());
    QVERIFY(bodyGlobal.top() >= hostGlobal.top());

    // Destroying the anchor widget falls back cleanly to global ThemeManager without crashing.
    delete anchor;
    anchor = nullptr;
    QCoreApplication::processEvents();

    // Global theme is still smallTheme; popup is now detached from hostWindow's Replace scope.
    QVERIFY(ThemeBinding::ensureCurrent(&popup, nullptr, true));
    QCOMPARE(popup.shadowRadius(), 6);
    QCOMPARE(popup.popupCornerRadius(), 6);
}

void TstStage4Theme::comboBoxThemePaletteAndPopupSync() {
    ThemeContext ctx;

    ctx.rendererRegistry().registerComboBoxRenderer(
        QStringLiteral("test.combo.renderer"),
        [](const QVariantMap& props) -> RendererRegistry::ComboBoxRendererPtr {
            return QSharedPointer<const CustomComboBoxRenderer>::create(
                props.value(QStringLiteral("tag")).toInt());
        });

    auto builderA = ThemeFixture::light(QStringLiteral("combo-a"));
    {
        auto& rule = builderA.rule(QStringLiteral("ComboBox"));
        rule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f5f7fb")))));
        rule.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#eaf0fb")))));
        rule.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#ffffff")))));
        rule.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#fff1f2")))));
        rule.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#eceff4")))));
        rule.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#9aa5b4")));
        rule.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(), QColor(QStringLiteral("#2563eb")));
        rule.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(), QColor(QStringLiteral("#dc2626")));
        rule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#18202c")));
        rule.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), QColor(QStringLiteral("#7b8794")));
        rule.setProperty(StylePropertyNames::borderWidth(), 2.0);
        rule.setProperty(StylePropertyNames::cornerRadius(), 10);
        rule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(8.0)
            .setTint(QColor(240, 244, 255, 35)).styleData());
        rule.setRenderer(RendererRef::byId(
            QStringLiteral("test.combo.renderer"),
            QVariantMap{{QStringLiteral("tag"), 42}}));

        auto& popupRule = builderA.rule(QStringLiteral("Popup"));
        popupRule.setProperty(StylePropertyNames::cornerRadius(), 11);
        popupRule.setEffect(ShadowStyle().setBlurRadius(18).styleData());
    }
    Theme themeA = builderA.build(&ctx.effectSchemas());

    auto builderB = ThemeFixture::dark(QStringLiteral("combo-b"));
    {
        auto& rule = builderB.rule(QStringLiteral("ComboBox"));
        rule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#f8fafc")));
        rule.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), QColor(QStringLiteral("#64748b")));
        rule.setProperty(StylePropertyNames::cornerRadius(), 14);
        rule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(15.0)
            .setTint(QColor(20, 25, 35, 80)).styleData());
    }
    Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid());

    InspectableComboBox combo;
    combo.setEditable(true);
    combo.addItems({QStringLiteral("Alpha"), QStringLiteral("Beta")});
    combo.setThemeContext(&ctx);
    showOffscreen(&combo);

    ctx.themeManager().setTheme(themeA);

    QCOMPARE(combo.borderNormal(), QColor(QStringLiteral("#9aa5b4")));
    QCOMPARE(combo.borderFocus(), QColor(QStringLiteral("#2563eb")));
    QCOMPARE(combo.borderError(), QColor(QStringLiteral("#dc2626")));
    QCOMPARE(combo.textColor(), QColor(QStringLiteral("#18202c")));
    QCOMPARE(combo.disabledTextColor(), QColor(QStringLiteral("#7b8794")));
    QCOMPARE(combo.borderWidth(), 2);
    QCOMPARE(combo.cornerRadius(), 10);
    QCOMPARE(combo.effects()->isGlassEnabled(), true);
    QCOMPARE(combo.effects()->glassStyle().blurRadius, 8.0);
    QCOMPARE(combo.effects()->glassStyle().tint, QColor(240, 244, 255, 35));

    // Editable ComboBox internal QLineEdit palette updates with theme text colors.
    QVERIFY(combo.lineEdit() != nullptr);
    QCOMPARE(combo.lineEdit()->palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#18202c")));
    QCOMPARE(combo.lineEdit()->palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#7b8794")));

    auto customComboRenderer = combo.comboBoxRenderer().dynamicCast<const CustomComboBoxRenderer>();
    QVERIFY(customComboRenderer != nullptr);
    QCOMPARE(customComboRenderer->tag(), 42);

    // Same-value locking on cornerRadius and single-field glass lock on blurRadius.
    combo.setCornerRadius(10);
    combo.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(8.0); });

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(combo.cornerRadius(), 10);
    QCOMPARE(combo.effects()->glassStyle().blurRadius, 8.0);
    QCOMPARE(combo.effects()->glassStyle().tint, QColor(20, 25, 35, 80));
    QCOMPARE(combo.lineEdit()->palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#f8fafc")));
    QCOMPARE(combo.lineEdit()->palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#64748b")));

    combo.clearCornerRadiusOverride();
    combo.effects()->clearGlassOverrides();
    QCOMPARE(combo.cornerRadius(), 14);
    QCOMPARE(combo.effects()->glassStyle().blurRadius, 15.0);

    // showPopup() inherits explicit context and pre-measurement syncs ComboListPopup.
    ctx.themeManager().setTheme(themeA);
    combo.showPopup();
    ComboListPopup* popup = combo.activePopup();
    QVERIFY(popup != nullptr);
    QCOMPARE(popup->themeContext(), &ctx);
    QCOMPARE(popup->popupCornerRadius(), 11);
    QCOMPARE(popup->shadowRadius(), 18);
    combo.hidePopup();
}

void TstStage4Theme::lineEditAndMultilineInputsThemeAndPalette() {
    ThemeContext ctx;

    ctx.rendererRegistry().registerInputRenderer(
        QStringLiteral("test.input.renderer"),
        [](const QVariantMap& props) -> RendererRegistry::InputRendererPtr {
            return QSharedPointer<const CustomInputRenderer>::create(
                props.value(QStringLiteral("tag")).toInt());
        });

    auto builderA = ThemeFixture::light(QStringLiteral("input-a"));
    {
        auto& baseRule = builderA.rule(QStringLiteral("Input"));
        baseRule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f7f9fc")))));
        baseRule.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#94a3b8")));
        baseRule.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(), QColor(QStringLiteral("#2563eb")));
        baseRule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#111827")));
        baseRule.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), QColor(QStringLiteral("#6b7280")));
        baseRule.setProperty(StylePropertyNames::borderWidth(), 2.0);
        baseRule.setProperty(StylePropertyNames::cornerRadius(), 9);
        baseRule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(7.0)
            .setTint(QColor(255, 255, 255, 36)).styleData());
        baseRule.setRenderer(RendererRef::byId(
            QStringLiteral("test.input.renderer"),
            QVariantMap{{QStringLiteral("tag"), 11}}));

        builderA.rule(QStringLiteral("LineEdit")).setProperty(StylePropertyNames::cornerRadius(), 12);
        for (const auto& type : {QStringLiteral("PlainTextEdit"), QStringLiteral("TextEdit"), QStringLiteral("TextBrowser")})
            builderA.rule(type).setProperty(StylePropertyNames::cornerRadius(), 15);
    }
    Theme themeA = builderA.build(&ctx.effectSchemas());

    auto builderB = ThemeFixture::dark(QStringLiteral("input-b"));
    {
        auto& baseRule = builderB.rule(QStringLiteral("Input"));
        baseRule.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#f1f5f9")));
        baseRule.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), QColor(QStringLiteral("#475569")));
        baseRule.setProperty(StylePropertyNames::cornerRadius(), 5);
        baseRule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(14.0)
            .setTint(QColor(15, 23, 42, 90)).styleData());
    }
    Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid());

    LineEdit lineEdit;
    PlainTextEdit plainEdit;
    TextEdit textEdit;
    TextBrowser textBrowser;

    lineEdit.setThemeContext(&ctx);
    plainEdit.setThemeContext(&ctx);
    textEdit.setThemeContext(&ctx);
    textBrowser.setThemeContext(&ctx);

    showOffscreen(&lineEdit);
    showOffscreen(&plainEdit);
    showOffscreen(&textEdit);
    showOffscreen(&textBrowser);

    ctx.themeManager().setTheme(themeA);

    // Specificity: "input" base + "input:line" / "input:multiline".
    QCOMPARE(lineEdit.cornerRadius(), 12);
    QCOMPARE(plainEdit.cornerRadius(), 15);
    QCOMPARE(textEdit.cornerRadius(), 15);
    QCOMPARE(textBrowser.cornerRadius(), 15);

    QCOMPARE(lineEdit.borderWidth(), qreal(2.0));
    QCOMPARE(plainEdit.borderWidth(), qreal(2.0));
    QCOMPARE(textEdit.borderWidth(), qreal(2.0));
    QCOMPARE(textBrowser.borderWidth(), qreal(2.0));

    // QPalette text colors synchronized across single-line and multiline inputs + viewports.
    QCOMPARE(lineEdit.palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#111827")));
    QCOMPARE(lineEdit.palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#6b7280")));

    QCOMPARE(plainEdit.palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#111827")));
    QCOMPARE(plainEdit.viewport()->palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#6b7280")));

    QCOMPARE(textEdit.palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#111827")));
    QCOMPARE(textEdit.viewport()->palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#6b7280")));

    QCOMPARE(textBrowser.palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#111827")));
    QCOMPARE(textBrowser.viewport()->palette().color(QPalette::Disabled, QPalette::Text), QColor(QStringLiteral("#6b7280")));

    // Custom InputRenderer resolved via RendererRegistry.
    auto lineRenderer = lineEdit.inputRenderer().dynamicCast<const CustomInputRenderer>();
    auto multiRenderer = plainEdit.inputRenderer().dynamicCast<const CustomInputRenderer>();
    QVERIFY(lineRenderer != nullptr);
    QVERIFY(multiRenderer != nullptr);
    QCOMPARE(lineRenderer->tag(), 11);
    QCOMPARE(multiRenderer->tag(), 11);

    // Same-value locking and single-field glass locking.
    lineEdit.setCornerRadius(12);
    lineEdit.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(7.0); });
    plainEdit.setCornerRadius(15);
    plainEdit.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(7.0); });

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(lineEdit.cornerRadius(), 12);
    QCOMPARE(lineEdit.effects()->glassStyle().blurRadius, 7.0);
    QCOMPARE(lineEdit.effects()->glassStyle().tint, QColor(15, 23, 42, 90));
    QCOMPARE(lineEdit.palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#f1f5f9")));

    QCOMPARE(plainEdit.cornerRadius(), 15);
    QCOMPARE(plainEdit.effects()->glassStyle().blurRadius, 7.0);
    QCOMPARE(plainEdit.effects()->glassStyle().tint, QColor(15, 23, 42, 90));
    QCOMPARE(plainEdit.viewport()->palette().color(QPalette::Active, QPalette::Text), QColor(QStringLiteral("#f1f5f9")));

    QCOMPARE(textEdit.cornerRadius(), 5);
    QCOMPARE(textBrowser.cornerRadius(), 5);

    // Clearing overrides restores themeB values.
    lineEdit.clearCornerRadiusOverride();
    lineEdit.effects()->clearGlassOverrides();
    plainEdit.clearCornerRadiusOverride();
    plainEdit.effects()->clearGlassOverrides();

    QCOMPARE(lineEdit.cornerRadius(), 5);
    QCOMPARE(lineEdit.effects()->glassStyle().blurRadius, 14.0);
    QCOMPARE(plainEdit.cornerRadius(), 5);
    QCOMPARE(plainEdit.effects()->glassStyle().blurRadius, 14.0);
}

void TstStage4Theme::soleApplicationStyleSheetOwnerAndHandoff() {
    DefaultContextQssGuard guard;

    auto& defaultCtx = ThemeContext::defaultContext();
    const QString baseline = QStringLiteral("QLabel { color: #123456; }");
    const QString themeQssX = QStringLiteral("QPushButton { color: #aa1111; }");
    const QString themeQssY = QStringLiteral("QPushButton { color: #11aa11; }");

    defaultCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Preserve);
    qApp->setStyleSheet(baseline);

    Theme tx = ThemeFixture::light(QStringLiteral("s401-x"))
                      .setNativeStyleSheet(themeQssX)
                      .build(&defaultCtx.effectSchemas());
    Theme ty = ThemeFixture::dark(QStringLiteral("s401-y"))
                      .setNativeStyleSheet(themeQssY)
                      .build(&defaultCtx.effectSchemas());
    QVERIFY(tx.isValid() && ty.isValid());

    // Default context takes over qApp with themeQssX.
    defaultCtx.themeManager().setTheme(tx);
    defaultCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(qApp->styleSheet(), themeQssX);

    // S4-01: a second standalone context cannot hijack qApp without explicit owner handoff.
    {
        ThemeContext rivalCtx;
        QVERIFY(!rivalCtx.allowsApplicationStyleSheet());
        QCOMPARE(ThemeContext::applicationStyleSheetOwner(), &defaultCtx);

        rivalCtx.themeManager().setTheme(ty);
        rivalCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
        QCOMPARE(rivalCtx.themeManager().nativeStyleSheetPolicy(), NativeStyleSheetPolicy::Preserve);
        QCOMPARE(qApp->styleSheet(), themeQssX);

        // Explicit host handoff releases defaultCtx first (restoring B) before granting ownership to rivalCtx.
        QVERIFY(ThemeContext::setApplicationStyleSheetOwner(&rivalCtx));
        QCOMPARE(ThemeContext::applicationStyleSheetOwner(), &rivalCtx);
        QVERIFY(!defaultCtx.allowsApplicationStyleSheet());
        QVERIFY(rivalCtx.allowsApplicationStyleSheet());
        QCOMPARE(defaultCtx.themeManager().nativeStyleSheetPolicy(), NativeStyleSheetPolicy::Preserve);
        QCOMPARE(qApp->styleSheet(), baseline);

        // Now rivalCtx captures the true original baseline B (not X).
        rivalCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
        QCOMPARE(qApp->styleSheet(), themeQssY);

        // Former owner cannot interfere with rivalCtx.
        defaultCtx.themeManager().setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
        QCOMPARE(qApp->styleSheet(), themeQssY);
    }

    // Destroying rivalCtx cleanly releases takeover, restores true baseline B, and returns ownership to defaultCtx.
    QCOMPARE(qApp->styleSheet(), baseline);
    QCOMPARE(ThemeContext::applicationStyleSheetOwner(), &defaultCtx);
    QVERIFY(defaultCtx.allowsApplicationStyleSheet());
}

void TstStage4Theme::nestedScopeNativeStyleSheetPropagation() {
    ThemeContext ctxA;
    ThemeContext ctxB;

    const QString lightQss = QStringLiteral("QPushButton { color: #222222; }");
    const QString darkQss = QStringLiteral("QPushButton { color: #eeeeee; }");
    const QString ctxBQss = QStringLiteral("QPushButton { color: #22aaee; }");

    auto lightBuilder = ThemeFixture::light(QStringLiteral("s402-light"))
                            .setNativeStyleSheet(lightQss);
    lightBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 6);
    Theme lightTheme = lightBuilder.build(&ctxA.effectSchemas());

    auto darkBuilder = ThemeFixture::dark(QStringLiteral("s402-dark"))
                           .setNativeStyleSheet(darkQss);
    darkBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 18);
    Theme darkTheme = darkBuilder.build(&ctxA.effectSchemas());

    auto ctxBBuilder = ThemeFixture::dark(QStringLiteral("s402-b"))
                           .setNativeStyleSheet(ctxBQss);
    ctxBBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 24);
    Theme ctxBTheme = ctxBBuilder.build(&ctxB.effectSchemas());
    QVERIFY(lightTheme.isValid() && darkTheme.isValid() && ctxBTheme.isValid());

    ctxA.themeManager().setTheme(lightTheme);
    ctxB.themeManager().setTheme(ctxBTheme);

    QWidget parentRoot;
    auto* childRoot = new QWidget(&parentRoot);
    auto* pinnedChildRoot = new QWidget(&parentRoot);
    auto* isolatedRoot = new QWidget(&parentRoot);
    auto* childCard = new CardBox(childRoot);
    auto* pinnedCard = new CardBox(pinnedChildRoot);
    showOffscreen(&parentRoot);

    const QString childBaseline = QStringLiteral("QWidget { font-size: 12px; }");
    const QString pinnedBaseline = QStringLiteral("QWidget { font-size: 13px; }");
    const QString isolatedBaseline = QStringLiteral("QWidget { font-size: 14px; }");
    childRoot->setStyleSheet(childBaseline);
    pinnedChildRoot->setStyleSheet(pinnedBaseline);
    isolatedRoot->setStyleSheet(isolatedBaseline);

    ThemeScope* parentScope = ThemeScope::create(&parentRoot, darkTheme, &ctxA);
    parentScope->apply();

    ThemeScope* childScope = ThemeScope::create(childRoot);
    childScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);

    // Child Inherit scope explicitly pinned to ctxA (S4-02 re-review scenario).
    ThemeScope* pinnedScope = ThemeScope::create(pinnedChildRoot, &ctxA);
    pinnedScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);

    ThemeScope* isolatedScope = ThemeScope::create(isolatedRoot, lightTheme);
    isolatedScope->apply();
    isolatedScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);

    QCOMPARE(childRoot->styleSheet(), childBaseline + QLatin1Char('\n') + darkQss);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline + QLatin1Char('\n') + darkQss);
    QCOMPARE(pinnedCard->cornerRadius(), 18);
    QCOMPARE(childCard->cornerRadius(), 18);
    QCOMPARE(isolatedRoot->styleSheet(), isolatedBaseline + QLatin1Char('\n') + lightQss);

    // Switching parent Replace scope's explicit context A -> B:
    // - pinnedScope remains in ctxA, loses parent's Replace boundary, and immediately falls back to ctxA's lightTheme.
    // - childScope follows ctxB (still under parent's Replace darkTheme).
    // - isolatedScope stays isolated on lightTheme.
    parentScope->setExplicitContext(&ctxB);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline + QLatin1Char('\n') + lightQss);
    QCOMPARE(pinnedCard->cornerRadius(), 6);
    QCOMPARE(isolatedRoot->styleSheet(), isolatedBaseline + QLatin1Char('\n') + lightQss);

    // Switching parent back B -> A round-trip: pinnedScope re-enters parent's Replace darkTheme
    // with baseline appearing only once and CardBox matching darkTheme.
    parentScope->setExplicitContext(&ctxA);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline + QLatin1Char('\n') + darkQss);
    QCOMPARE(pinnedChildRoot->styleSheet().count(pinnedBaseline), 1);
    QCOMPARE(pinnedCard->cornerRadius(), 18);

    // Switching parent Replace scope from dark -> light updates both Inherit children without duplicating.
    ThemeScope::create(&parentRoot, lightTheme, &ctxA)->apply();
    QCOMPARE(childRoot->styleSheet(), childBaseline + QLatin1Char('\n') + lightQss);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline + QLatin1Char('\n') + lightQss);
    QCOMPARE(childCard->cornerRadius(), 6);
    QCOMPARE(pinnedCard->cornerRadius(), 6);
    QCOMPARE(isolatedRoot->styleSheet(), isolatedBaseline + QLatin1Char('\n') + lightQss);

    // Switching parent Replace -> Inherit and switching parent context to ctxB propagates ctxB QSS to childScope.
    ThemeScope::remove(&parentRoot);
    parentScope = ThemeScope::create(&parentRoot, &ctxB);
    parentScope->setExplicitContext(&ctxB);
    QCOMPARE(childRoot->styleSheet(), childBaseline + QLatin1Char('\n') + ctxBQss);
    QCOMPARE(childCard->cornerRadius(), 24);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline + QLatin1Char('\n') + lightQss);
    QCOMPARE(pinnedCard->cornerRadius(), 6);

    // Reparenting childRoot under a ctxA Replace host updates childRoot's QSS immediately.
    QWidget otherHost;
    ThemeScope* otherScope = ThemeScope::create(&otherHost, darkTheme, &ctxA);
    otherScope->apply();
    childRoot->setParent(&otherHost);
    QCOMPARE(childRoot->styleSheet(), childBaseline + QLatin1Char('\n') + darkQss);

    // Destroying childScope and pinnedScope restores their own baselines.
    ThemeScope::remove(childRoot);
    ThemeScope::remove(pinnedChildRoot);
    QCOMPARE(childRoot->styleSheet(), childBaseline);
    QCOMPARE(pinnedChildRoot->styleSheet(), pinnedBaseline);
}

void TstStage4Theme::adaptivePopupRemeasuresBorderChangeAndPreservesEdgeAlignment() {
    ThemeContext ctx;

    auto makeBorderTheme = [&](const QString& id, int borderWidth) {
        auto builder = ThemeFixture::light(id);
        auto& rule = builder.rule(QStringLiteral("Popup"));
        rule.setProperty(StylePropertyNames::borderWidth(), qreal(borderWidth));
        rule.setProperty(StylePropertyNames::cornerRadius(), 8);
        rule.setEffect(ShadowStyle().setBlurRadius(10)
            .setOffset(QPoint(0, 0)).styleData());
        return builder.build(&ctx.effectSchemas());
    };

    Theme thinBorder = makeBorderTheme(QStringLiteral("s403-thin"), 1);
    Theme thickBorder = makeBorderTheme(QStringLiteral("s403-thick"), 8);
    QVERIFY(thinBorder.isValid() && thickBorder.isValid());

    const QStringList items = {
        QStringLiteral("Item 1"), QStringLiteral("Item 2"), QStringLiteral("Item 3"),
        QStringLiteral("Item 4"), QStringLiteral("Item 5"), QStringLiteral("Item 6")
    };

    // S4-03: changing ONLY borderWidth while visible re-measures adaptive height to match direct open.
    ctx.themeManager().setTheme(thinBorder);

    InspectablePopupMenu livePopup;
    livePopup.setAttribute(Qt::WA_DontShowOnScreen, true);
    livePopup.setThemeContext(&ctx);
    livePopup.setStrings(items);
    livePopup.setAdaptiveHeight(180, 6);
    showOffscreen(&livePopup);

    const QSize thinSize = livePopup.size();
    const QMargins thinShadow = livePopup.currentShadowMargins();

    ctx.themeManager().setTheme(thickBorder);
    QCoreApplication::processEvents();

    QCOMPARE(livePopup.popupBorderWidth(), 8);
    QCOMPARE(livePopup.currentShadowMargins(), thinShadow);
    QVERIFY(livePopup.height() >= thinSize.height() + 14);

    // Reference popup opened directly under thickBorder must match content height and scrollbar state.
    InspectablePopupMenu directPopup;
    directPopup.setAttribute(Qt::WA_DontShowOnScreen, true);
    directPopup.setThemeContext(&ctx);
    directPopup.setStrings(items);
    directPopup.setAdaptiveHeight(180, 6);
    showOffscreen(&directPopup);

    QCOMPARE(livePopup.size(), directPopup.size());
    QCOMPARE(livePopup.view()->verticalScrollBar()->maximum(),
             directPopup.view()->verticalScrollBar()->maximum());

    // Calling setPopupSize() disables adaptive sizing on subsequent borderWidth changes.
    livePopup.setPopupSize(QSize(180, 120));
    const QSize fixedSize = livePopup.size();
    ctx.themeManager().setTheme(thinBorder);
    QCOMPARE(livePopup.size(), fixedSize);

    // Edge flip check: when anchor is near middle of a tiny host window so BOTH below and above overflow,
    // keep original edge alignment rather than bouncing arbitrarily.
    QWidget smallHost;
    smallHost.setAttribute(Qt::WA_DontShowOnScreen, true);
    smallHost.resize(240, 110);
    smallHost.move(150, 150);
    smallHost.show();

    auto* midAnchor = new QWidget(&smallHost);
    midAnchor->setGeometry(20, 42, 100, 26);
    midAnchor->show();

    InspectablePopupMenu edgePopup;
    edgePopup.setAttribute(Qt::WA_DontShowOnScreen, true);
    edgePopup.setPopupAnimation(nullptr);
    edgePopup.setKeepInsideHostWindow(true);
    edgePopup.setThemeContext(&ctx);
    edgePopup.setStrings(items);
    edgePopup.setAdaptiveHeight(180, 6);
    edgePopup.moveToTargetBottom(midAnchor);
    showOffscreen(&edgePopup);

    const QRect anchorGlobal(midAnchor->mapToGlobal(QPoint(0, 0)), midAnchor->size());
    const int expectedBelowTop = anchorGlobal.bottom() + 1 + 4;
    const QRect bodyBefore = edgePopup.frameGeometry().marginsRemoved(edgePopup.currentShadowMargins());
    QCOMPARE(edgePopup.resolvedEdgeAlign(), Qt::TopEdge);
    QCOMPARE(bodyBefore.top(), expectedBelowTop);

    ctx.themeManager().setTheme(thickBorder);
    const QRect bodyAfter = edgePopup.frameGeometry().marginsRemoved(edgePopup.currentShadowMargins());
    QCOMPARE(edgePopup.resolvedEdgeAlign(), Qt::TopEdge);
    QCOMPARE(bodyAfter.top(), expectedBelowTop);
}

void TstStage4Theme::comboBoxAndSearchLineEditPopupStyleObjectOverrides() {
    ThemeContext ctx;

    auto builderA = ThemeFixture::light(QStringLiteral("s404-a"));
    {
        auto& rule = builderA.rule(QStringLiteral("Popup"));
        rule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#112233")))));
        rule.setProperty(StylePropertyNames::cornerRadius(), 8);
        rule.setProperty(StylePropertyNames::borderWidth(), 1.0);
        rule.setEffect(ShadowStyle().setBlurRadius(12).styleData());
        rule.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor(), QColor(QStringLiteral("#00ff00")));
    }
    auto builderB = ThemeFixture::dark(QStringLiteral("s404-b"));
    {
        auto& rule = builderB.rule(QStringLiteral("Popup"));
        rule.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#223344")))));
        rule.setProperty(StylePropertyNames::cornerRadius(), 14);
        rule.setProperty(StylePropertyNames::borderWidth(), 2.0);
        rule.setEffect(ShadowStyle().setBlurRadius(20).styleData());
        rule.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor(), QColor(QStringLiteral("#00ccff")));
    }
    Theme themeA = builderA.build(&ctx.effectSchemas());
    Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid());
    ctx.themeManager().setTheme(themeA);

    DefaultPopupMenuStyle customPopupStyle;
    customPopupStyle.popupCornerRadius = 24;
    customPopupStyle.popupBorderWidth = 4;
    customPopupStyle.shadowRadius = 30;

    DefaultPopupMenuListStyle customListStyle;
    customListStyle.itemSelectedText = QColor(QStringLiteral("#ff00aa"));

    // 1. ComboBox entry: business fields survive initial sync, live theme switch, and reopen;
    // unspecified background continues following themes A and B.
    InspectableComboBox combo;
    combo.setThemeContext(&ctx);
    combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
    combo.setPopupStyle(customPopupStyle);
    combo.setPopupListStyle(customListStyle);
    showOffscreen(&combo);

    combo.showPopup();
    ComboListPopup* comboPopup = combo.activePopup();
    QVERIFY(comboPopup != nullptr);
    QCOMPARE(comboPopup->popupCornerRadius(), 24);
    QCOMPARE(comboPopup->popupBorderWidth(), 4);
    QCOMPARE(comboPopup->shadowRadius(), 30);
    QCOMPARE(comboPopup->itemSelectedText(), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(comboPopup->popupBackgroundColor(), QColor(QStringLiteral("#112233")));

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(comboPopup->popupCornerRadius(), 24);
    QCOMPARE(comboPopup->popupBorderWidth(), 4);
    QCOMPARE(comboPopup->shadowRadius(), 30);
    QCOMPARE(comboPopup->itemSelectedText(), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(comboPopup->popupBackgroundColor(), QColor(QStringLiteral("#223344")));

    combo.hidePopup();
    combo.showPopup();
    ComboListPopup* reopened = combo.activePopup();
    QVERIFY(reopened != nullptr);
    QCOMPARE(reopened->popupCornerRadius(), 24);
    QCOMPARE(reopened->popupBorderWidth(), 4);
    QCOMPARE(reopened->shadowRadius(), 30);
    QCOMPARE(reopened->itemSelectedText(), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(reopened->popupBackgroundColor(), QColor(QStringLiteral("#223344")));
    combo.hidePopup();

    // S4-04 re-review: replacing style object on a visible popup clears revoked style-object fields
    // back to theme inheritance while preserving direct single-field locks.
    ctx.themeManager().setTheme(themeA);
    combo.showPopup();
    ComboListPopup* liveReplaced = combo.activePopup();
    QVERIFY(liveReplaced != nullptr);
    QCOMPARE(liveReplaced->popupCornerRadius(), 24);
    QCOMPARE(liveReplaced->popupBorderWidth(), 4);

    // Direct single-field setter lock on shadowRadius and hoverText must survive style-object replacement.
    liveReplaced->setPopupShadowRadius(28);
    liveReplaced->setItemHoverText(QColor(QStringLiteral("#abcdef")));

    DefaultPopupMenuStyle secondPopupStyle;
    secondPopupStyle.popupBorderWidth = 6;
    combo.setPopupStyle(secondPopupStyle);

    DefaultPopupMenuListStyle secondListStyle;
    secondListStyle.itemText = QColor(QStringLiteral("#334455"));
    combo.setPopupListStyle(secondListStyle);

    // cornerRadius and itemSelectedText reverted to themeA (8, #00ff00); new fields (6, #334455) applied;
    // direct locks (shadowRadius=28, itemHoverText=#abcdef) preserved.
    QCOMPARE(liveReplaced->popupCornerRadius(), 8);
    QCOMPARE(liveReplaced->popupBorderWidth(), 6);
    QCOMPARE(liveReplaced->shadowRadius(), 28);
    QCOMPARE(liveReplaced->itemText(), QColor(QStringLiteral("#334455")));
    QCOMPARE(liveReplaced->itemSelectedText(), QColor(QStringLiteral("#00ff00")));
    QCOMPARE(liveReplaced->itemHoverText(), QColor(QStringLiteral("#abcdef")));

    // Theme switch updates reverted fields to themeB while keeping second style object + direct locks.
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(liveReplaced->popupCornerRadius(), 14);
    QCOMPARE(liveReplaced->popupBorderWidth(), 6);
    QCOMPARE(liveReplaced->shadowRadius(), 28);
    QCOMPARE(liveReplaced->itemSelectedText(), QColor(QStringLiteral("#00ccff")));
    QCOMPARE(liveReplaced->itemHoverText(), QColor(QStringLiteral("#abcdef")));

    // Closing and reopening matches loading secondPopupStyle/secondListStyle directly under themeB.
    combo.hidePopup();
    combo.showPopup();
    ComboListPopup* reopenedSecond = combo.activePopup();
    QVERIFY(reopenedSecond != nullptr);
    QCOMPARE(reopenedSecond->popupCornerRadius(), 14);
    QCOMPARE(reopenedSecond->popupBorderWidth(), 6);
    QCOMPARE(reopenedSecond->shadowRadius(), 20);
    QCOMPARE(reopenedSecond->itemText(), QColor(QStringLiteral("#334455")));
    QCOMPARE(reopenedSecond->itemSelectedText(), QColor(QStringLiteral("#00ccff")));

    // Resetting to default style object clears style-object overrides back to themeB.
    combo.setPopupStyle(DefaultPopupMenuStyle{});
    QCOMPARE(reopenedSecond->popupBorderWidth(), 2);
    combo.hidePopup();

    // 2. Direct PopupMenu style-object configuration (matching SearchLineEdit's popup sequence)
    // produces identical initial, live-switch, and reopened behavior.
    ctx.themeManager().setTheme(themeA);
    SearchLineEdit search;
    search.setThemeContext(&ctx);
    search.setPopupStyle(customPopupStyle);
    search.setPopupListStyle(customListStyle);
    QCOMPARE(search.popupStyle().popupCornerRadius, 24);
    QCOMPARE(search.popupStyle().popupBorderWidth, 4);
    QCOMPARE(search.popupStyle().shadowRadius, 30);
    QCOMPARE(search.popupListStyle().itemSelectedText, QColor(QStringLiteral("#ff00aa")));

    PopupMenu searchStylePopup(&search);
    searchStylePopup.setAttribute(Qt::WA_DontShowOnScreen, true);
    searchStylePopup.setThemeContext(&ctx);
    searchStylePopup.setPopupStyle(new DefaultPopupMenuStyle(search.popupStyle()));
    searchStylePopup.setListStyle(new DefaultPopupMenuListStyle(search.popupListStyle()));
    ThemeBinding::ensureCurrent(&searchStylePopup, &search, true);
    showOffscreen(&searchStylePopup);

    QCOMPARE(searchStylePopup.popupCornerRadius(), 24);
    QCOMPARE(searchStylePopup.popupBorderWidth(), 4);
    QCOMPARE(searchStylePopup.shadowRadius(), 30);
    QCOMPARE(searchStylePopup.itemSelectedText(), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(searchStylePopup.popupBackgroundColor(), QColor(QStringLiteral("#112233")));

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(searchStylePopup.popupCornerRadius(), 24);
    QCOMPARE(searchStylePopup.popupBorderWidth(), 4);
    QCOMPARE(searchStylePopup.shadowRadius(), 30);
    QCOMPARE(searchStylePopup.itemSelectedText(), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(searchStylePopup.popupBackgroundColor(), QColor(QStringLiteral("#223344")));
}

void TstStage4Theme::anchoredTopLevelPopupRebindsOnScopeContextAndAnchorChange() {
    ThemeContext ctxA;
    ThemeContext ctxB;
    ThemeContext ctxC;

    auto makeShadowTheme = [](ThemeContext& ctx, const QString& id, int radius) {
        auto builder = ThemeFixture::light(id);
        builder.rule(QStringLiteral("Popup")).setEffect(ShadowStyle().setBlurRadius(radius).styleData());
        return builder.build(&ctx.effectSchemas());
    };

    Theme themeA1 = makeShadowTheme(ctxA, QStringLiteral("s405-a1"), 7);
    Theme themeA2 = makeShadowTheme(ctxA, QStringLiteral("s405-a2"), 9);
    Theme themeB1 = makeShadowTheme(ctxB, QStringLiteral("s405-b1"), 19);
    Theme themeB2 = makeShadowTheme(ctxB, QStringLiteral("s405-b2"), 25);
    Theme themeC1 = makeShadowTheme(ctxC, QStringLiteral("s405-c1"), 31);
    QVERIFY(themeA1.isValid() && themeA2.isValid() && themeB1.isValid() && themeB2.isValid() && themeC1.isValid());

    ctxA.themeManager().setTheme(themeA1);
    ctxB.themeManager().setTheme(themeB1);
    ctxC.themeManager().setTheme(themeC1);

    QWidget hostA;
    auto* anchor = new QWidget(&hostA);
    ThemeScope* scopeA = ThemeScope::create(&hostA, &ctxA);
    showOffscreen(&hostA);

    // Top-level PopupMenu with NO parent and NO explicit context inherits ctxA through anchor.
    PopupMenu popup;
    popup.setAttribute(Qt::WA_DontShowOnScreen, true);
    popup.setStrings({QStringLiteral("One"), QStringLiteral("Two")});
    QVERIFY(ThemeBinding::ensureCurrent(&popup, anchor, true));
    showOffscreen(&popup);
    QCOMPARE(popup.shadowRadius(), 7);

    // S4-05: switching anchor's scope to ctxB immediately rebinds top-level popup to ctxB.
    scopeA->setExplicitContext(&ctxB);
    QCOMPARE(popup.shadowRadius(), 19);

    // Committing on ctxB drives popup directly without manual sync; commits on ctxA no longer affect it.
    ctxB.themeManager().setTheme(themeB2);
    QCOMPARE(popup.shadowRadius(), 25);
    ctxA.themeManager().setTheme(themeA2);
    QCOMPARE(popup.shadowRadius(), 25);

    // Reparenting anchor into a ctxC container immediately rebinds popup to ctxC.
    QWidget hostC;
    ThemeScope::create(&hostC, &ctxC);
    showOffscreen(&hostC);
    anchor->setParent(&hostC);
    QCOMPARE(popup.shadowRadius(), 31);

    // Explicit context on popup takes priority over anchor's scope context.
    popup.setThemeContext(&ctxA);
    QCOMPARE(popup.shadowRadius(), 9);
    ctxC.themeManager().setTheme(makeShadowTheme(ctxC, QStringLiteral("s405-c2"), 35));
    QCOMPARE(popup.shadowRadius(), 9);
}

void TstStage4Theme::popupInheritedGlassBaseRespectsThemeAndSingleFieldLock() {
    ThemeContext ctx;

    auto builderA = ThemeFixture::light(QStringLiteral("s406-a"));
    {
        auto& rule = builderA.rule(QStringLiteral("Popup"));
        rule.setEffect(GlassStyle().setBlurRadius(24.0).styleData());
    }
    auto builderB = ThemeFixture::dark(QStringLiteral("s406-b"));
    {
        auto& rule = builderB.rule(QStringLiteral("Popup"));
        rule.setEffect(GlassStyle().setBlurRadius(16.0)
            .setTint(QColor(0, 255, 0, 50)).styleData());
    }
    Theme themeA = builderA.build(&ctx.effectSchemas());
    Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid());
    ctx.themeManager().setTheme(themeA);

    InspectableComboBox combo;
    combo.setThemeContext(&ctx);
    combo.addItems({QStringLiteral("A"), QStringLiteral("B")});
    GlassStyle hostGlass;
    hostGlass.enabled = true;
    hostGlass.blurRadius = 8.0;
    hostGlass.tint = QColor(10, 20, 30, 40);
    combo.effects()->setGlass(hostGlass);
    showOffscreen(&combo);

    // S4-06: popup inherits host glass base (enabled=true, tint=(10,20,30,40)),
    // while theme popup rule overrides blurRadius to 24.0.
    combo.showPopup();
    ComboListPopup* popup = combo.activePopup();
    QVERIFY(popup != nullptr);
    QCOMPARE(popup->effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(10, 20, 30, 40));

    // S4-06 re-review: host single-field glass edit updates inherited base without locking popup overrides.
    // blurRadius is declared by themeA (24.0) so it stays 24.0; tint is undeclared so it follows host.
    combo.effects()->setGlass([](GlassStyle& g) {
        g.blurRadius = 12.0;
        g.tint = QColor(30, 40, 50, 60);
    });
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(30, 40, 50, 60));

    // Switching to themeB updates popup blurRadius to 16.0 (not stuck at host's 12.0).
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 16.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(0, 255, 0, 50));

    // Locking ONLY tint directly on popup keeps tint fixed across host updates and theme switches.
    popup->effects()->setGlass([](GlassStyle& g) { g.tint = QColor(255, 0, 0, 50); });
    combo.effects()->setGlass([](GlassStyle& g) { g.tint = QColor(0, 0, 255, 50); });
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(255, 0, 0, 50));
    ctx.themeManager().setTheme(themeA);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(255, 0, 0, 50));
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);

    // Reopening popup matches live result after host single-field update.
    ctx.themeManager().setTheme(themeB);
    combo.hidePopup();
    combo.showPopup();
    ComboListPopup* reopenedGlassPopup = combo.activePopup();
    QVERIFY(reopenedGlassPopup != nullptr);
    QCOMPARE(reopenedGlassPopup->effects()->glassStyle().blurRadius, 16.0);
    QCOMPARE(reopenedGlassPopup->effects()->glassStyle().tint, QColor(0, 255, 0, 50));
    combo.hidePopup();

    // Submenu opened from a glass-enabled PopupMenu inherits glass base without locking popup blurRadius.
    ctx.themeManager().setTheme(themeA);
    PopupMenu rootMenu;
    rootMenu.setAttribute(Qt::WA_DontShowOnScreen, true);
    rootMenu.setThemeContext(&ctx);
    rootMenu.effects()->setGlass(hostGlass);

    PopupMenuItem childItem;
    childItem.text = QStringLiteral("SubItem");
    PopupMenuItem parentItem;
    parentItem.text = QStringLiteral("Parent");
    parentItem.children = {PopupMenuNode(childItem)};
    rootMenu.setItems({parentItem});
    rootMenu.setAdaptiveHeight(180);
    showOffscreen(&rootMenu);

    // Trigger submenu via Right key on first item.
    rootMenu.view()->setCurrentIndex(rootMenu.model()->index(0, 0));
    QKeyEvent rightKey(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QCoreApplication::sendEvent(rootMenu.view(), &rightKey);
    PopupMenu* submenu = rootMenu.activeSubmenu();
    QVERIFY(submenu != nullptr);
    QCOMPARE(submenu->effects()->isGlassEnabled(), true);
    QCOMPARE(submenu->effects()->glassStyle().blurRadius, 24.0);
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(submenu->effects()->glassStyle().blurRadius, 16.0);
}

void TstStage4Theme::popupListItemBackgroundNoneClearsAndRejectsNonSolid() {
    ThemeContext ctx;

    auto builderSolid = ThemeFixture::light(QStringLiteral("s407-solid"));
    {
        auto& rule = builderSolid.rule(QStringLiteral("Popup"));
        rule.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#ff3344")))));
        rule.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#3344ff")))));
    }
    auto builderNone = ThemeFixture::light(QStringLiteral("s407-none"));
    {
        auto& rule = builderNone.rule(QStringLiteral("Popup"));
        rule.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
        rule.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
    }
    auto builderGradient = ThemeFixture::light(QStringLiteral("s407-grad"));
    {
        bool ok = false;
        const SurfaceFill grad = SurfaceFill::fromCssString(
            QStringLiteral("linear-gradient(90deg, #ff0000, #0000ff)"), &ok);
        QVERIFY(ok);
        builderGradient.rule(QStringLiteral("Popup")).setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(), QVariant::fromValue(grad));
    }

    Theme solidTheme = builderSolid.build(&ctx.effectSchemas());
    Theme noneTheme = builderNone.build(&ctx.effectSchemas());
    Theme gradTheme = builderGradient.build(&ctx.effectSchemas());
    QVERIFY(solidTheme.isValid() && noneTheme.isValid() && gradTheme.isValid());

    PopupMenu popup;
    popup.setAttribute(Qt::WA_DontShowOnScreen, true);
    popup.setThemeContext(&ctx);
    popup.setStrings({QStringLiteral("One"), QStringLiteral("Two")});
    showOffscreen(&popup);

    // S4-07: Solid -> None clears both hover and selected backgrounds to invalid QColor().
    ctx.themeManager().setTheme(solidTheme);
    QCOMPARE(popup.itemHoverBackground(), QColor(QStringLiteral("#ff3344")));
    QCOMPARE(popup.itemSelectedBackground(), QColor(QStringLiteral("#3344ff")));

    ctx.themeManager().setTheme(noneTheme);
    QVERIFY(!popup.itemHoverBackground().isValid());
    QVERIFY(!popup.itemSelectedBackground().isValid());

    // Matches direct load of noneTheme.
    PopupMenu directNone;
    directNone.setAttribute(Qt::WA_DontShowOnScreen, true);
    directNone.setThemeContext(&ctx);
    showOffscreen(&directNone);
    QCOMPARE(popup.itemHoverBackground(), directNone.itemHoverBackground());
    QCOMPARE(popup.itemSelectedBackground(), directNone.itemSelectedBackground());

    // None -> Solid restores both colors.
    ctx.themeManager().setTheme(solidTheme);
    QCOMPARE(popup.itemHoverBackground(), QColor(QStringLiteral("#ff3344")));
    QCOMPARE(popup.itemSelectedBackground(), QColor(QStringLiteral("#3344ff")));

    // Non-solid fill (gradient) is rejected cleanly in precheck with diagnostic and preserves previous colors.
    const ThemeCommitReport badReport = ctx.themeManager().setTheme(gradTheme);
    QVERIFY(badReport.partialFailure);
    QVERIFY(badReport.failedCount >= 1);
    QVERIFY(!badReport.diagnostics.isEmpty());
    QCOMPARE(popup.itemHoverBackground(), QColor(QStringLiteral("#ff3344")));
    QCOMPARE(popup.itemSelectedBackground(), QColor(QStringLiteral("#3344ff")));
}

void TstStage4Theme::nativeQssBackgroundChangeRefreshesGlassBackdrop() {
    ThemeContext ctx;

    Theme redBgTheme = ThemeFixture::light(QStringLiteral("glass-qss-red"))
                              .setNativeStyleSheet(QStringLiteral("#glassHost { background-color: #ff0000; }"))
                              .build(&ctx.effectSchemas());
    Theme blueBgTheme = ThemeFixture::dark(QStringLiteral("glass-qss-blue"))
                               .setNativeStyleSheet(QStringLiteral("#glassHost { background-color: #0000ff; }"))
                               .build(&ctx.effectSchemas());
    QVERIFY(redBgTheme.isValid() && blueBgTheme.isValid());

    ctx.themeManager().setTheme(redBgTheme);

    QWidget host;
    host.setObjectName(QStringLiteral("glassHost"));
    host.setAttribute(Qt::WA_StyledBackground, true);
    host.resize(160, 120);

    ThemeScope* scope = ThemeScope::create(&host, &ctx);
    scope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);

    auto* card = new CardBox(&host);
    card->setGeometry(20, 20, 120, 80);
    card->setBackgroundColor(QColor(0, 0, 0, 0));
    card->setBorderVisible(false);
    card->setShadowVisible(false);
    GlassStyle glass;
    glass.enabled = true;
    glass.blurRadius = 2.0;
    glass.tint = QColor(0, 0, 0, 0);
    glass.edgeHighlight = false;
    glass.realtime = false;
    card->effects()->setGlass(glass);

    showOffscreen(&host);
    QCoreApplication::processEvents();

    auto sampleCenterPixel = [&]() -> QColor {
        QImage image(card->size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        card->render(&image);
        return image.pixelColor(image.width() / 2, image.height() / 2);
    };

    const QColor redSample = sampleCenterPixel();
    QVERIFY2(redSample.red() > 180 && redSample.blue() < 60,
             qPrintable(QStringLiteral("Expected red glass backdrop, got %1").arg(redSample.name())));

    // Switch theme: only the native QSS background changes (#ff0000 -> #0000ff).
    // Deferred glass refresh must re-capture the new backdrop automatically.
    ctx.themeManager().setTheme(blueBgTheme);
    QCoreApplication::processEvents();

    const QColor blueSample = sampleCenterPixel();
    QVERIFY2(blueSample.blue() > 180 && blueSample.red() < 60,
             qPrintable(QStringLiteral("Expected blue glass backdrop after QSS switch, got %1").arg(blueSample.name())));
}

void TstStage4Theme::scopeConflictSlotDestroyingScopeIsSafe() {
    ThemeContext ctx;

    Theme theme = ThemeFixture::light(QStringLiteral("s408-theme"))
                         .setNativeStyleSheet(QStringLiteral("QWidget { color: #112233; }"))
                         .build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    QWidget host;
    auto* card = new CardBox(&host);
    card->effects()->setGlassEnabled(true);
    showOffscreen(&host);

    QPointer<ThemeScope> scope = ThemeScope::create(&host, &ctx);
    QVERIFY(scope != nullptr);
    scope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
    QCOMPARE(host.styleSheet(), QStringLiteral("QWidget { color: #112233; }"));

    // Business code externally modifies host stylesheet, and a direct slot destroys the scope on conflict (S4-08).
    const QString businessQss = QStringLiteral("QWidget { color: #991155; }");
    host.setStyleSheet(businessQss);

    int conflictCount = 0;
    QObject::connect(scope.data(), &ThemeScope::nativeStyleSheetConflict, scope.data(),
                     [&](const QString&) {
                         ++conflictCount;
                         delete scope.data();
                     });

    scope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);

    QCOMPARE(conflictCount, 1);
    QVERIFY(scope.isNull());
    QCOMPARE(ThemeScope::find(&host), nullptr);
    QCOMPARE(host.styleSheet(), businessQss);
}

void TstStage4Theme::nestedScopeSubtreeReparentingUpdatesPinnedChild() {
    ThemeContext ctxA;
    ThemeContext ctxB;

    const QString lightQss = QStringLiteral("QPushButton { color: #222222; }");
    const QString darkQss = QStringLiteral("QPushButton { color: #eeeeee; }");
    const QString ctxBQss = QStringLiteral("QPushButton { color: #22aaee; }");

    auto lightBuilder = ThemeFixture::light(QStringLiteral("s402-move-light"))
                            .setNativeStyleSheet(lightQss);
    lightBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 6);
    Theme lightTheme = lightBuilder.build(&ctxA.effectSchemas());

    auto darkBuilder = ThemeFixture::dark(QStringLiteral("s402-move-dark"))
                           .setNativeStyleSheet(darkQss);
    darkBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 18);
    Theme darkTheme = darkBuilder.build(&ctxA.effectSchemas());

    auto ctxBBuilder = ThemeFixture::dark(QStringLiteral("s402-move-b"))
                           .setNativeStyleSheet(ctxBQss);
    ctxBBuilder.rule(QStringLiteral("CardBox")).setProperty(StylePropertyNames::cornerRadius(), 24);
    Theme ctxBTheme = ctxBBuilder.build(&ctxB.effectSchemas());
    QVERIFY(lightTheme.isValid() && darkTheme.isValid() && ctxBTheme.isValid());

    ctxA.themeManager().setTheme(lightTheme);
    ctxB.themeManager().setTheme(ctxBTheme);

    // HostA uses ctxA with Replace darkTheme; HostB uses ctxB.
    QWidget hostA;
    ThemeScope* scopeA = ThemeScope::create(&hostA, darkTheme, &ctxA);
    scopeA->apply();
    showOffscreen(&hostA);

    QWidget hostB;
    ThemeScope::create(&hostB, &ctxB);
    showOffscreen(&hostB);

    // Panel (Inherit, no explicit context) holds pinnedChild (Inherit, explicitly pinned to ctxA)
    // and isolatedChild (Replace, isolated from ancestor moves).
    auto* panel = new QWidget(&hostA);
    ThemeScope::create(panel);

    auto* pinnedChild = new QWidget(panel);
    const QString pinnedBaseline = QStringLiteral("QWidget { font-size: 13px; }");
    pinnedChild->setStyleSheet(pinnedBaseline);
    ThemeScope* pinnedScope = ThemeScope::create(pinnedChild, &ctxA);
    pinnedScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);
    auto* pinnedCard = new CardBox(pinnedChild);

    auto* isolatedChild = new QWidget(panel);
    const QString isoBaseline = QStringLiteral("QWidget { font-size: 15px; }");
    isolatedChild->setStyleSheet(isoBaseline);
    ThemeScope* isoScope = ThemeScope::create(isolatedChild, ctxBTheme, &ctxB);
    isoScope->apply();
    isoScope->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Append);
    auto* isoCard = new CardBox(isolatedChild);

    panel->show();
    pinnedChild->show();
    isolatedChild->show();
    QCoreApplication::processEvents();

    // Initial under HostA: pinnedChild inherits HostA's darkTheme; isolatedChild uses ctxBTheme.
    QCOMPARE(pinnedChild->styleSheet(), pinnedBaseline + QLatin1Char('\n') + darkQss);
    QCOMPARE(pinnedChild->styleSheet().count(pinnedBaseline), 1);
    QCOMPARE(pinnedCard->cornerRadius(), 18);
    QCOMPARE(isolatedChild->styleSheet(), isoBaseline + QLatin1Char('\n') + ctxBQss);
    QCOMPARE(isoCard->cornerRadius(), 24);

    // S4-02: moving Panel from HostA to HostB disconnects pinnedChild from HostA's Replace boundary.
    // pinnedChild must immediately fall back to ctxA's global lightTheme.
    panel->setParent(&hostB);
    panel->show();
    QCoreApplication::processEvents();

    QCOMPARE(pinnedChild->styleSheet(), pinnedBaseline + QLatin1Char('\n') + lightQss);
    QCOMPARE(pinnedChild->styleSheet().count(pinnedBaseline), 1);
    QCOMPARE(pinnedCard->cornerRadius(), 6);
    QCOMPARE(isolatedChild->styleSheet(), isoBaseline + QLatin1Char('\n') + ctxBQss);
    QCOMPARE(isoCard->cornerRadius(), 24);

    // Moving Panel back HostB -> HostA restores darkTheme without duplicating baseline.
    panel->setParent(&hostA);
    panel->show();
    QCoreApplication::processEvents();

    QCOMPARE(pinnedChild->styleSheet(), pinnedBaseline + QLatin1Char('\n') + darkQss);
    QCOMPARE(pinnedChild->styleSheet().count(pinnedBaseline), 1);
    QCOMPARE(pinnedCard->cornerRadius(), 18);
    QCOMPARE(isolatedChild->styleSheet(), isoBaseline + QLatin1Char('\n') + ctxBQss);
    QCOMPARE(isoCard->cornerRadius(), 24);
}

void TstStage4Theme::themeDrivenHostGlassUpdatesActivePopupAndSubmenu() {
    ThemeContext ctx;

    // Themes configure ComboBox glass while omitting Popup glass rules.
    auto makeHostGlassTheme = [&](const QString& id, bool enabled, qreal radius, const QColor& tint) {
        auto builder = ThemeFixture::light(id);
        auto& comboRule = builder.rule(QStringLiteral("ComboBox"));
        comboRule.setEffect(GlassStyle().setEnabled(enabled)
            .setBlurRadius(radius)
            .setTint(tint).styleData());
        return builder.build(&ctx.effectSchemas());
    };

    Theme themeA = makeHostGlassTheme(QStringLiteral("s406-host-a"), true, 8.0, QColor(10, 20, 30, 40));
    Theme themeB = makeHostGlassTheme(QStringLiteral("s406-host-b"), true, 24.0, QColor(40, 50, 60, 70));
    Theme themeOff = makeHostGlassTheme(QStringLiteral("s406-host-off"), false, 8.0, QColor(0, 0, 0, 0));

    auto popupWinsBuilder = ThemeFixture::dark(QStringLiteral("s406-popup-wins"));
    {
        auto& comboRule = popupWinsBuilder.rule(QStringLiteral("ComboBox"));
        comboRule.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(10.0)
            .setTint(QColor(15, 25, 35, 45)).styleData());
        popupWinsBuilder.rule(QStringLiteral("Popup")).setEffect(GlassStyle().setBlurRadius(30.0).styleData());
    }
    Theme themePopupWins = popupWinsBuilder.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid() && themeB.isValid() && themeOff.isValid() && themePopupWins.isValid());

    ctx.themeManager().setTheme(themeA);

    InspectableComboBox combo;
    combo.setThemeContext(&ctx);
    combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
    showOffscreen(&combo);

    QCOMPARE(combo.effects()->isGlassEnabled(), true);
    QCOMPARE(combo.effects()->glassStyle().blurRadius, 8.0);

    // S4-06: first open under themeA inherits radius=8, tint=(10,20,30,40).
    combo.showPopup();
    ComboListPopup* popup = combo.activePopup();
    QVERIFY(popup != nullptr);
    QCOMPARE(popup->effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 8.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(10, 20, 30, 40));

    // Live switch to themeB updates active popup's inherited base to radius=24, tint=(40,50,60,70).
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(popup->effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(40, 50, 60, 70));

    // Reopening under themeB yields identical values.
    combo.hidePopup();
    combo.showPopup();
    popup = combo.activePopup();
    QVERIFY(popup != nullptr);
    QCOMPARE(popup->effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(40, 50, 60, 70));

    // Enabled -> disabled transition on host theme turns off glass on active popup too.
    ctx.themeManager().setTheme(themeOff);
    QCOMPARE(combo.effects()->isGlassEnabled(), false);
    QCOMPARE(popup->effects()->isGlassEnabled(), false);

    // Disabled -> enabled transition restores glass on active popup.
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(combo.effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->isGlassEnabled(), true);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 24.0);

    // Popup explicit single-field tint lock + popup-rule blurRadius both win over host theme glass.
    popup->effects()->setGlass([](GlassStyle& g) { g.tint = QColor(255, 0, 128, 60); });
    ctx.themeManager().setTheme(themePopupWins);
    QCOMPARE(popup->effects()->glassStyle().blurRadius, 30.0);
    QCOMPARE(popup->effects()->glassStyle().tint, QColor(255, 0, 128, 60));
    combo.hidePopup();

    // Open submenu also tracks theme-driven glass changes on its parent PopupMenu.
    auto makePopupGlassTheme = [&](const QString& id, bool enabled, qreal radius) {
        auto builder = ThemeFixture::light(id);
        auto& rule = builder.rule(QStringLiteral("Popup"));
        rule.setEffect(GlassStyle().setEnabled(enabled)
            .setBlurRadius(radius).styleData());
        return builder.build(&ctx.effectSchemas());
    };
    Theme popupGlassA = makePopupGlassTheme(QStringLiteral("s406-sub-a"), true, 9.0);
    Theme popupGlassB = makePopupGlassTheme(QStringLiteral("s406-sub-b"), true, 21.0);
    Theme popupGlassOff = makePopupGlassTheme(QStringLiteral("s406-sub-off"), false, 9.0);
    QVERIFY(popupGlassA.isValid() && popupGlassB.isValid() && popupGlassOff.isValid());

    ctx.themeManager().setTheme(popupGlassA);

    PopupMenu rootMenu;
    rootMenu.setAttribute(Qt::WA_DontShowOnScreen, true);
    rootMenu.setThemeContext(&ctx);
    PopupMenuItem childItem;
    childItem.text = QStringLiteral("Leaf");
    PopupMenuItem parentItem;
    parentItem.text = QStringLiteral("Branch");
    parentItem.children = {PopupMenuNode(childItem)};
    rootMenu.setItems({parentItem});
    rootMenu.setAdaptiveHeight(180);
    showOffscreen(&rootMenu);

    rootMenu.view()->setCurrentIndex(rootMenu.model()->index(0, 0));
    QKeyEvent rightKey(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QCoreApplication::sendEvent(rootMenu.view(), &rightKey);
    PopupMenu* submenu = rootMenu.activeSubmenu();
    QVERIFY(submenu != nullptr);
    QCOMPARE(submenu->effects()->isGlassEnabled(), true);
    QCOMPARE(submenu->effects()->glassStyle().blurRadius, 9.0);

    ctx.themeManager().setTheme(popupGlassB);
    QCOMPARE(submenu->effects()->isGlassEnabled(), true);
    QCOMPARE(submenu->effects()->glassStyle().blurRadius, 21.0);

    ctx.themeManager().setTheme(popupGlassOff);
    QCOMPARE(submenu->effects()->isGlassEnabled(), false);
}

void TstStage4Theme::managerDestroyedDuringStyleSheetConflictAndTopologyCallback() {
    // 1. Destroying standalone ThemeContext inside nativeStyleSheetConflict during Inherit scope sync.
    {
        auto* ctx = new ThemeContext();
        QWidget rootA;
        ThemeScope* scopeA = ThemeScope::create(&rootA, ctx);
        scopeA->setNativeStyleSheetPolicy(NativeStyleSheetPolicy::Replace);
        auto* cardA = new CardBox(&rootA);

        QWidget survivingWindow;
        auto* survivingCard = new CardBox(&survivingWindow);
        survivingCard->setThemeContext(ctx);
        showOffscreen(&rootA);
        showOffscreen(&survivingWindow);

        const Theme t1 = ThemeFixture::light(QStringLiteral("lr01-qss-1"))
            .setNativeStyleSheet(QStringLiteral("QLabel { color: #111111; }"))
            .build(&ctx->effectSchemas());
        const Theme t2 = ThemeFixture::dark(QStringLiteral("lr01-qss-2"))
            .setNativeStyleSheet(QStringLiteral("QLabel { color: #222222; }"))
            .build(&ctx->effectSchemas());
        QVERIFY(t1.isValid() && t2.isValid());

        ctx->themeManager().setTheme(t1);
        QCOMPARE(rootA.styleSheet(), QStringLiteral("QLabel { color: #111111; }"));

        // External tamper triggers nativeStyleSheetConflict on the next setTheme().
        rootA.setStyleSheet(QStringLiteral("QLabel { color: #abcdef; }"));

        bool conflictDestroyed = false;
        QObject::connect(scopeA, &ThemeScope::nativeStyleSheetConflict, this,
                         [&](const QString&) {
                             if (!conflictDestroyed && ctx) {
                                 conflictDestroyed = true;
                                 delete ctx;
                                 ctx = nullptr;
                             }
                         },
                         Qt::DirectConnection);

        ctx->themeManager().setTheme(t2);
        QVERIFY(conflictDestroyed);
        QVERIFY(ctx == nullptr);
        QVERIFY(rootA.updatesEnabled());
        QVERIFY(survivingWindow.updatesEnabled());

        // Surviving widget can cleanly rebind to a fresh context.
        ThemeContext freshCtx;
        freshCtx.themeManager().setTheme(makeDarkTheme());
        survivingCard->setThemeContext(&freshCtx);
        QCOMPARE(survivingCard->themeContext(), &freshCtx);
        Q_UNUSED(cardA);
    }

    // 2. Destroying standalone ThemeContext inside a widget's synchronous signal during commitTargets().
    {
        auto* ctx = new ThemeContext();
        QWidget host;
        auto* scrollBar = new ScrollBar(Qt::Vertical, &host);
        auto* sibling = new CardBox(&host);
        scrollBar->setThemeContext(ctx);
        sibling->setThemeContext(ctx);
        showOffscreen(&host);

        ctx->themeManager().setTheme(makeLightTheme());

        bool destroyedInCommit = false;
        QObject::connect(scrollBar, &ScrollBar::scrollBarStyleChanged, this,
                         [&]() {
                             if (!destroyedInCommit && ctx) {
                                 destroyedInCommit = true;
                                 delete ctx;
                                 ctx = nullptr;
                             }
                         },
                         Qt::DirectConnection);

        ctx->themeManager().setTheme(makeDarkTheme());
        QVERIFY(destroyedInCommit);
        QVERIFY(ctx == nullptr);
        QVERIFY(host.updatesEnabled());
    }

    // 3. Cross-context ThemeManager::notifySubtreeTopologyChanged where group 1 destroys group 2's context.
    {
        ThemeContext ctx1;
        auto* ctx2 = new ThemeContext();

        bool destroyCtx2 = false;
        bool deletedInsideNotify = false;
        auto registerKiller = [&]() {
            return ctx1.rendererRegistry().registerShadowSurfaceRenderer(
                QStringLiteral("lr01.topo.killer"),
                [&](const QVariantMap&) {
                    if (destroyCtx2 && ctx2) {
                        destroyCtx2 = false;
                        deletedInsideNotify = true;
                        delete ctx2;
                        ctx2 = nullptr;
                    }
                    return QSharedPointer<const ShadowSurfaceRenderer>(new CustomShadowRenderer(1));
                });
        };
        QVERIFY(registerKiller());

        ThemeFixture b1 = ThemeFixture::light(QStringLiteral("lr01-topo-1"));
        b1.edit(QStringLiteral("CardBox"), [](WidgetStyleData& r) {
            r.setRenderer(RendererRef::byId(QStringLiteral("lr01.topo.killer")));
        });
        const Theme t1 = b1.build(&ctx1.effectSchemas());
        QVERIFY(t1.isValid());
        ctx1.themeManager().setTheme(t1);
        ctx2->themeManager().setTheme(makeDarkTheme());

        QWidget targetParent;
        ThemeScope::create(&targetParent, &ctx1);
        auto* container = new QWidget(&targetParent);
        auto* card1 = new CardBox(container);
        card1->setThemeContext(&ctx1);
        auto* card2 = new CardBox(container);
        card2->setThemeContext(ctx2);
        showOffscreen(&targetParent);

        // Both groups are live and visible; bump ctx1's renderer registry revision without committing yet.
        QVERIFY(registerKiller());
        QVERIFY(ctx2 != nullptr);
        QVERIFY(!deletedInsideNotify);

        destroyCtx2 = true;
        ThemeManager::notifySubtreeTopologyChanged(container);

        QVERIFY(deletedInsideNotify);
        QVERIFY(ctx2 == nullptr);
        QVERIFY(targetParent.updatesEnabled());
        QCOMPARE(card2->themeContext(), &ctx1);
    }
}

void TstStage4Theme::popupAndComboBoxOuterSyncDestructionSafety() {
    ThemeContext ctx;
    QPointer<QWidget> doomedWidget;
    bool destroyOnPopupSync = false;

    QVERIFY(ctx.rendererRegistry().registerShadowSurfaceRenderer(
        QStringLiteral("lr03.popup.killer"),
        [&](const QVariantMap&) {
            if (destroyOnPopupSync && doomedWidget) {
                destroyOnPopupSync = false;
                delete doomedWidget.data();
            }
            return QSharedPointer<const ShadowSurfaceRenderer>(new CustomShadowRenderer(9));
        }));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr03-popup-theme"));
    builder.edit(QStringLiteral("Popup"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.popup.killer")));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    // 1. BasePopupDlg::setVisible(true) exits cleanly when ensureThemeCurrent(true) destroys self.
    {
        auto* menu = new InspectablePopupMenu();
        menu->setAttribute(Qt::WA_DontShowOnScreen, true);
        menu->setThemeContext(&ctx);
        doomedWidget = menu;
        destroyOnPopupSync = true;
        menu->show();
        QVERIFY(doomedWidget.isNull());
    }

    // 2. ComboBox::showPopup() exits cleanly when popup sync destroys host ComboBox.
    {
        auto* combo = new InspectableComboBox();
        combo->setThemeContext(&ctx);
        combo->addItems({QStringLiteral("One"), QStringLiteral("Two")});
        showOffscreen(combo);
        doomedWidget = combo;
        destroyOnPopupSync = true;
        combo->showPopup();
        QVERIFY(doomedWidget.isNull());
    }
}

void TstStage4Theme::multilineAndIconInputMeasureSafety() {
    // LR-03: Multiline inputs (TextEdit, PlainTextEdit, TextBrowser) and IconLineEdit return invalid
    // size cleanly when their pending InputRenderer factory deletes them during sizeHint/minimumSizeHint.
    ThemeContext ctx;
    QPointer<QWidget> doomed;
    bool destroyNext = false;
    bool failNext = false;

    QVERIFY(ctx.rendererRegistry().registerInputRenderer(
        QStringLiteral("lr03.input.guard"),
        [&](const QVariantMap&) -> QSharedPointer<const InputRenderer> {
            if (destroyNext && doomed) {
                destroyNext = false;
                delete doomed.data();
                return QSharedPointer<const InputRenderer>(new CustomInputRenderer(1));
            }
            if (failNext)
                return {};
            return QSharedPointer<const InputRenderer>(new CustomInputRenderer(2));
        }));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr03-inputs"));
    builder.edit(QStringLiteral("Input"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.input.guard")));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    auto verifyDestroyOnMeasure = [&](auto makeWidget, bool minimum) {
        auto* widget = makeWidget();
        widget->setThemeContext(&ctx);
        doomed = widget;
        destroyNext = true;
        const QSize hint = minimum ? widget->minimumSizeHint() : widget->sizeHint();
        QVERIFY(doomed.isNull());
        QVERIFY(!hint.isValid());
    };

    verifyDestroyOnMeasure([] { return new TextEdit(); }, false);
    verifyDestroyOnMeasure([] { return new TextEdit(); }, true);
    verifyDestroyOnMeasure([] { return new PlainTextEdit(); }, false);
    verifyDestroyOnMeasure([] { return new PlainTextEdit(); }, true);
    verifyDestroyOnMeasure([] { return new TextBrowser(); }, false);
    verifyDestroyOnMeasure([] { return new TextBrowser(); }, true);
    verifyDestroyOnMeasure([] { return new IconLineEdit(); }, false);
    verifyDestroyOnMeasure([] { return new IconLineEdit(); }, true);

    // Ordinary factory failure still falls back to valid geometry.
    failNext = true;
    IconLineEdit survivingIcon;
    survivingIcon.setThemeContext(&ctx);
    survivingIcon.setText(QStringLiteral("Query"));
    QVERIFY(survivingIcon.sizeHint().isValid());
    QVERIFY(survivingIcon.minimumSizeHint().isValid());

    TextEdit survivingEdit;
    survivingEdit.setThemeContext(&ctx);
    QVERIFY(survivingEdit.sizeHint().isValid());
    QVERIFY(survivingEdit.minimumSizeHint().isValid());
}

void TstStage4Theme::searchLineEditPopupAboutToShowSafety() {
    // LR-09: SearchLineEdit::setSuggestions() safely handles popup deletion, popup replacement,
    // host deletion, and normal display inside popupAboutToShow().
    auto focusOffscreen = [](QWidget& window, QWidget* target) {
        showOffscreen(&window);
        window.activateWindow();
        target->setFocus(Qt::OtherFocusReason);
        QCoreApplication::processEvents();
    };
    {
        QWidget host;
        auto* search = new SearchLineEdit(&host);
        focusOffscreen(host, search);
        if (!search->hasFocus())
            QSKIP("Offscreen window could not obtain active focus on this desktop session");

        // 2a. Slot deletes only the popup while SearchLineEdit survives (both QPointers become null).
        bool deletePopupTriggered = false;
        QMetaObject::Connection conn = QObject::connect(
            search, &SearchLineEdit::popupAboutToShow, this,
            [&](PopupMenu* popup) {
                deletePopupTriggered = true;
                delete popup;
            },
            Qt::DirectConnection);
        search->setSuggestions({QStringLiteral("alpha"), QStringLiteral("beta")});
        QObject::disconnect(conn);
        QVERIFY(deletePopupTriggered);
        QVERIFY(!search->suggestionsVisible());

        // 2b. Slot deletes the original popup and reentrantly replaces it with a new popup.
        bool replaceTriggered = false;
        PopupMenu* replacedPopup = nullptr;
        conn = QObject::connect(
            search, &SearchLineEdit::popupAboutToShow, this,
            [&](PopupMenu* popup) {
                if (popup)
                    popup->setAttribute(Qt::WA_DontShowOnScreen, true);
                if (!replaceTriggered) {
                    replaceTriggered = true;
                    delete popup;
                    search->setSuggestions({QStringLiteral("replacement")});
                } else {
                    replacedPopup = popup;
                }
            },
            Qt::DirectConnection);
        search->setSuggestions({QStringLiteral("gamma")});
        QObject::disconnect(conn);
        QVERIFY(replaceTriggered);
        QVERIFY(replacedPopup != nullptr);
        QVERIFY(search->suggestionsVisible());
        search->clearSuggestions();

        // 2c. Normal display succeeds when slot leaves popup untouched.
        int shownCount = 0;
        conn = QObject::connect(
            search, &SearchLineEdit::popupAboutToShow, this,
            [&](PopupMenu* popup) {
                if (popup)
                    popup->setAttribute(Qt::WA_DontShowOnScreen, true);
                ++shownCount;
            },
            Qt::DirectConnection);
        search->setSuggestions({QStringLiteral("delta"), QStringLiteral("epsilon")});
        QObject::disconnect(conn);
        QCOMPARE(shownCount, 1);
        QVERIFY(search->suggestionsVisible());
        search->clearSuggestions();
    }

    // 2d. Slot deletes the SearchLineEdit itself during popupAboutToShow().
    {
        QWidget host;
        auto* doomedSearch = new SearchLineEdit(&host);
        QPointer<SearchLineEdit> searchGuard(doomedSearch);
        focusOffscreen(host, doomedSearch);
        if (!doomedSearch->hasFocus())
            QSKIP("Offscreen window could not obtain active focus on this desktop session");

        QObject::connect(doomedSearch, &SearchLineEdit::popupAboutToShow, this,
                         [&](PopupMenu*) {
                             if (searchGuard)
                                 delete searchGuard.data();
                         },
                         Qt::DirectConnection);
        doomedSearch->setSuggestions({QStringLiteral("zeta")});
        QVERIFY(searchGuard.isNull());
    }
}

void TstStage4Theme::popupStyleAndComboBoxForwardingDestructionSafety() {
    // LR-11: PopupMenu::setPopupStyle()/setListStyle() and ComboBox::setPopupListStyle() safely
    // handle popup destruction, host destruction, reentrant popup replacement, and normal updates.
    ThemeContext ctx;
    int factoryCalls = 0;
    std::function<void()> onFactoryCall;

    auto registerFactory = [&]() {
        return ctx.rendererRegistry().registerShadowSurfaceRenderer(
            QStringLiteral("lr11.popup.guard"),
            [&](const QVariantMap&) {
                ++factoryCalls;
                if (onFactoryCall)
                    onFactoryCall();
                return QSharedPointer<const ShadowSurfaceRenderer>(new CustomShadowRenderer(11));
            });
    };
    QVERIFY(registerFactory());

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr11-popup-theme"));
    builder.edit(QStringLiteral("Popup"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr11.popup.guard")));
        r.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(8.0).styleData());
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    // 1a. Direct PopupMenu::setPopupStyle() when factory deletes popup.
    {
        auto* menu = new InspectablePopupMenu();
        menu->setAttribute(Qt::WA_DontShowOnScreen, true);
        menu->setThemeContext(&ctx);
        menu->setItems({PopupMenuItem{QStringLiteral("Item A")}, PopupMenuItem{QStringLiteral("Item B")}});
        menu->show();
        QCoreApplication::processEvents();
        const int beforeCalls = factoryCalls;
        QVERIFY(beforeCalls >= 1);

        QPointer<InspectablePopupMenu> menuGuard(menu);
        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (menuGuard)
                delete menuGuard.data();
        };

        auto* nextStyle = new DefaultPopupMenuStyle();
        nextStyle->popupCornerRadius = 14;
        menu->setPopupStyle(nextStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(menuGuard.isNull());
    }

    // 1b. Direct PopupMenu::setListStyle() when factory deletes popup.
    {
        auto* menu = new InspectablePopupMenu();
        menu->setAttribute(Qt::WA_DontShowOnScreen, true);
        menu->setThemeContext(&ctx);
        menu->setItems({PopupMenuItem{QStringLiteral("Item A")}, PopupMenuItem{QStringLiteral("Item B")}});
        menu->show();
        QCoreApplication::processEvents();
        const int beforeCalls = factoryCalls;

        QPointer<InspectablePopupMenu> menuGuard(menu);
        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (menuGuard)
                delete menuGuard.data();
        };

        auto* nextListStyle = new DefaultPopupMenuListStyle();
        nextListStyle->itemText = QColor(QStringLiteral("#0f172a"));
        menu->setListStyle(nextListStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(menuGuard.isNull());
    }

    // 1c. Direct PopupMenu normal update preserves style application and deferred glass refresh.
    {
        InspectablePopupMenu menu;
        menu.setAttribute(Qt::WA_DontShowOnScreen, true);
        menu.setThemeContext(&ctx);
        menu.setItems({PopupMenuItem{QStringLiteral("Item A")}, PopupMenuItem{QStringLiteral("Item B")}});
        menu.show();
        QCoreApplication::processEvents();
        const int beforeCalls = factoryCalls;
        QVERIFY(menu.effects()->isGlassEnabled());

        auto* nextPopupStyle = new DefaultPopupMenuStyle();
        nextPopupStyle->popupCornerRadius = 15;
        menu.setPopupStyle(nextPopupStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QCOMPARE(menu.shadowCornerRadius(), 15);

        auto* nextListStyle = new DefaultPopupMenuListStyle();
        nextListStyle->itemText = QColor(QStringLiteral("#1d4ed8"));
        menu.setListStyle(nextListStyle);
        QCoreApplication::processEvents();
        QCOMPARE(factoryCalls, beforeCalls + 2);
        const auto* appliedList = dynamic_cast<const DefaultPopupMenuListStyle*>(menu.listStyle());
        QVERIFY(appliedList != nullptr);
        QCOMPARE(appliedList->itemText, QColor(QStringLiteral("#1d4ed8")));
        QVERIFY(menu.effects()->isGlassEnabled());
    }

    // 2a. ComboBox::setPopupListStyle() when factory deletes only the active popup.
    {
        InspectableComboBox combo;
        combo.setThemeContext(&ctx);
        combo.setItemIconHint(true);
        combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
        showOffscreen(&combo);
        combo.showPopup();
        QPointer<ComboListPopup> popupGuard(combo.activePopup());
        QVERIFY(popupGuard != nullptr);
        const int beforeCalls = factoryCalls;

        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (popupGuard)
                delete popupGuard.data();
        };

        DefaultPopupMenuListStyle listStyle;
        listStyle.itemText = QColor(QStringLiteral("#334155"));
        combo.setPopupListStyle(listStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(popupGuard.isNull());
        QVERIFY(combo.activePopup() == nullptr);
    }

    // 2b. ComboBox::setPopupListStyle() when factory deletes host ComboBox.
    {
        auto* combo = new InspectableComboBox();
        combo->setThemeContext(&ctx);
        combo->setItemIconHint(true);
        combo->addItems({QStringLiteral("One"), QStringLiteral("Two")});
        showOffscreen(combo);
        combo->showPopup();
        QPointer<InspectableComboBox> comboGuard(combo);
        QPointer<ComboListPopup> popupGuard(combo->activePopup());
        QVERIFY(popupGuard != nullptr);
        const int beforeCalls = factoryCalls;

        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (comboGuard)
                delete comboGuard.data();
        };

        DefaultPopupMenuListStyle listStyle;
        listStyle.itemText = QColor(QStringLiteral("#334155"));
        combo->setPopupListStyle(listStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(comboGuard.isNull());
        QVERIFY(popupGuard.isNull());
    }

    // 2c. ComboBox::setPopupListStyle() reentrant popup replacement must NOT touch the replaced popup.
    {
        InspectableComboBox combo;
        combo.setThemeContext(&ctx);
        combo.setItemIconHint(true);
        combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
        showOffscreen(&combo);
        combo.showPopup();
        QPointer<ComboListPopup> originalPopup(combo.activePopup());
        QPointer<ComboListPopup> replacedPopup;
        QVERIFY(originalPopup != nullptr);
        const int beforeCalls = factoryCalls;

        onFactoryCall = [&]() {
            onFactoryCall = {};
            combo.hidePopup();
            combo.showPopup();
            replacedPopup = combo.activePopup();
            if (replacedPopup)
                replacedPopup->setIconHint(false);
        };

        DefaultPopupMenuListStyle listStyle;
        listStyle.itemText = QColor(QStringLiteral("#334155"));
        combo.setPopupListStyle(listStyle);
        QVERIFY(factoryCalls >= beforeCalls + 1);
        QVERIFY(replacedPopup != nullptr);
        QVERIFY(replacedPopup != originalPopup);
        QCOMPARE(combo.activePopup(), replacedPopup.data());
        // Original request must not overwrite replacedPopup's iconHint back to true.
        QCOMPARE(replacedPopup->iconHint(), false);
        combo.hidePopup();
    }

    // 2d. ComboBox::setPopupListStyle() normal update preserves iconHint and applies list style.
    {
        InspectableComboBox combo;
        combo.setThemeContext(&ctx);
        combo.setItemIconHint(true);
        combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
        showOffscreen(&combo);
        combo.showPopup();
        QPointer<ComboListPopup> popup(combo.activePopup());
        QVERIFY(popup != nullptr);
        const int beforeCalls = factoryCalls;

        DefaultPopupMenuListStyle listStyle;
        listStyle.itemText = QColor(QStringLiteral("#047857"));
        listStyle.iconHint = false;
        combo.setPopupListStyle(listStyle);
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(popup != nullptr);
        QCOMPARE(popup->iconHint(), true);
        const auto* appliedList = dynamic_cast<const DefaultPopupMenuListStyle*>(popup->listStyle());
        QVERIFY(appliedList != nullptr);
        QCOMPARE(appliedList->itemText, QColor(QStringLiteral("#047857")));
        combo.hidePopup();
    }
}

void TstStage4Theme::searchLineEditPopupStyleForwardingDestructionSafety() {
    // LR-11: SearchLineEdit::setPopupStyle(), setPopupListStyle(), setMaximumVisibleItems(), and
    // setPopupWidth() safely handle popup deletion, host deletion, replacement, and normal updates.
    ThemeContext ctx;
    int factoryCalls = 0;
    std::function<void()> onFactoryCall;

    auto registerFactory = [&]() {
        return ctx.rendererRegistry().registerShadowSurfaceRenderer(
            QStringLiteral("lr11.search.guard"),
            [&](const QVariantMap&) {
                ++factoryCalls;
                if (onFactoryCall)
                    onFactoryCall();
                return QSharedPointer<const ShadowSurfaceRenderer>(new CustomShadowRenderer(12));
            });
    };
    QVERIFY(registerFactory());

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr11-search-theme"));
    builder.edit(QStringLiteral("Popup"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr11.search.guard")));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    auto focusOffscreen = [](QWidget& window, QWidget* target) {
        showOffscreen(&window);
        window.activateWindow();
        target->setFocus(Qt::OtherFocusReason);
        QCoreApplication::processEvents();
    };

    auto openSearchPopup = [&](SearchLineEdit* search) -> QPointer<PopupMenu> {
        QPointer<PopupMenu> captured;
        QMetaObject::Connection conn = QObject::connect(
            search, &SearchLineEdit::popupAboutToShow, this,
            [&](PopupMenu* popup) {
                if (popup)
                    popup->setAttribute(Qt::WA_DontShowOnScreen, true);
                captured = popup;
            },
            Qt::DirectConnection);
        search->setSuggestions({QStringLiteral("alpha"), QStringLiteral("beta"),
                                QStringLiteral("gamma"), QStringLiteral("delta")});
        QObject::disconnect(conn);
        QCoreApplication::processEvents();
        return captured;
    };

    // Probe focus availability once.
    {
        QWidget probeHost;
        auto* probe = new SearchLineEdit(&probeHost);
        focusOffscreen(probeHost, probe);
        if (!probe->hasFocus())
            QSKIP("Offscreen window could not obtain active focus on this desktop session");
    }

    // 1. setPopupStyle() & setPopupListStyle(): popup deletion and host deletion.
    for (int mode = 0; mode < 4; ++mode) {
        QWidget host;
        auto* search = new SearchLineEdit(&host);
        search->setThemeContext(&ctx);
        focusOffscreen(host, search);
        QVERIFY(search->hasFocus());
        QPointer<SearchLineEdit> searchGuard(search);
        QPointer<PopupMenu> popupGuard = openSearchPopup(search);
        QVERIFY(popupGuard != nullptr);
        QVERIFY(search->suggestionsVisible());
        const int beforeCalls = factoryCalls;

        const bool deleteHost = (mode == 1 || mode == 3);
        const bool isListStyle = (mode >= 2);
        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (deleteHost) {
                if (searchGuard)
                    delete searchGuard.data();
            } else if (popupGuard) {
                delete popupGuard.data();
            }
        };

        if (isListStyle) {
            DefaultPopupMenuListStyle st;
            st.itemText = QColor(QStringLiteral("#7c3aed"));
            search->setPopupListStyle(st);
        } else {
            DefaultPopupMenuStyle st;
            st.popupCornerRadius = 14;
            search->setPopupStyle(st);
        }
        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(popupGuard.isNull());
        QCOMPARE(searchGuard.isNull(), deleteHost);
    }

    // 2. setMaximumVisibleItems() & setPopupWidth(): dirty registry triggers factory during setAdaptiveHeight().
    for (int mode = 0; mode < 4; ++mode) {
        QWidget host;
        auto* search = new SearchLineEdit(&host);
        search->setThemeContext(&ctx);
        focusOffscreen(host, search);
        QVERIFY(search->hasFocus());
        QPointer<SearchLineEdit> searchGuard(search);
        QPointer<PopupMenu> popupGuard = openSearchPopup(search);
        QVERIFY(popupGuard != nullptr);

        // Bump renderer registry revision so setAdaptiveHeight()'s ensureThemeCurrent(true) runs factory.
        QVERIFY(registerFactory());
        const int beforeCalls = factoryCalls;

        const bool deleteHost = (mode == 1 || mode == 3);
        const bool isWidth = (mode >= 2);
        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (deleteHost) {
                if (searchGuard)
                    delete searchGuard.data();
            } else if (popupGuard) {
                delete popupGuard.data();
            }
        };

        if (isWidth)
            search->setPopupWidth(260);
        else
            search->setMaximumVisibleItems(2);

        QCOMPARE(factoryCalls, beforeCalls + 1);
        QVERIFY(popupGuard.isNull());
        QCOMPARE(searchGuard.isNull(), deleteHost);
    }

    // 3. Reentrant replacement during setPopupStyle() and setPopupWidth() must NOT reposition/resize replacement.
    {
        QWidget host;
        auto* search = new SearchLineEdit(&host);
        search->setThemeContext(&ctx);
        focusOffscreen(host, search);
        QVERIFY(search->hasFocus());
        QPointer<PopupMenu> originalPopup = openSearchPopup(search);
        QVERIFY(originalPopup != nullptr);

        QPointer<PopupMenu> replacedPopup;
        const QPoint sentinelPos(13, 17);
        const int beforeCalls = factoryCalls;
        onFactoryCall = [&]() {
            onFactoryCall = {};
            if (originalPopup)
                delete originalPopup.data();
            replacedPopup = openSearchPopup(search);
            if (replacedPopup)
                replacedPopup->move(sentinelPos);
        };

        DefaultPopupMenuStyle st;
        st.popupCornerRadius = 16;
        search->setPopupStyle(st);
        QVERIFY(factoryCalls >= beforeCalls + 1);
        QVERIFY(replacedPopup != nullptr);
        QVERIFY(replacedPopup != originalPopup);
        QCOMPARE(replacedPopup->pos(), sentinelPos);

        // Normal updates keep resizing and positioning intact.
        const int widthBefore = replacedPopup->width();
        search->setPopupWidth(320);
        QVERIFY(replacedPopup->width() >= 320);
        QVERIFY(replacedPopup->width() != widthBefore);
        search->setMaximumVisibleItems(2);
        QVERIFY(search->suggestionsVisible());
        search->clearSuggestions();
    }
}

QTEST_MAIN(TstStage4Theme)
#include "tststage4theme.moc"
