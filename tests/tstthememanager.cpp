#include "animatedwidgets/buttons/buttonrenderer.h"
#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/theme/customstyles.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/spotlightstyle.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/themepresets.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QColor>
#include <QEasingCurve>
#include <QPointer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <functional>
#include <memory>

using namespace animatedwidgets;

namespace {

class NarrowSchemaTestEffect final : public VisualEffect {
    Q_OBJECT
    Q_PROPERTY(int strength READ strength WRITE setStrength)

public:
    explicit NarrowSchemaTestEffect(QObject* parent = nullptr)
        : VisualEffect(parent)
    {
    }

    static QString staticEffectId() {
        return QStringLiteral("test.s04.narrow");
    }

    QString effectId() const override {
        return staticEffectId();
    }

    RenderPasses renderPasses() const override {
        return RenderPass::Foreground;
    }

    void paint(QPainter&, RenderPass, const SurfaceGeometry&) const override {
    }

    int strength() const {
        return m_strength;
    }

    void setStrength(int value) {
        m_strength = value;
    }

private:
    int m_strength = 10;
};

class BadgeButton : public FilledButton {
    Q_OBJECT
    Q_PROPERTY(QColor badgeColor MEMBER badgeColor)
    Q_PROPERTY(int badgeRadius MEMBER badgeRadius)
    AW_STYLE_NAME("BadgeButton")
    AW_STYLE_PROPERTIES(badgeColor, badgeRadius)
    AW_STYLE_STATE_PROPERTIES(badgeColor)

public:
    using FilledButton::FilledButton;
    QColor badgeColor;
    int badgeRadius = 0;
};

class ThirdPartyCard : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QColor backgroundColor MEMBER backgroundColor)
    Q_PROPERTY(int cornerRadius MEMBER cornerRadius)

public:
    QColor backgroundColor;
    int cornerRadius = 3;
};

class BadgeButtonStyle : public CustomWidgetStyle<BadgeButton, BadgeButtonStyle> {
public:
    AW_STYLE_PROPERTY(QColor, BadgeColor, badgeColor)
    AW_STYLE_PROPERTY(int, BadgeRadius, badgeRadius)
};

class StrengthStyle : public CustomEffectStyle<NarrowSchemaTestEffect, StrengthStyle> {
public:
    AW_STYLE_PROPERTY(int, Strength, strength)
};

class CustomRenderer : public ButtonRenderer {
};

class OtherRenderer : public ButtonRenderer {
};

class WorkerThread final : public QThread {
public:
    explicit WorkerThread(std::function<void()> fn)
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

class ThemeManagerTest : public QObject {
    Q_OBJECT

private slots:
    void initialStateAndThemeValueSemantics();
    void batchImportExportAndDeferredValidation();
    void customStyleCatalogAndRegistration();
    void registryOrderCaseSensitivityUnicodeAndCopyIsolation();
    void applicationSourceAndSameNamePreviewIsolation();
    void removeClearAndResetSemantics();
    void validationFailuresAndInvalidThemeRejection();
    void offThreadCallsRejectedWithoutSideEffects();
    void reentrantThemeAddedAndFifoOrderingWithTargetRecheck();
    void reentrantThemeUpdatedSameNamePreviewIsolation();
    void reentrantThemeChangedSwitchAndRemoveCurrentTheme();
    void reentrantCallbackDestroyingThemeContext();
    void reentrantQueuedEmptyRetryDoesNotLoopAndPreservesFifo();
    void setThemeByNameRevalidatesAgainstCurrentEffectSchema();
    void externalRawStringBufferMutationCannotCorruptAssociationOrQueue();
    void dualThemeContextStrictIsolation();
    void rendererRefRegistryLookupAndCommitScopeNullHandling();
};

void ThemeManagerTest::batchImportExportAndDeferredValidation() {
    ThemeContext context;
    auto& manager = context.themeManager();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto ocean = QStringLiteral("Ocean");
    const auto original = Theme::create(ocean).setCornerRadius(7);
    const auto preview = Theme::create(ocean).setCornerRadius(11);
    QVERIFY(manager.addTheme(original).ok);
    QVERIFY(manager.setTheme(preview).ok);
    const auto revision = manager.revision();
    QFile invalid(dir.filePath(QStringLiteral("a.json")));
    QVERIFY(invalid.open(QIODevice::WriteOnly));
    QVERIFY(invalid.write(R"({"version":2,"name":"Ocean","cornerRadius":-1})") > 0);
    invalid.close();
    const auto other = Theme::create(QStringLiteral("a/b"));
    QVERIFY(other.save(dir.filePath(QStringLiteral("b.json"))));
    QVERIFY(Theme::create(QStringLiteral("A_B")).save(dir.filePath(QStringLiteral("c.JSON"))));
    QVERIFY(dir.isValid() && QDir(dir.path()).mkdir(QStringLiteral("child")));
    const auto report = manager.loadThemes(dir.path());
    QVERIFY(!report.ok);
    QCOMPARE(report.errors.size(), 1);
    QCOMPARE(report.skipped.size(), 1);
    QCOMPARE(report.succeededNames, (QStringList{other.name(), QStringLiteral("A_B")}));
    QCOMPARE(manager.theme(ocean).value(), original);
    QCOMPARE(manager.revision(), revision);
    QVERIFY(Theme::create(ocean).setCornerRadius(15).save(invalid.fileName()));
    QVERIFY(manager.loadTheme(invalid.fileName()).ok);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 11);
    QCOMPARE(manager.revision(), revision);
    const auto saved = manager.saveThemes(dir.filePath(QStringLiteral("export")));
    QVERIFY(saved.ok);
    QCOMPARE(saved.exportedFiles.size(), 3);
    QVERIFY(saved.exportedFiles.value(other.name()).toCaseFolded()
            != saved.exportedFiles.value(QStringLiteral("A_B")).toCaseFolded());
    for (auto it = saved.exportedFiles.cbegin(); it != saved.exportedFiles.cend(); ++it)
        QCOMPARE(Theme::load(it.value()).name(), it.key());

    const auto late = Theme::fromJson(R"({"version":2,"name":"late","widgets":{"Badge":{"badgeRadius":7}}})");
    QVERIFY(late.isValid());
    QVERIFY(context.registerWidgetStyle<BadgeButton>(QStringLiteral("Badge"), {},
        {{QStringLiteral("badgeRadius"), WidgetPropertyRange{0, 12}}}));
    QVERIFY(manager.addTheme(late).ok);
    const auto bad = Theme::fromJson(R"({"version":2,"name":"late","widgets":{"Badge":{"badgeRadius":13}}})");
    QVERIFY(!manager.addTheme(bad).ok);
    QCOMPARE(manager.theme(late.name()).value(), late);
    ThemeLoadError issue;
    QVERIFY(!Theme::fromJson(R"({"version":2,"name":"duplicate","widgets":{"Badge":{},"BadgeButton":{}}})",
                            context.codecContext(), &issue).isValid());
    QCOMPARE(issue.path, QStringLiteral("widgets.BadgeButton"));
}

