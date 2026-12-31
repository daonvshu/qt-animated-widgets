#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/inputs/doublespinbox.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/shadow/shadowwidget.h"
#include "animatedwidgets/style/styleresolver.h"
#include "animatedwidgets/style/theme.h"
#include "testlegacythemehelper.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/spotlightstyle.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QCoreApplication>
#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QtTest>

#include <memory>

namespace {

using namespace animatedwidgets;
using namespace animatedwidgets::testsupport;

class RecordingOrderEffect : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(QColor tint READ tint WRITE setTint)
    Q_PROPERTY(int strength READ strength WRITE setStrength)

public:
    explicit RecordingOrderEffect(const QString& id, QStringList* log = nullptr, QObject* parent = nullptr)
        : VisualEffect(parent)
        , m_id(id)
        , m_log(log)
    {
        setZOrder(15);
    }

    QString effectId() const override {
        return m_id;
    }

    RenderPasses renderPasses() const override {
        return RenderPass::FillOverlay;
    }

    bool isActive() const override {
        return isEnabled();
    }

    QColor tint() const {
        return m_tint;
    }

    void setTint(const QColor& color) {
        if (m_tint == color)
            return;
        m_tint = color;
        notifyPropertyChanged();
    }

    int strength() const {
        return m_strength;
    }

    void setStrength(int value) {
        if (m_strength == value)
            return;
        m_strength = value;
        notifyPropertyChanged();
    }

    void setLog(QStringList* log) {
        m_log = log;
    }

    void paint(QPainter&, RenderPass, const SurfaceGeometry&) const override {
        if (m_log)
            m_log->append(m_id);
    }

private:
    QString m_id;
    QStringList* m_log = nullptr;
    QColor m_tint = QColor(255, 255, 255, 128);
    int m_strength = 50;
};

class SecondaryOrderEffect final : public RecordingOrderEffect {
public:
    using RecordingOrderEffect::RecordingOrderEffect;
};

class InvalidEnumDefaultEffect : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(Mode mode READ mode WRITE setMode)

public:
    enum Mode {
        Alpha = 1,
        Beta = 2
    };
    Q_ENUM(Mode)

    explicit InvalidEnumDefaultEffect(QObject* parent = nullptr)
        : VisualEffect(parent)
    {
    }

    static QString staticEffectId() {
        return QStringLiteral("test.badenum");
    }

    QString effectId() const override {
        return staticEffectId();
    }

    RenderPasses renderPasses() const override {
        return RenderPass::FillOverlay;
    }

    Mode mode() const {
        return static_cast<Mode>(99);
    }

    void setMode(Mode) {
    }

    void paint(QPainter&, RenderPass, const SurfaceGeometry&) const override {
    }
};

class TaggedOriginEffect : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(int level READ level WRITE setLevel)

public:
    explicit TaggedOriginEffect(const QString& id, QString tag, QObject* parent = nullptr)
        : VisualEffect(parent)
        , m_id(id)
        , m_tag(std::move(tag))
    {
    }

    QString effectId() const override {
        return m_id;
    }

    RenderPasses renderPasses() const override {
        return RenderPass::FillOverlay;
    }

    QString tag() const {
        return m_tag;
    }

    int level() const {
        return m_level;
    }

    void setLevel(int value) {
        m_level = value;
    }

    void paint(QPainter&, RenderPass, const SurfaceGeometry&) const override {
    }

private:
    QString m_id;
    QString m_tag;
    int m_level = 1;
};

class RejectingWriteEffect : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(int alpha READ alpha WRITE setAlpha)
    Q_PROPERTY(int beta READ beta WRITE setBeta)

public:
    explicit RejectingWriteEffect(bool* rejectBetaFlag = nullptr, QObject* parent = nullptr)
        : VisualEffect(parent)
        , m_rejectBeta(rejectBetaFlag)
    {
        setZOrder(18);
    }

    static QString staticEffectId() {
        return QStringLiteral("test.rejectwrite");
    }

    QString effectId() const override {
        return staticEffectId();
    }

    RenderPasses renderPasses() const override {
        return RenderPass::FillOverlay;
    }

    int alpha() const {
        return m_alpha;
    }

    void setAlpha(int value) {
        m_alpha = value;
    }

    int beta() const {
        return m_beta;
    }

    void setBeta(int value) {
        if (m_rejectBeta && *m_rejectBeta)
            return;
        m_beta = value;
    }

    void paint(QPainter&, RenderPass, const SurfaceGeometry&) const override {
    }

private:
    bool* m_rejectBeta = nullptr;
    int m_alpha = 1;
    int m_beta = 2;
};

class GlassRefreshSpyAdapter final : public IThemeStyleAdapter {
public:
    ThemeWidgetDefaults captureThemeDefaults() const override {
        return {};
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2&,
                                          const StyleApplyOptions&, QString*) override {
        m_glassEnabled = target.glass.enabled;
        m_blurRadius = target.glass.blurRadius;
        ++applyCount;
        return AdapterApplyResult::Applied;
    }

    bool hasActiveGlass() const override {
        return m_glassEnabled;
    }

    void refreshGlassBackdrop() override {
        ++refreshCount;
        lastRefreshedBlurRadius = m_blurRadius;
    }

    bool m_glassEnabled = false;
    qreal m_blurRadius = 6.0;
    int applyCount = 0;
    int refreshCount = 0;
    qreal lastRefreshedBlurRadius = 0.0;
};

void showOffscreen(QWidget& widget) {
    widget.setAttribute(Qt::WA_DontShowOnScreen, true);
    widget.resize(160, 48);
    widget.show();
}

} // namespace

class TstEffectTheme : public QObject {
    Q_OBJECT

private slots:
    void effectRegistryBuiltInAndCustom();
    void themeEffectLifecycleAndAnimationContinuity();
    void effectOrderingAndSameZOrderDrawOrder();
    void ownershipSeparationThemeFirstAndBusinessFirst();
    void forwardingSetterFieldOverrideSeparation();
    void explicitDisableDefersCreation();
    void oneShotRemoveVsPersistentSuppression();
    void glassThemeIntegrationSameValueLockingAndDeferredRefresh();
    void dropShadowConflictAndSupportedTarget();
    void builderAddAndPatchEnabledMatrix();
    void atomicCommitRollbackOnFactoryFailure();
    void commitStageTwoLayerRollbackOnWriteFailure();
    void synchronousSlotRemovalTakeoverAndCoalescing();
    void deferredCreationDirectEnableRestoresThemeAndGlass();
    void suppressedAndFailedEnableBlocksDefaultCreation();
    void crossContextAndFactoryReplacementRebindsOrigin();
    void invalidSetterAndRegistryValidationRejected();
    void runningAnimationContinuesAcrossAppearanceChange();
    void effectChangedDestroyingOrMutatingHostDuringCommitAndSetter();
    void nestedSamePropertySetterPreservesInnermostOverrideAndRollback();
    void resetOverridesBatchAndReentrancySafe();
    void clearThemeManagedEffectsZeroMatchPreservesExplicitAndProtected();
    void suppressUpdatesTopologyBeforeSignalAndSurvivesHostDestruction();
    void protectedDropShadowRejectsTemplateAdd();
    void deferredSetPropertyAndSchemaValidationConsistentAcrossWidgets();
    void glassSingleFieldLockAndInheritResetWhenAlreadyEnabled();
};

void TstEffectTheme::effectRegistryBuiltInAndCustom() {
    ThemeContext ctx;
    EffectRegistry& registry = ctx.effectRegistry();

    QVERIFY(registry.contains(SheenEffect::staticEffectId()));
    QVERIFY(registry.contains(SpotlightEffect::staticEffectId()));
    QVERIFY(registry.contains(DropShadowEffect::staticEffectId()));

    const EffectSchema* sheenSchema = registry.schemaTable().find(SheenEffect::staticEffectId());
    QVERIFY(sheenSchema != nullptr);
    QCOMPARE(sheenSchema->defaultZOrder, 20);
    QVERIFY(sheenSchema->findProperty(QStringLiteral("trigger")) != nullptr);
    QCOMPARE(sheenSchema->findProperty(QStringLiteral("trigger"))->type, EffectPropertyType::Enum);
    QVERIFY(sheenSchema->findProperty(QStringLiteral("angle"))->hasRange);
    QCOMPARE(sheenSchema->findProperty(QStringLiteral("angle"))->minValue, -75.0);
    QCOMPARE(sheenSchema->findProperty(QStringLiteral("angle"))->maxValue, 75.0);

    const EffectSchema* shadowSchema = registry.schemaTable().find(DropShadowEffect::staticEffectId());
    QVERIFY(shadowSchema != nullptr);
    QCOMPARE(shadowSchema->defaultZOrder, -100);
    QCOMPARE(shadowSchema->findProperty(QStringLiteral("offset"))->type, EffectPropertyType::PointF);
    QCOMPARE(shadowSchema->findProperty(QStringLiteral("edges"))->type, EffectPropertyType::Flags);

    QString err;
    const quint64 revBefore = registry.revision();
    QVERIFY(registry.registerEffect(
        QStringLiteral("test.custom"),
        [] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.custom")); },
        {{QStringLiteral("strength"), EffectPropertyConstraint::range(0.0, 100.0)}},
        &err));
    QVERIFY(err.isEmpty());
    QVERIFY(registry.revision() > revBefore);

    // An ID already associated with another effect type must be rejected.
    QVERIFY(!registry.registerEffect(
        QStringLiteral("test.custom"),
        [] { return std::make_unique<SecondaryOrderEffect>(QStringLiteral("test.custom")); },
        {},
        &err));
    QVERIFY(!err.isEmpty());

    // Atomic property application rejects invalid updates without partial writes.
    auto effect = registry.createEffect(QStringLiteral("test.custom"));
    QVERIFY(effect != nullptr);
    auto* typed = qobject_cast<RecordingOrderEffect*>(effect.get());
    QVERIFY(typed != nullptr);
    const QColor originalTint = typed->tint();

    QVERIFY(!registry.applyProperties(
        effect.get(),
        {{QStringLiteral("tint"), QColor(Qt::red)}, {QStringLiteral("strength"), 250}},
        &err));
    QCOMPARE(typed->tint(), originalTint);
    QCOMPARE(typed->strength(), 50);

    bool changed = false;
    QVERIFY(registry.applyProperties(
        effect.get(),
        {{QStringLiteral("tint"), QColor(Qt::red)}, {QStringLiteral("strength"), 80}},
        &err, &changed));
    QVERIFY(changed);
    QCOMPARE(typed->tint(), QColor(Qt::red));
    QCOMPARE(typed->strength(), 80);

    // Re-applying identical properties reports unchanged.
    QVERIFY(registry.applyProperties(
        effect.get(),
        {{QStringLiteral("tint"), QColor(Qt::red)}, {QStringLiteral("strength"), 80}},
        &err, &changed));
    QVERIFY(!changed);
}

