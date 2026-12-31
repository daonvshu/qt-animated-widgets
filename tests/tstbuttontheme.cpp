#include "animatedwidgets/buttons/borderedbutton.h"
#include "animatedwidgets/buttons/borderediconbutton.h"
#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/buttons/fillediconbutton.h"
#include "animatedwidgets/buttons/hoverbutton.h"
#include "animatedwidgets/buttons/hovericonbutton.h"
#include "animatedwidgets/buttons/outlinebutton.h"
#include "animatedwidgets/buttons/outlineiconbutton.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/theme.h"
#include "themefixtures.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/theme/themescope.h"

#include <QColor>
#include <QMarginsF>
#include <QPointer>
#include <QThread>
#include <QWidget>
#include <QtTest>

using namespace animatedwidgets;
using namespace animatedwidgets::testsupport;

namespace {

class PaddedTestButtonRenderer final : public ButtonRenderer {
public:
    explicit PaddedTestButtonRenderer(qreal extraPadding)
        : m_extraPadding(extraPadding)
    {
    }

    QMarginsF contentInsets(const ButtonLayoutOption& option) const override {
        return ButtonRenderer::contentInsets(option)
            + QMarginsF(m_extraPadding, m_extraPadding, m_extraPadding, m_extraPadding);
    }

private:
    qreal m_extraPadding = 0.0;
};

class HostWindowHelper final {
public:
    static void showOffscreen(QWidget& widget) {
        widget.setAttribute(Qt::WA_DontShowOnScreen, true);
        widget.show();
    }
};

class WorkerRunner final : public QThread {
public:
    explicit WorkerRunner(std::function<void()> fn)
        : m_fn(std::move(fn))
    {
    }

protected:
    void run() override {
        if (m_fn)
            m_fn();
    }

private:
    std::function<void()> m_fn;
};

} // namespace

class TstButtonTheme : public QObject {
    Q_OBJECT

private slots:
    void unthemedButtonsKeepConstructorDefaults();
    void globalThemeSwitchBrandCloneAndIndependentIconVariants();
    void sameValueLockingAndImmediateUnlock();
    void rolesNestedScopesReparentingAndReplaceIsolation();
    void contextDestroyedBeforeWidgetsAndScopes();
    void destructionDuringCustomizerRendererFactoryAndScopeSignal();
    void reentrantSizeHintInFactoryAndMidResolveRoleMutation();
    void crossContextScopeTruncationAndSubtreeReparenting();
    void sameNameRendererRebindAcrossContextsAndFactoryReplacement();
    void precheckFailurePreservesUnsyncedBusinessSetterAndRendererInstance();
    void backgroundThreadWriteCallsRejectedBeforeWidgetAccess();
    void replaceBoundaryIsolatesInvalidationAndCustomizerCalls();
    void sameSnapshotConvergenceHiddenDeferralAndPreMeasure();
    void reentrancyUpdatesEnabledPreservationAndDestructionSafety();
    void dualThemeContextStrictIsolation();
    void outerSyncDestructionGuardsSizeHintEffectAndGlass();
    void reentrantRoleRevertDuringApplyTriggersFullSync();
    void retryFailedBindingsBoundedRecursionOnCommitCompleted();
};