void ThemeManagerTest::initialStateAndThemeValueSemantics() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QVERIFY(manager.themeNames().isEmpty());
    QVERIFY(!manager.currentTheme().has_value());
    QVERIFY(manager.currentThemeName().isEmpty());
    QVERIFY(!manager.currentSnapshot());
    QCOMPARE(manager.revision(), quint64(0));

    // Invalid names produce invalid Theme values.
    QVERIFY(!Theme().isValid());
    QVERIFY(!Theme::create(QString()).isValid());
    QVERIFY(!Theme::create(QStringLiteral("   \t\n ")).isValid());

    // Blank named theme preserves trimmed Unicode name and Unspecified color scheme.
    Theme ocean = Theme::create(QStringLiteral("  深海 Ocean  "));
    QVERIFY(ocean.isValid());
    QCOMPARE(ocean.name(), QStringLiteral("深海 Ocean"));
    QCOMPARE(ocean.colorScheme(), ColorScheme::Unspecified);
    QVERIFY(!ocean.hasNativeStyleSheet());

    ocean.setColorScheme(ColorScheme::Dark)
        .setBackgroundColor(QColor(QStringLiteral("#0f172a")))
        .setSurfaceColor(QColor(QStringLiteral("#1e293b")))
        .setAccentColor(QColor(QStringLiteral("#0ea5e9")))
        .setTextColor(QColor(QStringLiteral("#f8fafc")))
        .setBorderColor(QColor(QStringLiteral("#334155")))
        .setSuccessColor(QColor(QStringLiteral("#22c55e")))
        .setWarningColor(QColor(QStringLiteral("#f59e0b")))
        .setErrorColor(QColor(QStringLiteral("#ef4444")))
        .setCornerRadius(10)
        .setBorderWidth(1.5)
        .setAnimationDuration(220)
        .setEasingCurve(QEasingCurve::OutCubic)
        .setHoverIntensity(-0.15)
        .setPressedIntensity(-0.30)
        .setCheckedIntensity(-0.20)
        .setDisabledOpacity(0.45)
        .setNativeStyleSheet(QStringLiteral("QLabel { color: #f8fafc; }"));

    ocean.hover().setAccentColor(QColor(QStringLiteral("#38bdf8")));
    ocean.add(FilledButtonStyle(QStringLiteral("danger")).setBackgroundColor(QColor(QStringLiteral("#dc2626"))));
    ocean.add(GlassStyle().setBlurRadius(16.0));
    ocean.disable<SheenStyle>();

    QVERIFY(ocean.contains<FilledButtonStyle>(QStringLiteral("danger")));
    QVERIFY(ocean.contains<GlassStyle>());
    QVERIFY(ocean.contains<SheenStyle>());

    // Derived copy and snapshot isolation.
    const ThemeSnapshotPtr snapBefore = ocean.snapshot();
    Theme derived = Theme::create(QStringLiteral("Derived"), ocean);
    QVERIFY(derived.isValid());
    QCOMPARE(derived.name(), QStringLiteral("Derived"));
    derived.setAccentColor(Inherit).setCornerRadius(4);
    derived.remove<GlassStyle>();

    QCOMPARE(snapBefore->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0ea5e9")));
    QCOMPARE(snapBefore->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 10);
    QVERIFY(snapBefore->containsThemeEffect(GlassStyle::staticEffectId()));

    const ThemeSnapshotPtr derivedSnap = derived.snapshot();
    QVERIFY(!derivedSnap->hasGlobalProperty(StylePropertyNames::accentColor()));
    QCOMPARE(derivedSnap->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 4);
    QVERIFY(!derivedSnap->containsThemeEffect(GlassStyle::staticEffectId()));

    // clear() resets properties, rules, effects, and QSS while preserving name().
    derived.clear();
    QVERIFY(derived.isValid());
    QCOMPARE(derived.name(), QStringLiteral("Derived"));
    QCOMPARE(derived.colorScheme(), ColorScheme::Unspecified);
    QVERIFY(!derived.hasNativeStyleSheet());
    QVERIFY(!derived.contains<FilledButtonStyle>(QStringLiteral("danger")));
    QVERIFY(!derived.contains<SheenStyle>());
}