void TstEffectTheme::themeEffectLifecycleAndAnimationContinuity() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("theme-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle()
                        .setColor(QColor(Qt::red))
                        .setRadius(140.0)
                        .setFadeDuration(800).styleData()));
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setTrigger(SheenStyle::Trigger::Loop)
                        .setColor(QColor(Qt::yellow))
                        .setDuration(600).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("theme-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setRadius(80.0).styleData()));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeB.isValid());

    LegacyThemeDraft builderC = LegacyThemeDraft::light().setId(QStringLiteral("theme-c"));
    builderC.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::cyan)).styleData()).setEnabled(false));
    });
    const Theme themeC = builderC.build(&ctx.effectSchemas());
    QVERIFY(themeC.isValid());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    ctx.themeManager().setTheme(themeA);
    SurfaceEffects* fx = button.effects();
    auto* spotlightA = fx->effect<SpotlightEffect>();
    auto* sheenA = fx->effect<SheenEffect>();
    QVERIFY(spotlightA != nullptr);
    QVERIFY(sheenA != nullptr);
    QVERIFY(fx->isThemeManaged<SpotlightEffect>());
    QVERIFY(fx->isThemeManaged<SheenEffect>());
    QCOMPARE(spotlightA->color(), QColor(Qt::red));
    QCOMPARE(spotlightA->radius(), 140.0);
    QCOMPARE(spotlightA->fadeDuration(), 800);
    QCOMPARE(sheenA->trigger(), SheenEffect::Trigger::Loop);
    QCOMPARE(sheenA->duration(), 600);

    // Activate runtime animation state on Spotlight before switching themes.
    spotlightA->setState(QPointF(24.0, 18.0), 0.65);
    QCOMPARE(spotlightA->position(), QPointF(24.0, 18.0));
    QVERIFY(qFuzzyCompare(spotlightA->opacity(), 0.65));

    // Switch to Theme B: Spotlight must reuse exact same instance in place, reset omitted fields to defaults,
    // preserve animation continuity, and release removed Sheen.
    ctx.themeManager().setTheme(themeB);
    auto* spotlightB = fx->effect<SpotlightEffect>();
    QCOMPARE(spotlightB, spotlightA);
    QCOMPARE(spotlightB->radius(), 80.0);
    QCOMPARE(spotlightB->color(), SpotlightEffect::defaultColor());
    QCOMPARE(spotlightB->fadeDuration(), SpotlightEffect::defaultFadeDuration());
    QCOMPARE(spotlightB->position(), QPointF(24.0, 18.0));
    QVERIFY(qFuzzyCompare(spotlightB->opacity(), 0.65));
    QVERIFY(fx->effect<SheenEffect>() == nullptr);

    // Switch to Theme C: disabled theme-declared effect is created disabled.
    ctx.themeManager().setTheme(themeC);
    QVERIFY(fx->effect<SpotlightEffect>() == nullptr);
    auto* sheenC = fx->effect<SheenEffect>();
    QVERIFY(sheenC != nullptr);
    QVERIFY(!sheenC->isEnabled());
    QCOMPARE(sheenC->color(), QColor(Qt::cyan));
}

void TstEffectTheme::effectOrderingAndSameZOrderDrawOrder() {
    ThemeContext ctx;
    QStringList paintLog;

    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.orderA"),
        [&paintLog] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.orderA"), &paintLog); }));
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.orderB"),
        [&paintLog] { return std::make_unique<SecondaryOrderEffect>(QStringLiteral("test.orderB"), &paintLog); }));

    LegacyThemeDraft builderAB = LegacyThemeDraft::light().setId(QStringLiteral("order-ab"));
    builderAB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(EffectSpec::add(QStringLiteral("test.orderA")));
        r.addEffect(EffectSpec::add(QStringLiteral("test.orderB")));
    });
    const Theme themeAB = builderAB.build(&ctx.effectSchemas());
    QVERIFY(themeAB.isValid());

    LegacyThemeDraft builderBA = LegacyThemeDraft::light().setId(QStringLiteral("order-ba"));
    builderBA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(EffectSpec::add(QStringLiteral("test.orderB")));
        r.addEffect(EffectSpec::add(QStringLiteral("test.orderA")));
    });
    const Theme themeBA = builderBA.build(&ctx.effectSchemas());
    QVERIFY(themeBA.isValid());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    // Business adds an ExplicitOwned effect with identical zOrder = 15 before applying theme.
    auto explicitEffect = std::make_unique<RecordingOrderEffect>(QStringLiteral("test.explicitC"), &paintLog);
    explicitEffect->setEnabled(true);
    button.effects()->add(std::move(explicitEffect));

    ctx.themeManager().setTheme(themeAB);

    button.resize(160, 48);
    QImage canvas(160, 48, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    paintLog.clear();
    button.render(&canvas, QPoint(), QRegion(), QWidget::RenderFlags());
    QCOMPARE(paintLog, QStringList({QStringLiteral("test.orderA"),
                                    QStringLiteral("test.orderB"),
                                    QStringLiteral("test.explicitC")}));

    // Reorder theme effects from [A, B] to [B, A]: ThemeManaged items reorder while staying before ExplicitOwned.
    ctx.themeManager().setTheme(themeBA);
    paintLog.clear();
    button.render(&canvas, QPoint(), QRegion(), QWidget::RenderFlags());
    QCOMPARE(paintLog, QStringList({QStringLiteral("test.orderB"),
                                    QStringLiteral("test.orderA"),
                                    QStringLiteral("test.explicitC")}));
}

void TstEffectTheme::ownershipSeparationThemeFirstAndBusinessFirst() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("own-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::blue)).setDuration(500).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("own-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::green)).setDuration(900).styleData()));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());

    const Theme themeEmpty = LegacyThemeDraft::light().setId(QStringLiteral("own-empty")).build();

    // Case 1: Theme-first -> borrow via effect() preserves ThemeManaged; takeOwnership() promotes.
    FilledButton btnThemeFirst;
    btnThemeFirst.setThemeContext(&ctx);
    showOffscreen(btnThemeFirst);

    ctx.themeManager().setTheme(themeA);
    SurfaceEffects* fx1 = btnThemeFirst.effects();
    SheenEffect* borrowed1 = fx1->effect<SheenEffect>();
    QVERIFY(borrowed1 != nullptr);
    QVERIFY(fx1->isThemeManaged<SheenEffect>());

    QVERIFY(fx1->takeOwnership<SheenEffect>());
    QVERIFY(!fx1->isThemeManaged<SheenEffect>());

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(fx1->effect<SheenEffect>(), borrowed1);
    QCOMPARE(borrowed1->color(), QColor(Qt::blue));
    QCOMPARE(borrowed1->duration(), 500);

    ctx.themeManager().setTheme(themeEmpty);
    QCOMPARE(fx1->effect<SheenEffect>(), borrowed1);

    // Case 2: Business-first -> add() marks ExplicitOwned; theme switch never overwrites or removes it.
    FilledButton btnBizFirst;
    btnBizFirst.setThemeContext(&ctx);
    showOffscreen(btnBizFirst);

    auto bizSheen = std::make_unique<SheenEffect>();
    bizSheen->setColor(QColor(Qt::cyan));
    bizSheen->setDuration(1200);
    bizSheen->setEnabled(true);
    SheenEffect* bizPtr = qobject_cast<SheenEffect*>(btnBizFirst.effects()->add(std::move(bizSheen)));
    QVERIFY(bizPtr != nullptr);
    QVERIFY(!btnBizFirst.effects()->isThemeManaged<SheenEffect>());

    ctx.themeManager().setTheme(themeA);
    QCOMPARE(btnBizFirst.effects()->effect<SheenEffect>(), bizPtr);
    QCOMPARE(bizPtr->color(), QColor(Qt::cyan));
    QCOMPARE(bizPtr->duration(), 1200);

    ctx.themeManager().setTheme(themeEmpty);
    QCOMPARE(btnBizFirst.effects()->effect<SheenEffect>(), bizPtr);
}

void TstEffectTheme::forwardingSetterFieldOverrideSeparation() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("fwd-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setColor(QColor(Qt::blue))
                        .setDuration(600)
                        .setAngle(10.0).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("fwd-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setColor(QColor(Qt::green))
                        .setDuration(900)
                        .setAngle(45.0).styleData()));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());

    const Theme themeNone = LegacyThemeDraft::light().setId(QStringLiteral("fwd-none")).build();

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    ctx.themeManager().setTheme(themeA);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::blue));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 600);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("angle")).toDouble(), 10.0);

    // Property override locks only color without taking ownership.
    button.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::red));
    QVERIFY(button.effects()->isThemeManaged<SheenEffect>());
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));

    // Switch to Theme B: color remains locked to red, while duration & angle inherit from Theme B.
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 900);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("angle")).toDouble(), 45.0);

    // Switch to Theme None: ThemeManaged instance is released, field override does not implicitly enable it.
    ctx.themeManager().setTheme(themeNone);
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(!button.effects()->isEnabled<SheenEffect>());
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));

    // Explicitly enabling rebuilds with schema defaults + preserved color override.
    button.effects()->setEnabled<SheenEffect>(true);
    QVERIFY(button.effects()->isEnabled<SheenEffect>());
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), SheenEffect::defaultDuration());

    // Switch back to Theme B, then reset effect overrides to restore Theme B's green color immediately.
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
    button.effects()->resetOverride<SheenEffect>();
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::green));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 900);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("angle")).toDouble(), 45.0);
}

void TstEffectTheme::explicitDisableDefersCreation() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("defer-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::magenta)).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    // Explicitly disabling an uncreated effect defers instantiation.
    button.effects()->setEnabled<SheenEffect>(false);
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);

    ctx.themeManager().setTheme(themeA);
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(!button.effects()->isEnabled<SheenEffect>());

    // Resetting effect overrides lets the active theme instantiate and enable it immediately.
    button.effects()->resetOverride<SheenEffect>();
    auto* sheen = button.effects()->effect<SheenEffect>();
    QVERIFY(sheen != nullptr);
    QVERIFY(sheen->isEnabled());
    QCOMPARE(sheen->color(), QColor(Qt::magenta));
}