void TstButtonTheme::unthemedButtonsKeepConstructorDefaults() {
    ThemeContext ctx;

    QWidget host;
    auto* bordered = new BorderedButton(&host);
    auto* filled = new FilledButton(&host);
    bordered->setThemeContext(&ctx);
    filled->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(host);

    QCOMPARE(bordered->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#ffffff")));
    QCOMPARE(bordered->borderNormal(), QColor(QStringLiteral("#c8ccd4")));
    QCOMPARE(bordered->cornerRadius(), 6);
    QCOMPARE(filled->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#3478f6")));
    QCOMPARE(filled->contentNormal(), QColor(QStringLiteral("#ffffff")));

    bordered->setCornerRadius(10);
    QCOMPARE(bordered->cornerRadius(), 10);
}

void TstButtonTheme::globalThemeSwitchBrandCloneAndIndependentIconVariants() {
    ThemeContext ctx;

    QWidget host;
    auto* bordered = new BorderedButton(&host);
    auto* borderedIcon = new BorderedIconButton(&host);
    auto* filled = new FilledButton(&host);
    auto* filledIcon = new FilledIconButton(&host);
    auto* outline = new OutlineButton(&host);
    auto* outlineIcon = new OutlineIconButton(&host);
    auto* hover = new HoverButton(&host);
    auto* hoverIcon = new HoverIconButton(&host);

    for (AnimatedButtonBase* btn : std::initializer_list<AnimatedButtonBase*>{
             bordered, borderedIcon, filled, filledIcon, outline, outlineIcon, hover, hoverIcon}) {
        btn->setThemeContext(&ctx);
    }
    HostWindowHelper::showOffscreen(host);

    Theme light = makeLightTheme();
    Theme dark = makeDarkTheme();
    light.hover().setBackgroundColor(QColor(0xe2e8f0));
    dark.hover().setBackgroundColor(QColor(0x334155));
    QVERIFY(light.isValid() && dark.isValid());

    const ThemeCommitReport lightReport = ctx.themeManager().setTheme(light);
    QVERIFY(!lightReport.partialFailure);
    QCOMPARE(lightReport.syncedCount, 8);
    QCOMPARE(bordered->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>().solidColor());
    QCOMPARE(borderedIcon->borderNormal(), light.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>());
    QCOMPARE(filled->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(filledIcon->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(outline->borderNormal(), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(outlineIcon->contentNormal(), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(hover->backgroundColor(ButtonState::Hover), light.snapshot()->globalStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor()).value<SurfaceFill>().solidColor());
    QCOMPARE(hoverIcon->contentNormal(), light.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    const ThemeCommitReport darkReport = ctx.themeManager().setTheme(dark);
    QVERIFY(!darkReport.partialFailure);
    QCOMPARE(darkReport.syncedCount, 8);
    QCOMPARE(bordered->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>().solidColor());
    QCOMPARE(borderedIcon->borderNormal(), dark.snapshot()->globalProperty(StylePropertyNames::borderColor()).value<QColor>());
    QCOMPARE(filled->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(filledIcon->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(outline->borderNormal(), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(outlineIcon->contentNormal(), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(hover->backgroundColor(ButtonState::Hover), dark.snapshot()->globalStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor()).value<SurfaceFill>().solidColor());
    QCOMPARE(hoverIcon->contentNormal(), dark.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    // Clone and differentiate text vs icon variants independently.
    ThemeFixture brandBuilder = ThemeFixture::from(light, QStringLiteral("brand"));
    brandBuilder.theme.setAccentColor(QColor(QStringLiteral("#9333ea")));
    brandBuilder.theme.setCornerRadius(14);
    brandBuilder.edit(QStringLiteral("FilledIconButton"), [](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::cornerRadius(), 4);
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#0ea5e9")))));
    });
    const Theme brand = brandBuilder.build();
    QVERIFY(brand.isValid());

    ctx.themeManager().setTheme(brand);
    QCOMPARE(filled->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#9333ea")));
    QCOMPARE(filled->cornerRadius(), 14);
    QCOMPARE(filledIcon->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#0ea5e9")));
    QCOMPARE(filledIcon->cornerRadius(), 4);
    QCOMPARE(outline->borderNormal(), QColor(QStringLiteral("#9333ea")));
    QCOMPARE(bordered->cornerRadius(), 14);

    // Switch back to original light snapshot: verifies A -> B -> A restores exact light values.
    ctx.themeManager().setTheme(light);
    QCOMPARE(filled->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(filledIcon->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(filledIcon->cornerRadius(), light.snapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt());
}

void TstButtonTheme::sameValueLockingAndImmediateUnlock() {
    ThemeContext ctx;

    Theme themeA = ThemeFixture::light(QStringLiteral("a"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 8);
            r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f8fafc")))));
        })
        .build();
    Theme themeB = ThemeFixture::dark(QStringLiteral("b"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 18);
            r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#1e293b")))));
        })
        .build();
    QVERIFY(themeA.isValid() && themeB.isValid());

    QWidget host;
    auto* btn = new BorderedButton(&host);
    btn->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(host);

    ctx.themeManager().setTheme(themeA);
    QCOMPARE(btn->cornerRadius(), 8);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#f8fafc")));

    btn->setCornerRadius(8);
    btn->setBackgroundNormal(QColor(QStringLiteral("#f8fafc")));

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(btn->cornerRadius(), 8);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#f8fafc")));

    btn->clearCornerRadiusOverride();
    QCOMPARE(btn->cornerRadius(), 18);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#f8fafc")));

    btn->clearBackgroundOverride(ButtonState::Normal);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#1e293b")));

    btn->setBackgroundNormal(QColor(QStringLiteral("#ef4444")));
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#ef4444")));
    btn->resetThemeOverrides();
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#1e293b")));
}

void TstButtonTheme::rolesNestedScopesReparentingAndReplaceIsolation() {
    ThemeContext ctx;
    const Theme light = makeLightTheme();
    Theme dark = makeDarkTheme();
    dark.add(FilledButtonStyle(QStringLiteral("danger")).setBackgroundColor(QColor(0xf87171)));
    ctx.themeManager().setTheme(dark);

    QWidget root;
    auto* pageA = new QWidget(&root);
    auto* subPage = new QWidget(pageA);
    auto* pageB = new QWidget(&root);
    auto* previewPanel = new QWidget(pageA);

    ThemeScope* scopeA = ThemeScope::create(pageA, &ctx);
    ThemeScope* subScope = ThemeScope::create(subPage);
    ThemeScope* scopeB = ThemeScope::create(pageB, &ctx);
    ThemeScope* previewScope = ThemeScope::create(previewPanel, light);
    QVERIFY(scopeA && subScope && scopeB && previewScope);

    scopeA->add(ButtonStyle().setCornerRadius(10).setAnimationDuration(420));
    scopeA->apply();
    subScope->add(FilledButtonStyle().setCornerRadius(16));
    subScope->apply();
    scopeB->add(ButtonStyle().setCornerRadius(2));
    scopeB->apply();

    previewScope->add(ButtonStyle().setCornerRadius(22));
    previewScope->apply();

    auto* btn = new FilledButton(subPage);
    auto* previewBtn = new FilledButton(previewPanel);
    HostWindowHelper::showOffscreen(root);

    QCOMPARE(btn->cornerRadius(), 16);
    QCOMPARE(btn->animationDuration(), 420);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());

    btn->setStyleRole(QStringLiteral("danger"));
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::errorColor()).value<QColor>());
    btn->setStyleRole(QString());
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());

    QCOMPARE(previewBtn->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(previewBtn->cornerRadius(), 22);
    QCOMPARE(previewBtn->animationDuration(), light.snapshot()->globalProperty(StylePropertyNames::animationDuration()).toInt());

    btn->setParent(pageB);
    btn->show();
    QCOMPARE(btn->cornerRadius(), 2);
    QCOMPARE(btn->animationDuration(), dark.snapshot()->globalProperty(StylePropertyNames::animationDuration()).toInt());

    ThemeScope::remove(pageB);
    QCOMPARE(btn->cornerRadius(), dark.snapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt());
}

void TstButtonTheme::contextDestroyedBeforeWidgetsAndScopes() {
    // S2-01: Stack-allocated ThemeContext destroyed before widget and scope must not dangle.
    QWidget container;
    auto* scopedChild = new FilledButton(&container);
    FilledButton standalone;
    standalone.setText(QStringLiteral("Safe"));
    scopedChild->setText(QStringLiteral("Scoped"));

    ThemeScope* scope = nullptr;
    {
        ThemeContext preview;
        preview.themeManager().setTheme(makeDarkTheme());
        standalone.setThemeContext(&preview);
        scope = ThemeScope::create(&container, &preview);
        QVERIFY(scope != nullptr);
        scope->add(ButtonStyle().setCornerRadius(19));
        scope->apply();
        HostWindowHelper::showOffscreen(container);
        HostWindowHelper::showOffscreen(standalone);
        QCOMPARE(standalone.backgroundColor(ButtonState::Normal), makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
        QCOMPARE(scopedChild->cornerRadius(), 19);
    }

    // After preview is destroyed, querying context, measuring sizeHint(), and re-injecting a new context are safe.
    QCOMPARE(standalone.themeContext(), &ThemeContext::defaultContext());
    QCOMPARE(scope->context(), &ThemeContext::defaultContext());
    QVERIFY(!scope->hasExplicitContext());
    QVERIFY(standalone.sizeHint().isValid());
    QVERIFY(scopedChild->sizeHint().isValid());

    ThemeContext fresh;
    Theme freshTheme = ThemeFixture::light(QStringLiteral("fresh"))
        .edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 11);
        })
        .build();
    fresh.themeManager().setTheme(freshTheme);

    standalone.setThemeContext(&fresh);
    QCOMPARE(standalone.cornerRadius(), 11);
}

void TstButtonTheme::destructionDuringCustomizerRendererFactoryAndScopeSignal() {
    // S2-02: Synchronous deletion of button/scope inside customizer, renderer factory, and scope changed() signal.
    ThemeContext ctx;
    const Theme light = makeLightTheme();
    const Theme dark = makeDarkTheme();

    // Case 1: Renderer factory synchronously deletes the current button.
    {
        ThemeContext factoryCtx;
        QWidget host;
        QPointer<BorderedButton> doomed = new BorderedButton(&host);
        auto* survivor = new BorderedButton(&host);
        doomed->setThemeContext(&factoryCtx);
        survivor->setThemeContext(&factoryCtx);
        doomed->setStyleRole(QStringLiteral("kill"));
        HostWindowHelper::showOffscreen(host);

        factoryCtx.rendererRegistry().registerButtonRenderer(
            QStringLiteral("killer"),
            [&](const QVariantMap&) -> RendererRegistry::ButtonRendererPtr {
                if (doomed)
                    delete doomed.data();
                return QSharedPointer<PaddedTestButtonRenderer>::create(4.0);
            });

        Theme killerTheme = ThemeFixture::dark()
            .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
                r.setProperty(StylePropertyNames::cornerRadius(), 13);
            })
            .editRole(QStringLiteral("BorderedButton"), QStringLiteral("kill"), [](WidgetStyleData& r) {
                r.setRenderer(RendererRef::byId(QStringLiteral("killer")));
            })
            .build();
        QVERIFY(killerTheme.isValid());

        const ThemeCommitReport report = factoryCtx.themeManager().setTheme(killerTheme);
        QVERIFY(doomed.isNull());
        QVERIFY(!report.partialFailure);
        QCOMPARE(report.syncedCount, 1);
        QCOMPARE(survivor->cornerRadius(), 13);
    }

    // Case 2: Slot directly connected to ThemeScope::changed() deletes the ThemeScope itself.
    {
        ThemeContext scopeCtx;
        scopeCtx.themeManager().setTheme(light);
        QWidget host;
        QPointer<ThemeScope> scope = ThemeScope::create(&host, &scopeCtx);
        auto* btn = new FilledButton(&host);
        HostWindowHelper::showOffscreen(host);

        QObject::connect(scope.data(), &ThemeScope::changed, this, [&] {
            if (scope)
                ThemeScope::remove(&host);
        });

        scope->add(ButtonStyle().setCornerRadius(21));
        const ThemeCommitReport report = scope->apply();
        QVERIFY(report.ok);
        QVERIFY(scope.isNull());
        QCOMPARE(btn->cornerRadius(), light.snapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt());
    }
    Q_UNUSED(ctx);
    Q_UNUSED(dark);
}

void TstButtonTheme::reentrantSizeHintInFactoryAndMidResolveRoleMutation() {
    // S2-03 Case 1: Renderer factory queries button->sizeHint() without infinite recursion.
    {
        ThemeContext ctx;
        QWidget host;
        auto* btn = new BorderedButton(&host);
        btn->setText(QStringLiteral("Measure"));
        btn->setThemeContext(&ctx);
        HostWindowHelper::showOffscreen(host);

        int factoryCalls = 0;
        const auto padded = QSharedPointer<PaddedTestButtonRenderer>::create(10.0);
        ctx.rendererRegistry().registerButtonRenderer(
            QStringLiteral("measuring"),
            [&](const QVariantMap&) {
                ++factoryCalls;
                const QSize midSyncSize = btn->sizeHint();
                Q_UNUSED(midSyncSize);
                return padded;
            });

        Theme t = ThemeFixture::light()
            .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
                r.setRenderer(RendererRef::byId(QStringLiteral("measuring")));
            })
            .build();
        QVERIFY(t.isValid());

        const ThemeCommitReport report = ctx.themeManager().setTheme(t);
        QVERIFY(!report.partialFailure);
        QCOMPARE(factoryCalls, 1);
        QCOMPARE(btn->buttonRenderer(), padded);
    }

    // S2-03 Case 2: Renderer factory mutates button role mid-resolve; final style must match the NEW role ("danger").
    {
        ThemeContext ctx;
        QWidget host;
        ThemeScope* scope = ThemeScope::create(&host, &ctx);
        Q_UNUSED(scope);
        auto* btn = new FilledButton(&host);
        HostWindowHelper::showOffscreen(host);

        bool switchedRole = false;
        ctx.rendererRegistry().registerButtonRenderer(
            QStringLiteral("role.switcher"),
            [&](const QVariantMap&) {
                if (!switchedRole) {
                    switchedRole = true;
                    btn->setStyleRole(QStringLiteral("danger"));
                }
                return QSharedPointer<PaddedTestButtonRenderer>::create(2.0);
            });

        const Theme dark = ThemeFixture::dark()
            .editRole(QStringLiteral("FilledButton"), QStringLiteral("danger"), [](WidgetStyleData& r) {
                r.setProperty(StylePropertyNames::backgroundColor(), WidgetStyleData::encodeFillColor(QColor(0xf87171)));
            })
            .edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
                r.setRenderer(RendererRef::byId(QStringLiteral("role.switcher")));
            })
            .build();
        const ThemeCommitReport report = ctx.themeManager().setTheme(dark);
        QVERIFY(!report.partialFailure);
        QCOMPARE(report.syncedCount, 1);
        QCOMPARE(btn->styleRole(), QStringLiteral("danger"));
        QCOMPARE(btn->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::errorColor()).value<QColor>());
    }
}