void ThemeManagerTest::registryOrderCaseSensitivityUnicodeAndCopyIsolation() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QSignalSpy addedSpy(&manager, &ThemeManager::themeAdded);
    QSignalSpy updatedSpy(&manager, &ThemeManager::themeUpdated);
    QSignalSpy listSpy(&manager, &ThemeManager::themeListChanged);
    QSignalSpy changedSpy(&manager, &ThemeManager::themeChanged);

    Theme alpha = Theme::create(QStringLiteral("  Alpha  ")).setAccentColor(QColor(QStringLiteral("#111111")));
    Theme alphaLower = Theme::create(QStringLiteral("alpha")).setAccentColor(QColor(QStringLiteral("#222222")));
    Theme unicode = Theme::create(QStringLiteral(" 极光 蓝 ")).setAccentColor(QColor(QStringLiteral("#333333")));

    const ThemeCommitReport r1 = manager.addTheme(alpha);
    const ThemeCommitReport r2 = manager.addTheme(alphaLower);
    const ThemeCommitReport r3 = manager.addTheme(unicode);
    QVERIFY(r1.ok && !r1.queued && !r1.partialFailure && r1.syncedCount == 0);
    QVERIFY(r2.ok && r3.ok);
    QCOMPARE(manager.revision(), quint64(0));
    QCOMPARE(changedSpy.count(), 0);

    QCOMPARE(manager.themeNames(),
             (QStringList{QStringLiteral("Alpha"), QStringLiteral("alpha"), QStringLiteral("极光 蓝")}));
    QVERIFY(manager.containsTheme(QStringLiteral("  Alpha\t")));
    QVERIFY(manager.containsTheme(QStringLiteral("alpha")));
    QVERIFY(!manager.containsTheme(QStringLiteral("ALPHA")));
    QVERIFY(manager.containsTheme(QStringLiteral("极光 蓝")));

    QCOMPARE(addedSpy.count(), 3);
    QCOMPARE(listSpy.count(), 3);
    QCOMPARE(updatedSpy.count(), 0);

    // Replacing an existing entry preserves its original list position and does not emit themeListChanged.
    Theme alphaUpdated = Theme::create(QStringLiteral("Alpha")).setAccentColor(QColor(QStringLiteral("#444444")));
    const ThemeCommitReport replaceReport = manager.addTheme(alphaUpdated);
    QVERIFY(replaceReport.ok && !replaceReport.queued);
    QCOMPARE(manager.themeNames(),
             (QStringList{QStringLiteral("Alpha"), QStringLiteral("alpha"), QStringLiteral("极光 蓝")}));
    QCOMPARE(updatedSpy.count(), 1);
    QCOMPARE(updatedSpy.first().first().toString(), QStringLiteral("Alpha"));
    QCOMPARE(listSpy.count(), 3);

    // Mutating the local Theme or queried copy does not mutate the registered snapshot.
    alphaUpdated.setAccentColor(QColor(QStringLiteral("#999999")));
    std::optional<Theme> fetched = manager.theme(QStringLiteral("Alpha"));
    QVERIFY(fetched.has_value());
    QCOMPARE(fetched->snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#444444")));
    fetched->setAccentColor(QColor(QStringLiteral("#777777")));
    QCOMPARE(manager.theme(QStringLiteral("Alpha"))->snapshot()
                 ->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#444444")));
    QVERIFY(!manager.theme(QStringLiteral("Missing")).has_value());
}

void ThemeManagerTest::applicationSourceAndSameNamePreviewIsolation() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QSignalSpy updatedSpy(&manager, &ThemeManager::themeUpdated);
    QSignalSpy changedSpy(&manager, &ThemeManager::themeChanged);

    Theme ocean = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    QVERIFY(manager.addTheme(ocean).ok);

    // Activate registered theme by name -> establishes update association.
    const ThemeCommitReport activateReport = manager.setTheme(QStringLiteral("  Ocean "));
    QVERIFY(activateReport.ok && !activateReport.queued);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.revision(), quint64(1));
    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(changedSpy.last().first().toString(), QStringLiteral("Ocean"));

    // Replacing registered "Ocean" auto-refreshes active snapshot and emits themeUpdated -> themeChanged.
    QStringList signalOrder;
    QObject::connect(&manager, &ThemeManager::themeUpdated, this,
                     [&](const QString& name) { signalOrder.append(QStringLiteral("updated:") + name); });
    QObject::connect(&manager, &ThemeManager::themeChanged, this,
                     [&](const QString& name) { signalOrder.append(QStringLiteral("changed:") + name); });

    Theme oceanTeal = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0d9488")));
    const ThemeCommitReport updateActiveReport = manager.addTheme(oceanTeal);
    QVERIFY(updateActiveReport.ok);
    QCOMPARE(manager.revision(), quint64(2));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0d9488")));
    QCOMPARE(signalOrder, (QStringList{QStringLiteral("updated:Ocean"), QStringLiteral("changed:Ocean")}));

    // Direct independent preview with the SAME name detaches update association without modifying registry.
    Theme preview = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#7c3aed")));
    const ThemeCommitReport previewReport = manager.setTheme(preview);
    QVERIFY(previewReport.ok);
    QCOMPARE(manager.revision(), quint64(3));
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#7c3aed")));
    QCOMPARE(manager.theme(QStringLiteral("Ocean"))->snapshot()
                 ->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0d9488")));

    // Re-registering green "Ocean" updates registry ONLY; independent purple preview stays untouched.
    const int changedBefore = changedSpy.count();
    Theme oceanGreen = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#16a34a")));
    const ThemeCommitReport greenRegReport = manager.addTheme(oceanGreen);
    QVERIFY(greenRegReport.ok);
    QCOMPARE(manager.revision(), quint64(3));
    QCOMPARE(changedSpy.count(), changedBefore);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#7c3aed")));

    // Re-activating by name switches to the latest registered green snapshot and restores update association.
    const ThemeCommitReport rebindReport = manager.setTheme(QStringLiteral("Ocean"));
    QVERIFY(rebindReport.ok);
    QCOMPARE(manager.revision(), quint64(4));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#16a34a")));

    // Direct setTheme(unregistered) does not auto-register.
    Theme adhoc = Theme::create(QStringLiteral("AdHoc")).setAccentColor(QColor(QStringLiteral("#ea580c")));
    QVERIFY(manager.setTheme(adhoc).ok);
    QVERIFY(!manager.containsTheme(QStringLiteral("AdHoc")));
    QCOMPARE(manager.currentThemeName(), QStringLiteral("AdHoc"));
    QVERIFY(updatedSpy.count() >= 2);
}

void ThemeManagerTest::removeClearAndResetSemantics() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QSignalSpy removedSpy(&manager, &ThemeManager::themeRemoved);
    QSignalSpy listSpy(&manager, &ThemeManager::themeListChanged);
    QSignalSpy changedSpy(&manager, &ThemeManager::themeChanged);

    Theme ocean = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    Theme forest = Theme::create(QStringLiteral("Forest")).setAccentColor(QColor(QStringLiteral("#15803d")));
    QVERIFY(manager.addTheme(ocean).ok);
    QVERIFY(manager.addTheme(forest).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);

    const quint64 revBeforeRemove = manager.revision();
    const int changedBeforeRemove = changedSpy.count();

    // Removing the active registered theme preserves active snapshot and detaches association.
    QVERIFY(!manager.removeTheme(QStringLiteral("Unknown")));
    QVERIFY(manager.removeTheme(QStringLiteral(" Ocean ")));
    QVERIFY(!manager.containsTheme(QStringLiteral("Ocean")));
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.revision(), revBeforeRemove);
    QCOMPARE(changedSpy.count(), changedBeforeRemove);
    QCOMPARE(removedSpy.count(), 1);
    QCOMPARE(removedSpy.first().first().toString(), QStringLiteral("Ocean"));

    // Re-registering "Ocean" after detachment does not auto-refresh the detached active snapshot.
    Theme oceanV2 = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0ea5e9")));
    QVERIFY(manager.addTheme(oceanV2).ok);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0284c7")));
    QCOMPARE(manager.revision(), revBeforeRemove);

    // clearThemes() empties registry while preserving current snapshot.
    QVERIFY(manager.setTheme(QStringLiteral("Forest")).ok);
    const quint64 revBeforeClear = manager.revision();
    const int removedBeforeClear = removedSpy.count();
    const int listBeforeClear = listSpy.count();
    manager.clearThemes();
    QVERIFY(manager.themeNames().isEmpty());
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Forest"));
    QCOMPARE(manager.revision(), revBeforeClear);
    QCOMPARE(removedSpy.count(), removedBeforeClear + 2);
    QCOMPARE(listSpy.count(), listBeforeClear + 1);

    // Re-add and test resetTheme(): clears active snapshot while keeping registry intact.
    QVERIFY(manager.addTheme(oceanV2).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);
    const quint64 revBeforeReset = manager.revision();
    const ThemeCommitReport resetReport = manager.resetTheme();
    QVERIFY(resetReport.ok && !resetReport.queued);
    QVERIFY(!manager.currentTheme().has_value());
    QVERIFY(manager.currentThemeName().isEmpty());
    QCOMPARE(manager.revision(), revBeforeReset + 1);
    QCOMPARE(changedSpy.last().first().toString(), QString());
    QVERIFY(manager.containsTheme(QStringLiteral("Ocean")));

    // Can re-activate registered theme after resetTheme().
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
}