void TstEffectTheme::oneShotRemoveVsPersistentSuppression() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("sup-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::blue)).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("sup-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::green)).styleData()));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    ctx.themeManager().setTheme(themeA);
    QVERIFY(button.effects()->effect<SheenEffect>() != nullptr);

    // One-shot remove() removes immediately; re-submitting the same theme reconciles and recreates it.
    QVERIFY(button.effects()->remove<SheenEffect>());
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    ctx.themeManager().setTheme(themeA);
    QVERIFY(button.effects()->effect<SheenEffect>() != nullptr);

    // One-shot clear() removes immediately; next sync recreates it.
    button.effects()->clear();
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    ctx.themeManager().setTheme(themeA);
    QVERIFY(button.effects()->effect<SheenEffect>() != nullptr);

    // Persistent suppression survives both same-snapshot re-sync and switching to another theme.
    button.effects()->suppress<SheenEffect>();
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    ctx.themeManager().setTheme(themeA);
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);
    ctx.themeManager().setTheme(themeB);
    QVERIFY(button.effects()->effect<SheenEffect>() == nullptr);

    // resetOverride clears suppression and restores Theme B's sheen immediately.
    button.effects()->resetOverride<SheenEffect>();
    auto* restored = button.effects()->effect<SheenEffect>();
    QVERIFY(restored != nullptr);
    QCOMPARE(restored->color(), QColor(Qt::green));
}

void TstEffectTheme::glassThemeIntegrationSameValueLockingAndDeferredRefresh() {
    ThemeContext ctx;

    LegacyThemeDraft builderOff = LegacyThemeDraft::light().setId(QStringLiteral("glass-off"));
    builderOff.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.glass().enabled = false;
        r.glass().blurRadius = 10.0;
    });
    const Theme themeOff = builderOff.build();

    LegacyThemeDraft builderGlass1 = LegacyThemeDraft::dark().setId(QStringLiteral("glass-1"));
    builderGlass1.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.glass().enabled = true;
        r.glass().blurRadius = 14.0;
        r.glass().tint = QColor(10, 20, 30, 80);
    });
    const Theme themeGlass1 = builderGlass1.build();

    LegacyThemeDraft builderGlass2 = LegacyThemeDraft::dark().setId(QStringLiteral("glass-2"));
    builderGlass2.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.glass().enabled = true;
        r.glass().blurRadius = 22.0;
        r.glass().tint = QColor(40, 50, 60, 96);
    });
    const Theme themeGlass2 = builderGlass2.build();

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    // Disabled glass theme must not allocate GlassSurface lazily.
    ctx.themeManager().setTheme(themeOff);
    QVERIFY(!button.effects()->hasGlass());
    QVERIFY(!button.effects()->isGlassEnabled());

    // Same-value locking on default blurRadius (6.0) without allocating GlassSurface before theme enables glass.
    button.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(6.0); });
    QVERIFY(!button.effects()->hasGlass());

    ctx.themeManager().setTheme(themeGlass1);
    QVERIFY(button.effects()->hasGlass());
    QVERIFY(button.effects()->isGlassEnabled());
    QCOMPARE(button.effects()->glassStyle().blurRadius, 6.0);
    QCOMPARE(button.effects()->glassStyle().tint, QColor(10, 20, 30, 80));

    // Clearing glass overrides restores Theme 1's blurRadius immediately.
    button.effects()->clearGlassOverrides();
    QCOMPARE(button.effects()->glassStyle().blurRadius, 14.0);

    // Deferred glass refresh ordering and stale-refresh discard across rapid switches.
    ctx.themeManager().setTheme(themeOff);
    QCoreApplication::processEvents();

    QWidget spyHost;
    showOffscreen(spyHost);
    GlassRefreshSpyAdapter spyAdapter;
    WidgetThemeSpec spySpec;
    spySpec.typeChain = QStringList{QStringLiteral("Button")};
    ThemeBinding spyBinding(&spyHost, spySpec, &spyAdapter, &ctx);

    QSignalSpy commitSpy(&ctx.themeManager(), &ThemeManager::commitCompleted);
    int refreshAtCommitTime = -1;
    connect(&ctx.themeManager(), &ThemeManager::commitCompleted, &spyHost, [&] {
        refreshAtCommitTime = spyAdapter.refreshCount;
    });

    // Rapid switch: Glass 1 -> Glass 2 before event loop processes deferred singleShot timers.
    ctx.themeManager().setTheme(themeGlass1);
    ctx.themeManager().setTheme(themeGlass2);
    QCOMPARE(commitSpy.count(), 2);
    QCOMPARE(refreshAtCommitTime, 0);
    QCOMPARE(spyAdapter.refreshCount, 0);

    QCoreApplication::processEvents();
    QCOMPARE(spyAdapter.refreshCount, 1);
    QCOMPARE(spyAdapter.lastRefreshedBlurRadius, 22.0);
}

void TstEffectTheme::dropShadowConflictAndSupportedTarget() {
    ThemeContext ctx;

    LegacyThemeDraft builder = LegacyThemeDraft::light().setId(QStringLiteral("shadow-test"));
    builder.rule(QStringLiteral("card"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(ShadowStyle()
                        .setBlurRadius(18.0)
                        .setOffset(QPointF(2.0, 6.0))
                        .setEdges(Qt::TopEdge | Qt::BottomEdge)
                        .setColor(QColor(12, 24, 36, 140)).styleData()));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());

    // Host supporting ShadowPatch rejects duplicate animatedwidgets.dropshadow in generic effect stack.
    StyleResolveInput conflictInput;
    conflictInput.target = StyleSelector::make(QStringLiteral("card"));
    conflictInput.globalTheme = theme.snapshot();
    conflictInput.effectSchemas = &ctx.effectSchemas();
    conflictInput.supportsShadowPatch = true;
    const StyleResolveResult conflictRes = StyleResolver::resolve(conflictInput);
    QVERIFY(!conflictRes.ok);
    QVERIFY(!conflictRes.errors.isEmpty());

    // Host without ShadowPatch resolves DropShadowEffect cleanly and applies QPointF + Qt::Edges.
    StyleResolveInput allowedInput = conflictInput;
    allowedInput.supportsShadowPatch = false;
    const StyleResolveResult allowedRes = StyleResolver::resolve(allowedInput);
    QVERIFY(allowedRes.ok);
    QCOMPARE(allowedRes.style.effects.size(), 1);

    auto effect = ctx.effectRegistry().createEffect(DropShadowEffect::staticEffectId());
    QVERIFY(effect != nullptr);
    QString err;
    QVERIFY(ctx.effectRegistry().applyProperties(effect.get(), allowedRes.style.effects.first().properties, &err));

    auto* shadow = qobject_cast<DropShadowEffect*>(effect.get());
    QVERIFY(shadow != nullptr);
    QCOMPARE(shadow->blurRadius(), 18.0);
    QCOMPARE(shadow->offset(), QPointF(2.0, 6.0));
    QCOMPARE(shadow->edges(), Qt::Edges(Qt::TopEdge | Qt::BottomEdge));
    QCOMPARE(shadow->color(), QColor(12, 24, 36, 140));
}