void TstButtonTheme::crossContextScopeTruncationAndSubtreeReparenting() {
    // S2-04 Case 1: Context B child inside Context A page must NOT inherit Context A's scope.
    ThemeContext ctxA;
    ThemeContext ctxB;
    ctxA.themeManager().setTheme(makeLightTheme());
    ctxB.themeManager().setTheme(makeDarkTheme());

    QWidget root;
    auto* pageA = new QWidget(&root);
    auto* pageB = new QWidget(&root);
    ThemeScope* scopeA = ThemeScope::create(pageA, &ctxA);
    ThemeScope* scopeB = ThemeScope::create(pageB, &ctxB);
    QVERIFY(scopeA && scopeB);

    scopeA->add(ButtonStyle().setCornerRadius(12));
    scopeA->apply();
    scopeB->add(ButtonStyle().setCornerRadius(20));
    scopeB->apply();

    auto* foreignChild = new FilledButton(pageA);
    foreignChild->setThemeContext(&ctxB);
    HostWindowHelper::showOffscreen(root);

    // foreignChild uses ctxB's dark theme and ignores scopeA's cornerRadius (12).
    QCOMPARE(foreignChild->backgroundColor(ButtonState::Normal), makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(foreignChild->cornerRadius(), makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt());

    // Updating scopeA must still have zero effect on foreignChild.
    scopeA->add(ButtonStyle().setCornerRadius(18));
    scopeA->apply();
    QCOMPARE(foreignChild->cornerRadius(), makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt());

    // S2-04 Case 2: Moving a panel with an Inherit scope (no explicit context) from pageA to pageB
    // automatically migrates the entire subtree from ctxA to ctxB.
    auto* movablePanel = new QWidget(pageA);
    ThemeScope* movableScope = ThemeScope::create(movablePanel);
    QVERIFY(movableScope && !movableScope->hasExplicitContext());
    movableScope->add(ButtonStyle().setAnimationDuration(410));
    movableScope->apply();
    auto* panelBtn = new FilledButton(movablePanel);
    movablePanel->show();

    QCOMPARE(movableScope->context(), &ctxA);
    QCOMPARE(panelBtn->themeContext(), &ctxA);
    QCOMPARE(panelBtn->cornerRadius(), 18); // From scopeA.
    QCOMPARE(panelBtn->animationDuration(), 410);

    movablePanel->setParent(pageB);
    movablePanel->show();

    QCOMPARE(movableScope->context(), &ctxB);
    QCOMPARE(panelBtn->themeContext(), &ctxB);
    QCOMPARE(panelBtn->cornerRadius(), 20); // Now from scopeB!
    QCOMPARE(panelBtn->backgroundColor(ButtonState::Normal), makeDarkTheme().snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());

    // Further updates to ctxA / scopeA no longer affect the moved panel; updates to scopeB do.
    scopeA->add(ButtonStyle().setCornerRadius(3));
    scopeA->apply();
    QCOMPARE(panelBtn->cornerRadius(), 20);

    scopeB->add(ButtonStyle().setCornerRadius(25));
    scopeB->apply();
    QCOMPARE(panelBtn->cornerRadius(), 25);
}

void TstButtonTheme::sameNameRendererRebindAcrossContextsAndFactoryReplacement() {
    // S2-05: Same RendererRef ID registered with different factories across ctxA, ctxB, replacement, and missing ctxC.
    ThemeContext ctxA;
    ThemeContext ctxB;
    ThemeContext ctxC;

    const auto rendererA = QSharedPointer<PaddedTestButtonRenderer>::create(4.0);
    const auto rendererB1 = QSharedPointer<PaddedTestButtonRenderer>::create(16.0);
    const auto rendererB2 = QSharedPointer<PaddedTestButtonRenderer>::create(28.0);

    QVERIFY(ctxA.rendererRegistry().registerButtonRenderer(
        QStringLiteral("padded"), [rendererA](const QVariantMap&) { return rendererA; }));
    QVERIFY(ctxB.rendererRegistry().registerButtonRenderer(
        QStringLiteral("padded"), [rendererB1](const QVariantMap&) { return rendererB1; }));

    Theme sharedTheme = ThemeFixture::light(QStringLiteral("shared-renderer"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setRenderer(RendererRef::byId(QStringLiteral("padded")));
        })
        .build();
    QVERIFY(sharedTheme.isValid());

    ctxA.themeManager().setTheme(sharedTheme);
    ctxB.themeManager().setTheme(sharedTheme);
    ctxC.themeManager().setTheme(sharedTheme);

    QWidget host;
    auto* btn = new BorderedButton(&host);
    btn->setText(QStringLiteral("Pad"));
    btn->setThemeContext(&ctxA);
    HostWindowHelper::showOffscreen(host);

    QCOMPARE(btn->buttonRenderer(), rendererA);
    const QSize sizeA = btn->sizeHint();

    // Switching to ctxB rebinds "padded" even though RendererRef is identical.
    btn->setThemeContext(&ctxB);
    QCOMPARE(btn->buttonRenderer(), rendererB1);
    const QSize sizeB1 = btn->sizeHint();
    QVERIFY(sizeB1.width() > sizeA.width());

    // Replacing factory inside ctxB bumps registry revision and rebinds on next measurement/sync.
    QVERIFY(ctxB.rendererRegistry().registerButtonRenderer(
        QStringLiteral("padded"), [rendererB2](const QVariantMap&) { return rendererB2; }));
    const QSize sizeB2 = btn->sizeHint();
    QCOMPARE(btn->buttonRenderer(), rendererB2);
    QVERIFY(sizeB2.width() > sizeB1.width());

    // Switching to ctxC (where "padded" is NOT registered) fails cleanly and keeps rendererB2.
    btn->setThemeContext(&ctxC);
    QCOMPARE(btn->buttonRenderer(), rendererB2);
    const ThemeCommitReport retryReport = ctxC.themeManager().retryFailedBindings();
    QVERIFY(retryReport.partialFailure);
    QCOMPARE(retryReport.failedCount, 1);
    QCOMPARE(btn->buttonRenderer(), rendererB2);
}

void TstButtonTheme::precheckFailurePreservesUnsyncedBusinessSetterAndRendererInstance() {
    // S2-06: Business setter before sync + failing switch must keep the setter value AND existing renderer instance.
    ThemeContext ctx;
    int factoryCalls = 0;
    ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("fresh-each-time"),
        [&](const QVariantMap&) {
            ++factoryCalls;
            return QSharedPointer<PaddedTestButtonRenderer>::create(6.0);
        });

    Theme themeA = ThemeFixture::light(QStringLiteral("a"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 8);
            r.setRenderer(RendererRef::byId(QStringLiteral("fresh-each-time")));
        })
        .build();
    Theme themeB = ThemeFixture::dark(QStringLiteral("b"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 14);
            r.setRenderer(RendererRef::byId(QStringLiteral("missing.renderer")));
        })
        .build();
    QVERIFY(themeA.isValid() && themeB.isValid());

    QWidget host;
    auto* btn = new BorderedButton(&host);
    btn->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(host);

    ctx.themeManager().setTheme(themeA);
    QCOMPARE(btn->cornerRadius(), 8);
    QCOMPARE(factoryCalls, 1);
    const AnimatedButtonBase::RendererPtr originalInstance = btn->buttonRenderer();

    // User writes cornerRadius = 24 before next sync, then switches to themeB (missing renderer).
    btn->setCornerRadius(24);
    QCOMPARE(btn->cornerRadius(), 24);

    const ThemeCommitReport failReport = ctx.themeManager().setTheme(themeB);
    QVERIFY(failReport.partialFailure);
    QCOMPARE(failReport.failedCount, 1);
    QCOMPARE(btn->cornerRadius(), 24);                // Must NOT revert to 8!
    QCOMPARE(btn->buttonRenderer(), originalInstance); // Exact same strong pointer!
    QCOMPARE(factoryCalls, 1);                         // Factory was NOT re-invoked!

    // Register missing renderer and retry: keeps explicit cornerRadius (24) and binds new renderer.
    const auto recoveredRenderer = QSharedPointer<PaddedTestButtonRenderer>::create(10.0);
    ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("missing.renderer"),
        [recoveredRenderer](const QVariantMap&) { return recoveredRenderer; });
    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QVERIFY(!retryReport.partialFailure);
    QCOMPARE(btn->cornerRadius(), 24);
    QCOMPARE(btn->buttonRenderer(), recoveredRenderer);
}