void ThemeManagerTest::validationFailuresAndInvalidThemeRejection() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    Theme ocean = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    QVERIFY(manager.addTheme(ocean).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);
    const quint64 revBaseline = manager.revision();

    QSignalSpy addedSpy(&manager, &ThemeManager::themeAdded);
    QSignalSpy updatedSpy(&manager, &ThemeManager::themeUpdated);
    QSignalSpy changedSpy(&manager, &ThemeManager::themeChanged);

    // D-001: Passing invalid Theme{} to setTheme() must be rejected, NEVER treated as resetTheme().
    const ThemeCommitReport invalidSet = manager.setTheme(Theme{});
    QVERIFY(!invalidSet.ok);
    QVERIFY(!invalidSet.queued);
    QVERIFY(!invalidSet.partialFailure);
    QVERIFY(!invalidSet.validationErrors.isEmpty());
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.revision(), revBaseline);

    // Unknown theme name fails with zero side effects.
    const ThemeCommitReport unknownSet = manager.setTheme(QStringLiteral("DoesNotExist"));
    QVERIFY(!unknownSet.ok);
    QVERIFY(!unknownSet.validationErrors.isEmpty());
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.revision(), revBaseline);

    // Invalid property value (hoverIntensity out of [-1, 1]) rejected on both addTheme and setTheme.
    Theme badIntensity = Theme::create(QStringLiteral("Ocean")).setHoverIntensity(2.5);
    const ThemeCommitReport badAdd = manager.addTheme(badIntensity);
    QVERIFY(!badAdd.ok);
    QVERIFY(!badAdd.validationErrors.isEmpty());
    QCOMPARE(manager.revision(), revBaseline);
    QCOMPARE(manager.theme(QStringLiteral("Ocean"))->snapshot()
                 ->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0284c7")));

    const ThemeCommitReport badDirect = manager.setTheme(badIntensity);
    QVERIFY(!badDirect.ok);
    QVERIFY(!badDirect.validationErrors.isEmpty());
    QCOMPARE(manager.revision(), revBaseline);

    // Invalid glass blur radius rejected without touching active state or update association.
    Theme badGlass = Theme::create(QStringLiteral("BadGlass")).add(GlassStyle().setBlurRadius(-5.0));
    const ThemeCommitReport badGlassReport = manager.addTheme(badGlass);
    QVERIFY(!badGlassReport.ok);
    QVERIFY(!badGlassReport.validationErrors.isEmpty());
    QVERIFY(!manager.containsTheme(QStringLiteral("BadGlass")));

    QCOMPARE(addedSpy.count(), 0);
    QCOMPARE(updatedSpy.count(), 0);
    QCOMPARE(changedSpy.count(), 0);

    // Registered update association with "Ocean" must still be intact after failed attempts.
    Theme oceanNext = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0369a1")));
    QVERIFY(manager.addTheme(oceanNext).ok);
    QCOMPARE(manager.revision(), revBaseline + 1);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0369a1")));
}

void ThemeManagerTest::offThreadCallsRejectedWithoutSideEffects() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    Theme ocean = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    QVERIFY(manager.addTheme(ocean).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);
    const quint64 baselineRev = manager.revision();

    ThemeCommitReport addReport;
    ThemeCommitReport setSnapReport;
    ThemeCommitReport setNameReport;
    ThemeCommitReport resetReport;
    ThemeCommitReport retryReport;
    bool removeResult = true;

    WorkerThread worker([&] {
        Theme other = Theme::create(QStringLiteral("WorkerTheme")).setAccentColor(QColor(QStringLiteral("#ef4444")));
        addReport = manager.addTheme(other);
        setSnapReport = manager.setTheme(other);
        setNameReport = manager.setTheme(QStringLiteral("Ocean"));
        resetReport = manager.resetTheme();
        retryReport = manager.retryFailedBindings();
        removeResult = manager.removeTheme(QStringLiteral("Ocean"));
        manager.clearThemes();
    });
    worker.start();
    QVERIFY(worker.wait(5000));

    for (const ThemeCommitReport& r : {addReport, setSnapReport, setNameReport, resetReport, retryReport}) {
        QVERIFY(!r.ok);
        QVERIFY(!r.queued);
        QVERIFY(!r.partialFailure);
        QCOMPARE(r.revision, quint64(0));
        QVERIFY(!r.validationErrors.isEmpty());
        QCOMPARE(r.validationErrors.first().field, QStringLiteral("thread"));
        QVERIFY(!r.diagnostics.isEmpty());
    }
    QCOMPARE(addReport.themeName, QStringLiteral("WorkerTheme"));
    QCOMPARE(setSnapReport.themeName, QStringLiteral("WorkerTheme"));
    QCOMPARE(setNameReport.themeName, QStringLiteral("Ocean"));
    QVERIFY(resetReport.themeName.isEmpty());
    QVERIFY(retryReport.themeName.isEmpty());
    QVERIFY(!removeResult);
    QCOMPARE(manager.revision(), baselineRev);
    QVERIFY(manager.containsTheme(QStringLiteral("Ocean")));
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));

    // D-042: Concurrent GUI-thread publications while a worker thread invokes rejected entry points.
    std::atomic<bool> stopWorker{false};
    std::atomic<int> workerChecks{0};
    std::atomic<bool> workerUnexpectedOk{false};
    WorkerThread concurrentWorker([&] {
        Theme probe = Theme::create(QStringLiteral("Probe"));
        while (!stopWorker.load(std::memory_order_relaxed)) {
            const ThemeCommitReport r1 = manager.setTheme(probe);
            const ThemeCommitReport r2 = manager.retryFailedBindings();
            const ThemeCommitReport r3 = manager.resetTheme();
            if (r1.ok || r2.ok || r3.ok || r1.revision != 0 || r2.revision != 0 || r3.revision != 0
                || !r2.themeName.isEmpty()) {
                workerUnexpectedOk.store(true, std::memory_order_relaxed);
                break;
            }
            workerChecks.fetch_add(1, std::memory_order_relaxed);
        }
    });
    concurrentWorker.start();
    for (int i = 0; i < 40; ++i) {
        Theme wave = Theme::create(QStringLiteral("Ocean")).setCornerRadius(i);
        QVERIFY(manager.addTheme(wave).ok);
    }
    stopWorker.store(true, std::memory_order_relaxed);
    QVERIFY(concurrentWorker.wait(5000));
    QVERIFY(!workerUnexpectedOk.load());
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.revision(), baselineRev + 40);
}