void TstEffectTheme::builderAddAndPatchEnabledMatrix() {
    // Add defaults to enabled, while a patch preserves an omitted enabled flag.
    const EffectSpec sheenAddDefault = LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::red)).styleData());
    const EffectSpec sheenPatchDefault = LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::red)).styleData(), EffectOperation::Patch);
    const EffectSpec sheenAddFalse = LegacyThemeDraft::effect(SheenStyle().styleData()).setEnabled(false);
    const EffectSpec sheenPatchFalse = LegacyThemeDraft::effect(SheenStyle().styleData(), EffectOperation::Patch).setEnabled(false);
    const EffectSpec sheenAddTrue = LegacyThemeDraft::effect(SheenStyle().styleData()).setEnabled(true);
    const EffectSpec sheenPatchTrue = LegacyThemeDraft::effect(SheenStyle().styleData(), EffectOperation::Patch).setEnabled(true);

    QCOMPARE(sheenAddDefault.operation, EffectOperation::Add);
    QCOMPARE(sheenAddDefault.enabled, std::optional<bool>(true));
    QCOMPARE(sheenPatchDefault.operation, EffectOperation::Patch);
    QVERIFY(!sheenPatchDefault.enabled.has_value());
    QCOMPARE(sheenAddFalse.enabled, std::optional<bool>(false));
    QCOMPARE(sheenPatchFalse.enabled, std::optional<bool>(false));
    QCOMPARE(sheenAddTrue.enabled, std::optional<bool>(true));
    QCOMPARE(sheenPatchTrue.enabled, std::optional<bool>(true));

    const EffectSpec spotAddDefault = LegacyThemeDraft::effect(SpotlightStyle().setRadius(90.0).styleData());
    const EffectSpec spotPatchDefault = LegacyThemeDraft::effect(SpotlightStyle().setRadius(90.0).styleData(), EffectOperation::Patch);
    const EffectSpec spotPatchFalse = LegacyThemeDraft::effect(SpotlightStyle().styleData(), EffectOperation::Patch).setEnabled(false);
    const EffectSpec spotPatchTrue = LegacyThemeDraft::effect(SpotlightStyle().styleData(), EffectOperation::Patch).setEnabled(true);
    QCOMPARE(spotAddDefault.enabled, std::optional<bool>(true));
    QVERIFY(!spotPatchDefault.enabled.has_value());
    QCOMPARE(spotPatchFalse.enabled, std::optional<bool>(false));
    QCOMPARE(spotPatchTrue.enabled, std::optional<bool>(true));

    const EffectSpec shadowAddDefault = LegacyThemeDraft::effect(ShadowStyle().setBlurRadius(10.0).styleData());
    const EffectSpec shadowPatchDefault = LegacyThemeDraft::effect(ShadowStyle().setBlurRadius(10.0).styleData(), EffectOperation::Patch);
    const EffectSpec shadowPatchFalse = LegacyThemeDraft::effect(ShadowStyle().styleData(), EffectOperation::Patch).setEnabled(false);
    const EffectSpec shadowPatchTrue = LegacyThemeDraft::effect(ShadowStyle().styleData(), EffectOperation::Patch).setEnabled(true);
    QCOMPARE(shadowAddDefault.enabled, std::optional<bool>(true));
    QVERIFY(!shadowPatchDefault.enabled.has_value());
    QCOMPARE(shadowPatchFalse.enabled, std::optional<bool>(false));
    QCOMPARE(shadowPatchTrue.enabled, std::optional<bool>(true));

    // End-to-end resolver check: patching color on a disabled sheen preserves enabled == false.
    ThemeContext ctx;
    LegacyThemeDraft baseBuilder = LegacyThemeDraft::light().setId(QStringLiteral("patch-base"));
    baseBuilder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::blue)).styleData()).setEnabled(false));
    });
    const Theme baseTheme = baseBuilder.build(&ctx.effectSchemas());
    QVERIFY(baseTheme.isValid());

    ThemePatch scopePatch;
    scopePatch.rule(QStringLiteral("button")).patchEffect(
        LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::red)).styleData(), EffectOperation::Patch));

    StyleResolveInput input;
    input.target = StyleSelector::make(QStringLiteral("button"));
    input.globalTheme = baseTheme.snapshot();
    input.effectSchemas = &ctx.effectSchemas();
    ScopeLayer layer;
    layer.mode = ScopeMode::Inherit;
    layer.fixedPatch = scopePatch;
    input.scopes.append(layer);

    const StyleResolveResult res = StyleResolver::resolve(input);
    QVERIFY(res.ok);
    QCOMPARE(res.style.effects.size(), 1);
    QCOMPARE(res.style.effects.first().enabled, false);
    QCOMPARE(res.style.effects.first().properties.value(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
}

void TstEffectTheme::atomicCommitRollbackOnFactoryFailure() {
    // S3-02: Factory returning null at commit time leaves failed button's surface & effects completely intact.
    ThemeContext ctx;
    bool failFactory = false;
    int factoryCalls = 0;
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.flaky"),
        [&]() -> std::unique_ptr<VisualEffect> {
            ++factoryCalls;
            if (failFactory)
                return {};
            return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.flaky"));
        }));

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("atomic-a"));
    builderA.rule(QStringLiteral("button:filled"), [](StyleRulePatch& r) {
        r.surface().cornerRadius = 8;
        r.surface().background.normal = SurfaceFill::solid(QColor(Qt::blue));
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::yellow)).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("atomic-b"));
    builderB.rule(QStringLiteral("button:filled"), [](StyleRulePatch& r) {
        r.surface().cornerRadius = 20;
        r.surface().background.normal = SurfaceFill::solid(QColor(Qt::red));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setRadius(100.0).styleData()));
    });
    builderB.rule(QStringLiteral("button:filled.faulty"), [](StyleRulePatch& r) {
        r.removeEffect(SpotlightEffect::staticEffectId());
        r.addEffect(EffectSpec::add(QStringLiteral("test.flaky")));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeB.isValid());

    FilledButton faultyBtn;
    faultyBtn.setStyleRole(QStringLiteral("faulty"));
    faultyBtn.setThemeContext(&ctx);
    showOffscreen(faultyBtn);

    FilledButton siblingBtn;
    siblingBtn.setThemeContext(&ctx);
    showOffscreen(siblingBtn);

    ctx.themeManager().setTheme(themeA);
    SheenEffect* originalSheen = faultyBtn.effects()->effect<SheenEffect>();
    QVERIFY(originalSheen != nullptr);
    QCOMPARE(faultyBtn.cornerRadius(), 8);
    QCOMPARE(faultyBtn.backgroundColor(ButtonState::Normal), QColor(Qt::blue));

    // Trigger factory failure on theme switch: faultyBtn must keep Theme A intact, siblingBtn commits Theme B.
    failFactory = true;
    const ThemeCommitReport failedReport = ctx.themeManager().setTheme(themeB);
    QVERIFY(failedReport.partialFailure);
    QCOMPARE(failedReport.failedCount, 1);
    QCOMPARE(failedReport.syncedCount, 1);

    QCOMPARE(siblingBtn.cornerRadius(), 20);
    QCOMPARE(siblingBtn.backgroundColor(ButtonState::Normal), QColor(Qt::red));
    QVERIFY(siblingBtn.effects()->effect<SpotlightEffect>() != nullptr);

    QCOMPARE(faultyBtn.cornerRadius(), 8);
    QCOMPARE(faultyBtn.backgroundColor(ButtonState::Normal), QColor(Qt::blue));
    QCOMPARE(faultyBtn.effects()->effect<SheenEffect>(), originalSheen);
    QVERIFY(faultyBtn.effects()->effect(QStringLiteral("test.flaky")) == nullptr);
    QVERIFY(faultyBtn.themeBinding()->isFailedForCurrentTarget());

    // Recover factory and retry: faultyBtn converges to Theme B, then switching back to A matches direct load.
    failFactory = false;
    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QVERIFY(!retryReport.partialFailure);
    QCOMPARE(retryReport.syncedCount, 1);
    QCOMPARE(faultyBtn.cornerRadius(), 20);
    QCOMPARE(faultyBtn.backgroundColor(ButtonState::Normal), QColor(Qt::red));
    QVERIFY(faultyBtn.effects()->effect(QStringLiteral("test.flaky")) != nullptr);
    QVERIFY(faultyBtn.effects()->effect<SheenEffect>() == nullptr);

    ctx.themeManager().setTheme(themeA);
    QCOMPARE(faultyBtn.cornerRadius(), 8);
    QCOMPARE(faultyBtn.backgroundColor(ButtonState::Normal), QColor(Qt::blue));
    QVERIFY(faultyBtn.effects()->effect<SheenEffect>() != nullptr);
    QVERIFY(faultyBtn.effects()->effect(QStringLiteral("test.flaky")) == nullptr);
}

void TstEffectTheme::commitStageTwoLayerRollbackOnWriteFailure() {
    // S3-02: Commit-stage setter rejection rolls back both intra-effect and cross-effect writes
    // before touching removals, mounts, ordering, or host button properties.
    ThemeContext ctx;
    bool rejectBeta = false;
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.first"),
        [] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.first")); }));
    QVERIFY(ctx.effectRegistry().registerEffect(
        RejectingWriteEffect::staticEffectId(),
        [&] { return std::make_unique<RejectingWriteEffect>(&rejectBeta); }));

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("rb-a"));
    builderA.rule(QStringLiteral("button:filled"), [](StyleRulePatch& r) {
        r.surface().cornerRadius = 8;
        r.surface().background.normal = SurfaceFill::solid(QColor(Qt::blue));
        r.addEffect(EffectSpec::add(QStringLiteral("test.first"))
                        .setZOrder(12)
                        .setProperty(QStringLiteral("strength"), 10)
                        .setProperty(QStringLiteral("tint"), QColor(Qt::blue)));
        r.addEffect(EffectSpec::add(RejectingWriteEffect::staticEffectId())
                        .setZOrder(18)
                        .setProperty(QStringLiteral("alpha"), 1)
                        .setProperty(QStringLiteral("beta"), 2));
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::yellow)).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());
    QVERIFY(themeA.isValid());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("rb-b"));
    builderB.rule(QStringLiteral("button:filled"), [](StyleRulePatch& r) {
        r.surface().cornerRadius = 20;
        r.surface().background.normal = SurfaceFill::solid(QColor(Qt::red));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setRadius(100.0).styleData()));
    });
    builderB.rule(QStringLiteral("button:filled.writefail"), [](StyleRulePatch& r) {
        r.removeEffect(SpotlightEffect::staticEffectId());
        r.addEffect(EffectSpec::add(QStringLiteral("test.first"))
                        .setZOrder(25)
                        .setEnabled(false)
                        .setProperty(QStringLiteral("strength"), 90)
                        .setProperty(QStringLiteral("tint"), QColor(Qt::yellow)));
        r.addEffect(EffectSpec::add(RejectingWriteEffect::staticEffectId())
                        .setZOrder(30)
                        .setProperty(QStringLiteral("alpha"), 50)
                        .setProperty(QStringLiteral("beta"), 60));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());
    QVERIFY(themeB.isValid());

    FilledButton failBtn;
    failBtn.setStyleRole(QStringLiteral("writefail"));
    failBtn.setThemeContext(&ctx);
    showOffscreen(failBtn);

    FilledButton siblingBtn;
    siblingBtn.setThemeContext(&ctx);
    showOffscreen(siblingBtn);

    ctx.themeManager().setTheme(themeA);
    auto* first = qobject_cast<RecordingOrderEffect*>(
        failBtn.effects()->effect(QStringLiteral("test.first")));
    auto* second = qobject_cast<RejectingWriteEffect*>(
        failBtn.effects()->effect(RejectingWriteEffect::staticEffectId()));
    SheenEffect* originalSheen = failBtn.effects()->effect<SheenEffect>();
    QVERIFY(first && second && originalSheen);

    // Enable runtime rejection on second->setBeta: first updates completely, second writes alpha=50 then fails beta=60.
    rejectBeta = true;
    const ThemeCommitReport failedReport = ctx.themeManager().setTheme(themeB);
    QVERIFY(failedReport.partialFailure);
    QCOMPARE(failedReport.failedCount, 1);
    QCOMPARE(failedReport.syncedCount, 1);

    // Sibling committed Theme B cleanly.
    QCOMPARE(siblingBtn.cornerRadius(), 20);
    QCOMPARE(siblingBtn.backgroundColor(ButtonState::Normal), QColor(Qt::red));
    QVERIFY(siblingBtn.effects()->effect<SpotlightEffect>() != nullptr);

    // Both intra-effect (second->alpha) and cross-effect (first->strength/tint/zOrder/enabled) rolled back cleanly,
    // sheen was not removed, and host button properties stayed at Theme A.
    QCOMPARE(second->alpha(), 1);
    QCOMPARE(second->beta(), 2);
    QCOMPARE(second->zOrder(), 18);
    QCOMPARE(first->strength(), 10);
    QCOMPARE(first->tint(), QColor(Qt::blue));
    QCOMPARE(first->zOrder(), 12);
    QVERIFY(first->isEnabled());
    QCOMPARE(failBtn.effects()->effect<SheenEffect>(), originalSheen);
    QCOMPARE(failBtn.cornerRadius(), 8);
    QCOMPARE(failBtn.backgroundColor(ButtonState::Normal), QColor(Qt::blue));

    // Path 1: switching back to A keeps consistent state; re-attempting B with rejectBeta cleared succeeds on retry.
    ctx.themeManager().setTheme(themeA);
    QCOMPARE(first->strength(), 10);
    QCOMPARE(second->alpha(), 1);

    ctx.themeManager().setTheme(themeB);
    QVERIFY(failBtn.themeBinding()->isFailedForCurrentTarget());
    rejectBeta = false;
    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QVERIFY(!retryReport.partialFailure);
    QCOMPARE(retryReport.syncedCount, 1);
    QCOMPARE(first->strength(), 90);
    QCOMPARE(first->tint(), QColor(Qt::yellow));
    QCOMPARE(first->zOrder(), 25);
    QVERIFY(!first->isEnabled());
    QCOMPARE(second->alpha(), 50);
    QCOMPARE(second->beta(), 60);
    QCOMPARE(second->zOrder(), 30);
    QVERIFY(failBtn.effects()->effect<SheenEffect>() == nullptr);
    QCOMPARE(failBtn.cornerRadius(), 20);
    QCOMPARE(failBtn.backgroundColor(ButtonState::Normal), QColor(Qt::red));
}