void TstButtonTheme::backgroundThreadWriteCallsRejectedBeforeWidgetAccess() {
    // S2-07: Off-GUI-thread calls to ThemeManager and ThemeScope write entry points are rejected safely.
    ThemeContext ctx;
    QWidget host;
    ThemeScope* scope = ThemeScope::create(&host, &ctx);
    QVERIFY(scope != nullptr);
    const quint64 initialScopeRev = scope->revision();
    const quint64 initialMgrRev = ctx.themeManager().revision();

    ThemeCommitReport setThemeReport;
    ThemeCommitReport retryReport;
    ThemeCommitReport scopeApplyReport;
    ThemeScope* workerCreate = scope;

    WorkerRunner worker([&] {
        setThemeReport = ctx.themeManager().setTheme(makeDarkTheme());
        retryReport = ctx.themeManager().retryFailedBindings();
        workerCreate = ThemeScope::create(&host, makeDarkTheme(), &ctx);
        scope->add(ButtonStyle().setCornerRadius(14));
        scopeApplyReport = scope->apply();
    });
    worker.start();
    QVERIFY(worker.wait(5000));

    QVERIFY(!setThemeReport.ok);
    QVERIFY(!retryReport.ok);
    QVERIFY(!scopeApplyReport.ok);
    QVERIFY(workerCreate == nullptr);
    QCOMPARE(scope->revision(), initialScopeRev);
    QCOMPARE(ctx.themeManager().revision(), initialMgrRev);
}