void ThemeManagerTest::reentrantThemeAddedAndFifoOrderingWithTargetRecheck() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QStringList events;
    ThemeCommitReport nestedAddReport;
    ThemeCommitReport nestedSetOkReport;
    bool nestedRemoveResult = false;
    ThemeCommitReport nestedSetRemovedReport;
    QVector<ThemeCommitReport> completedReports;

    QObject::connect(&manager, &ThemeManager::themeAdded, this, [&](const QString& name) {
        events.append(QStringLiteral("added:") + name);
        if (name == QLatin1String("Alpha")) {
            Theme beta = Theme::create(QStringLiteral("Beta")).setAccentColor(QColor(QStringLiteral("#2563eb")));
            nestedAddReport = manager.addTheme(beta);
            nestedSetOkReport = manager.setTheme(QStringLiteral("Beta"));
            nestedRemoveResult = manager.removeTheme(QStringLiteral("Beta"));
            // Re-checking target on execution must see Beta was removed by step 3 and fail cleanly.
            nestedSetRemovedReport = manager.setTheme(QStringLiteral("Beta"));
        }
    });
    QObject::connect(&manager, &ThemeManager::themeListChanged, this, [&] {
        events.append(QStringLiteral("listChanged"));
    });
    QObject::connect(&manager, &ThemeManager::themeRemoved, this, [&](const QString& name) {
        events.append(QStringLiteral("removed:") + name);
    });
    QObject::connect(&manager, &ThemeManager::themeChanged, this, [&](const QString& name) {
        events.append(QStringLiteral("changed:") + name);
    });
    QObject::connect(&manager, &ThemeManager::commitCompleted, this, [&](const ThemeCommitReport& report) {
        completedReports.append(report);
        events.append(QStringLiteral("commit:%1:%2")
                          .arg(report.themeName, report.ok ? QStringLiteral("ok") : QStringLiteral("fail")));
    });

    Theme alpha = Theme::create(QStringLiteral("Alpha")).setAccentColor(QColor(QStringLiteral("#111827")));
    const ThemeCommitReport outer = manager.addTheme(alpha);

    QVERIFY(outer.ok && !outer.queued);
    QCOMPARE(outer.deferredReentrantCount, 4);
    QVERIFY(nestedAddReport.ok && nestedAddReport.queued && nestedAddReport.deferredReentrantCount == 1);
    QVERIFY(nestedSetOkReport.ok && nestedSetOkReport.queued && nestedSetOkReport.deferredReentrantCount == 1);
    QVERIFY(nestedRemoveResult);
    QVERIFY(nestedSetRemovedReport.ok && nestedSetRemovedReport.queued);

    // Outer Alpha batch completed before queued Beta operations ran in strict FIFO order.
    QCOMPARE(events, (QStringList{
        QStringLiteral("added:Alpha"),
        QStringLiteral("listChanged"),
        QStringLiteral("commit:Alpha:ok"),
        QStringLiteral("added:Beta"),
        QStringLiteral("listChanged"),
        QStringLiteral("commit:Beta:ok"),
        QStringLiteral("changed:Beta"),
        QStringLiteral("commit:Beta:ok"),
        QStringLiteral("removed:Beta"),
        QStringLiteral("listChanged"),
        QStringLiteral("commit:Beta:fail")
    }));

    QVERIFY(manager.containsTheme(QStringLiteral("Alpha")));
    QVERIFY(!manager.containsTheme(QStringLiteral("Beta")));
    // Beta remained displayed as detached snapshot after removeTheme("Beta"), and failed setTheme("Beta") kept it.
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Beta"));
    QCOMPARE(completedReports.last().ok, false);
    QVERIFY(!completedReports.last().validationErrors.isEmpty());
}