void TstEffectTheme::synchronousSlotRemovalTakeoverAndCoalescing() {
    // S3-03 & S3-08: Coalesced effectsChanged, actual synchronous removal in slot,
    // per-property stop on direct takeover, and safe same-ID replacement.
    ThemeContext ctx;
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.notify"),
        [] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.notify")); }));

    LegacyThemeDraft builderBoth = LegacyThemeDraft::light().setId(QStringLiteral("slot-both"));
    builderBoth.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::blue)).setDuration(400).setAngle(15.0).styleData()));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setRadius(100.0).setColor(QColor(Qt::green)).styleData()));
    });
    const Theme themeBoth = builderBoth.build(&ctx.effectSchemas());

    LegacyThemeDraft builderKeepSpot = LegacyThemeDraft::dark().setId(QStringLiteral("slot-keepspot"));
    builderKeepSpot.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::red)).setDuration(600).styleData()));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setRadius(100.0).setColor(QColor(Qt::green)).styleData()));
    });
    const Theme themeKeepSpot = builderKeepSpot.build(&ctx.effectSchemas());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    // Coalescing check (S3-08): mounting 2 effects + multi-property config emits effectsChanged once.
    QSignalSpy effectsSpy(button.effects(), &SurfaceEffects::effectsChanged);
    ctx.themeManager().setTheme(themeBoth);
    QCOMPARE(effectsSpy.count(), 1);

    // Synchronous removal of an existing Spotlight inside effectsChanged actually removes it,
    // leaves binding dirty (not swallowing callback topology change), and next sync restores it.
    bool removedInSlot = false;
    QMetaObject::Connection conn = connect(button.effects(), &SurfaceEffects::effectsChanged,
                                           &button, [&] {
        if (!removedInSlot)
            removedInSlot = button.effects()->remove<SpotlightEffect>();
    });
    ctx.themeManager().setTheme(themeKeepSpot);
    disconnect(conn);
    QVERIFY(removedInSlot);
    QVERIFY(button.effects()->effect<SpotlightEffect>() == nullptr);
    QVERIFY(button.themeBinding()->isDirty());

    ctx.themeManager().setTheme(themeKeepSpot);
    QVERIFY(button.effects()->effect<SpotlightEffect>() != nullptr);

    // Direct VisualEffect::changed slot taking ownership during strength write must stop tint, zOrder, and enabled writes.
    LegacyThemeDraft builderNotify1 = LegacyThemeDraft::light().setId(QStringLiteral("slot-n1"));
    builderNotify1.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        EffectSpec spec = EffectSpec::add(QStringLiteral("test.notify"));
        spec.setZOrder(15);
        spec.setProperty(QStringLiteral("tint"), QColor(Qt::blue));
        spec.setProperty(QStringLiteral("strength"), 20);
        r.addEffect(spec);
    });
    const Theme themeN1 = builderNotify1.build(&ctx.effectSchemas());

    LegacyThemeDraft builderNotify2 = LegacyThemeDraft::dark().setId(QStringLiteral("slot-n2"));
    builderNotify2.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        EffectSpec spec = EffectSpec::add(QStringLiteral("test.notify"));
        spec.setZOrder(99);
        spec.setEnabled(false);
        spec.setProperty(QStringLiteral("tint"), QColor(Qt::red));
        spec.setProperty(QStringLiteral("strength"), 80);
        r.addEffect(spec);
    });
    const Theme themeN2 = builderNotify2.build(&ctx.effectSchemas());

    // Passive takeover: business takes ownership on first property write (strength=80); tint stays Theme 1's blue.
    FilledButton takeoverBtn;
    takeoverBtn.setThemeContext(&ctx);
    showOffscreen(takeoverBtn);
    ctx.themeManager().setTheme(themeN1);
    auto* notifyEffect = qobject_cast<RecordingOrderEffect*>(
        takeoverBtn.effects()->effect(QStringLiteral("test.notify")));
    QVERIFY(notifyEffect != nullptr);

    connect(notifyEffect, &VisualEffect::changed, &takeoverBtn, [&] {
        takeoverBtn.effects()->takeOwnership(QStringLiteral("test.notify"));
    });
    ctx.themeManager().setTheme(themeN2);
    QVERIFY(!takeoverBtn.effects()->isThemeManaged(QStringLiteral("test.notify")));
    QCOMPARE(notifyEffect->strength(), 80);
    QCOMPARE(notifyEffect->tint(), QColor(Qt::blue));
    QCOMPARE(notifyEffect->zOrder(), 15);
    QVERIFY(notifyEffect->isEnabled());
    QVERIFY(takeoverBtn.themeBinding()->isDirty());

    // Active takeover + same-ID business replacement: business replaces effect with its own cyan instance during changed().
    FilledButton replaceBtn;
    replaceBtn.setThemeContext(&ctx);
    showOffscreen(replaceBtn);
    ctx.themeManager().setTheme(themeN1);
    auto* origEffect = qobject_cast<RecordingOrderEffect*>(
        replaceBtn.effects()->effect(QStringLiteral("test.notify")));
    QVERIFY(origEffect != nullptr);

    RecordingOrderEffect* bizRaw = nullptr;
    connect(origEffect, &VisualEffect::changed, &replaceBtn, [&] {
        auto biz = std::make_unique<RecordingOrderEffect>(QStringLiteral("test.notify"));
        biz->setTint(QColor(Qt::cyan));
        biz->setStrength(77);
        biz->setZOrder(42);
        biz->setEnabled(true);
        bizRaw = qobject_cast<RecordingOrderEffect*>(replaceBtn.effects()->add(std::move(biz)));
    });
    ctx.themeManager().setTheme(themeN2);
    QVERIFY(bizRaw != nullptr);
    QCOMPARE(replaceBtn.effects()->effect(QStringLiteral("test.notify")), bizRaw);
    QVERIFY(!replaceBtn.effects()->isThemeManaged(QStringLiteral("test.notify")));
    QCOMPARE(bizRaw->tint(), QColor(Qt::cyan));
    QCOMPARE(bizRaw->strength(), 77);
    QCOMPARE(bizRaw->zOrder(), 42);
    QVERIFY(bizRaw->isEnabled());
}

void TstEffectTheme::deferredCreationDirectEnableRestoresThemeAndGlass() {
    // S3-04 & S3-05: Direct manual enable after deferred creation merges active theme parameters & zOrder immediately.
    ThemeContext ctx;

    LegacyThemeDraft builder = LegacyThemeDraft::dark().setId(QStringLiteral("deferred-merge"));
    builder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.glass().enabled = false;
        r.glass().blurRadius = 22.0;
        r.glass().tint = QColor(12, 34, 56, 120);
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setColor(QColor(Qt::magenta))
                        .setDuration(1600)
                        .setAngle(45.0)
                        .setZOrder(35).styleData()));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle()
                        .setColor(QColor(Qt::cyan))
                        .setRadius(210.0)
                        .setZOrder(25).styleData()));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());
    QVERIFY(theme.isValid());

    // S3-04: Explicit disable before theme -> deferred -> direct enable restores full theme params & zOrder.
    FilledButton btnEffects;
    btnEffects.setThemeContext(&ctx);
    showOffscreen(btnEffects);
    btnEffects.effects()->setEnabled<SheenEffect>(false);
    btnEffects.effects()->setEnabled<SpotlightEffect>(false);

    ctx.themeManager().setTheme(theme);
    QVERIFY(btnEffects.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(btnEffects.effects()->effect<SpotlightEffect>() == nullptr);

    btnEffects.effects()->setEnabled<SheenEffect>(true);
    auto* sheen = btnEffects.effects()->effect<SheenEffect>();
    QVERIFY(sheen != nullptr);
    QVERIFY(sheen->isEnabled());
    QCOMPARE(sheen->color(), QColor(Qt::magenta));
    QCOMPARE(sheen->duration(), 1600);
    QCOMPARE(sheen->angle(), 45.0);
    QCOMPARE(sheen->zOrder(), 35);

    btnEffects.effects()->setEnabled<SpotlightEffect>(true);
    auto* spot = btnEffects.effects()->effect<SpotlightEffect>();
    QVERIFY(spot != nullptr);
    QVERIFY(spot->isEnabled());
    QCOMPARE(spot->color(), QColor(Qt::cyan));
    QCOMPARE(spot->radius(), 210.0);
    QCOMPARE(spot->zOrder(), 25);

    // Also verify color override combined with direct enable preserves user override + theme other fields.
    FilledButton btnOverrideEnable;
    btnOverrideEnable.effects()->setEnabled<SheenEffect>(false);
    btnOverrideEnable.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::yellow));
    btnOverrideEnable.setThemeContext(&ctx);
    showOffscreen(btnOverrideEnable);
    QVERIFY(btnOverrideEnable.effects()->effect<SheenEffect>() == nullptr);

    btnOverrideEnable.effects()->setEnabled<SheenEffect>(true);
    QCOMPARE(btnOverrideEnable.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::yellow));
    QCOMPARE(btnOverrideEnable.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 1600);
    QCOMPARE(btnOverrideEnable.effects()->property<SheenEffect>(QStringLiteral("angle")).toDouble(), 45.0);
    QCOMPARE(btnOverrideEnable.effects()->effect<SheenEffect>()->zOrder(), 35);

    // S3-05: Disabled glass theme avoids allocation; first setGlassEnabled(true) immediately merges full GlassStyle.
    FilledButton btnGlass;
    btnGlass.setThemeContext(&ctx);
    showOffscreen(btnGlass);
    ctx.themeManager().setTheme(theme);
    QVERIFY(!btnGlass.effects()->hasGlass());

    btnGlass.effects()->setGlassEnabled(true);
    QVERIFY(btnGlass.effects()->isGlassEnabled());
    QCOMPARE(btnGlass.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(btnGlass.effects()->glassStyle().tint, QColor(12, 34, 56, 120));

    // S3-05 + same-value lock + consecutive setters without intermediate re-theming.
    FilledButton btnGlassLocked;
    btnGlassLocked.setThemeContext(&ctx);
    showOffscreen(btnGlassLocked);
    QVERIFY(!btnGlassLocked.effects()->hasGlass());

    btnGlassLocked.effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(6.0); });
    QVERIFY(!btnGlassLocked.effects()->hasGlass());
    btnGlassLocked.effects()->setGlass([](GlassStyle& g) { g.setTint(QColor(Qt::red)); });
    btnGlassLocked.effects()->setGlassEnabled(true);
    QVERIFY(btnGlassLocked.effects()->isGlassEnabled());
    QCOMPARE(btnGlassLocked.effects()->glassStyle().blurRadius, 6.0);
    QCOMPARE(btnGlassLocked.effects()->glassStyle().tint, QColor(Qt::red));
}