void TstButtonTheme::replaceBoundaryIsolatesInvalidationAndCustomizerCalls() {
    // S2-08: Changes above a Replace scope must NOT leak into the preview subtree.
    ThemeContext ctx;
    const Theme light = makeLightTheme();
    const Theme dark = makeDarkTheme();
    ctx.themeManager().setTheme(light);

    QWidget root;
    auto* outerPage = new QWidget(&root);
    auto* previewPanel = new QWidget(outerPage);

    ThemeScope* outerScope = ThemeScope::create(outerPage, &ctx);
    ThemeScope* previewScope = ThemeScope::create(previewPanel, light);
    QVERIFY(outerScope && previewScope);

    previewScope->add(ButtonStyle().setCornerRadius(11));
    previewScope->apply();

    auto* previewBtn = new FilledButton(previewPanel);
    HostWindowHelper::showOffscreen(root);

    QCOMPARE(previewBtn->cornerRadius(), 11);

    // Global theme switches and outerScope edits must NOT affect previewBtn!
    ctx.themeManager().setTheme(dark);
    ctx.themeManager().setTheme(light);
    outerScope->add(ButtonStyle().setCornerRadius(22));
    outerScope->apply();
    QCOMPARE(previewBtn->cornerRadius(), 11);

    // Updating previewScope itself updates previewBtn while retaining local cornerRadius override.
    ThemeScope::create(previewPanel, dark)->apply();
    QCOMPARE(previewBtn->cornerRadius(), 11);
    QCOMPARE(previewBtn->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
}

void TstButtonTheme::sameSnapshotConvergenceHiddenDeferralAndPreMeasure() {
    ThemeContext ctx;
    const auto wideRenderer = QSharedPointer<PaddedTestButtonRenderer>::create(16.0);
    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("wide"),
        [wideRenderer](const QVariantMap&) { return wideRenderer; }));

    Theme themeWithBadRole = ThemeFixture::dark(QStringLiteral("dark-mixed"))
        .edit(QStringLiteral("BorderedButton"), [](WidgetStyleData& r) {
            r.setProperty(StylePropertyNames::cornerRadius(), 15);
            r.setRenderer(RendererRef::byId(QStringLiteral("wide")));
        })
        .editRole(QStringLiteral("BorderedButton"), QStringLiteral("fail"), [](WidgetStyleData& r) {
            r.setRenderer(RendererRef::byId(QStringLiteral("never.exists")));
        })
        .build();
    QVERIFY(themeWithBadRole.isValid());

    QWidget visibleHost;
    auto* failingVisible = new BorderedButton(&visibleHost);
    failingVisible->setThemeContext(&ctx);
    failingVisible->setStyleRole(QStringLiteral("fail"));
    HostWindowHelper::showOffscreen(visibleHost);

    QWidget hiddenHost;
    auto* hiddenBtn = new BorderedButton(&hiddenHost);
    hiddenBtn->setText(QStringLiteral("Hidden"));
    hiddenBtn->setThemeContext(&ctx);
    const QSize hiddenInitialSize = hiddenBtn->sizeHint();

    int themeChangedCalls = 0;
    QObject::connect(&ctx.themeManager(), &ThemeManager::themeChanged, this,
                     [&](const QString&) {
                         ++themeChangedCalls;
                         if (themeChangedCalls == 1)
                             ctx.themeManager().setTheme(themeWithBadRole);
                     });

    const ThemeCommitReport report1 = ctx.themeManager().setTheme(themeWithBadRole);
    QCOMPARE(themeChangedCalls, 1);
    QCOMPARE(report1.failedCount, 1);
    QCOMPARE(report1.deferredHiddenCount, 1);
    const quint64 revAfterFirst = ctx.themeManager().revision();

    QCOMPARE(hiddenBtn->cornerRadius(), 6);

    const ThemeCommitReport report2 = ctx.themeManager().setTheme(themeWithBadRole);
    QVERIFY(report2.shortCircuited);
    QCOMPARE(ctx.themeManager().revision(), revAfterFirst);
    QCOMPARE(themeChangedCalls, 1);

    const QSize measuredSize = hiddenBtn->sizeHint();
    QCOMPARE(hiddenBtn->cornerRadius(), 15);
    QVERIFY(measuredSize.width() > hiddenInitialSize.width());
}