void ThemeManagerTest::reentrantThemeUpdatedSameNamePreviewIsolation() {
    // D-012 core scenario: direct slot on themeUpdated switches to same-name independent preview.
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    Theme oceanBlue = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    QVERIFY(manager.addTheme(oceanBlue).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Ocean")).ok);

    Theme previewPurple = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#7c3aed")));
    ThemeCommitReport queuedPreviewReport;
    QStringList trace;

    QObject::connect(&manager, &ThemeManager::themeUpdated, this, [&](const QString& name) {
        trace.append(QStringLiteral("updated:") + name);
        if (name == QLatin1String("Ocean") && !queuedPreviewReport.queued) {
            queuedPreviewReport = manager.setTheme(previewPurple);
            // Mutating local preview after queued call must NOT contaminate queued snapshot.
            previewPurple.setAccentColor(QColor(QStringLiteral("#000000")));
        }
    });
    QObject::connect(&manager, &ThemeManager::themeChanged, this, [&](const QString& name) {
        const QColor accent = manager.currentSnapshot()
            ? manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>()
            : QColor();
        trace.append(QStringLiteral("changed:%1:%2").arg(name, accent.name()));
    });

    Theme oceanGreen = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#16a34a")));
    const ThemeCommitReport outer = manager.addTheme(oceanGreen);
    QVERIFY(outer.ok);
    QVERIFY(queuedPreviewReport.ok && queuedPreviewReport.queued);

    // Outer green update finished its batch first, then queued purple preview applied and detached association.
    QCOMPARE(trace, (QStringList{
        QStringLiteral("updated:Ocean"),
        QStringLiteral("changed:Ocean:#16a34a"),
        QStringLiteral("changed:Ocean:#7c3aed")
    }));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#7c3aed")));
    QCOMPARE(manager.theme(QStringLiteral("Ocean"))->snapshot()
                 ->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#16a34a")));

    // Subsequent registered update must NOT overwrite the detached same-name preview.
    Theme oceanRed = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#dc2626")));
    QVERIFY(manager.addTheme(oceanRed).ok);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#7c3aed")));
    QCOMPARE(manager.theme(QStringLiteral("Ocean"))->snapshot()
                 ->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#dc2626")));
}

void ThemeManagerTest::reentrantThemeChangedSwitchAndRemoveCurrentTheme() {
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    Theme themeA = Theme::create(QStringLiteral("A")).setAccentColor(QColor(QStringLiteral("#111111")));
    Theme themeB = Theme::create(QStringLiteral("B")).setAccentColor(QColor(QStringLiteral("#222222")));
    QVERIFY(manager.addTheme(themeA).ok);
    QVERIFY(manager.addTheme(themeB).ok);

    bool switchedOnce = false;
    bool removedOnce = false;
    QObject::connect(&manager, &ThemeManager::themeChanged, this, [&](const QString& name) {
        if (name == QLatin1String("A") && !switchedOnce) {
            switchedOnce = true;
            const ThemeCommitReport queued = manager.setTheme(QStringLiteral("B"));
            QVERIFY(queued.ok && queued.queued);
        } else if (name == QLatin1String("B") && !removedOnce) {
            removedOnce = true;
            QVERIFY(manager.removeTheme(QStringLiteral("B")));
        }
    });

    const ThemeCommitReport outer = manager.setTheme(QStringLiteral("A"));
    QVERIFY(outer.ok);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("B"));
    QVERIFY(manager.containsTheme(QStringLiteral("A")));
    QVERIFY(!manager.containsTheme(QStringLiteral("B")));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#222222")));
}

void ThemeManagerTest::reentrantCallbackDestroyingThemeContext() {
    // Verify destruction inside themeAdded, themeUpdated, and themeChanged signals does not crash or touch dead state.
    for (int phase = 0; phase < 3; ++phase) {
        auto ctx = std::make_unique<ThemeContext>();
        QPointer<ThemeManager> managerGuard(&ctx->themeManager());

        if (phase >= 1) {
            Theme seed = Theme::create(QStringLiteral("Seed")).setAccentColor(QColor(QStringLiteral("#0284c7")));
            QVERIFY(ctx->themeManager().addTheme(seed).ok);
            if (phase == 1)
                QVERIFY(ctx->themeManager().setTheme(QStringLiteral("Seed")).ok);
        }

        if (phase == 0) {
            QObject::connect(&ctx->themeManager(), &ThemeManager::themeAdded, this, [&] {
                ctx->themeManager().setTheme(QStringLiteral("Seed")); // queued then discarded on destroy
                ctx.reset();
            });
            Theme seed = Theme::create(QStringLiteral("Seed")).setAccentColor(QColor(QStringLiteral("#0284c7")));
            (void)ctx->themeManager().addTheme(seed);
        } else if (phase == 1) {
            QObject::connect(&ctx->themeManager(), &ThemeManager::themeUpdated, this, [&] {
                ctx->themeManager().resetTheme();
                ctx.reset();
            });
            Theme updated = Theme::create(QStringLiteral("Seed")).setAccentColor(QColor(QStringLiteral("#16a34a")));
            (void)ctx->themeManager().addTheme(updated);
        } else {
            QObject::connect(&ctx->themeManager(), &ThemeManager::themeChanged, this, [&] {
                ctx->themeManager().resetTheme();
                ctx.reset();
            });
            (void)ctx->themeManager().setTheme(QStringLiteral("Seed"));
        }

        QVERIFY(!ctx);
        QVERIFY(managerGuard.isNull());
    }
}

void ThemeManagerTest::reentrantQueuedEmptyRetryDoesNotLoopAndPreservesFifo() {
    // D-041: A commitCompleted slot calling retryFailedBindings() when zero bindings failed must not loop.
    {
        ThemeContext ctx;
        ThemeManager& manager = ctx.themeManager();

        Theme themeA = Theme::create(QStringLiteral("A")).setAccentColor(QColor(QStringLiteral("#0284c7")));
        Theme themeB = Theme::create(QStringLiteral("B")).setAccentColor(QColor(QStringLiteral("#16a34a")));
        QVERIFY(manager.addTheme(themeA).ok);
        QVERIFY(manager.addTheme(themeB).ok);

        constexpr int kCallbackCap = 10;
        int totalCommits = 0;
        int retryQueuedCount = 0;
        int retryShortCircuitCount = 0;
        bool queuedFollowUpB = false;

        QObject::connect(&manager, &ThemeManager::commitCompleted, this,
                         [&](const ThemeCommitReport& report) {
                             ++totalCommits;
                             if (totalCommits >= kCallbackCap)
                                 return;

                             const ThemeCommitReport nested = manager.retryFailedBindings();
                             if (nested.queued) {
                                 ++retryQueuedCount;
                             } else if (nested.shortCircuited) {
                                 ++retryShortCircuitCount;
                                 // Normal FIFO mutations queued inside the retry completion must still run.
                                 if (!queuedFollowUpB && report.themeName == QLatin1String("A")) {
                                     queuedFollowUpB = true;
                                     const ThemeCommitReport queuedB = manager.setTheme(QStringLiteral("B"));
                                     QVERIFY(queuedB.ok && queuedB.queued);
                                 }
                             }
                         });

        const ThemeCommitReport outer = manager.setTheme(QStringLiteral("A"));
        QVERIFY(outer.ok && !outer.queued);
        QVERIFY(totalCommits < kCallbackCap);
        QCOMPARE(retryQueuedCount, 2); // Once from A's commitCompleted, once from B's commitCompleted.
        QCOMPARE(retryShortCircuitCount, 2); // Both empty queued retries short-circuited nested retry calls.
        QCOMPARE(totalCommits, 4); // A commit -> A empty retry -> B commit -> B empty retry.
        QCOMPARE(manager.currentThemeName(), QStringLiteral("B"));
    }

    // Destroying ThemeContext inside a queued empty retry's commitCompleted callback must remain safe.
    {
        auto ctx = std::make_unique<ThemeContext>();
        QPointer<ThemeManager> managerGuard(&ctx->themeManager());
        Theme seed = Theme::create(QStringLiteral("Seed")).setAccentColor(QColor(QStringLiteral("#0284c7")));
        QVERIFY(ctx->themeManager().addTheme(seed).ok);

        int calls = 0;
        QObject::connect(&ctx->themeManager(), &ThemeManager::commitCompleted, this,
                         [&](const ThemeCommitReport& report) {
                             ++calls;
                             if (calls == 1) {
                                 const ThemeCommitReport queued = ctx->themeManager().retryFailedBindings();
                                 QVERIFY(queued.ok && queued.queued);
                             } else if (calls == 2 && report.shortCircuited) {
                                 const ThemeCommitReport nested = ctx->themeManager().retryFailedBindings();
                                 QVERIFY(nested.shortCircuited && !nested.queued);
                                 ctx.reset();
                             }
                         });

        (void)ctx->themeManager().setTheme(QStringLiteral("Seed"));
        QCOMPARE(calls, 2);
        QVERIFY(!ctx);
        QVERIFY(managerGuard.isNull());
    }
}

void ThemeManagerTest::setThemeByNameRevalidatesAgainstCurrentEffectSchema() {
    // D-043: Re-validating registered snapshot against current EffectRegistry on both direct and queued setTheme(name).
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    QVERIFY(ctx.effectRegistry().registerEffect<NarrowSchemaTestEffect>(
        {{QStringLiteral("strength"), EffectPropertyConstraint::range(0, 100)}}));

    Theme baseline = Theme::create(QStringLiteral("Base")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    Theme narrowFx = Theme::create(QStringLiteral("NarrowFX"));
    EffectStyleData fx = EffectStyleData::enabled(NarrowSchemaTestEffect::staticEffectId());
    fx.setProperty(QStringLiteral("strength"), 80);
    narrowFx.addEffect(fx);

    QVERIFY(manager.addTheme(baseline).ok);
    QVERIFY(manager.addTheme(narrowFx).ok);
    QVERIFY(manager.setTheme(QStringLiteral("Base")).ok);
    const quint64 revBefore = manager.revision();

    // Narrow the registered effect schema so strength=80 is no longer valid.
    QVERIFY(ctx.effectRegistry().unregisterEffect(NarrowSchemaTestEffect::staticEffectId()));
    QVERIFY(ctx.effectRegistry().registerEffect<NarrowSchemaTestEffect>(
        {{QStringLiteral("strength"), EffectPropertyConstraint::range(0, 50)}}));

    // 1. Direct setTheme(name) must fail and preserve current theme, association, revision, and registry.
    const ThemeCommitReport directFail = manager.setTheme(QStringLiteral("NarrowFX"));
    QVERIFY(!directFail.ok);
    QVERIFY(!directFail.validationErrors.isEmpty());
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Base"));
    QCOMPARE(manager.revision(), revBefore);
    QVERIFY(manager.containsTheme(QStringLiteral("NarrowFX")));

    // 2. Queued setTheme(name) drained after schema narrowing must also fail via commitCompleted without mutation.
    QVector<ThemeCommitReport> completed;
    bool queuedOnce = false;
    QObject::connect(&manager, &ThemeManager::themeChanged, this, [&](const QString& name) {
        if (name == QLatin1String("Base") && !queuedOnce) {
            queuedOnce = true;
            const ThemeCommitReport queued = manager.setTheme(QStringLiteral("NarrowFX"));
            QVERIFY(queued.ok && queued.queued);
        }
    });
    QObject::connect(&manager, &ThemeManager::commitCompleted, this,
                     [&](const ThemeCommitReport& report) { completed.append(report); });

    Theme baseV2 = Theme::create(QStringLiteral("Base")).setAccentColor(QColor(QStringLiteral("#0369a1")));
    const ThemeCommitReport updateBase = manager.addTheme(baseV2);
    QVERIFY(updateBase.ok);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Base"));
    QCOMPARE(manager.revision(), revBefore + 1);
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0369a1")));
    QVERIFY(completed.size() >= 2);
    QCOMPARE(completed.last().themeName, QStringLiteral("NarrowFX"));
    QVERIFY(!completed.last().ok);
    QVERIFY(!completed.last().validationErrors.isEmpty());
}

void ThemeManagerTest::externalRawStringBufferMutationCannotCorruptAssociationOrQueue() {
    // D-044: Mutating a QString::fromRawData buffer after setTheme(name) or reentrant calls must not affect stored names.
    ThemeContext ctx;
    ThemeManager& manager = ctx.themeManager();

    Theme oceanV1 = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0284c7")));
    Theme forest = Theme::create(QStringLiteral("Forest")).setAccentColor(QColor(QStringLiteral("#15803d")));
    QVERIFY(manager.addTheme(oceanV1).ok);
    QVERIFY(manager.addTheme(forest).ok);

    // 1. Direct setTheme(rawName) followed by external buffer mutation must keep "Ocean" association intact.
    QChar activeBuf[5] = {QChar(u'O'), QChar(u'c'), QChar(u'e'), QChar(u'a'), QChar(u'n')};
    const QString activeRaw = QString::fromRawData(activeBuf, 5);
    QVERIFY(manager.setTheme(activeRaw).ok);
    activeBuf[0] = QChar(u'X');

    Theme oceanV2 = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0d9488")));
    QVERIFY(manager.addTheme(oceanV2).ok);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(manager.currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0d9488")));

    // 2. Queued setTheme(rawName) and queued removeTheme(rawName) must retain detached names after buffer mutation.
    QChar queueSwitchBuf[5] = {QChar(u'O'), QChar(u'c'), QChar(u'e'), QChar(u'a'), QChar(u'n')};
    QChar queueRemoveBuf[5] = {QChar(u'O'), QChar(u'c'), QChar(u'e'), QChar(u'a'), QChar(u'n')};
    bool queuedFromForest = false;

    QObject::connect(&manager, &ThemeManager::themeChanged, this, [&](const QString& name) {
        if (name == QLatin1String("Forest") && !queuedFromForest) {
            queuedFromForest = true;
            const QString rawSwitch = QString::fromRawData(queueSwitchBuf, 5);
            const QString rawRemove = QString::fromRawData(queueRemoveBuf, 5);
            const ThemeCommitReport queuedSwitch = manager.setTheme(rawSwitch);
            const bool queuedRemove = manager.removeTheme(rawRemove);
            QVERIFY(queuedSwitch.ok && queuedSwitch.queued);
            QVERIFY(queuedRemove);
            // Mutate both external buffers before the queued operations drain.
            queueSwitchBuf[0] = QChar(u'Y');
            queueRemoveBuf[0] = QChar(u'Z');
        }
    });

    QVERIFY(manager.setTheme(QStringLiteral("Forest")).ok);
    QCOMPARE(manager.currentThemeName(), QStringLiteral("Ocean"));
    QVERIFY(!manager.containsTheme(QStringLiteral("Ocean")));
    QVERIFY(manager.containsTheme(QStringLiteral("Forest")));
}

void ThemeManagerTest::dualThemeContextStrictIsolation() {
    ThemeContext ctxA;
    ThemeContext ctxB;

    Theme oceanA = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#0ea5e9")));
    Theme oceanB = Theme::create(QStringLiteral("Ocean")).setAccentColor(QColor(QStringLiteral("#f97316")));

    QVERIFY(ctxA.themeManager().addTheme(oceanA).ok);
    QVERIFY(ctxB.themeManager().addTheme(oceanB).ok);
    QVERIFY(ctxA.themeManager().setTheme(QStringLiteral("Ocean")).ok);

    QCOMPARE(ctxA.themeManager().currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(ctxA.themeManager().revision(), quint64(1));
    QVERIFY(!ctxB.themeManager().currentTheme().has_value());
    QCOMPARE(ctxB.themeManager().revision(), quint64(0));

    QVERIFY(ctxB.themeManager().setTheme(QStringLiteral("Ocean")).ok);
    QCOMPARE(ctxA.themeManager().currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0ea5e9")));
    QCOMPARE(ctxB.themeManager().currentSnapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#f97316")));

    // Mutating ctxA registry/current theme leaves ctxB completely isolated.
    QVERIFY(ctxA.themeManager().resetTheme().ok);
    ctxA.themeManager().clearThemes();
    QVERIFY(ctxA.themeManager().themeNames().isEmpty());
    QVERIFY(ctxB.themeManager().containsTheme(QStringLiteral("Ocean")));
    QCOMPARE(ctxB.themeManager().currentThemeName(), QStringLiteral("Ocean"));
    QCOMPARE(ctxB.themeManager().revision(), quint64(1));
}

void ThemeManagerTest::rendererRefRegistryLookupAndCommitScopeNullHandling() {
    ThemeContext ctx;
    int capturedRadius = -1;
    const auto customRenderer = QSharedPointer<const ButtonRenderer>::create();

    QVERIFY(ctx.rendererRegistry().registerButtonRenderer(
        QStringLiteral("s05.button"),
        [&](const QVariantMap& props) {
            capturedRadius = props.value(QStringLiteral("radius"), -1).toInt();
            return customRenderer;
        }));

    // 1. RendererRef::none() resolves cleanly to null (default renderer fallback).
    bool ok = false;
    QString err;
    QCOMPARE(ctx.rendererRegistry().createButtonRenderer(RendererRef::none(), &ok, &err),
             RendererRegistry::ButtonRendererPtr{});
    QVERIFY(ok);
    QVERIFY(err.isEmpty());

    // 2. RendererRef::byId passes detached properties and returns registered instance.
    ok = false;
    err.clear();
    const auto resolved = ctx.rendererRegistry().createButtonRenderer(
        RendererRef::byId(QStringLiteral("s05.button"), {{QStringLiteral("radius"), 12}}), &ok, &err);
    QVERIFY(ok);
    QVERIFY(err.isEmpty());
    QCOMPARE(resolved, customRenderer);
    QCOMPARE(capturedRadius, 12);

    // 3. Unknown renderer ID reports explicit error without throwing.
    ok = true;
    err.clear();
    const auto missing = ctx.rendererRegistry().createButtonRenderer(
        RendererRef::byId(QStringLiteral("s05.missing")), &ok, &err);
    QVERIFY(!ok);
    QVERIFY(!missing);
    QVERIFY(err.contains(QStringLiteral("s05.missing")));

    // 4. commitScope(nullptr, ...) fails gracefully without mutating manager state.
    const ThemeCommitReport nullScopeReport = ctx.themeManager().commitScope(nullptr, true);
    QVERIFY(!nullScopeReport.ok);
    QCOMPARE(ctx.themeManager().revision(), quint64(0));
}

void ThemeManagerTest::customStyleCatalogAndRegistration() {
    static_assert(std::is_same_v<decltype(ThemeBinding::attach(static_cast<ThirdPartyCard*>(nullptr),
        {"backgroundColor", "cornerRadius"})), ThemeBinding*>);
    static_assert(std::is_same_v<decltype(ThemeBinding::attach(static_cast<BadgeButton*>(nullptr))), ThemeBinding*>);
    static_assert(std::is_same_v<decltype(BadgeButtonStyle().setCornerRadius(12).setBadgeRadius(8)), BadgeButtonStyle&&>);
    static_assert(std::is_same_v<decltype(StrengthStyle().setZOrder(2).setStrength(16)), StrengthStyle&&>);

    ThemeContext a;
    ThemeContext b;
    QString error;
    const auto& catalog = a.codecContext();
    QVERIFY(a.registerWidgetStyle<BadgeButton>(QStringLiteral("BadgeA"), {},
        {{QStringLiteral("badgeRadius"), WidgetPropertyRange{0, 12}}}));
    QVERIFY(b.registerWidgetStyle<BadgeButton>(QStringLiteral("BadgeB")));
    QCOMPARE(catalog.widget(QStringLiteral("BadgeButton"))->name, QStringLiteral("BadgeA"));
    QCOMPARE(b.codecContext().widget(QStringLiteral("BadgeButton"))->name, QStringLiteral("BadgeB"));
    QVERIFY(!a.registerWidgetStyle<BadgeButton>(QStringLiteral("BadgeB"), {}, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!a.registerWidgetStyle<ThirdPartyCard>(QStringLiteral("BadgeA")));
    QVERIFY(!a.registerWidgetStyle<ThirdPartyCard>(QStringLiteral("Card"), {QStringLiteral("missing")}));
    QVERIFY(a.registerWidgetStyle<ThirdPartyCard>(QStringLiteral("Card"),
        {QStringLiteral("backgroundColor"), QStringLiteral("cornerRadius")}));
    const auto* card = catalog.widget(QStringLiteral("Card"));
    QVERIFY(card);
    const auto color = card->extensions.value(QStringLiteral("backgroundColor"));
    QVariant normalized;
    QVERIFY(color.normalize(QVariant::fromValue(SurfaceFill::solid(Qt::red)), &normalized));
    QCOMPARE(normalized.value<QColor>(), QColor(Qt::red));
    const auto* integer = catalog.propertyCodec(QMetaType::Int);
    const auto* real = catalog.propertyCodec(QMetaType::Float);
    QVERIFY(integer && real);
    QCOMPARE(integer->decode(QJsonValue(12), nullptr), QVariant(12));
    QVERIFY(!integer->decode(QJsonValue(1.25), nullptr).isValid());
    QCOMPARE(real->decode(QJsonValue(1.25), nullptr).toFloat(), 1.25f);

    QVERIFY(a.effectRegistry().registerEffect<NarrowSchemaTestEffect>());
    const quint64 generation = a.effectRegistry().effectGeneration(NarrowSchemaTestEffect::staticEffectId());
    QVERIFY(a.effectRegistry().registerEffect<NarrowSchemaTestEffect>());
    QVERIFY(a.effectRegistry().effectGeneration(NarrowSchemaTestEffect::staticEffectId()) > generation);
    QVERIFY(catalog.effectSchemas().contains(NarrowSchemaTestEffect::staticEffectId()));
    QVERIFY(!b.codecContext().effectSchemas().contains(NarrowSchemaTestEffect::staticEffectId()));
    auto& registry = a.rendererRegistry();
    QVERIFY(registry.registerRenderer<CustomRenderer>(QStringLiteral("custom")));
    QVERIFY(!registry.registerRenderer<OtherRenderer>(QStringLiteral("custom")));
    QVERIFY(!registry.registerRenderer<CustomRenderer>(QStringLiteral("different")));
    QVERIFY(registry.createButtonRenderer(RendererRef::byType<CustomRenderer>()));
    QVERIFY(!b.rendererRegistry().createButtonRenderer(RendererRef::byType<CustomRenderer>()));
    Theme typed = Theme::create(QStringLiteral("typed"));
    typed.add(FilledButtonStyle().setRenderer<CustomRenderer>());
    QVERIFY(typed.toJson(b.codecContext()).isEmpty());
    QVERIFY(b.rendererRegistry().registerRenderer<CustomRenderer>(QStringLiteral("alternate")));
    const auto encodedId = [&](const ThemeContext& context) {
        const auto bytes = typed.toJson(context.codecContext());
        const auto widgets = QJsonDocument::fromJson(bytes).object().value(QStringLiteral("widgets")).toObject();
        const auto button = widgets.value(FilledButtonStyle::staticWidgetType()).toObject();
        return button.value(QStringLiteral("renderer")).toObject().value(QStringLiteral("type")).toString();
    };
    QCOMPARE(encodedId(a), QStringLiteral("custom"));
    QCOMPARE(encodedId(b), QStringLiteral("alternate"));
    QVERIFY(registry.registerButtonRenderer(QStringLiteral("factory"), [](const QVariantMap&) {
        return QSharedPointer<ButtonRenderer>::create();
    }));
    QVERIFY(!registry.registerRenderer<OtherRenderer>(QStringLiteral("factory")));

    Theme theme = Theme::create(QStringLiteral("Custom"));
    theme.add(BadgeButtonStyle().setCornerRadius(12).setBadgeRadius(8).add(StrengthStyle().setStrength(16)));
    theme.add(WidgetStyle<ThirdPartyCard>().setProperty("backgroundColor", QColor(Qt::red)).setProperty("cornerRadius", 8));
    theme.add(EffectStyle<NarrowSchemaTestEffect>().setProperty("strength", 16));
    theme.add(FilledButtonStyle().setRenderer<CustomRenderer>());
    WidgetStyle<BadgeButton> role(QStringLiteral("accent"));
    role.hover().checked().setProperty("badgeColor", QColor(Qt::green));
    theme.add(role);
    QVERIFY(a.themeManager().setTheme(theme).ok);
    theme.add(WidgetStyle<BadgeButton>().setProperty("badgeRadius", 24));
    QVERIFY(!a.themeManager().setTheme(theme).ok);
    theme.add(WidgetStyle<BadgeButton>().setProperty("visible", false));
    QVERIFY(!a.themeManager().setTheme(theme).ok);
    role.hover().setProperty("badgeRadius", 2);
    Theme invalid = Theme::create(QStringLiteral("Invalid"));
    invalid.add(role);
    QVERIFY(!a.themeManager().setTheme(invalid).ok);
    QVERIFY(a.registerWidgetStyle<ThirdPartyCard>(QStringLiteral("Card"), {QStringLiteral("cornerRadius")}));
    QVERIFY(!catalog.widget(QStringLiteral("Card"))->properties.contains(QStringLiteral("backgroundColor")));
    QVERIFY(registry.unregisterRenderer(QStringLiteral("custom")));
    QVERIFY(catalog.rendererId(typeid(CustomRenderer)).isEmpty());
    QVERIFY(a.effectRegistry().unregisterEffect(NarrowSchemaTestEffect::staticEffectId()));
    QVERIFY(!catalog.effectSchemas().contains(NarrowSchemaTestEffect::staticEffectId()));
    QVERIFY(a.registerWidgetStyle<BadgeButton>(QStringLiteral("BadgeA"), {QStringLiteral("badgeRadius")}));
    QVERIFY(!catalog.widget(QStringLiteral("BadgeA"))->extensions.contains(QStringLiteral("badgeColor")));
    QVERIFY(a.unregisterWidgetStyle(QStringLiteral("BadgeA")));
    QVERIFY(!catalog.widget(QStringLiteral("BadgeButton")));
}

QTEST_GUILESS_MAIN(ThemeManagerTest)

#include "tstthememanager.moc"