void TstEffectTheme::suppressedAndFailedEnableBlocksDefaultCreation() {
    // S3-04: Persistent suppression and sync failure both block fallback default creation on set*Enabled(true).
    ThemeContext ctx;
    bool failFactory = false;
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.gatefail"),
        [&]() -> std::unique_ptr<VisualEffect> {
            if (failFactory)
                return {};
            return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.gatefail"));
        }));

    LegacyThemeDraft builderNormal = LegacyThemeDraft::light().setId(QStringLiteral("gate-normal"));
    builderNormal.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::magenta)).setDuration(1500).styleData()));
        r.addEffect(LegacyThemeDraft::effect(SpotlightStyle().setColor(QColor(Qt::cyan)).setRadius(180.0).styleData()));
    });
    const Theme themeNormal = builderNormal.build(&ctx.effectSchemas());

    LegacyThemeDraft builderWithFlaky = LegacyThemeDraft::dark().setId(QStringLiteral("gate-flaky"));
    builderWithFlaky.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::yellow)).setDuration(900).styleData()));
        r.addEffect(EffectSpec::add(QStringLiteral("test.gatefail")));
    });
    const Theme themeWithFlaky = builderWithFlaky.build(&ctx.effectSchemas());

    // Case 1: Persistent suppression blocks setEnabled(true) until resetOverride().
    FilledButton supBtn;
    supBtn.setThemeContext(&ctx);
    showOffscreen(supBtn);
    ctx.themeManager().setTheme(themeNormal);

    supBtn.effects()->suppress<SheenEffect>();
    supBtn.effects()->suppress<SpotlightEffect>();
    supBtn.effects()->setEnabled<SheenEffect>(true);
    supBtn.effects()->setEnabled<SpotlightEffect>(true);

    QVERIFY(supBtn.effects()->isSuppressed<SheenEffect>());
    QVERIFY(supBtn.effects()->isSuppressed<SpotlightEffect>());
    QVERIFY(supBtn.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(supBtn.effects()->effect<SpotlightEffect>() == nullptr);

    ctx.themeManager().setTheme(themeNormal);
    QVERIFY(supBtn.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(supBtn.effects()->effect<SpotlightEffect>() == nullptr);

    supBtn.effects()->resetOverride<SheenEffect>();
    supBtn.effects()->resetOverride<SpotlightEffect>();
    QVERIFY(supBtn.effects()->effect<SheenEffect>() != nullptr);
    QCOMPARE(supBtn.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::magenta));
    QCOMPARE(supBtn.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 1500);
    QVERIFY(supBtn.effects()->effect<SpotlightEffect>() != nullptr);
    QCOMPARE(supBtn.effects()->property<SpotlightEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::cyan));
    QCOMPARE(supBtn.effects()->property<SpotlightEffect>(QStringLiteral("radius")).toDouble(), 180.0);

    // Case 2: Sync failure on another effect blocks default Sheen instantiation during setEnabled(true).
    FilledButton failBtn;
    failBtn.effects()->setEnabled<SheenEffect>(false);
    failBtn.setThemeContext(&ctx);
    showOffscreen(failBtn);
    QVERIFY(failBtn.effects()->effect<SheenEffect>() == nullptr);

    failFactory = true;
    const ThemeCommitReport failReport = ctx.themeManager().setTheme(themeWithFlaky);
    QVERIFY(failReport.partialFailure);
    QVERIFY(failBtn.themeBinding()->isFailedForCurrentTarget());

    failBtn.effects()->setEnabled<SheenEffect>(true);
    QVERIFY(failBtn.themeBinding()->isFailedForCurrentTarget());
    QVERIFY(failBtn.effects()->effect<SheenEffect>() == nullptr);
    QVERIFY(failBtn.effects()->effect(QStringLiteral("test.gatefail")) == nullptr);

    // Fixing factory and retrying succeeds cleanly; then direct enable activates theme's yellow sheen.
    failFactory = false;
    const ThemeCommitReport retryReport = ctx.themeManager().retryFailedBindings();
    QVERIFY(!retryReport.partialFailure);
    QVERIFY(failBtn.effects()->effect(QStringLiteral("test.gatefail")) != nullptr);
    QVERIFY(failBtn.effects()->effect<SheenEffect>() == nullptr);

    failBtn.effects()->setEnabled<SheenEffect>(true);
    QVERIFY(failBtn.effects()->effect<SheenEffect>() != nullptr);
    QCOMPARE(failBtn.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::yellow));
    QCOMPARE(failBtn.effects()->property<SheenEffect>(QStringLiteral("duration")).toInt(), 900);
}

void TstEffectTheme::crossContextAndFactoryReplacementRebindsOrigin() {
    // S3-06: Switching contexts or replacing a factory with the same ID must swap the instance,
    // while registering an unrelated effect keeps the existing instance intact.
    ThemeContext ctxA;
    ThemeContext ctxB;
    int callsA = 0;
    int callsB = 0;
    int callsB2 = 0;

    QVERIFY(ctxA.effectRegistry().registerEffect(
        QStringLiteral("test.origin"),
        [&] {
            ++callsA;
            return std::make_unique<TaggedOriginEffect>(QStringLiteral("test.origin"), QStringLiteral("ctxA"));
        }));
    QVERIFY(ctxB.effectRegistry().registerEffect(
        QStringLiteral("test.origin"),
        [&] {
            ++callsB;
            return std::make_unique<TaggedOriginEffect>(QStringLiteral("test.origin"), QStringLiteral("ctxB"));
        }));

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("orig-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(EffectSpec::add(QStringLiteral("test.origin")).setProperty(QStringLiteral("level"), 5));
    });
    const Theme themeA = builderA.build(&ctxA.effectSchemas());
    ctxA.themeManager().setTheme(themeA);

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("orig-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(EffectSpec::add(QStringLiteral("test.origin")).setProperty(QStringLiteral("level"), 5));
    });
    const Theme themeB = builderB.build(&ctxB.effectSchemas());
    ctxB.themeManager().setTheme(themeB);

    FilledButton button;
    button.setThemeContext(&ctxA);
    showOffscreen(button);

    auto* instA = qobject_cast<TaggedOriginEffect*>(button.effects()->effect(QStringLiteral("test.origin")));
    QVERIFY(instA != nullptr);
    QCOMPARE(instA->tag(), QStringLiteral("ctxA"));

    // Move to ctxB with same ID and identical property value -> must create ctxB instance!
    button.setThemeContext(&ctxB);
    auto* instB = qobject_cast<TaggedOriginEffect*>(button.effects()->effect(QStringLiteral("test.origin")));
    QVERIFY(instB != nullptr);
    QCOMPARE(instB->tag(), QStringLiteral("ctxB"));
    QVERIFY(callsB >= 2); // 1 prototype + 1 mounted

    // Unregister and re-register same ID with a new factory in ctxB -> must replace with ctxB2 instance!
    QVERIFY(ctxB.effectRegistry().unregisterEffect(QStringLiteral("test.origin")));
    QVERIFY(ctxB.effectRegistry().registerEffect(
        QStringLiteral("test.origin"),
        [&] {
            ++callsB2;
            return std::make_unique<TaggedOriginEffect>(QStringLiteral("test.origin"), QStringLiteral("ctxB2"));
        }));
    ctxB.themeManager().setTheme(themeB);
    auto* instB2 = qobject_cast<TaggedOriginEffect*>(button.effects()->effect(QStringLiteral("test.origin")));
    QVERIFY(instB2 != nullptr);
    QCOMPARE(instB2->tag(), QStringLiteral("ctxB2"));
    const int callsBeforeUnrelated = callsB2;

    // Registering an unrelated effect in ctxB bumps registry revision but must preserve instB2 in place!
    QVERIFY(ctxB.effectRegistry().registerEffect(
        QStringLiteral("test.unrelated"),
        [] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.unrelated")); }));
    ctxB.themeManager().setTheme(themeB);
    auto* instAfterUnrelated = qobject_cast<TaggedOriginEffect*>(
        button.effects()->effect(QStringLiteral("test.origin")));
    QCOMPARE(instAfterUnrelated, instB2);
    QCOMPARE(callsB2, callsBeforeUnrelated);
}

void TstEffectTheme::invalidSetterAndRegistryValidationRejected() {
    // S3-07: Invalid property override value (invalid QColor) is rejected without poisoning overrides or future themes.
    ThemeContext ctx;
    LegacyThemeDraft builder = LegacyThemeDraft::light().setId(QStringLiteral("valid-sheen"));
    builder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::blue)).styleData()));
    });
    const Theme theme = builder.build(&ctx.effectSchemas());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    // Invalid color before effect creation must not poison future theme commit.
    QVERIFY(!button.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor()));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color"), SheenEffect::defaultColor()).value<QColor>(),
             SheenEffect::defaultColor());

    const ThemeCommitReport report1 = ctx.themeManager().setTheme(theme);
    QVERIFY(!report1.partialFailure);
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::blue));

    // Invalid color on existing effect must preserve previous valid color.
    QVERIFY(button.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::red)));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
    QVERIFY(!button.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor()));
    QCOMPARE(button.effects()->property<SheenEffect>(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));

    // S3-09: Registry rejects misspelled constraint keys, invalid default enum codes, and runtime mismatched IDs.
    QString err;
    QVERIFY(!ctx.effectRegistry().registerEffect(
        QStringLiteral("test.badconstraint"),
        [] { return std::make_unique<RecordingOrderEffect>(QStringLiteral("test.badconstraint")); },
        {{QStringLiteral("strenght"), EffectPropertyConstraint::range(0.0, 100.0)}},
        &err));
    QVERIFY(err.contains(QStringLiteral("strenght")));
    QVERIFY(err.contains(QStringLiteral("test.badconstraint")));

    err.clear();
    QVERIFY(!ctx.effectRegistry().registerEffect<InvalidEnumDefaultEffect>({}, &err));
    QVERIFY(!err.isEmpty());

    bool returnWrongId = false;
    QVERIFY(ctx.effectRegistry().registerEffect(
        QStringLiteral("test.mismatch"),
        [&]() -> std::unique_ptr<VisualEffect> {
            return std::make_unique<RecordingOrderEffect>(
                returnWrongId ? QStringLiteral("test.wrong") : QStringLiteral("test.mismatch"));
        }));
    returnWrongId = true;
    err.clear();
    QVERIFY(ctx.effectRegistry().createEffect(QStringLiteral("test.mismatch"), &err) == nullptr);
    QVERIFY(err.contains(QStringLiteral("test.wrong")));
}