void TstButtonTheme::reentrancyUpdatesEnabledPreservationAndDestructionSafety() {
    ThemeContext ctx;
    const Theme light = makeLightTheme();
    const Theme dark = makeDarkTheme();

    QWidget enabledWindow;
    auto* btn1 = new FilledButton(&enabledWindow);
    auto* ephemeralBtn = new FilledButton(&enabledWindow);
    btn1->setThemeContext(&ctx);
    ephemeralBtn->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(enabledWindow);

    QWidget disabledUpdatesWindow;
    auto* btn2 = new FilledButton(&disabledUpdatesWindow);
    btn2->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(disabledUpdatesWindow);
    disabledUpdatesWindow.setUpdatesEnabled(false);

    bool triggered = false;
    QObject::connect(&ctx.themeManager(), &ThemeManager::themeChanged, this,
                     [&](const QString& activeName) {
                         if (!triggered && activeName == light.name()) {
                             triggered = true;
                             delete ephemeralBtn;
                             ephemeralBtn = nullptr;
                             ctx.themeManager().setTheme(dark);
                         }
                     });

    ctx.themeManager().setTheme(light);

    QVERIFY(ctx.themeManager().currentTheme().has_value());
    QCOMPARE(*ctx.themeManager().currentTheme(), dark);
    QCOMPARE(btn1->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(btn2->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QVERIFY(enabledWindow.updatesEnabled());
    QVERIFY(!disabledUpdatesWindow.updatesEnabled());
}

void TstButtonTheme::dualThemeContextStrictIsolation() {
    ThemeContext ctxA;
    ThemeContext ctxB;

    QWidget hostA;
    auto* btnA = new FilledButton(&hostA);
    btnA->setThemeContext(&ctxA);
    HostWindowHelper::showOffscreen(hostA);

    QWidget hostB;
    auto* btnB = new FilledButton(&hostB);
    btnB->setThemeContext(&ctxB);
    HostWindowHelper::showOffscreen(hostB);

    const Theme light = makeLightTheme();
    const Theme dark = makeDarkTheme();

    ctxA.themeManager().setTheme(dark);
    QCOMPARE(btnA->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(btnB->backgroundColor(ButtonState::Normal), QColor(QStringLiteral("#3478f6")));

    ctxB.themeManager().setTheme(light);
    QCOMPARE(btnB->backgroundColor(ButtonState::Normal), light.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
    QCOMPARE(btnA->backgroundColor(ButtonState::Normal), dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>());
}

void TstButtonTheme::outerSyncDestructionGuardsSizeHintEffectAndGlass() {
    ThemeContext ctx;
    QPointer<FilledButton> doomed;
    bool destroyNext = false;
    bool failNext = false;
    bool reenterSizeHint = false;
    QSize reentrantHint;

    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("lr03.guard"),
        [&](const QVariantMap&) -> QSharedPointer<const ButtonRenderer> {
            if (destroyNext) {
                destroyNext = false;
                delete doomed.data();
                return QSharedPointer<const ButtonRenderer>(new PaddedTestButtonRenderer(4.0));
            }
            if (reenterSizeHint && doomed) {
                reenterSizeHint = false;
                reentrantHint = doomed->sizeHint();
            }
            if (failNext)
                return {};
            return QSharedPointer<const ButtonRenderer>(new PaddedTestButtonRenderer(6.0));
        }));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr03-theme"));
    builder.edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr03.guard")));
        r.setEffect(SheenStyle().setColor(QColor(Qt::white)).styleData());
        r.setEffect(GlassStyle().setEnabled(true)
            .setBlurRadius(10.0).styleData());
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    // 1. Destruction during hidden sizeHint() returns empty QSize safely.
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        doomed = btn;
        destroyNext = true;
        const QSize hint = btn->sizeHint();
        QVERIFY(doomed.isNull());
        QVERIFY(hint.isEmpty());
    }

    // 2. Destruction during setEnabled<SheenEffect>(true) exits cleanly without touching destroyed members.
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        doomed = btn;
        destroyNext = true;
        btn->effects()->setEnabled<SheenEffect>(true);
        QVERIFY(doomed.isNull());
    }

    // 3. Destruction during setGlassEnabled(true) and setGlass() exits cleanly.
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        doomed = btn;
        destroyNext = true;
        btn->effects()->setGlassEnabled(true);
        QVERIFY(doomed.isNull());
    }
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        doomed = btn;
        destroyNext = true;
        btn->effects()->setGlass([](GlassStyle& g) { g.blurRadius = 12.0; });
        QVERIFY(doomed.isNull());
    }

    // 4. Ordinary factory failure and reentrant sizeHint() inside factory preserve fallback behavior.
    {
        FilledButton btn;
        btn.setThemeContext(&ctx);
        btn.setText(QStringLiteral("Fallback"));
        doomed = &btn;
        failNext = true;
        const QSize failedHint = btn.sizeHint();
        QVERIFY(failedHint.isValid() && !failedHint.isEmpty());

        failNext = false;
        reenterSizeHint = true;
        reentrantHint = QSize();
        const QSize okHint = btn.sizeHint();
        QVERIFY(reentrantHint.isValid() && !reentrantHint.isEmpty());
        QVERIFY(okHint.width() > failedHint.width());
    }
}

void TstButtonTheme::reentrantRoleRevertDuringApplyTriggersFullSync() {
    ThemeContext ctx;
    const QColor blueBg(QStringLiteral("#1d4ed8"));
    const QColor redBg(QStringLiteral("#dc2626"));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr06-theme"));
    builder.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleA"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(blueBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 6);
    });
    builder.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleB"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(redBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 12);
        r.setEffect(SheenStyle().setColor(QColor(Qt::yellow)).styleData());
    });
    builder.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleC"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(blueBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 18);
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());
    ctx.themeManager().setTheme(theme);

    QWidget host;
    auto* btn = new FilledButton(&host);
    btn->setThemeContext(&ctx);
    btn->setStyleRole(QStringLiteral("roleA"));
    HostWindowHelper::showOffscreen(host);

    QCOMPARE(btn->backgroundColor(ButtonState::Normal), blueBg);
    QCOMPARE(btn->cornerRadius(), 6);
    QVERIFY(btn->effects()->effect(SheenEffect::staticEffectId()) == nullptr);

    // Case 1: A -> B triggers effectsChanged; direct slot reverts role back to A mid-apply.
    bool revertedToA = false;
    QMetaObject::Connection conn = QObject::connect(
        btn->effects(), &SurfaceEffects::effectsChanged, this,
        [&]() {
            if (!revertedToA && btn->styleRole() == QLatin1String("roleB")) {
                revertedToA = true;
                btn->setStyleRole(QStringLiteral("roleA"));
            }
        },
        Qt::DirectConnection);

    btn->setStyleRole(QStringLiteral("roleB"));
    QObject::disconnect(conn);

    QVERIFY(revertedToA);
    QCOMPARE(btn->styleRole(), QStringLiteral("roleA"));
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), blueBg);
    QCOMPARE(btn->cornerRadius(), 6);
    QVERIFY(btn->effects()->effect(SheenEffect::staticEffectId()) == nullptr);
    QCOMPARE(btn->themeBinding()->lastAppliedStyle().backgroundFill().solidColor(), blueBg);

    // Case 2: A -> B -> C where C shares background with A but has distinct cornerRadius and no sheen.
    bool switchedToC = false;
    conn = QObject::connect(
        btn->effects(), &SurfaceEffects::effectsChanged, this,
        [&]() {
            if (!switchedToC && btn->styleRole() == QLatin1String("roleB")) {
                switchedToC = true;
                btn->setStyleRole(QStringLiteral("roleC"));
            }
        },
        Qt::DirectConnection);

    btn->setStyleRole(QStringLiteral("roleB"));
    QObject::disconnect(conn);

    QVERIFY(switchedToC);
    QCOMPARE(btn->styleRole(), QStringLiteral("roleC"));
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), blueBg);
    QCOMPARE(btn->cornerRadius(), 18);
    QVERIFY(btn->effects()->effect(SheenEffect::staticEffectId()) == nullptr);

    // Case 3: A -> B -> C where C's first renderer creation fails; verify snapshot/failure state & recovery.
    bool failRoleC = true;
    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("lr06.failC"),
        [&](const QVariantMap&) -> QSharedPointer<const ButtonRenderer> {
            if (failRoleC)
                return {};
            return QSharedPointer<const ButtonRenderer>(new PaddedTestButtonRenderer(4.0));
        }));

    ThemeFixture builderFailC = ThemeFixture::light(QStringLiteral("lr06-failc"));
    builderFailC.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleA"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(blueBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 6);
    });
    builderFailC.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleB"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(redBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 12);
        r.setEffect(SheenStyle().setColor(QColor(Qt::yellow)).styleData());
    });
    builderFailC.editRole(QStringLiteral("FilledButton"), QStringLiteral("roleC"), [&](WidgetStyleData& r) {
        r.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(blueBg)));
        r.setProperty(StylePropertyNames::cornerRadius(), 20);
        r.setRenderer(RendererRef::byId(QStringLiteral("lr06.failC")));
    });
    const Theme themeFailC = builderFailC.build(&ctx.effectSchemas());
    QVERIFY(themeFailC.isValid());

    btn->setStyleRole(QStringLiteral("roleA"));
    ctx.themeManager().setTheme(themeFailC);
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), blueBg);
    QCOMPARE(btn->cornerRadius(), 6);
    QVERIFY(!btn->themeBinding()->isFailedForCurrentTarget());

    bool switchedToFailingC = false;
    conn = QObject::connect(
        btn->effects(), &SurfaceEffects::effectsChanged, this,
        [&]() {
            if (!switchedToFailingC && btn->styleRole() == QLatin1String("roleB")) {
                switchedToFailingC = true;
                btn->setStyleRole(QStringLiteral("roleC"));
            }
        },
        Qt::DirectConnection);

    btn->setStyleRole(QStringLiteral("roleB"));
    QObject::disconnect(conn);

    QVERIFY(switchedToFailingC);
    QCOMPARE(btn->styleRole(), QStringLiteral("roleC"));
    // Intermediate state B was applied on pass 1 before pass 2 failed precheck for C; snapshot matches B.
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), redBg);
    QCOMPARE(btn->cornerRadius(), 12);
    QVERIFY(btn->effects()->effect(SheenEffect::staticEffectId()) != nullptr);
    QCOMPARE(btn->themeBinding()->lastAppliedStyle().backgroundFill().solidColor(), redBg);
    QCOMPARE(btn->themeBinding()->lastAppliedStyle().cornerRadius(), 12);
    QVERIFY(btn->themeBinding()->isFailedForCurrentTarget());

    // After the renderer factory recovers, retryFailedBindings() performs a full sync to C and removes B's sheen.
    failRoleC = false;
    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QVERIFY(!retryReport.partialFailure);
    QCOMPARE(retryReport.syncedCount, 1);
    QVERIFY(!btn->themeBinding()->isFailedForCurrentTarget());
    QCOMPARE(btn->backgroundColor(ButtonState::Normal), blueBg);
    QCOMPARE(btn->cornerRadius(), 20);
    QVERIFY(btn->effects()->effect(SheenEffect::staticEffectId()) == nullptr);
    QCOMPARE(btn->themeBinding()->lastAppliedStyle().backgroundFill().solidColor(), blueBg);
    QCOMPARE(btn->themeBinding()->lastAppliedStyle().cornerRadius(), 20);
}