void TstEffectTheme::runningAnimationContinuesAcrossAppearanceChange() {
    ThemeContext ctx;

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("anim-a"));
    builderA.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setTrigger(SheenStyle::Trigger::Manual)
                        .setColor(QColor(Qt::blue))
                        .setWidth(0.30)
                        .setDuration(1200).styleData()));
    });
    const Theme themeA = builderA.build(&ctx.effectSchemas());

    LegacyThemeDraft builderB = LegacyThemeDraft::dark().setId(QStringLiteral("anim-b"));
    builderB.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
        r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                        .setTrigger(SheenStyle::Trigger::Manual)
                        .setColor(QColor(Qt::red))
                        .setWidth(0.55)
                        .setDuration(1200).styleData()));
    });
    const Theme themeB = builderB.build(&ctx.effectSchemas());

    FilledButton button;
    button.setThemeContext(&ctx);
    showOffscreen(button);

    ctx.themeManager().setTheme(themeA);
    SheenEffect* sheen = button.effects()->effect<SheenEffect>();
    QVERIFY(sheen != nullptr);

    sheen->play();
    QTest::qWait(40);
    QVERIFY(sheen->isRunning());
    const qreal progressBefore = sheen->progress();
    QVERIFY(progressBefore > 0.0);

    // Appearance-only change must reuse exact instance and keep running animation advancing without reset.
    ctx.themeManager().setTheme(themeB);
    QCOMPARE(button.effects()->effect<SheenEffect>(), sheen);
    QVERIFY(sheen->isRunning());
    QVERIFY(sheen->progress() >= progressBefore);
    QCOMPARE(sheen->color(), QColor(Qt::red));
    QCOMPARE(sheen->width(), 0.55);
}

void TstEffectTheme::effectChangedDestroyingOrMutatingHostDuringCommitAndSetter() {
    ThemeContext ctx;

    auto makeSheenTheme = [&](const QString& id, const QColor& color, qreal width) {
        LegacyThemeDraft builder = LegacyThemeDraft::light().setId(id);
        builder.rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
            r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                            .setTrigger(SheenStyle::Trigger::Manual)
                            .setColor(color)
                            .setWidth(width)
                            .setDuration(400).styleData()));
        });
        return builder.build(&ctx.effectSchemas());
    };

    const Theme themeA = makeSheenTheme(QStringLiteral("lr02-a"), QColor(Qt::blue), 0.25);
    const Theme themeB = makeSheenTheme(QStringLiteral("lr02-b"), QColor(Qt::red), 0.50);
    QVERIFY(themeA.isValid() && themeB.isValid());
    ctx.themeManager().setTheme(themeA);

    // 1. Direct VisualEffect::changed slot destroys host during theme commit in-place update.
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        showOffscreen(*btn);
        QPointer<FilledButton> btnGuard(btn);
        SheenEffect* sheen = btn->effects()->effect<SheenEffect>();
        QVERIFY(sheen != nullptr);

        QObject::connect(sheen, &VisualEffect::changed, this,
                         [&]() {
                             if (btnGuard)
                                 delete btnGuard.data();
                         },
                         Qt::DirectConnection);

        const ThemeCommitReport report = ctx.themeManager().setTheme(themeB);
        QVERIFY(btnGuard.isNull());
        QVERIFY(!report.partialFailure);
    }

    // 2. Direct VisualEffect::changed slot destroys host during public setProperty() override.
    ctx.themeManager().setTheme(themeA);
    {
        auto* btn = new FilledButton();
        btn->setThemeContext(&ctx);
        showOffscreen(*btn);
        QPointer<FilledButton> btnGuard(btn);
        SheenEffect* sheen = btn->effects()->effect<SheenEffect>();
        QVERIFY(sheen != nullptr);

        QObject::connect(sheen, &VisualEffect::changed, this,
                         [&]() {
                             if (btnGuard)
                                 delete btnGuard.data();
                         },
                         Qt::DirectConnection);

        btn->effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::yellow));
        QVERIFY(btnGuard.isNull());
    }

    // 3. Direct VisualEffect::changed slot replaces the effect with a business-owned same-ID instance.
    ctx.themeManager().setTheme(themeA);
    {
        FilledButton btn;
        btn.setThemeContext(&ctx);
        showOffscreen(btn);
        SheenEffect* oldSheen = btn.effects()->effect<SheenEffect>();
        QVERIFY(oldSheen != nullptr);

        bool replaced = false;
        SheenEffect* businessSheen = nullptr;
        QObject::connect(oldSheen, &VisualEffect::changed, this,
                         [&]() {
                             if (replaced)
                                 return;
                             replaced = true;
                             auto custom = std::make_unique<SheenEffect>();
                             custom->setColor(QColor(Qt::cyan));
                             custom->setWidth(0.75);
                             businessSheen = custom.get();
                             btn.effects()->add(std::move(custom));
                         },
                         Qt::DirectConnection);

        ctx.themeManager().setTheme(themeB);
        QVERIFY(replaced);
        QCOMPARE(btn.effects()->effect<SheenEffect>(), businessSheen);
        QCOMPARE(businessSheen->color(), QColor(Qt::cyan));
        QCOMPARE(businessSheen->width(), 0.75);
    }
}

void TstEffectTheme::nestedSamePropertySetterPreservesInnermostOverrideAndRollback() {
    ThemeContext ctx;

    auto makeSheenTheme = [&](const QString& id, const QColor& color) {
        LegacyThemeDraft builder = LegacyThemeDraft::light().setId(id);
        builder.rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
            r.addEffect(LegacyThemeDraft::effect(SheenStyle()
                            .setTrigger(SheenStyle::Trigger::Manual)
                            .setColor(color)
                            .setDuration(300).styleData()));
        });
        return builder.build(&ctx.effectSchemas());
    };

    const Theme themeA = makeSheenTheme(QStringLiteral("lr07-a"), QColor(Qt::blue));
    const Theme themeB = makeSheenTheme(QStringLiteral("lr07-b"), QColor(Qt::magenta));
    QVERIFY(themeA.isValid() && themeB.isValid());
    ctx.themeManager().setTheme(themeA);

    // 1. Nested same-property setter: outer setProperty(red) triggers slot calling setProperty(green).
    {
        FilledButton btn;
        btn.setThemeContext(&ctx);
        showOffscreen(btn);
        SheenEffect* sheen = btn.effects()->effect<SheenEffect>();
        QVERIFY(sheen != nullptr);

        bool nestedFired = false;
        QMetaObject::Connection conn = QObject::connect(
            sheen, &VisualEffect::changed, this,
            [&]() {
                if (!nestedFired && sheen->color() == QColor(Qt::red)) {
                    nestedFired = true;
                    btn.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::green));
                }
            },
            Qt::DirectConnection);

        btn.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::red));
        QObject::disconnect(conn);

        QVERIFY(nestedFired);
        QCOMPARE(sheen->color(), QColor(Qt::green));
        // Subsequent theme switch must preserve innermost override (green), not outer (red).
        ctx.themeManager().setTheme(themeB);
        QCOMPARE(sheen->color(), QColor(Qt::green));
    }

    // 2. Nested resetOverride during outer setProperty(red) must not be overwritten back to red.
    ctx.themeManager().setTheme(themeA);
    {
        FilledButton btn;
        btn.setThemeContext(&ctx);
        showOffscreen(btn);
        SheenEffect* sheen = btn.effects()->effect<SheenEffect>();
        QVERIFY(sheen != nullptr);

        bool resetFired = false;
        QMetaObject::Connection conn = QObject::connect(
            sheen, &VisualEffect::changed, this,
            [&]() {
                if (!resetFired && sheen->color() == QColor(Qt::red)) {
                    resetFired = true;
                    btn.effects()->resetOverride<SheenEffect>();
                }
            },
            Qt::DirectConnection);

        btn.effects()->setProperty<SheenEffect>(QStringLiteral("color"), QColor(Qt::red));
        QObject::disconnect(conn);

        QVERIFY(resetFired);
        ctx.themeManager().setTheme(themeB);
        QCOMPARE(sheen->color(), QColor(Qt::magenta));
    }
}

void TstEffectTheme::resetOverridesBatchAndReentrancySafe() {
    // FX-01: No active theme; two theme-managed effects created via setEnabled<T>(true) plus one explicit effect.
    // A direct slot on effectsChanged deletes the second effect during resetOverrides() and must observe a single
    // complete batch removal without dereferencing freed pointers, while preserving explicit-owned effects.
    ThemeContext ctx;
    FilledButton btn;
    btn.setThemeContext(&ctx);
    showOffscreen(btn);

    btn.effects()->setEnabled<SheenEffect>(true);
    btn.effects()->setEnabled<SpotlightEffect>(true);
    auto* custom = btn.effects()->add(std::make_unique<RecordingOrderEffect>(QStringLiteral("test.explicit")));
    QVERIFY(custom != nullptr);
    QVERIFY(btn.effects()->has<SheenEffect>());
    QVERIFY(btn.effects()->has<SpotlightEffect>());
    QVERIFY(btn.effects()->isThemeManaged<SheenEffect>());
    QVERIFY(btn.effects()->isThemeManaged<SpotlightEffect>());
    QVERIFY(!btn.effects()->isThemeManaged(QStringLiteral("test.explicit")));

    int signalCount = 0;
    bool observedBothRemoved = false;
    QMetaObject::Connection conn = QObject::connect(
        btn.effects(), &SurfaceEffects::effectsChanged, this,
        [&]() {
            ++signalCount;
            observedBothRemoved = !btn.effects()->has<SheenEffect>() && !btn.effects()->has<SpotlightEffect>();
            btn.effects()->remove<SpotlightEffect>();
        },
        Qt::DirectConnection);

    btn.effects()->resetOverrides();
    QObject::disconnect(conn);

    QCOMPARE(signalCount, 1);
    QVERIFY(observedBothRemoved);
    QVERIFY(!btn.effects()->has<SheenEffect>());
    QVERIFY(!btn.effects()->has<SpotlightEffect>());
    QVERIFY(btn.effects()->has(QStringLiteral("test.explicit")));
}