void TstButtonTheme::retryFailedBindingsBoundedRecursionOnCommitCompleted() {
    ThemeContext ctx;
    bool failFactory = true;
    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("lr08.flaky"),
        [&](const QVariantMap&) -> QSharedPointer<const ButtonRenderer> {
            if (failFactory)
                return {};
            return QSharedPointer<const ButtonRenderer>(new PaddedTestButtonRenderer(5.0));
        }));

    ThemeFixture builder = ThemeFixture::light(QStringLiteral("lr08-theme"));
    builder.edit(QStringLiteral("FilledButton"), [](WidgetStyleData& r) {
        r.setRenderer(RendererRef::byId(QStringLiteral("lr08.flaky")));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());

    QWidget host;
    auto* btn = new FilledButton(&host);
    btn->setThemeContext(&ctx);
    HostWindowHelper::showOffscreen(host);

    const ThemeCommitReport initial = ctx.themeManager().setTheme(theme);
    QVERIFY(initial.partialFailure);
    QCOMPARE(initial.failedCount, 1);
    QVERIFY(btn->themeBinding()->isFailedForCurrentTarget());

    int callbackDepth = 0;
    int maxDepth = 0;
    int reentrantShortCircuits = 0;
    int totalCallbacks = 0;
    QMetaObject::Connection conn = QObject::connect(
        &ctx.themeManager(), &ThemeManager::commitCompleted, this,
        [&](const ThemeCommitReport& report) {
            ++totalCallbacks;
            ++callbackDepth;
            maxDepth = qMax(maxDepth, callbackDepth);
            if (report.partialFailure && totalCallbacks < 10) {
                const ThemeCommitReport nested = ctx.themeManager().retryFailedBindings();
                if (nested.shortCircuited)
                    ++reentrantShortCircuits;
            }
            --callbackDepth;
        },
        Qt::DirectConnection);

    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QObject::disconnect(conn);

    QVERIFY(retryReport.partialFailure);
    QCOMPARE(retryReport.failedCount, 1);
    QCOMPARE(maxDepth, 1);
    QCOMPARE(totalCallbacks, 1);
    QCOMPARE(reentrantShortCircuits, 1);
    QVERIFY(btn->themeBinding()->isFailedForCurrentTarget());

    // Once the factory recovers, an explicit retry succeeds cleanly.
    failFactory = false;
    const ThemeCommitReport recovered = ctx.themeManager().retryFailedBindings();
    QVERIFY(!recovered.partialFailure);
    QCOMPARE(recovered.failedCount, 0);
    QCOMPARE(recovered.syncedCount, 1);
    QVERIFY(!btn->themeBinding()->isFailedForCurrentTarget());
}

QTEST_MAIN(TstButtonTheme)
#include "tstbuttontheme.moc"