void TstEffectTheme::clearThemeManagedEffectsZeroMatchPreservesExplicitAndProtected() {
    // FX-08 Case 1: Only explicit-owned effect + deferred disable override -> resetOverrides() must keep
    // exact pointer, ownership, order, topology version, and emit zero effectsChanged signals.
    {
        FilledButton btn;
        SheenEffect* explicitSheen = btn.effects()->add<SheenEffect>();
        QVERIFY(explicitSheen != nullptr);
        QPointer<SheenEffect> sheenGuard(explicitSheen);
        auto* explicitCustom = qobject_cast<RecordingOrderEffect*>(
            btn.effects()->add(std::make_unique<RecordingOrderEffect>(QStringLiteral("test.order"))));
        QVERIFY(explicitCustom != nullptr);
        QPointer<RecordingOrderEffect> customGuard(explicitCustom);

        // Deferred disable records an override without creating a theme-managed instance.
        btn.effects()->setEnabled<SpotlightEffect>(false);

        auto* pipeline = btn.findChild<SurfacePipeline*>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(pipeline != nullptr);
        const quint64 beforeVersion = pipeline->effectTopologyVersion();
        QSignalSpy spy(btn.effects(), &SurfaceEffects::effectsChanged);

        btn.effects()->resetOverrides();

        QCOMPARE(spy.count(), 0);
        QCOMPARE(pipeline->effectTopologyVersion(), beforeVersion);
        QVERIFY(!sheenGuard.isNull());
        QVERIFY(!customGuard.isNull());
        QCOMPARE(btn.effects()->effect<SheenEffect>(), explicitSheen);
        QCOMPARE(btn.effects()->effect(QStringLiteral("test.order")), explicitCustom);
        const QVector<VisualEffect*> order = btn.effects()->all();
        QCOMPARE(order.size(), 2);
        QCOMPARE(order.at(0), explicitSheen);
        QCOMPARE(order.at(1), explicitCustom);
        QVERIFY(!btn.effects()->isThemeManaged<SheenEffect>());
        QVERIFY(!btn.effects()->isThemeManaged(QStringLiteral("test.order")));
    }

    // FX-08 Case 2: Only protected built-in DropShadowEffect on ShadowWidget + deferred disable.
    {
        ShadowWidget shadowWidget;
        DropShadowEffect* shadow = shadowWidget.effects()->effect<DropShadowEffect>();
        QVERIFY(shadow != nullptr);
        QPointer<DropShadowEffect> shadowGuard(shadow);

        shadowWidget.effects()->setEnabled<SheenEffect>(false);

        auto* pipeline = shadowWidget.findChild<SurfacePipeline*>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(pipeline != nullptr);
        const quint64 beforeVersion = pipeline->effectTopologyVersion();
        QSignalSpy spy(shadowWidget.effects(), &SurfaceEffects::effectsChanged);

        shadowWidget.effects()->resetOverrides();

        QCOMPARE(spy.count(), 0);
        QCOMPARE(pipeline->effectTopologyVersion(), beforeVersion);
        QVERIFY(!shadowGuard.isNull());
        QCOMPARE(shadowWidget.effects()->effect<DropShadowEffect>(), shadow);
    }

    // FX-08 Case 3: Mixed ownership -> removes only theme-managed, preserves explicit-owned & protected.
    {
        ShadowWidget shadowWidget;
        DropShadowEffect* shadow = shadowWidget.effects()->effect<DropShadowEffect>();
        SheenEffect* explicitSheen = shadowWidget.effects()->add<SheenEffect>();
        shadowWidget.effects()->setEnabled<SpotlightEffect>(true);
        QVERIFY(shadow && explicitSheen);
        QVERIFY(shadowWidget.effects()->has<SpotlightEffect>());
        QVERIFY(shadowWidget.effects()->isThemeManaged<SpotlightEffect>());

        QSignalSpy spy(shadowWidget.effects(), &SurfaceEffects::effectsChanged);
        shadowWidget.effects()->resetOverrides();

        QCOMPARE(spy.count(), 1);
        QCOMPARE(shadowWidget.effects()->effect<DropShadowEffect>(), shadow);
        QCOMPARE(shadowWidget.effects()->effect<SheenEffect>(), explicitSheen);
        QVERIFY(!shadowWidget.effects()->has<SpotlightEffect>());
    }
}

void TstEffectTheme::suppressUpdatesTopologyBeforeSignalAndSurvivesHostDestruction() {
    // FX-02 Path A: direct slot on effectsChanged destroys host during suppress<T>().
    {
        ThemeContext ctx;
        LegacyThemeDraft builder = LegacyThemeDraft::light().setId(QStringLiteral("fx02-a"));
        builder.rule(QStringLiteral("button"), [](StyleRulePatch& r) {
            r.addEffect(LegacyThemeDraft::effect(SheenStyle().setColor(QColor(Qt::white)).setDuration(400).styleData()));
        });
        ctx.themeManager().setTheme(builder.build(&ctx.effectSchemas()));

        auto* btn = new FilledButton;
        QPointer<FilledButton> guard(btn);
        btn->setThemeContext(&ctx);
        showOffscreen(*btn);
        QVERIFY(btn->effects()->has<SheenEffect>());

        bool destroyedInSlot = false;
        QObject::connect(
            btn->effects(), &SurfaceEffects::effectsChanged, this,
            [&]() {
                if (!destroyedInSlot) {
                    destroyedInSlot = true;
                    delete btn;
                }
            },
            Qt::DirectConnection);

        btn->effects()->suppress<SheenEffect>();
        QVERIFY(destroyedInSlot);
        QVERIFY(guard.isNull());
    }

    // FX-02 Path B: direct slot on SurfacePipeline::effectsChanged observes updated topology version & suppression.
    {
        QWidget host;
        SurfacePipeline pipeline(&host);
        pipeline.addThemeManagedEffect(std::make_unique<SheenEffect>());
        const quint64 beforeVersion = pipeline.effectTopologyVersion();

        quint64 versionInSlot = 0;
        bool suppressedInSlot = false;
        bool mountedInSlot = true;
        QObject::connect(
            &pipeline, &SurfacePipeline::effectsChanged, this,
            [&]() {
                versionInSlot = pipeline.effectTopologyVersion();
                suppressedInSlot = pipeline.isThemeEffectSuppressed(SheenEffect::staticEffectId());
                mountedInSlot = pipeline.effect(SheenEffect::staticEffectId()) != nullptr;
            },
            Qt::DirectConnection);

        pipeline.suppressThemeEffect(SheenEffect::staticEffectId());
        QVERIFY(versionInSlot > beforeVersion);
        QCOMPARE(versionInSlot, pipeline.effectTopologyVersion());
        QVERIFY(suppressedInSlot);
        QVERIFY(!mountedInSlot);
    }
}

void TstEffectTheme::protectedDropShadowRejectsTemplateAdd() {
    // FX-03: ShadowWidget protects its built-in DropShadowEffect from template add<T>() and add<T>(fn).
    ShadowWidget widget;
    QVERIFY(widget.effects()->has<DropShadowEffect>());
    QCOMPARE(widget.effects()->add<DropShadowEffect>(), nullptr);

    int callbackRuns = 0;
    DropShadowEffect* added = widget.effects()->add<DropShadowEffect>([&](DropShadowEffect&) {
        ++callbackRuns;
    });
    QCOMPARE(added, nullptr);
    QCOMPARE(callbackRuns, 0);

    // Non-protected effects still create and configure normally.
    SheenEffect* sheen = widget.effects()->add<SheenEffect>([](SheenEffect& s) {
        s.setDuration(777);
    });
    QVERIFY(sheen != nullptr);
    QCOMPARE(sheen->duration(), 777);
}

void TstEffectTheme::deferredSetPropertyAndSchemaValidationConsistentAcrossWidgets() {
    // FX-05: Button, SpinBox, and DoubleSpinBox share identical deferred setProperty and schema validation.
    FilledButton button;
    SpinBox spinBox;
    DoubleSpinBox doubleSpinBox;

    for (SurfaceEffects* fx : {button.effects(), spinBox.effects(), doubleSpinBox.effects()}) {
        // Deferred configure before enable.
        QVERIFY(fx->setProperty<SheenEffect>(QStringLiteral("duration"), 1200));
        QCOMPARE(fx->property<SheenEffect>(QStringLiteral("duration")).toInt(), 1200);
        fx->setEnabled<SheenEffect>(true);
        QVERIFY(fx->isEnabled<SheenEffect>());
        QVERIFY(fx->effect<SheenEffect>() != nullptr);
        QCOMPARE(fx->effect<SheenEffect>()->duration(), 1200);

        // Schema validation rejects invalid values consistently even when mounted.
        QVERIFY(!fx->setProperty<SheenEffect>(QStringLiteral("trigger"), QStringLiteral("InvalidTrigger")));
        QVERIFY(!fx->setProperty<SheenEffect>(QStringLiteral("color"), QColor()));
        QVERIFY(!fx->setProperty<SheenEffect>(QStringLiteral("duration"), QStringLiteral("not-a-number")));
        QVERIFY(!fx->setProperty<SheenEffect>(QStringLiteral("nonExistentProp"), 42));
        QCOMPARE(fx->effect<SheenEffect>()->duration(), 1200);

        // Unregistered custom effect still allows direct Q_PROPERTY writes when mounted.
        auto* custom = qobject_cast<RecordingOrderEffect*>(
            fx->add(std::make_unique<RecordingOrderEffect>(QStringLiteral("test.unregistered"))));
        QVERIFY(custom != nullptr);
        QVERIFY(fx->setProperty(QStringLiteral("test.unregistered"), QStringLiteral("strength"), 77));
        QCOMPARE(custom->strength(), 77);
    }
}

void TstEffectTheme::glassSingleFieldLockAndInheritResetWhenAlreadyEnabled() {
    // S03: Single-field GlassStyle callback edits lock only the touched field, allow other fields to inherit
    // across theme switches, and restore theme inheritance per field via setXxx(Inherit).
    ThemeContext ctx;
    const QColor tintA(0x44, 0x55, 0x66, 0x80);
    const QColor tintB(0x77, 0x88, 0x99, 0xcc);
    const QColor customTint(0x11, 0x22, 0x33, 0xaa);

    LegacyThemeDraft builderA = LegacyThemeDraft::light().setId(QStringLiteral("s03-glass-a"));
    builderA.rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
        r.glass().enabled = true;
        r.glass().blurRadius = 12.0;
        r.glass().tint = tintA;
    });
    Theme themeA = builderA.build(&ctx.effectSchemas());

    LegacyThemeDraft builderB = LegacyThemeDraft::light().setId(QStringLiteral("s03-glass-b"));
    builderB.rule(QStringLiteral("button"), [&](StyleRulePatch& r) {
        r.glass().enabled = true;
        r.glass().blurRadius = 22.0;
        r.glass().tint = tintB;
    });
    Theme themeB = builderB.build(&ctx.effectSchemas());

    ctx.themeManager().setTheme(themeA);
    FilledButton btn;
    btn.setThemeContext(&ctx);
    showOffscreen(btn);

    QVERIFY(btn.effects()->isGlassEnabled());
    QCOMPARE(btn.effects()->glassStyle().blurRadius, 12.0);
    QCOMPARE(btn.effects()->glassStyle().tint, tintA);

    // Override tint via GlassStyle fluent setter -> blurRadius continues inheriting across theme switches.
    btn.effects()->setGlass([&](GlassStyle& g) {
        g.setTint(customTint);
    });
    QCOMPARE(btn.effects()->glassStyle().tint, customTint);

    ctx.themeManager().setTheme(themeB);
    QCOMPARE(btn.effects()->glassStyle().blurRadius, 22.0);
    QCOMPARE(btn.effects()->glassStyle().tint, customTint);

    // Clearing tint back to Inherit restores Theme B's tint immediately while keeping blurRadius locked if set.
    btn.effects()->setGlass([](GlassStyle& g) {
        g.setTint(Inherit).setBlurRadius(18.0);
    });
    QCOMPARE(btn.effects()->glassStyle().tint, tintB);
    QCOMPARE(btn.effects()->glassStyle().blurRadius, 18.0);
}

QTEST_MAIN(TstEffectTheme)
#include "tsteffecttheme.moc"
