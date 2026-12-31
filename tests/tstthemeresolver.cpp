#include "animatedwidgets/style/buttonstyles.h"
#include "animatedwidgets/style/calendarstyles.h"
#include "animatedwidgets/style/comboboxstyles.h"
#include "animatedwidgets/style/containerstyles.h"
#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/inputstyles.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/popupstyles.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/selectionstyles.h"
#include "animatedwidgets/style/sliderstyles.h"
#include "animatedwidgets/style/progressbarstyles.h"
#include "animatedwidgets/style/scrollbarstyles.h"
#include "animatedwidgets/style/switchstyles.h"
#include "animatedwidgets/style/labelstyles.h"
#include "animatedwidgets/style/themepresets.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/sheenstyle.h"
#include "animatedwidgets/style/spotlightstyle.h"
#include "animatedwidgets/style/stylederivation.h"
#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/style/theme.h"
#include "animatedwidgets/style/widgetstyledata.h"

#include <QColor>
#include <QEasingCurve>
#include <QMetaEnum>
#include <QPoint>
#include <QPointF>
#include <QtTest>

#include <limits>
#include <type_traits>
#include <utility>

using namespace animatedwidgets;

namespace {

class TestThemeFixtures {
public:
    static bool buildEffectSchemas(EffectSchemaTable* table, QString* error = nullptr) {
        if (!table)
            return false;

        EffectSchema sheen;
        sheen.effectId = QStringLiteral("sheen");
        sheen.defaultZOrder = 10;
        sheen.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 110)),
            EffectPropertySchema::real(QStringLiteral("angle"), 22.0, -180.0, 180.0),
            EffectPropertySchema::real(QStringLiteral("width"), 0.35, 0.05, 1.0),
            EffectPropertySchema::integer(QStringLiteral("duration"), 650, 50, 5000),
            EffectPropertySchema::integer(QStringLiteral("interval"), 2400, 0, 60000),
            EffectPropertySchema::enumeration(
                QStringLiteral("trigger"), QStringLiteral("OnHover"),
                {QStringLiteral("Manual"), QStringLiteral("OnHover"), QStringLiteral("Loop")},
                {0, 1, 2}),
        };
        if (!table->registerSchema(sheen, error))
            return false;

        EffectSchema spotlight;
        spotlight.effectId = QStringLiteral("spotlight");
        spotlight.defaultZOrder = 10;
        spotlight.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 56)),
            EffectPropertySchema::real(QStringLiteral("radius"), 120.0, 10.0, 600.0),
            EffectPropertySchema::boolean(QStringLiteral("borderHighlight"), false),
            EffectPropertySchema::color(QStringLiteral("borderColor"), QColor(255, 255, 255, 120)),
            EffectPropertySchema::integer(QStringLiteral("fadeDuration"), 240, 0, 3000),
        };
        if (!table->registerSchema(spotlight, error))
            return false;

        EffectSchema dropShadow;
        dropShadow.effectId = QStringLiteral("animatedwidgets.dropshadow");
        dropShadow.defaultZOrder = -10;
        dropShadow.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(0, 0, 0, 48)),
            EffectPropertySchema::real(QStringLiteral("blurRadius"), 12.0, 0.0, 128.0),
        };
        if (!table->registerSchema(dropShadow, error))
            return false;

        return true;
    }

    static QString formatErrors(const QVector<StyleValidationError>& errors) {
        QStringList lines;
        for (const StyleValidationError& err : errors)
            lines.append(QStringLiteral("[%1 %2 %3] %4").arg(err.themeId, err.selector, err.field, err.message));
        return lines.join(QStringLiteral("; "));
    }
};

} // namespace

class TstThemeResolver : public QObject {
    Q_OBJECT

private slots:
    void v2DefaultsIsolationAndClosedLoop();
    void sparseNamedBlankThemeAndValidation();
    void sparseExplicitZeroTransparentAndInheritRestore();
    void stateSetOrderIndependenceAndProxyLifetimeContracts();
    void sparseThemeCopyDerivationAndSnapshotIsolation();
    void sparseWholeReplacementButtonStylesEffectsAndRendererRef();

    void v2BidirectionalColorAndFillDerivation();
    void v2LayeredPriorityRoleFirstTypeChainAndOrderIndependence();
    void v2CombinedStatesConflictResolutionAndBackgroundRule();
    void v2CoefficientChangeDiffTraceAndValidation();
    void v2OnDemandCombinedStatesAutoFallbackImageOverlayStrictValidationAndTrace();
    void v2PlanStructuralDiffModeSwitchAndZeroSpeculativeCache();
    void v2EffectsWholeReplacementDisableInheritStableOrderAndGlass();
    void v2NestedReplaceInheritScopesAndInstanceOverrideRestore();
    void v2DisableEffectClearRendererAndAutoDerivationStep();
    void v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates();
    void v2Stage7SingleLineInputsChainSemanticsStatesAndOverrides();
    void v2Stage7MultilineAndSpinBoxChainSemanticsStatesAndOverrides();
    void v2Stage7CompositeInputsStylesChainsDividersAndManagedOverrides();
    void v2Stage7SelectionsStylesHierarchyStatesFallbacksAndIsolation();
    void v2Stage7ContainersShadowCardStylesHierarchyStatesAndEffects();
    void v2Stage7PopupsStylesHierarchySelectedRoleAndValidation();
    void v2Stage7ComboBoxesStylesChainsSemanticsAndIsolation();
    void v2Stage7CalendarsStyleHierarchySemanticsStatesAndIsolation();
    void v2Stage8ControlStylesAndPresets();
};

void TstThemeResolver::v2DefaultsIsolationAndClosedLoop() {
    StyleResolveInputV2 input;
    input.typeChain = QStringList{ButtonStyle::staticWidgetType()};
    const auto key = StylePropertyNames::cornerRadius();
    input.defaults.setProperty(key, 6);
    const auto initial = StyleResolverV2::resolve(input);
    QVERIFY(initial.ok);
    QCOMPARE(initial.style.property(key).toInt(), 6);
    input.instanceOverrides.setProperty(key, 6);
    Theme theme = Theme::create(QStringLiteral("loop"));
    theme.add(ButtonStyle().setCornerRadius(14));
    input.globalTheme = theme.snapshot();
    theme.add(ButtonStyle().setCornerRadius(22));
    QCOMPARE(StyleResolverV2::resolve(input).style.property(key).toInt(), 6);
    input.instanceOverrides = WidgetStyleData{};
    QCOMPARE(StyleResolverV2::resolve(input).style.property(key).toInt(), 14);
    input.globalTheme = theme.snapshot();
    QCOMPARE(StyleResolverV2::resolve(input).style.property(key).toInt(), 22);
    input.globalTheme.clear();
    const auto restored = StyleResolverV2::resolve(input);
    QVERIFY(restored.ok);
    QVERIFY(StyleDiffV2::compute(initial.style, restored.style).isEmpty());
}

namespace s01_test_detail {

struct LargeCustomPayload {
    int values[16] = {};

    bool operator==(const LargeCustomPayload& other) const {
        for (int i = 0; i < 16; ++i) {
            if (values[i] != other.values[i])
                return false;
        }
        return true;
    }
};

} // namespace s01_test_detail

Q_DECLARE_METATYPE(s01_test_detail::LargeCustomPayload)

namespace {

struct DummyStyleRenderer {
};

template <typename T, typename = void>
struct CanCallLvalueHover : std::false_type {
};

template <typename T>
struct CanCallLvalueHover<T, std::void_t<decltype(std::declval<T&>().hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallRvalueHover : std::false_type {
};

template <typename T>
struct CanCallRvalueHover<T, std::void_t<decltype(std::declval<T&&>().hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallSetterThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallSetterThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().setCornerRadius(12).hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallAddThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallAddThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().add(SheenStyle()).hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallDisableThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallDisableThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().template disable<SheenStyle>().hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallRemoveThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallRemoveThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().template remove<SheenStyle>().hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallClearThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallClearThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().clear().hover())>> : std::true_type {
};

template <typename T, typename = void>
struct CanCallRendererThenHoverOnRvalue : std::false_type {
};

template <typename T>
struct CanCallRendererThenHoverOnRvalue<
    T, std::void_t<decltype(std::declval<T&&>().setRenderer(std::declval<const QString&>()).hover())>>
    : std::true_type {
};

} // namespace

void TstThemeResolver::sparseNamedBlankThemeAndValidation() {
    Theme defaultInvalid;
    QVERIFY(!defaultInvalid.isValid());
    QVERIFY(defaultInvalid.name().isEmpty());
    QCOMPARE(defaultInvalid.colorScheme(), ColorScheme::Unspecified);
    QVERIFY(!defaultInvalid.snapshot());

    // Mutating an invalid Theme is a safe no-op and never produces a snapshot.
    defaultInvalid.setCornerRadius(12)
        .setColorScheme(ColorScheme::Dark)
        .setNativeStyleSheet(QStringLiteral("QWidget {}"))
        .add(FilledButtonStyle().setCornerRadius(8))
        .add(SheenStyle().setDuration(500));
    QVERIFY(!defaultInvalid.isValid());
    QVERIFY(!defaultInvalid.snapshot());
    QVERIFY(!defaultInvalid.contains<FilledButtonStyle>());
    QVERIFY(!defaultInvalid.contains<SheenStyle>());

    QVERIFY(!Theme::create(QString()).isValid());
    QVERIFY(!Theme::create(QStringLiteral("   \t\r\n  ")).isValid());

    Theme ocean = Theme::create(QStringLiteral("  Ocean Breeze 海洋  "));
    QVERIFY(ocean.isValid());
    QCOMPARE(ocean.name(), QStringLiteral("Ocean Breeze 海洋"));
    QCOMPARE(ocean.colorScheme(), ColorScheme::Unspecified);

    ThemeSnapshotPtr blankSnap = ocean.snapshot();
    QVERIFY(blankSnap);
    QVERIFY(blankSnap->isValid());
    QCOMPARE(blankSnap->name(), QStringLiteral("Ocean Breeze 海洋"));
    QCOMPARE(blankSnap->colorScheme(), ColorScheme::Unspecified);
    QVERIFY(!blankSnap->hasNativeStyleSheet());
    QVERIFY(blankSnap->globalProperties().isEmpty());
    QVERIFY(blankSnap->globalStateProperties().isEmpty());
    QVERIFY(blankSnap->widgetStyles().isEmpty());
    QVERIFY(blankSnap->themeEffects().isEmpty());

    // Names are case-sensitive after trimming.
    Theme lowerOcean = Theme::create(QStringLiteral("ocean breeze 海洋"));
    QVERIFY(lowerOcean.isValid());
    QVERIFY(ocean != lowerOcean);

    // clear() removes all explicit config and resets colorScheme while keeping name() and validity.
    ocean.setColorScheme(ColorScheme::Dark)
        .setAccentColor(QColor(QStringLiteral("#0284c7")))
        .setNativeStyleSheet(QStringLiteral("QLabel { color: red; }"))
        .add(FilledButtonStyle().setCornerRadius(12))
        .add(SheenStyle().setDuration(600));
    ocean.hover().setAccentColor(QColor(QStringLiteral("#0369a1")));
    ocean.clear();

    QVERIFY(ocean.isValid());
    QCOMPARE(ocean.name(), QStringLiteral("Ocean Breeze 海洋"));
    QCOMPARE(ocean.colorScheme(), ColorScheme::Unspecified);
    QVERIFY(!ocean.contains<FilledButtonStyle>());
    QVERIFY(!ocean.contains<SheenStyle>());

    ThemeSnapshotPtr clearedSnap = ocean.snapshot();
    QVERIFY(clearedSnap);
    QCOMPARE(*clearedSnap, *blankSnap);
}

void TstThemeResolver::sparseExplicitZeroTransparentAndInheritRestore() {
    Theme theme = Theme::create(QStringLiteral("Sparse"));
    theme.setCornerRadius(0)
        .setBorderWidth(0.0)
        .setAnimationDuration(0)
        .setHoverIntensity(0.0)
        .setPressedIntensity(0.0)
        .setCheckedIntensity(0.0)
        .setDisabledOpacity(0.0)
        .setBackgroundColor(QColor(Qt::transparent))
        .setSurfaceColor(QColor())
        .setNativeStyleSheet(QString())
        .setEasingCurve(QEasingCurve::Linear);

    ThemeSnapshotPtr snap = theme.snapshot();
    QVERIFY(snap);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::cornerRadius()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 0);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::borderWidth()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::borderWidth()).toDouble(), 0.0);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::animationDuration()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::animationDuration()).toInt(), 0);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::hoverIntensity()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::hoverIntensity()).toDouble(), 0.0);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::disabledOpacity()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::disabledOpacity()).toDouble(), 0.0);
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::easingCurve()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::easingCurve()).toInt(),
             static_cast<int>(QEasingCurve::Linear));
    QVERIFY(snap->hasNativeStyleSheet());
    QVERIFY(snap->nativeStyleSheet().isEmpty());

    // Explicit transparent QColor is stored as a solid transparent SurfaceFill, not unset.
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::backgroundColor()));
    const SurfaceFill bgFill = snap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>();
    QCOMPARE(bgFill.type(), SurfaceFill::Type::Solid);
    QVERIFY(bgFill.solidColor().isValid());
    QCOMPARE(bgFill.solidColor().alpha(), 0);

    // Explicit invalid QColor remains distinct from unset so later validation can diagnose it.
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::surfaceColor()));
    QCOMPARE(snap->globalProperty(StylePropertyNames::surfaceColor()).userType(), QMetaType::QColor);
    QVERIFY(!snap->globalProperty(StylePropertyNames::surfaceColor()).value<QColor>().isValid());

    // Single-field Inherit restore clears only the targeted declaration and preserves siblings.
    theme.setCornerRadius(Inherit)
        .setHoverIntensity(Inherit)
        .setNativeStyleSheet(Inherit)
        .setBackgroundColor(Inherit);
    snap = theme.snapshot();
    QVERIFY(!snap->hasGlobalProperty(StylePropertyNames::cornerRadius()));
    QVERIFY(!snap->hasGlobalProperty(StylePropertyNames::hoverIntensity()));
    QVERIFY(!snap->hasGlobalProperty(StylePropertyNames::backgroundColor()));
    QVERIFY(!snap->hasNativeStyleSheet());
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::borderWidth()));
    QVERIFY(snap->hasGlobalProperty(StylePropertyNames::disabledOpacity()));

    // Verify sparse zero/false/transparent and single-field Inherit on widget styles and state bags.
    FilledButtonStyle btn(QStringLiteral("danger"));
    btn.setBackgroundColor(QColor(Qt::transparent))
        .setCornerRadius(0)
        .setIconHint(false)
        .setIconSpacing(0);
    btn.hover()
        .setBackgroundColor(QColor(QStringLiteral("#b91c1c")))
        .setTextColor(QColor(Qt::transparent));

    QVERIFY(btn.styleData().hasProperty(StylePropertyNames::iconHint()));
    QCOMPARE(btn.styleData().property(StylePropertyNames::iconHint()).toBool(), false);
    QVERIFY(btn.styleData().hasProperty(StylePropertyNames::iconSpacing()));
    QCOMPARE(btn.styleData().property(StylePropertyNames::iconSpacing()).toInt(), 0);
    QVERIFY(btn.styleData().hasStateProperty(StyleState::Hover, StylePropertyNames::backgroundColor()));
    QVERIFY(btn.styleData().hasStateProperty(StyleState::Hover, StylePropertyNames::textColor()));

    btn.hover().setBackgroundColor(Inherit);
    QVERIFY(!btn.styleData().hasStateProperty(StyleState::Hover, StylePropertyNames::backgroundColor()));
    QVERIFY(btn.styleData().hasStateProperty(StyleState::Hover, StylePropertyNames::textColor()));
    QCOMPARE(btn.styleData().stateProperties().size(), 1);

    // Clearing the last property in a StatePropertyBag removes the empty state entry completely.
    btn.hover().setTextColor(Inherit);
    QVERIFY(btn.styleData().stateProperties().isEmpty());
    QVERIFY(btn.styleData().hasProperty(StylePropertyNames::cornerRadius()));
}

void TstThemeResolver::stateSetOrderIndependenceAndProxyLifetimeContracts() {
    static_assert(!std::is_copy_constructible_v<ButtonStateProxy>);
    static_assert(!std::is_move_constructible_v<ButtonStateProxy>);
    static_assert(!std::is_copy_assignable_v<ButtonStateProxy>);
    static_assert(!std::is_move_assignable_v<ButtonStateProxy>);
    static_assert(!std::is_copy_constructible_v<ThemeGlobalStateProxy>);
    static_assert(!std::is_move_constructible_v<ThemeGlobalStateProxy>);
    static_assert(!std::is_copy_assignable_v<ThemeGlobalStateProxy>);
    static_assert(!std::is_move_assignable_v<ThemeGlobalStateProxy>);

    static_assert(CanCallLvalueHover<FilledButtonStyle>::value);
    static_assert(!CanCallRvalueHover<FilledButtonStyle>::value);
    static_assert(!CanCallSetterThenHoverOnRvalue<FilledButtonStyle>::value);
    static_assert(!CanCallAddThenHoverOnRvalue<FilledButtonStyle>::value);
    static_assert(!CanCallDisableThenHoverOnRvalue<FilledButtonStyle>::value);
    static_assert(!CanCallRemoveThenHoverOnRvalue<FilledButtonStyle>::value);
    static_assert(!CanCallRendererThenHoverOnRvalue<FilledButtonStyle>::value);

    static_assert(CanCallLvalueHover<Theme>::value);
    static_assert(!CanCallRvalueHover<Theme>::value);
    static_assert(!CanCallSetterThenHoverOnRvalue<Theme>::value);
    static_assert(!CanCallAddThenHoverOnRvalue<Theme>::value);
    static_assert(!CanCallDisableThenHoverOnRvalue<Theme>::value);
    static_assert(!CanCallClearThenHoverOnRvalue<Theme>::value);

    // D-021: Rvalue state proxy setters return prvalues rather than dangling lvalue references.
    static_assert(std::is_same_v<decltype(std::declval<FilledButtonStyle&>().hover().setBorderWidth(2.0)),
                                 ButtonStateProxy>);
    static_assert(std::is_same_v<decltype(std::declval<ButtonStateProxy&>().setBorderWidth(2.0)),
                                 ButtonStateProxy&>);
    static_assert(std::is_same_v<decltype(std::declval<Theme&>().hover().setAccentColor(QColor())),
                                 ThemeGlobalStateProxy>);
    static_assert(std::is_same_v<decltype(std::declval<ThemeGlobalStateProxy&>().setAccentColor(QColor())),
                                 ThemeGlobalStateProxy&>);
    static_assert(std::is_rvalue_reference_v<decltype(FilledButtonStyle().setCornerRadius(12))>);
    static_assert(std::is_rvalue_reference_v<
                  decltype(Theme::create(std::declval<const QString&>()).setCornerRadius(8))>);
    static_assert(std::is_rvalue_reference_v<decltype(ShadowStyle().setBlurRadius(12.0).setZOrder(-10))>);

    const StateSet a = StateSet(StyleState::Checked) | StyleState::Hover;
    const StateSet b = StateSet(StyleState::Hover) | StyleState::Checked;
    QCOMPARE(a, b);
    QCOMPARE(a.count(), 2);
    QCOMPARE(a.toKey(), QStringLiteral("checked:hover"));
    QCOMPARE(b.toKey(), QStringLiteral("checked:hover"));

    bool ok = false;
    QCOMPARE(StateSet::fromKey(QStringLiteral("hover:checked"), &ok), a);
    QVERIFY(ok);
    QCOMPARE(StateSet::fromKey(QStringLiteral("checked:hover"), &ok), a);
    QVERIFY(ok);
    QCOMPARE(StateSet::fromKey(QStringLiteral("  "), &ok), StateSet());
    QVERIFY(ok);
    StateSet::fromKey(QStringLiteral("checked::hover"), &ok);
    QVERIFY(!ok);
    StateSet::fromKey(QStringLiteral("unknown"), &ok);
    QVERIFY(!ok);

    // Order-independent state chaining writes to the exact same state entry.
    FilledButtonStyle button;
    button.checked().hover().setBackgroundColor(QColor(QStringLiteral("#22c55e"))).setBorderWidth(1.5);
    button.hover().checked().setTextColor(QColor(QStringLiteral("#ffffff")));
    QCOMPARE(button.styleData().stateProperties().size(), 1);
    QVERIFY(button.styleData().hasStateProperty(a, StylePropertyNames::backgroundColor()));
    QVERIFY(button.styleData().hasStateProperty(a, StylePropertyNames::borderWidth()));
    QVERIFY(button.styleData().hasStateProperty(a, StylePropertyNames::textColor()));

    // Chaining from a named proxy does not mutate the parent proxy's state set.
    auto checkedProxy = button.checked();
    QCOMPARE(checkedProxy.states(), StateSet(StyleState::Checked));
    checkedProxy.pressed().setBorderColor(QColor(QStringLiteral("#15803d")));
    checkedProxy.focus().setBorderWidth(2.0);
    QCOMPARE(checkedProxy.states(), StateSet(StyleState::Checked));
    QVERIFY(button.styleData().hasStateProperty(
        StateSet(StyleState::Checked) | StyleState::Pressed, StylePropertyNames::borderColor()));
    QVERIFY(button.styleData().hasStateProperty(
        StateSet(StyleState::Checked) | StyleState::Focus, StylePropertyNames::borderWidth()));
    QVERIFY(!button.styleData().hasStateProperty(
        StateSet(StyleState::Checked) | StyleState::Pressed | StyleState::Focus,
        StylePropertyNames::borderWidth()));

    // Global state proxy on Theme supports order-independent states and Inherit clearing.
    Theme theme = Theme::create(QStringLiteral("States"));
    theme.focus().hover().setBorderColor(QColor(QStringLiteral("#f59e0b")));
    theme.hover().focus().setAccentColor(QColor(QStringLiteral("#0ea5e9")));
    ThemeSnapshotPtr snap = theme.snapshot();
    const StateSet focusHover = StateSet(StyleState::Focus) | StyleState::Hover;
    QCOMPARE(snap->globalStateProperties().size(), 1);
    QCOMPARE(snap->globalStateProperty(focusHover, StylePropertyNames::borderColor()).value<QColor>(),
             QColor(QStringLiteral("#f59e0b")));
    QCOMPARE(snap->globalStateProperty(focusHover, StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0ea5e9")));

    theme.hover().focus().setBorderColor(Inherit);
    snap = theme.snapshot();
    QVERIFY(!snap->hasGlobalStateProperty(focusHover, StylePropertyNames::borderColor()));
    QVERIFY(snap->hasGlobalStateProperty(focusHover, StylePropertyNames::accentColor()));

    // Rvalue widget style construction still chains base setters and effects cleanly into theme.add().
    theme.add(FilledButtonStyle(QStringLiteral("danger"))
                  .setBackgroundColor(QColor(QStringLiteral("#dc2626")))
                  .setCornerRadius(10)
                  .add(SheenStyle().setDuration(600))
                  .disable<SpotlightStyle>());
    QVERIFY(theme.contains<FilledButtonStyle>(QStringLiteral("danger")));
    Theme quickTheme = Theme::create(QStringLiteral("Quick"))
                               .setCornerRadius(8)
                               .add(ShadowStyle().setBlurRadius(12.0).setZOrder(-10))
                               .add(FilledButtonStyle().setCornerRadius(12));
    QVERIFY(quickTheme.isValid());
    QVERIFY(quickTheme.contains<ShadowStyle>());
    QVERIFY(quickTheme.contains<FilledButtonStyle>());
}

void TstThemeResolver::sparseThemeCopyDerivationAndSnapshotIsolation() {
    // Nested QVariantMap / QVariantList references mutated by caller must not leak into styles or snapshots.
    QVariantMap nestedMap;
    QVariant& strengthRef = nestedMap[QStringLiteral("strength")];
    strengthRef = 0.5;
    QVariantMap rendererProps;
    rendererProps.insert(QStringLiteral("nested"), nestedMap);
    rendererProps.insert(QStringLiteral("stops"), QVariantList{0.2, 0.8});

    Theme base = Theme::create(QStringLiteral("Base"));
    base.setColorScheme(ColorScheme::Dark)
        .setAccentColor(QColor(QStringLiteral("#0ea5e9")))
        .setCornerRadius(8)
        .add(SheenStyle().setDuration(700))
        .add(FilledButtonStyle(QStringLiteral("primary"))
                 .setCornerRadius(12)
                 .setRenderer(QStringLiteral("badge"), rendererProps));

    // Mutate caller's nested reference after adding to theme.
    strengthRef = 0.95;

    ThemeSnapshotPtr snap1 = base.snapshot();
    QVERIFY(snap1);

    // Value copy is independent.
    Theme copy = base;
    copy.setCornerRadius(24);
    copy.add(FilledButtonStyle(QStringLiteral("primary")).setCornerRadius(20));

    // Derivation preserves source config under a new name and edits independently.
    Theme derived = Theme::create(QStringLiteral("Derived"), base);
    QVERIFY(derived.isValid());
    QCOMPARE(derived.name(), QStringLiteral("Derived"));
    QCOMPARE(derived.colorScheme(), ColorScheme::Dark);
    QVERIFY(derived.contains<FilledButtonStyle>(QStringLiteral("primary")));
    QVERIFY(derived.contains<SheenStyle>());

    derived.setCornerRadius(4).disable<SheenStyle>();
    base.setAccentColor(QColor(QStringLiteral("#16a34a")));

    // Invalid base produces an invalid derived theme.
    QVERIFY(!Theme::create(QStringLiteral("FromInvalid"), Theme()).isValid());

    // Original published snapshot remains completely untouched by copy, derived, and post-snapshot base edits.
    QCOMPARE(snap1->name(), QStringLiteral("Base"));
    QCOMPARE(snap1->globalProperty(StylePropertyNames::accentColor()).value<QColor>(),
             QColor(QStringLiteral("#0ea5e9")));
    QCOMPARE(snap1->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 8);
    const WidgetStyleData* primaryStyle =
        snap1->findWidgetStyle(StyleTargetKey::make(QStringLiteral("FilledButton"), QStringLiteral("primary")));
    QVERIFY(primaryStyle);
    QCOMPARE(primaryStyle->property(StylePropertyNames::cornerRadius()).toInt(), 12);
    QVERIFY(primaryStyle->hasRenderer());
    QCOMPARE(primaryStyle->renderer()->properties()
                 .value(QStringLiteral("nested")).toMap()
                 .value(QStringLiteral("strength")).toDouble(),
             0.5);

    // Independent copy and derived snapshots reflect their own edits only.
    ThemeSnapshotPtr copySnap = copy.snapshot();
    ThemeSnapshotPtr derivedSnap = derived.snapshot();
    QCOMPARE(copySnap->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 24);
    QCOMPARE(derivedSnap->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 4);
    QVERIFY(derivedSnap->findThemeEffect(SheenStyle::staticEffectId())->isDisabled());
    QVERIFY(snap1->findThemeEffect(SheenStyle::staticEffectId())->isEnabled());

    // Reconstructing an editable Theme from a published snapshot preserves deep equality and isolation.
    Theme roundTripped = Theme::fromSnapshot(snap1);
    QVERIFY(roundTripped.isValid());
    QCOMPARE(*roundTripped.snapshot(), *snap1);
    roundTripped.setCornerRadius(99);
    QCOMPARE(snap1->globalProperty(StylePropertyNames::cornerRadius()).toInt(), 8);

    // Moved-from Theme behaves cleanly as an invalid theme equal to default-constructed Theme.
    Theme movedTarget(std::move(copy));
    QVERIFY(movedTarget.isValid());
    QVERIFY(!copy.isValid());
    QCOMPARE(copy, Theme());

    // D-022: Shared QVariant leaves mutated via caller-retained QVariant::data() pointers cannot
    // contaminate stored styles, derived copies, or published snapshots (top-level and nested).
    Theme leafTheme = Theme::create(QStringLiteral("LeafIsolation"));
    QVariant topFillVariant = QVariant::fromValue(SurfaceFill::solid(Qt::red));
    auto* topFillPtr = static_cast<SurfaceFill*>(topFillVariant.data());
    leafTheme.setGlobalProperty(StylePropertyNames::backgroundColor(), topFillVariant);

    QVariant nestedFillVariant = QVariant::fromValue(SurfaceFill::solid(Qt::red));
    auto* nestedFillPtr = static_cast<SurfaceFill*>(nestedFillVariant.data());
    QVariantMap nestedEffectMap;
    nestedEffectMap.insert(QStringLiteral("fill"), nestedFillVariant);
    EffectStyleData customEffect = EffectStyleData::enabled(QStringLiteral("custom.leaf"));
    customEffect.setProperty(QStringLiteral("nested"), nestedEffectMap);
    leafTheme.addEffect(customEffect);

    s01_test_detail::LargeCustomPayload payload;
    payload.values[0] = 42;
    QVariant customVariant = QVariant::fromValue(payload);
    auto* customPtr = static_cast<s01_test_detail::LargeCustomPayload*>(customVariant.data());
    leafTheme.setGlobalProperty(QStringLiteral("customPayload"), customVariant);

    QString qssText = QStringLiteral("QPushButton { color: red; }");
    QChar* qssPtr = qssText.data();
    leafTheme.setNativeStyleSheet(qssText);

    Theme leafDerived = Theme::create(QStringLiteral("LeafDerived"), leafTheme);
    ThemeSnapshotPtr leafSnap = leafTheme.snapshot();
    ThemeSnapshotPtr leafDerivedSnap = leafDerived.snapshot();

    *topFillPtr = SurfaceFill::solid(Qt::blue);
    *nestedFillPtr = SurfaceFill::solid(Qt::green);
    customPtr->values[0] = 999;
    qssPtr[0] = QLatin1Char('X');

    QCOMPARE(leafTheme.snapshot()->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>(),
             SurfaceFill::solid(Qt::red));
    QCOMPARE(leafSnap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>(),
             SurfaceFill::solid(Qt::red));
    QCOMPARE(leafDerivedSnap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>(),
             SurfaceFill::solid(Qt::red));

    QCOMPARE(leafSnap->findThemeEffect(QStringLiteral("custom.leaf"))
                 ->property(QStringLiteral("nested")).toMap()
                 .value(QStringLiteral("fill")).value<SurfaceFill>(),
             SurfaceFill::solid(Qt::red));
    QCOMPARE(leafDerivedSnap->findThemeEffect(QStringLiteral("custom.leaf"))
                 ->property(QStringLiteral("nested")).toMap()
                 .value(QStringLiteral("fill")).value<SurfaceFill>(),
             SurfaceFill::solid(Qt::red));

    QCOMPARE(leafSnap->globalProperty(QStringLiteral("customPayload"))
                 .value<s01_test_detail::LargeCustomPayload>().values[0], 42);
    QCOMPARE(leafDerivedSnap->globalProperty(QStringLiteral("customPayload"))
                 .value<s01_test_detail::LargeCustomPayload>().values[0], 42);
    QCOMPARE(leafSnap->nativeStyleSheet(), QStringLiteral("QPushButton { color: red; }"));
    QCOMPARE(leafDerivedSnap->nativeStyleSheet(), QStringLiteral("QPushButton { color: red; }"));

    // D-022: Image path, theme name, target role, effect ID, renderer ID, and property keys
    // remain isolated even when caller mutates pre-acquired QString::data() buffers.
    QString imagePath = QStringLiteral("a.png");
    QChar* imagePathPtr = imagePath.data();
    QString themeName = QStringLiteral("Ocean");
    QChar* themeNamePtr = themeName.data();
    QString derivedName = QStringLiteral("OceanDerived");
    QChar* derivedNamePtr = derivedName.data();
    QString roleName = QStringLiteral("danger");
    QChar* roleNamePtr = roleName.data();
    QString effectId = QStringLiteral("custom.glow");
    QChar* effectIdPtr = effectId.data();
    QString rendererId = QStringLiteral("custom.renderer");
    QChar* rendererIdPtr = rendererId.data();
    QString propKey = QStringLiteral("customKey");
    QChar* propKeyPtr = propKey.data();

    Theme strTheme = Theme::create(themeName);
    strTheme.setBackgroundColor(SurfaceFill::fromImage(imagePath));
    strTheme.setGlobalProperty(propKey, 7);
    strTheme.addEffect(EffectStyleData::enabled(effectId));
    strTheme.add(FilledButtonStyle(roleName)
                     .setCornerRadius(10)
                     .setRenderer(rendererId));

    Theme strDerived = Theme::create(derivedName, strTheme);
    ThemeSnapshotPtr strSnap = strTheme.snapshot();
    ThemeSnapshotPtr strDerivedSnap = strDerived.snapshot();

    imagePathPtr[0] = QLatin1Char('b');
    themeNamePtr[0] = QLatin1Char('X');
    derivedNamePtr[0] = QLatin1Char('Y');
    roleNamePtr[0] = QLatin1Char('z');
    effectIdPtr[0] = QLatin1Char('z');
    rendererIdPtr[0] = QLatin1Char('z');
    propKeyPtr[0] = QLatin1Char('z');

    const StyleTargetKey expectedKey = StyleTargetKey::make(QStringLiteral("FilledButton"), QStringLiteral("danger"));
    for (const ThemeSnapshotPtr& currentSnap : {strTheme.snapshot(), strSnap, strDerivedSnap}) {
        QVERIFY(currentSnap);
        const SurfaceFill storedImg = currentSnap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>();
        QCOMPARE(storedImg.type(), SurfaceFill::Type::Image);
        QCOMPARE(storedImg.imageSource(), QStringLiteral("a.png"));
        QVERIFY(currentSnap->hasGlobalProperty(QStringLiteral("customKey")));
        QCOMPARE(currentSnap->globalProperty(QStringLiteral("customKey")).toInt(), 7);
        QVERIFY(currentSnap->containsThemeEffect(QStringLiteral("custom.glow")));

        const WidgetStyleData* roleStyle = currentSnap->findWidgetStyle(expectedKey);
        QVERIFY(roleStyle);
        QCOMPARE(roleStyle->target().role, QStringLiteral("danger"));
        QVERIFY(roleStyle->hasRenderer());
        QCOMPARE(roleStyle->renderer()->rendererId(), QStringLiteral("custom.renderer"));
    }
    QCOMPARE(strTheme.name(), QStringLiteral("Ocean"));
    QCOMPARE(strSnap->name(), QStringLiteral("Ocean"));
    QCOMPARE(strDerived.name(), QStringLiteral("OceanDerived"));
    QCOMPARE(strDerivedSnap->name(), QStringLiteral("OceanDerived"));

    // D-024: SurfaceFill converted from Image to Solid or None keeps its type and effective value
    // across theme storage, derivation, and snapshot round-trip.
    SurfaceFill imageToSolid = SurfaceFill::fromImage(QStringLiteral("a.png"));
    imageToSolid.setSolidColor(QColor(Qt::red));
    QCOMPARE(imageToSolid.type(), SurfaceFill::Type::Solid);

    Theme solidTheme = Theme::create(QStringLiteral("ImageToSolid"));
    solidTheme.setBackgroundColor(imageToSolid);
    Theme solidDerived = Theme::create(QStringLiteral("ImageToSolidDerived"), solidTheme);
    ThemeSnapshotPtr solidSnap = solidTheme.snapshot();
    ThemeSnapshotPtr solidRoundTripSnap = Theme::fromSnapshot(solidSnap).snapshot();
    for (const ThemeSnapshotPtr& currentSnap : {solidSnap, solidDerived.snapshot(), solidRoundTripSnap}) {
        const SurfaceFill stored = currentSnap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>();
        QCOMPARE(stored.type(), SurfaceFill::Type::Solid);
        QCOMPARE(stored.solidColor(), QColor(Qt::red));
    }

    SurfaceFill imageToNone = SurfaceFill::fromImage(QStringLiteral("a.png"));
    imageToNone.setSolidColor(QColor());
    QCOMPARE(imageToNone.type(), SurfaceFill::Type::None);

    Theme noneTheme = Theme::create(QStringLiteral("ImageToNone"));
    noneTheme.setBackgroundColor(imageToNone);
    Theme noneDerived = Theme::create(QStringLiteral("ImageToNoneDerived"), noneTheme);
    ThemeSnapshotPtr noneSnap = noneTheme.snapshot();
    ThemeSnapshotPtr noneRoundTripSnap = Theme::fromSnapshot(noneSnap).snapshot();
    for (const ThemeSnapshotPtr& currentSnap : {noneSnap, noneDerived.snapshot(), noneRoundTripSnap}) {
        const SurfaceFill stored = currentSnap->globalProperty(StylePropertyNames::backgroundColor()).value<SurfaceFill>();
        QCOMPARE(stored.type(), SurfaceFill::Type::None);
        QVERIFY(stored.isEmpty());
        QVERIFY(!stored.solidColor().isValid());
    }
}

void TstThemeResolver::sparseWholeReplacementButtonStylesEffectsAndRendererRef() {
    Theme theme = Theme::create(QStringLiteral("ButtonsAndEffects"));

    // All 9 conflict-free button style classes carry distinct canonical widget type keys.
    theme.add(ButtonStyle().setCornerRadius(6))
        .add(FilledButtonStyle().setCornerRadius(8))
        .add(OutlineButtonStyle().setBorderWidth(2.0))
        .add(BorderedButtonStyle().setBorderWidth(1.5))
        .add(HoverButtonStyle().setHoverIntensity(-0.2))
        .add(FilledIconButtonStyle().setCornerRadius(10))
        .add(OutlineIconButtonStyle().setBorderWidth(1.0))
        .add(BorderedIconButtonStyle().setCornerRadius(4))
        .add(HoverIconButtonStyle().setIconHint(false));

    QVERIFY(theme.contains<ButtonStyle>());
    QVERIFY(theme.contains<FilledButtonStyle>());
    QVERIFY(theme.contains<OutlineButtonStyle>());
    QVERIFY(theme.contains<BorderedButtonStyle>());
    QVERIFY(theme.contains<HoverButtonStyle>());
    QVERIFY(theme.contains<FilledIconButtonStyle>());
    QVERIFY(theme.contains<OutlineIconButtonStyle>());
    QVERIFY(theme.contains<BorderedIconButtonStyle>());
    QVERIFY(theme.contains<HoverIconButtonStyle>());
    QCOMPARE(theme.snapshot()->widgetStyles().size(), 9);

    // Same (widgetType, role) replacement replaces properties, states, effects, and renderer as a whole.
    FilledButtonStyle danger(QStringLiteral("danger"));
    danger.setBackgroundColor(QColor(QStringLiteral("#dc2626")))
        .setCornerRadius(12)
        .setRenderer<DummyStyleRenderer>()
        .add(SheenStyle().setTrigger(SheenStyle::Trigger::Loop).setDuration(800))
        .add(SpotlightStyle().setRadius(140.0).setBorderHighlight(true));
    danger.hover().setBackgroundColor(QColor(QStringLiteral("#b91c1c")));

    theme.add(danger);
    theme.add(FilledIconButtonStyle(QStringLiteral("danger")).setCornerRadius(16));

    // Whole-replace ("FilledButton", "danger") with a minimal style carrying only cornerRadius.
    theme.add(FilledButtonStyle(QStringLiteral("danger")).setCornerRadius(14));

    ThemeSnapshotPtr snap = theme.snapshot();
    const WidgetStyleData* replaced =
        snap->findWidgetStyle(StyleTargetKey::make(QStringLiteral("FilledButton"), QStringLiteral("danger")));
    QVERIFY(replaced);
    QCOMPARE(replaced->property(StylePropertyNames::cornerRadius()).toInt(), 14);
    QVERIFY(!replaced->hasProperty(StylePropertyNames::backgroundColor()));
    QVERIFY(replaced->stateProperties().isEmpty());
    QVERIFY(replaced->effects().isEmpty());
    QVERIFY(!replaced->hasRenderer());

    // Sibling role and sibling icon variant remain untouched.
    const WidgetStyleData* defaultFilled =
        snap->findWidgetStyle(StyleTargetKey::make(QStringLiteral("FilledButton")));
    const WidgetStyleData* dangerIcon =
        snap->findWidgetStyle(StyleTargetKey::make(QStringLiteral("FilledIconButton"), QStringLiteral("danger")));
    QVERIFY(defaultFilled);
    QCOMPARE(defaultFilled->property(StylePropertyNames::cornerRadius()).toInt(), 8);
    QVERIFY(dangerIcon);
    QCOMPARE(dangerIcon->property(StylePropertyNames::cornerRadius()).toInt(), 16);

    // Ordered theme effects replace in place without changing declaration position.
    theme.add(ShadowStyle()
                  .setColor(QColor(0, 0, 0, 64))
                  .setBlurRadius(18.0)
                  .setOffset(QPoint(0, 4))
                  .setEdges(Qt::BottomEdge | Qt::RightEdge)
                  .setZOrder(-50))
        .add(SheenStyle().setTrigger(SheenStyle::Trigger::OnHover).setWidth(0.4).setDuration(600))
        .add(SpotlightStyle().setRadius(120.0).setFadeDuration(200));

    // Replace sheen in place: old width/duration are dropped (whole-effect replacement), index 1 preserved.
    theme.add(SheenStyle().setDuration(900));
    snap = theme.snapshot();
    QCOMPARE(snap->themeEffects().size(), 3);
    QCOMPARE(snap->themeEffects().at(0).effectId, ShadowStyle::staticEffectId());
    QCOMPARE(snap->themeEffects().at(1).effectId, SheenStyle::staticEffectId());
    QCOMPARE(snap->themeEffects().at(2).effectId, SpotlightStyle::staticEffectId());
    QCOMPARE(snap->themeEffects().at(1).property(QStringLiteral("duration")).toInt(), 900);
    QVERIFY(!snap->themeEffects().at(1).hasProperty(QStringLiteral("width")));
    QCOMPARE(snap->themeEffects().at(0).property(QStringLiteral("offset")).toPointF(), QPointF(0.0, 4.0));
    QCOMPARE(snap->themeEffects().at(0).property(QStringLiteral("edges")).toInt(),
             static_cast<int>(Qt::BottomEdge | Qt::RightEdge));
    QCOMPARE(snap->themeEffects().at(0).zOrder.value(), -50);

    // Disabling sheen preserves index 1; removing sheen removes it from the list.
    theme.disable<SheenStyle>();
    snap = theme.snapshot();
    QCOMPARE(snap->themeEffects().at(1).effectId, SheenStyle::staticEffectId());
    QVERIFY(snap->themeEffects().at(1).isDisabled());

    QVERIFY(theme.remove<SheenStyle>());
    QVERIFY(!theme.contains<SheenStyle>());
    QVERIFY(!theme.remove<SheenStyle>());
    QCOMPARE(theme.snapshot()->themeEffects().size(), 2);

    // D-023: Writing an explicit EffectPolicy::Inherit normalizes to removal at both theme and widget layers,
    // so clearing A from [A, B] leaves [B] and re-adding A appends to [B, A], while disable preserves slot order.
    Theme orderTheme = Theme::create(QStringLiteral("EffectOrder"));
    orderTheme.add(ShadowStyle().setBlurRadius(10.0))
        .add(SheenStyle().setDuration(500));

    EffectStyleData inheritShadow;
    inheritShadow.effectId = ShadowStyle::staticEffectId();
    inheritShadow.policy = EffectPolicy::Inherit;
    orderTheme.addEffect(inheritShadow);

    QVERIFY(!orderTheme.contains<ShadowStyle>());
    ThemeSnapshotPtr orderSnap = orderTheme.snapshot();
    QCOMPARE(orderSnap->themeEffects().size(), 1);
    QCOMPARE(orderSnap->themeEffects().at(0).effectId, SheenStyle::staticEffectId());

    orderTheme.add(ShadowStyle().setBlurRadius(20.0));
    orderSnap = orderTheme.snapshot();
    QCOMPARE(orderSnap->themeEffects().size(), 2);
    QCOMPARE(orderSnap->themeEffects().at(0).effectId, SheenStyle::staticEffectId());
    QCOMPARE(orderSnap->themeEffects().at(1).effectId, ShadowStyle::staticEffectId());

    orderTheme.disable<SheenStyle>();
    orderSnap = orderTheme.snapshot();
    QCOMPARE(orderSnap->themeEffects().size(), 2);
    QCOMPARE(orderSnap->themeEffects().at(0).effectId, SheenStyle::staticEffectId());
    QVERIFY(orderSnap->themeEffects().at(0).isDisabled());
    QCOMPARE(orderSnap->themeEffects().at(1).effectId, ShadowStyle::staticEffectId());

    FilledButtonStyle orderButton;
    orderButton.add(ShadowStyle().setBlurRadius(8.0))
        .add(SheenStyle().setDuration(400));
    orderButton.addEffect(inheritShadow);
    QVERIFY(!orderButton.contains<ShadowStyle>());
    QCOMPARE(orderButton.styleData().effects().size(), 1);
    QCOMPARE(orderButton.styleData().effects().at(0).effectId, SheenStyle::staticEffectId());

    orderButton.add(ShadowStyle().setBlurRadius(16.0));
    QCOMPARE(orderButton.styleData().effects().size(), 2);
    QCOMPARE(orderButton.styleData().effects().at(0).effectId, SheenStyle::staticEffectId());
    QCOMPARE(orderButton.styleData().effects().at(1).effectId, ShadowStyle::staticEffectId());

    orderButton.disable<SheenStyle>();
    QCOMPARE(orderButton.styleData().effects().size(), 2);
    QCOMPARE(orderButton.styleData().effects().at(0).effectId, SheenStyle::staticEffectId());
    QVERIFY(orderButton.styleData().effects().at(0).isDisabled());
    QCOMPARE(orderButton.styleData().effects().at(1).effectId, ShadowStyle::staticEffectId());

    // RendererRef variants: RegisteredId, TypeLookup, RuntimeHandle, and Inherit clear.
    const RendererRef byId = RendererRef::byId(QStringLiteral("custom-btn"));
    const RendererRef byType = RendererRef::byType<DummyStyleRenderer>();
    const RendererRef runtime = RendererRef::runtimeHandle(0x1234u);
    QCOMPARE(byId.kind(), RendererRef::Kind::RegisteredId);
    QVERIFY(byId.isSerializable());
    QCOMPARE(byType.kind(), RendererRef::Kind::TypeLookup);
    QVERIFY(byType.isSerializable());
    QVERIFY(byType.typeIndex().has_value());
    QCOMPARE(*byType.typeIndex(), std::type_index(typeid(DummyStyleRenderer)));
    QCOMPARE(runtime.kind(), RendererRef::Kind::RuntimeHandle);
    QVERIFY(!runtime.isSerializable());

    FilledButtonStyle rendererTest;
    rendererTest.setRenderer(byType);
    QVERIFY(rendererTest.styleData().hasRenderer());
    QCOMPARE(*rendererTest.styleData().renderer(), byType);
    rendererTest.setRenderer(Inherit);
    QVERIFY(!rendererTest.styleData().hasRenderer());
}

void TstThemeResolver::v2BidirectionalColorAndFillDerivation() {
    // Positive intensity always darkens, even on very dark colors (unlike Auto lifting).
    const QColor nearBlack(16, 16, 16);
    const QColor darkened = SurfaceFill::deriveColor(nearBlack, 0.5);
    QCOMPARE(darkened, QColor(8, 8, 8));

    // Negative intensity reliably lightens pure black toward white.
    const QColor pureBlack(0, 0, 0);
    const QColor lightenedBlack = SurfaceFill::deriveColor(pureBlack, -0.2);
    QCOMPARE(lightenedBlack, QColor(51, 51, 51));
    QCOMPARE(SurfaceFill::deriveColor(pureBlack, 0.2), pureBlack);

    // Zero intensity preserves original fill and color unchanged.
    const QColor midBlue(100, 150, 200);
    QCOMPARE(SurfaceFill::deriveColor(midBlue, 0.0), midBlue);
    const SurfaceFill solidBlue = SurfaceFill::solid(midBlue);
    QCOMPARE(solidBlue.withIntensity(0.0), solidBlue);

    // Completely transparent color stays completely transparent across positive, negative, Auto, and disabledOpacity.
    const SurfaceFill transparentFill = SurfaceFill::solid(QColor(Qt::transparent));
    QCOMPARE(transparentFill.withIntensity(0.25).solidColor().alpha(), 0);
    QCOMPARE(transparentFill.withIntensity(-0.25).solidColor().alpha(), 0);
    QCOMPARE(transparentFill.withDisabledOpacity(0.45).solidColor().alpha(), 0);
    QCOMPARE(StyleDerivationUtils::deriveFill(transparentFill, StyleState::Hover, {}).solidColor().alpha(), 0);

    // None fill stays None.
    QCOMPARE(SurfaceFill::none().withIntensity(0.2), SurfaceFill::none());
    QCOMPARE(SurfaceFill::none().withDisabledOpacity(0.45), SurfaceFill::none());

    // D-018: disabledOpacity scales overall opacity ONCE (0.8 * 0.5 * 0.45 = 0.18) for both solid and gradient fills.
    const QColor halfAlphaRed = QColor::fromRgbF(0.8, 0.2, 0.2, 0.5);
    const SurfaceFill solidHalf = SurfaceFill::solid(halfAlphaRed, 0.8);
    const SurfaceFill solidDisabled = solidHalf.withDisabledOpacity(0.45);
    QVERIFY(qAbs(solidDisabled.opacity() - 0.36) < 1e-6);
    QCOMPARE(solidDisabled.solidColor().alpha(), halfAlphaRed.alpha());
    const qreal solidEffectiveAlpha = solidDisabled.opacity() * solidDisabled.solidColor().alphaF();
    QVERIFY2(qAbs(solidEffectiveAlpha - 0.18) < 0.005,
             qPrintable(QStringLiteral("solidEffectiveAlpha=%1").arg(solidEffectiveAlpha)));

    const QColor stopA = QColor::fromRgbF(0.2, 0.4, 0.8, 0.5);
    const QColor stopB = QColor::fromRgbF(0.6, 0.2, 0.8, 0.5);
    const SurfaceFill gradHalf = SurfaceFill::linearGradient(45.0, stopA, stopB, 0.8);
    const SurfaceFill gradDisabled = gradHalf.withDisabledOpacity(0.45);
    QVERIFY(qAbs(gradDisabled.opacity() - 0.36) < 1e-6);
    QCOMPARE(gradDisabled.stops().at(0).second.alpha(), stopA.alpha());
    QCOMPARE(gradDisabled.stops().at(1).second.alpha(), stopB.alpha());
    const qreal gradEffectiveAlpha = gradDisabled.opacity() * gradDisabled.stops().at(0).second.alphaF();
    QVERIFY2(qAbs(gradEffectiveAlpha - 0.18) < 0.005,
             qPrintable(QStringLiteral("gradEffectiveAlpha=%1").arg(gradEffectiveAlpha)));

    // Standalone QColor disabledOpacity scales alpha once.
    const QColor textCol(30, 40, 50, 200);
    QCOMPARE(SurfaceFill::applyDisabledOpacity(textCol, 0.45).alpha(), 90);

    // Gradient, Mesh, Aurora, and Image fills all support signed intensity & disabledOpacity.
    const SurfaceFill gradDark = gradHalf.withIntensity(0.25);
    QVERIFY(gradDark.stops().at(0).second.red() < stopA.red());
    QCOMPARE(gradDark.stops().at(0).second.alpha(), stopA.alpha());

    const SurfaceFill radial = SurfaceFill::radialGradient(QColor(80, 100, 120), QColor(20, 40, 60));
    QVERIFY(radial.withIntensity(-0.25).stops().at(0).second.red() > 80);

    const SurfaceFill conical = SurfaceFill::conicalGradient(QColor(80, 100, 120), QColor(20, 40, 60));
    QVERIFY(conical.withIntensity(0.25).stops().at(0).second.red() < 80);

    const SurfaceFill mesh = SurfaceFill::meshGradient({
        {QPointF(0.0, 0.0), QColor(0, 0, 0)},
        {QPointF(1.0, 1.0), QColor(100, 100, 100)}
    });
    const SurfaceFill meshLight = mesh.withIntensity(-0.2);
    QCOMPARE(meshLight.meshPoints().at(0).color, QColor(51, 51, 51));
    QVERIFY(meshLight.meshPoints().at(1).color.red() > 100);

    SurfaceFill::AuroraRibbon ribbon;
    ribbon.color = QColor(40, 80, 120);
    const SurfaceFill aurora = SurfaceFill::auroraGradient(QColor(0, 0, 0), {ribbon});
    const SurfaceFill auroraLight = aurora.withIntensity(-0.2);
    QCOMPARE(auroraLight.auroraBaseColor(), QColor(51, 51, 51));
    QVERIFY(auroraLight.auroraRibbons().at(0).color.red() > 40);

    const SurfaceFill img = SurfaceFill::fromImage(QStringLiteral(":/textures/bg.png"));
    const SurfaceFill imgDark = img.withIntensity(0.2);
    QCOMPARE(imgDark.imageOverlay().red(), 0);
    QCOMPARE(imgDark.imageOverlay().alpha(), 51);
    const SurfaceFill imgLight = img.withIntensity(-0.2);
    QCOMPARE(imgLight.imageOverlay().red(), 255);
    QCOMPARE(imgLight.imageOverlay().alpha(), 51);
    const SurfaceFill imgChained = imgDark.withIntensity(0.2);
    QVERIFY(imgChained.imageOverlay().alpha() > imgDark.imageOverlay().alpha());
    QVERIFY(qAbs(img.withDisabledOpacity(0.45).opacity() - 0.45) < 1e-6);

    // Unset coefficients preserve Auto behavior.
    const AutoDerivationConfig autoCfg;
    const DerivationCoefficients emptyCoeffs;
    QCOMPARE(StyleDerivationUtils::deriveFill(SurfaceFill::solid(QColor(10, 10, 10)),
                                              StyleState::Hover, emptyCoeffs, autoCfg),
             SurfaceFill::solid(QColor(10, 10, 10)).adjusted(autoCfg.hoverDarkerFactor));
}

void TstThemeResolver::v2LayeredPriorityRoleFirstTypeChainAndOrderIndependence() {
    auto makeFilledIconInput = [](const QString& role) {
        StyleResolveInputV2 input;
        input.typeChain = QStringList{
            FilledIconButtonStyle::staticWidgetType(),
            FilledButtonStyle::staticWidgetType(),
            ButtonStyle::staticWidgetType()
        };
        input.role = role;
        input.semanticBindings = StyleResolverV2::standardButtonBindings(FilledIconButtonStyle::staticWidgetType());
        input.defaults.setProperty(StylePropertyNames::backgroundColor(),
                                   WidgetStyleData::encodeFillColor(QColor(QStringLiteral("#64748b"))));
        input.defaults.setProperty(StylePropertyNames::textColor(), QColor(Qt::white));
        input.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        input.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        input.collectTrace = true;
        return input;
    };

    // D-002: Explicit ButtonStyle("primary") rule in Layer 3 beats built-in SemanticGlobal accentColor in Layer 2.
    {
        Theme theme = Theme::create(QStringLiteral("Brand"));
        theme.setAccentColor(QColor(QStringLiteral("#0284c7")))
            .add(ButtonStyle(QStringLiteral("primary")).setBackgroundColor(QColor(QStringLiteral("#7c3aed"))));

        StyleResolveInputV2 input = makeFilledIconInput(QStringLiteral("primary"));
        input.globalTheme = theme.snapshot();
        const StyleResolveResultV2 res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#7c3aed"))));
        const PropertyResolveTrace* bgTrace = res.trace.find(StylePropertyNames::backgroundColor());
        QVERIFY(bgTrace);
        QCOMPARE(bgTrace->sourceLayer, StyleSourceLayer::ThemeRule);
        QCOMPARE(bgTrace->matchedRule, StyleTargetKey::make(QStringLiteral("Button"), QStringLiteral("primary")));
    }

    // Role-first > type-chain, independent of add() order.
    {
        Theme orderA = Theme::create(QStringLiteral("OrderA"));
        orderA.add(ButtonStyle(QStringLiteral("danger")).setCornerRadius(8))
            .add(FilledIconButtonStyle().setCornerRadius(20));

        Theme orderB = Theme::create(QStringLiteral("OrderB"));
        orderB.add(FilledIconButtonStyle().setCornerRadius(20))
            .add(ButtonStyle(QStringLiteral("danger")).setCornerRadius(8));

        StyleResolveInputV2 dangerIn = makeFilledIconInput(QStringLiteral("danger"));
        dangerIn.globalTheme = orderA.snapshot();
        const StyleResolveResultV2 resA = StyleResolverV2::resolve(dangerIn);
        dangerIn.globalTheme = orderB.snapshot();
        const StyleResolveResultV2 resB = StyleResolverV2::resolve(dangerIn);
        QCOMPARE(resA.style.cornerRadius(), 8);
        QCOMPARE(resB.style.cornerRadius(), 8);

        StyleResolveInputV2 plainIn = makeFilledIconInput(QString());
        plainIn.globalTheme = orderA.snapshot();
        QCOMPARE(StyleResolverV2::resolve(plainIn).style.cornerRadius(), 20);

        // Orthogonal property falls back to unroled variant rule when role rule omits cornerRadius.
        Theme ortho = Theme::create(QStringLiteral("Ortho"));
        ortho.add(ButtonStyle(QStringLiteral("danger")).setBackgroundColor(QColor(QStringLiteral("#dc2626"))))
            .add(FilledIconButtonStyle().setCornerRadius(20));
        dangerIn.globalTheme = ortho.snapshot();
        const StyleResolveResultV2 orthoRes = StyleResolverV2::resolve(dangerIn);
        QCOMPARE(orthoRes.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#dc2626"))));
        QCOMPARE(orthoRes.style.cornerRadius(), 20);

        // Specific FilledButtonStyle("danger") overrides ButtonStyle("danger") for both Filled and FilledIcon.
        ortho.add(FilledButtonStyle(QStringLiteral("danger")).setCornerRadius(12));
        dangerIn.globalTheme = ortho.snapshot();
        QCOMPARE(StyleResolverV2::resolve(dangerIn).style.cornerRadius(), 12);
    }

    // D-007 + D-013 full 5-row provenance table (red base vs blue global hover).
    {
        const QColor blue(QStringLiteral("#0284c7"));
        const QColor darkBlue(QStringLiteral("#0369a1"));
        const QColor red(QStringLiteral("#dc2626"));
        const QColor darkRed(QStringLiteral("#b91c1c"));

        Theme theme = Theme::create(QStringLiteral("Ocean"));
        theme.setAccentColor(blue).setHoverIntensity(0.2).setPressedIntensity(0.35);
        theme.hover().setAccentColor(darkBlue);

        StyleResolveInputV2 input = makeFilledIconInput(QStringLiteral("danger"));
        input.globalTheme = theme.snapshot();

        // Row 1: No danger rule -> inherits theme hover accent darkBlue.
        StyleResolveResultV2 res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkBlue));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Hover)->sourceLayer,
                 StyleSourceLayer::SemanticGlobal);

        // Row 2: Add danger red base -> hover derives from red (NEVER jumps to theme darkBlue!).
        FilledButtonStyle danger(QStringLiteral("danger"));
        danger.setBackgroundColor(red);
        theme.add(danger);
        input.globalTheme = theme.snapshot();
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(red).withIntensity(0.2));
        const PropertyResolveTrace* hoverTrace = res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Hover);
        QVERIFY(hoverTrace);
        QCOMPARE(hoverTrace->sourceLayer, StyleSourceLayer::ThemeRule);
        QCOMPARE(hoverTrace->origin, ResolveValueOrigin::Derived);

        // Row 3: Add explicit darkRed hover -> hover uses darkRed, pressed still derives from red.
        danger.hover().setBackgroundColor(darkRed);
        theme.add(danger);
        input.globalTheme = theme.snapshot();
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkRed));
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(red).withIntensity(0.35));

        // Row 4: Clear danger hover with Inherit (D-013) -> hover returns to deriving from red.
        danger.hover().setBackgroundColor(Inherit);
        theme.add(danger);
        input.globalTheme = theme.snapshot();
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(red).withIntensity(0.2));

        // Row 5: Clear danger base with Inherit (D-013) -> re-inherits theme darkBlue hover!
        danger.setBackgroundColor(Inherit);
        theme.add(danger);
        input.globalTheme = theme.snapshot();
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkBlue));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Hover)->sourceLayer,
                 StyleSourceLayer::SemanticGlobal);
    }

    // D-007 across ScopePatch vs ThemeRule + Replace truncation + Transparent vs Inherit.
    {
        const QColor blue(QStringLiteral("#2563eb"));
        const QColor darkBlue(QStringLiteral("#1d4ed8"));
        const QColor red(QStringLiteral("#dc2626"));

        Theme globalTheme = Theme::create(QStringLiteral("Global"));
        FilledButtonStyle globalBtn;
        globalBtn.setBackgroundColor(blue);
        globalBtn.hover().setBackgroundColor(darkBlue);
        globalTheme.setHoverIntensity(0.15).add(globalBtn);

        Theme scopePatch = Theme::create(QStringLiteral("ScopePatch"));
        scopePatch.add(FilledButtonStyle().setBackgroundColor(red));

        StyleResolveInputV2 input = makeFilledIconInput(QString());
        input.globalTheme = globalTheme.snapshot();
        input.scopes = {{ScopeMode::Inherit, {}, scopePatch.snapshot()}};

        // Scope sets red base -> hover derives from red rather than jumping to globalTheme's darkBlue.
        StyleResolveResultV2 res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(red).withIntensity(0.15));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Hover)->sourceLayer,
                 StyleSourceLayer::ScopePatch);

        // Explicit transparent in higher scope stops lookup (does NOT fall through to global blue).
        Theme transparentScope = Theme::create(QStringLiteral("TransparentScope"));
        transparentScope.add(FilledButtonStyle().setBackgroundColor(QColor(Qt::transparent)));
        input.scopes = {{ScopeMode::Inherit, {}, transparentScope.snapshot()}};
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.style.backgroundFill(), SurfaceFill::solid(QColor(Qt::transparent)));
        QCOMPARE(res.style.backgroundFill(StyleState::Hover).solidColor().alpha(), 0);

        // Replace scope with blank theme truncates outer Inherit scopes and globalTheme back to WidgetDefault.
        Theme blankReplace = Theme::create(QStringLiteral("BlankPanel"));
        input.scopes = {
            {ScopeMode::Inherit, {}, scopePatch.snapshot()},
            {ScopeMode::Replace, blankReplace.snapshot(), {}}
        };
        res = StyleResolverV2::resolve(input);
        QCOMPARE(res.effectiveThemeName, QStringLiteral("BlankPanel"));
        QCOMPARE(res.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#64748b"))));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor())->sourceLayer, StyleSourceLayer::WidgetDefault);
    }

    // Semantic fallbackGlobalProperty: CardBox surfaceColor falls back to backgroundColor only when surfaceColor is unset.
    {
        Theme theme = Theme::create(QStringLiteral("CardTheme"));
        theme.setBackgroundColor(QColor(QStringLiteral("#f1f5f9")));

        StyleResolveInputV2 cardIn;
        cardIn.typeChain = QStringList{QStringLiteral("CardBox")};
        cardIn.semanticBindings = {
            {StylePropertyNames::backgroundColor(), StylePropertyNames::surfaceColor(),
             StylePropertyNames::backgroundColor(), true}
        };
        cardIn.globalTheme = theme.snapshot();
        QCOMPARE(StyleResolverV2::resolve(cardIn).style.backgroundFill(),
                 SurfaceFill::solid(QColor(QStringLiteral("#f1f5f9"))));

        theme.setSurfaceColor(QColor(QStringLiteral("#ffffff")));
        cardIn.globalTheme = theme.snapshot();
        QCOMPARE(StyleResolverV2::resolve(cardIn).style.backgroundFill(),
                 SurfaceFill::solid(QColor(QStringLiteral("#ffffff"))));
    }
}

void TstThemeResolver::v2CombinedStatesConflictResolutionAndBackgroundRule() {
    // State normalization rules.
    QCOMPARE(StyleResolverV2::normalizeStates(
                 StyleState::Disabled | StyleState::Hover | StyleState::Pressed | StyleState::Focus | StyleState::Checked),
             StyleState::Disabled | StyleState::Checked);
    QCOMPARE(StyleResolverV2::normalizeStates(StyleState::Pressed | StyleState::Hover | StyleState::Focus),
             StyleState::Pressed | StyleState::Focus);
    QCOMPARE(StyleResolverV2::normalizeStates(StyleState::ReadOnly | StyleState::Focus),
             StyleState::ReadOnly | StyleState::Focus);

    const QColor baseSlate(QStringLiteral("#64748b"));
    const QColor green(QStringLiteral("#16a34a"));
    const QColor gray(QStringLiteral("#9ca3af"));
    const QColor explicitCheckedDisabled(QStringLiteral("#4d7c0f"));
    const QColor checkedHoverCol(QStringLiteral("#22c55e"));
    const QColor focusHoverCol(QStringLiteral("#f59e0b"));
    const QColor checkedFocusBorder(QStringLiteral("#10b981"));
    const QColor focusHoverBorder(QStringLiteral("#eab308"));

    Theme theme = Theme::create(QStringLiteral("ConflictMatrix"));
    theme.setHoverIntensity(0.15)
        .setPressedIntensity(0.30)
        .setCheckedIntensity(0.20)
        .setDisabledOpacity(0.45);

    FilledButtonStyle btn;
    btn.setBackgroundColor(baseSlate);
    btn.checked().setBackgroundColor(green);
    btn.disabled().setBackgroundColor(gray);
    btn.pressed().setBackgroundColor(gray);
    btn.checked().hover().setBackgroundColor(checkedHoverCol);
    btn.focus().hover().setBackgroundColor(focusHoverCol);
    btn.checked().focus().setBorderColor(checkedFocusBorder);
    btn.focus().hover().setBorderColor(focusHoverBorder);
    theme.add(btn);

    StyleResolveInputV2 input;
    input.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
    input.requestedStates = {
        StyleState::Checked | StyleState::Disabled,
        StyleState::Checked | StyleState::Pressed,
        StyleState::Checked | StyleState::Focus | StyleState::Hover,
        StyleState::Disabled | StyleState::Hover
    };
    input.globalTheme = theme.snapshot();
    input.collectTrace = true;

    StyleResolveResultV2 res = StyleResolverV2::resolve(input);

    // Table row 1 (D-006): checked + disabled derives from green checked (NOT gray disabled!).
    QCOMPARE(res.style.backgroundFill(StyleState::Checked | StyleState::Disabled),
             SurfaceFill::solid(green).withDisabledOpacity(0.45));
    const PropertyResolveTrace* cdTrace =
        res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Checked | StyleState::Disabled);
    QVERIFY(cdTrace);
    QCOMPARE(cdTrace->matchedStates, StateSet(StyleState::Checked));
    QCOMPARE(cdTrace->origin, ResolveValueOrigin::Derived);

    // D-006: checked + pressed also derives from green checked (NOT gray pressed!).
    QCOMPARE(res.style.backgroundFill(StyleState::Checked | StyleState::Pressed),
             SurfaceFill::solid(green).withIntensity(0.30));

    // Table row 3: checked + focus + hover -> focus:hover beats checked:hover for background.
    QCOMPARE(res.style.backgroundFill(StyleState::Checked | StyleState::Focus | StyleState::Hover),
             SurfaceFill::solid(focusHoverCol));

    // Table row 4: checked + focus + hover -> checked:focus beats focus:hover for borderColor.
    QCOMPARE(res.style.borderColor(StyleState::Checked | StyleState::Focus | StyleState::Hover),
             checkedFocusBorder);

    // Normalized lookup: Disabled | Hover normalizes to Disabled and hits explicit gray disabled.
    QCOMPARE(res.style.backgroundFill(StyleState::Disabled | StyleState::Hover), SurfaceFill::solid(gray));

    // Table row 2: adding explicit checked:disabled beats deriving from checked.
    btn.checked().disabled().setBackgroundColor(explicitCheckedDisabled);
    theme.add(btn);
    input.globalTheme = theme.snapshot();
    res = StyleResolverV2::resolve(input);
    QCOMPARE(res.style.backgroundFill(StyleState::Checked | StyleState::Disabled),
             SurfaceFill::solid(explicitCheckedDisabled));

    // Checked + hover with ONLY base color derives checked first, then applies hoverIntensity.
    Theme baseOnlyTheme = Theme::create(QStringLiteral("BaseOnly"));
    baseOnlyTheme.setCheckedIntensity(0.20)
        .setHoverIntensity(0.10)
        .add(FilledButtonStyle().setBackgroundColor(QColor(200, 100, 50)));
    StyleResolveInputV2 baseOnlyIn;
    baseOnlyIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType()};
    baseOnlyIn.requestedStates = {StyleState::Checked, StyleState::Checked | StyleState::Hover};
    baseOnlyIn.globalTheme = baseOnlyTheme.snapshot();
    const StyleResolveResultV2 baseOnlyRes = StyleResolverV2::resolve(baseOnlyIn);
    const SurfaceFill expectedChecked = SurfaceFill::solid(QColor(200, 100, 50)).withIntensity(0.20);
    QCOMPARE(baseOnlyRes.style.backgroundFill(StyleState::Checked), expectedChecked);
    QCOMPARE(baseOnlyRes.style.backgroundFill(StyleState::Checked | StyleState::Hover),
             expectedChecked.withIntensity(0.10));

    // Persistent Error/Selected states also participate in Step-2 derivation.
    WidgetStyleData errorInputRule(StyleTargetKey::make(QStringLiteral("LineEdit")));
    errorInputRule.setProperty(StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(QColor(Qt::white)));
    errorInputRule.setStateProperty(StyleState::Error, StylePropertyNames::backgroundColor(),
                                    WidgetStyleData::encodeFillColor(QColor(254, 226, 226)));
    Theme inputTheme = Theme::create(QStringLiteral("Inputs"));
    inputTheme.setHoverIntensity(0.10).addWidgetStyle(errorInputRule);
    StyleResolveInputV2 errIn;
    errIn.typeChain = QStringList{QStringLiteral("LineEdit")};
    errIn.requestedStates = {StyleState::Error | StyleState::Hover};
    errIn.globalTheme = inputTheme.snapshot();
    QCOMPARE(StyleResolverV2::resolve(errIn).style.backgroundFill(StyleState::Error | StyleState::Hover),
             SurfaceFill::solid(QColor(254, 226, 226)).withIntensity(0.10));
}

void TstThemeResolver::v2CoefficientChangeDiffTraceAndValidation() {
    auto makeInput = [](const ThemeSnapshotPtr& snap, const QVector<ScopeLayerV2>& scopes = {}) {
        StyleResolveInputV2 input;
        input.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        input.semanticBindings = StyleResolverV2::standardButtonBindings(FilledButtonStyle::staticWidgetType());
        input.requestedStates = {
            StyleState::Hover,
            StyleState::Pressed,
            StyleState::Checked,
            StyleState::Checked | StyleState::Hover,
            StyleState::Disabled
        };
        input.globalTheme = snap;
        input.scopes = scopes;
        input.collectTrace = true;
        return input;
    };

    // Changing ONLY hoverIntensity recomputes derived hover colors and emits a Fill StyleDiffV2.
    Theme themeA = Theme::create(QStringLiteral("CoeffA"));
    themeA.setAccentColor(QColor(100, 120, 140))
        .setCornerRadius(8)
        .setHoverIntensity(0.20)
        .setDisabledOpacity(0.45)
        .add(SheenStyle().setDuration(600));

    Theme themeB = Theme::create(QStringLiteral("CoeffB"), themeA);
    themeB.setHoverIntensity(-0.20);

    const StyleResolveResultV2 resA = StyleResolverV2::resolve(makeInput(themeA.snapshot()));
    const StyleResolveResultV2 resB = StyleResolverV2::resolve(makeInput(themeB.snapshot()));
    QVERIFY(resA.style.backgroundFill(StyleState::Hover) != resB.style.backgroundFill(StyleState::Hover));
    QVERIFY(resA.style.backgroundFill(StyleState::Checked | StyleState::Hover)
            != resB.style.backgroundFill(StyleState::Checked | StyleState::Hover));

    const StyleDiffV2 coeffDiff = StyleDiffV2::compute(resA.style, resB.style);
    QVERIFY(!coeffDiff.isEmpty());
    QVERIFY(coeffDiff.coefficientsChanged);
    QVERIFY(coeffDiff.categories.testFlag(StyleChangeCategory::Fill));
    QVERIFY(coeffDiff.updatedStateProperties.contains(StateSet(StyleState::Hover)));
    QVERIFY(coeffDiff.updatedStateProperties.contains(StyleState::Checked | StyleState::Hover));

    // D-013: Explicit zero coefficient in scope overrides outer intensity; Inherit restores outer intensity.
    Theme zeroScope = Theme::create(QStringLiteral("ZeroScope"));
    zeroScope.setHoverIntensity(0.0);
    const StyleResolveResultV2 resZero = StyleResolverV2::resolve(
        makeInput(themeA.snapshot(), {{ScopeMode::Inherit, {}, zeroScope.snapshot()}}));
    QCOMPARE(resZero.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(QColor(100, 120, 140)));

    zeroScope.setHoverIntensity(Inherit);
    const StyleResolveResultV2 resRestored = StyleResolverV2::resolve(
        makeInput(themeA.snapshot(), {{ScopeMode::Inherit, {}, zeroScope.snapshot()}}));
    QCOMPARE(resRestored.style.backgroundFill(StyleState::Hover),
             SurfaceFill::solid(QColor(100, 120, 140)).withIntensity(0.20));

    // Closed-loop StyleDiffV2: A -> B == B, A -> C -> B == B, A -> B -> A == A.
    Theme themeC = Theme::create(QStringLiteral("CoeffC"));
    themeC.setAccentColor(QColor(30, 60, 90))
        .setCornerRadius(16)
        .setAnimationDuration(180)
        .setEasingCurve(QEasingCurve::InOutQuad)
        .add(FilledButtonStyle().setRenderer(QStringLiteral("custom-filled")).add(SpotlightStyle().setRadius(90.0)));
    const StyleResolveResultV2 resC = StyleResolverV2::resolve(makeInput(themeC.snapshot()));

    ResolvedStyleV2 stateAB = resA.style;
    StyleDiffV2::compute(stateAB, resB.style).applyTo(stateAB);
    QCOMPARE(stateAB, resB.style);

    ResolvedStyleV2 stateACB = resA.style;
    StyleDiffV2::compute(stateACB, resC.style).applyTo(stateACB);
    QCOMPARE(stateACB, resC.style);
    StyleDiffV2::compute(stateACB, resB.style).applyTo(stateACB);
    QCOMPARE(stateACB, resB.style);

    ResolvedStyleV2 stateABA = resA.style;
    StyleDiffV2::compute(stateABA, resB.style).applyTo(stateABA);
    StyleDiffV2::compute(stateABA, resA.style).applyTo(stateABA);
    QCOMPARE(stateABA, resA.style);

    // Snapshot validation diagnoses unreachable state combinations, out-of-range coefficients, invalid QColor, and negative geometry.
    QVERIFY(StyleResolverV2::validateSnapshot(*themeA.snapshot()).isEmpty());

    Theme badTheme = Theme::create(QStringLiteral("BadTheme"));
    badTheme.setHoverIntensity(1.5)
        .setDisabledOpacity(-0.1)
        .setCornerRadius(-4)
        .setAccentColor(QColor());
    FilledButtonStyle badBtn;
    badBtn.disabled().pressed().setBackgroundColor(QColor(Qt::red));
    badTheme.add(badBtn);

    const QVector<StyleValidationError> validationErrors = StyleResolverV2::validateSnapshot(*badTheme.snapshot());
    QVERIFY(validationErrors.size() >= 5);
    bool hasUnreachable = false;
    bool hasBadIntensity = false;
    bool hasBadDisabledOpacity = false;
    bool hasInvalidColor = false;
    bool hasNegativeRadius = false;
    for (const StyleValidationError& err : validationErrors) {
        if (err.field.contains(QStringLiteral("disabled:pressed")))
            hasUnreachable = true;
        if (err.field == StylePropertyNames::hoverIntensity())
            hasBadIntensity = true;
        if (err.field == StylePropertyNames::disabledOpacity())
            hasBadDisabledOpacity = true;
        if (err.field == StylePropertyNames::accentColor())
            hasInvalidColor = true;
        if (err.field == StylePropertyNames::cornerRadius())
            hasNegativeRadius = true;
    }
    QVERIFY(hasUnreachable);
    QVERIFY(hasBadIntensity);
    QVERIFY(hasBadDisabledOpacity);
    QVERIFY(hasInvalidColor);
    QVERIFY(hasNegativeRadius);
}

void TstThemeResolver::v2OnDemandCombinedStatesAutoFallbackImageOverlayStrictValidationAndTrace() {
    // --- D-025: Empty requestedStates resolves arbitrary valid combinations & extended states on demand ---
    {
        const QColor red(QStringLiteral("#dc2626"));
        const QColor green(QStringLiteral("#16a34a"));
        const QColor lime(QStringLiteral("#84cc16"));
        const QColor amber(QStringLiteral("#f59e0b"));
        const QColor blueBorder(QStringLiteral("#2563eb"));
        const QColor goldBorder(QStringLiteral("#eab308"));

        Theme themeA = Theme::create(QStringLiteral("OnDemandA"));
        themeA.setHoverIntensity(0.20)
            .setPressedIntensity(0.35)
            .setDisabledOpacity(0.45);

        FilledButtonStyle btn;
        btn.setBackgroundColor(red).setCornerRadius(10);
        btn.checked().setBackgroundColor(green);
        btn.checked().hover().setBackgroundColor(lime);
        btn.focus().hover().setBackgroundColor(amber);
        btn.checked().focus().setBorderColor(blueBorder);
        btn.focus().hover().setBorderColor(goldBorder);
        themeA.add(btn);

        StyleResolveInputV2 input;
        input.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        input.supportedStates = StyleState::Hover | StyleState::Pressed | StyleState::Focus
            | StyleState::Checked | StyleState::Disabled;
        // Intentionally leave input.requestedStates EMPTY!
        input.globalTheme = themeA.snapshot();
        input.collectTrace = true;

        const StyleResolveResultV2 resA = StyleResolverV2::resolve(input);
        QVERIFY(resA.style.isStateResolved(StyleState::Checked | StyleState::Hover));
        QVERIFY(resA.style.isStateResolved(StyleState::Checked | StyleState::Focus | StyleState::Hover));

        // Explicit checked:hover hit with empty requestedStates.
        QCOMPARE(resA.style.backgroundFill(StyleState::Checked | StyleState::Hover), SurfaceFill::solid(lime));
        // Persistent checked + pressed and checked + disabled derived on demand.
        QCOMPARE(resA.style.backgroundFill(StyleState::Checked | StyleState::Pressed),
                 SurfaceFill::solid(green).withIntensity(0.35));
        QCOMPARE(resA.style.backgroundFill(StyleState::Checked | StyleState::Disabled),
                 SurfaceFill::solid(green).withDisabledOpacity(0.45));
        // focus:hover and checked:focus:hover conflict resolution on demand.
        QCOMPARE(resA.style.backgroundFill(StyleState::Focus | StyleState::Hover), SurfaceFill::solid(amber));
        QCOMPARE(resA.style.backgroundFill(StyleState::Checked | StyleState::Focus | StyleState::Hover),
                 SurfaceFill::solid(amber));
        QCOMPARE(resA.style.borderColor(StyleState::Checked | StyleState::Focus | StyleState::Hover),
                 blueBorder);

        // Removing explicit checked:hover derives checked:hover automatically from checked background.
        btn.checked().hover().setBackgroundColor(Inherit);
        Theme themeDerived = Theme::create(QStringLiteral("OnDemandDerived"), themeA);
        themeDerived.add(btn);
        input.globalTheme = themeDerived.snapshot();
        const StyleResolveResultV2 resDerived = StyleResolverV2::resolve(input);
        QCOMPARE(resDerived.style.backgroundFill(StyleState::Checked | StyleState::Hover),
                 SurfaceFill::solid(green).withIntensity(0.20));

        // Modifying ONLY a combined state color produces a non-empty Fill StyleDiffV2 under empty requestedStates.
        FilledButtonStyle btnB = btn;
        btnB.checked().hover().setBackgroundColor(QColor(QStringLiteral("#22c55e")));
        Theme themeB = Theme::create(QStringLiteral("OnDemandB"), themeA);
        themeB.add(btnB);
        input.globalTheme = themeB.snapshot();
        const StyleResolveResultV2 resB = StyleResolverV2::resolve(input);

        const StyleDiffV2 comboDiff = StyleDiffV2::compute(resA.style, resB.style);
        QVERIFY(!comboDiff.isEmpty());
        QVERIFY(comboDiff.categories.testFlag(StyleChangeCategory::Fill));
        QVERIFY(comboDiff.updatedStateProperties.contains(StyleState::Checked | StyleState::Hover));
        ResolvedStyleV2 applied = resA.style;
        comboDiff.applyTo(applied);
        QCOMPARE(applied, resB.style);
        QCOMPARE(applied.backgroundFill(StyleState::Checked | StyleState::Hover),
                 SurfaceFill::solid(QColor(QStringLiteral("#22c55e"))));

        // Identical inputs yield an empty StyleDiffV2 even with separate on-demand plans.
        input.globalTheme = themeA.snapshot();
        const StyleResolveResultV2 resA2 = StyleResolverV2::resolve(input);
        QCOMPARE(resA.style, resA2.style);
        QVERIFY(StyleDiffV2::compute(resA.style, resA2.style).isEmpty());

        // Extended states (Error, ReadOnly, Selected) and their legal combinations with empty requestedStates.
        WidgetStyleData extRule(StyleTargetKey::make(QStringLiteral("CustomField")));
        extRule.setProperty(StylePropertyNames::backgroundColor(),
                            WidgetStyleData::encodeFillColor(QColor(Qt::white)));
        extRule.setStateProperty(StyleState::Error, StylePropertyNames::backgroundColor(),
                                 WidgetStyleData::encodeFillColor(QColor(254, 226, 226)));
        extRule.setStateProperty(StyleState::ReadOnly, StylePropertyNames::backgroundColor(),
                                 WidgetStyleData::encodeFillColor(QColor(241, 245, 249)));
        extRule.setStateProperty(StyleState::Selected, StylePropertyNames::backgroundColor(),
                                 WidgetStyleData::encodeFillColor(QColor(219, 234, 254)));
        extRule.setStateProperty(StyleState::ReadOnly | StyleState::Focus, StylePropertyNames::borderColor(),
                                 QColor(QStringLiteral("#64748b")));
        Theme extTheme = Theme::create(QStringLiteral("ExtendedStates"));
        extTheme.setHoverIntensity(0.10).setDisabledOpacity(0.50).addWidgetStyle(extRule);

        StyleResolveInputV2 extIn;
        extIn.typeChain = QStringList{QStringLiteral("CustomField")};
        extIn.supportedStates = StyleState::Hover | StyleState::Focus | StyleState::Disabled
            | StyleState::Error | StyleState::ReadOnly | StyleState::Selected;
        extIn.globalTheme = extTheme.snapshot();
        const StyleResolveResultV2 extRes = StyleResolverV2::resolve(extIn);

        QCOMPARE(extRes.style.backgroundFill(StyleState::Error), SurfaceFill::solid(QColor(254, 226, 226)));
        QCOMPARE(extRes.style.backgroundFill(StyleState::Error | StyleState::Hover),
                 SurfaceFill::solid(QColor(254, 226, 226)).withIntensity(0.10));
        QCOMPARE(extRes.style.backgroundFill(StyleState::ReadOnly), SurfaceFill::solid(QColor(241, 245, 249)));
        QCOMPARE(extRes.style.borderColor(StyleState::ReadOnly | StyleState::Focus),
                 QColor(QStringLiteral("#64748b")));
        QCOMPARE(extRes.style.backgroundFill(StyleState::Selected), SurfaceFill::solid(QColor(219, 234, 254)));
        QCOMPARE(extRes.style.backgroundFill(StyleState::Selected | StyleState::Disabled),
                 SurfaceFill::solid(QColor(219, 234, 254)).withDisabledOpacity(0.50));

        // Unsupported states are filtered out (Checked not supported on CustomField -> resolves as Normal).
        QCOMPARE(extRes.style.backgroundFill(StyleState::Checked), SurfaceFill::solid(QColor(Qt::white)));

        // Explicit non-empty requestedStates distinguishes unresolved states from resolved ones.
        extIn.requestedStates = {StyleState::Error};
        const StyleResolveResultV2 restrictedRes = StyleResolverV2::resolve(extIn);
        QVERIFY(restrictedRes.style.isStateResolved(StyleState::Error));
        QVERIFY(!restrictedRes.style.isStateResolved(StyleState::Selected));
        QVERIFY(restrictedRes.style.findState(StyleState::Selected) == nullptr);
    }

    // --- D-026: AutoDerivationConfig::ButtonLegacy same-layer fallback without cross-layer leakage ---
    {
        const QColor red(QStringLiteral("#dc2626"));
        const QColor blue(QStringLiteral("#2563eb"));
        const QColor purple(QStringLiteral("#7c3aed"));
        const AutoDerivationConfig btnAuto = AutoDerivationConfig::forButton(15, 0.45);

        // Same layer: Normal=red, Hover=blue, no Pressed/Checked, no coefficients ->
        // Pressed derives 1 step from Hover(blue); Checked derives 1 step from Hover(blue).
        Theme hoverTheme = Theme::create(QStringLiteral("BtnAutoHover"));
        FilledButtonStyle hoverBtn;
        hoverBtn.setBackgroundColor(red);
        hoverBtn.hover().setBackgroundColor(blue);
        hoverTheme.add(hoverBtn);

        StyleResolveInputV2 in;
        in.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        in.autoDerivation = btnAuto;
        in.globalTheme = hoverTheme.snapshot();
        in.collectTrace = true;

        StyleResolveResultV2 res = StyleResolverV2::resolve(in);
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(blue).adjusted(115));
        QCOMPARE(res.style.backgroundFill(StyleState::Checked), SurfaceFill::solid(blue).adjusted(115));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Pressed)->matchedStates,
                 StateSet(StyleState::Hover));

        // Same layer with explicit Pressed=purple: Checked reuses Pressed(purple) directly.
        hoverBtn.pressed().setBackgroundColor(purple);
        hoverTheme.add(hoverBtn);
        in.globalTheme = hoverTheme.snapshot();
        res = StyleResolverV2::resolve(in);
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(purple));
        QCOMPARE(res.style.backgroundFill(StyleState::Checked), SurfaceFill::solid(purple));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Checked)->matchedStates,
                 StateSet(StyleState::Pressed));

        // Normal-only layer: Pressed and Checked derive 2 steps from Normal(red) (130).
        Theme normalOnlyTheme = Theme::create(QStringLiteral("BtnAutoNormal"));
        normalOnlyTheme.add(FilledButtonStyle().setBackgroundColor(red));
        in.globalTheme = normalOnlyTheme.snapshot();
        res = StyleResolverV2::resolve(in);
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(red).adjusted(130));
        QCOMPARE(res.style.backgroundFill(StyleState::Checked), SurfaceFill::solid(red).adjusted(130));

        // Explicit zero intensity overrides ButtonLegacy sibling fallback (with Hover=blue still present) and keeps Normal(red).
        hoverBtn.pressed().setBackgroundColor(Inherit);
        hoverTheme.add(hoverBtn);
        hoverTheme.setPressedIntensity(0.0).setCheckedIntensity(0.0);
        in.globalTheme = hoverTheme.snapshot();
        res = StyleResolverV2::resolve(in);
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(red));
        QCOMPARE(res.style.backgroundFill(StyleState::Checked), SurfaceFill::solid(red));

        // Cross-layer isolation: Scope sets Normal=red while lower Theme has Hover=blue ->
        // Scope MUST derive Pressed from Scope's Normal(red), NEVER borrowing Theme's Hover(blue)!
        Theme lowerTheme = Theme::create(QStringLiteral("LowerHover"));
        FilledButtonStyle lowerBtn;
        lowerBtn.setBackgroundColor(QColor(QStringLiteral("#0284c7")));
        lowerBtn.hover().setBackgroundColor(blue);
        lowerTheme.add(lowerBtn);

        Theme upperScope = Theme::create(QStringLiteral("UpperRed"));
        upperScope.add(FilledButtonStyle().setBackgroundColor(red));

        in.globalTheme = lowerTheme.snapshot();
        in.scopes = {{ScopeMode::Inherit, {}, upperScope.snapshot()}};
        res = StyleResolverV2::resolve(in);
        QCOMPARE(res.style.backgroundFill(StyleState::Pressed), SurfaceFill::solid(red).adjusted(130));
        QCOMPARE(res.trace.find(StylePropertyNames::backgroundColor(), StyleState::Pressed)->sourceLayer,
                 StyleSourceLayer::ScopePatch);
    }

    // --- D-027: Image Auto interactive derivation composites source-over existing overlay ---
    {
        const SurfaceFill baseImg = SurfaceFill::fromImage(QStringLiteral(":/textures/card.png"));

        // Without prior overlay, Auto result is identical to original QColor(0, 0, 0, alpha).
        const SurfaceFill plainAutoHover = baseImg.adjusted(108);
        QCOMPARE(plainAutoHover.imageOverlay(), QColor(0, 0, 0, 12));

        // Explicit Checked (-0.5 white overlay alpha 128) + Auto Hover (black alpha 12) composites instead of overwriting!
        Theme imgTheme = Theme::create(QStringLiteral("ImgAuto"));
        imgTheme.setCheckedIntensity(-0.5)
            .add(FilledButtonStyle().setBackgroundColor(baseImg));

        StyleResolveInputV2 imgIn;
        imgIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType()};
        imgIn.globalTheme = imgTheme.snapshot();
        const StyleResolveResultV2 imgRes = StyleResolverV2::resolve(imgIn);

        const SurfaceFill checkedImg = imgRes.style.backgroundFill(StyleState::Checked);
        const SurfaceFill checkedAutoHover = imgRes.style.backgroundFill(StyleState::Checked | StyleState::Hover);
        const SurfaceFill checkedAutoPressed = imgRes.style.backgroundFill(StyleState::Checked | StyleState::Pressed);
        const SurfaceFill plainHover = imgRes.style.backgroundFill(StyleState::Hover);

        QCOMPARE(checkedImg.imageOverlay(), QColor(255, 255, 255, 128));
        QVERIFY(checkedAutoHover.imageOverlay() != plainHover.imageOverlay());
        QVERIFY(checkedAutoHover.imageOverlay().alpha() > checkedImg.imageOverlay().alpha());
        QVERIFY(checkedAutoHover.imageOverlay().red() > 200); // Retains white checked feedback!
        QVERIFY(checkedAutoPressed.imageOverlay() != imgRes.style.backgroundFill(StyleState::Pressed).imageOverlay());
        QVERIFY(checkedAutoPressed.imageOverlay().red() < checkedAutoHover.imageOverlay().red());

        // Image with pre-existing colored overlay preserves tint under Auto Hover.
        SurfaceFill tintedImg = baseImg;
        tintedImg.setImageOverlay(QColor(30, 144, 255, 80));
        const SurfaceFill tintedAutoHover = tintedImg.adjusted(116);
        QVERIFY(tintedAutoHover.imageOverlay().alpha() > 80);
        QVERIFY(tintedAutoHover.imageOverlay().blue() > 150);
    }

    // --- D-028: Strict built-in property type, precision, overflow, finite, and custom validator checks ---
    {
        Theme legalZero = Theme::create(QStringLiteral("LegalZero"));
        legalZero.setCornerRadius(0)
            .setBorderWidth(0.0)
            .setAnimationDuration(0)
            .setHoverIntensity(0.0)
            .setPressedIntensity(0.0)
            .setCheckedIntensity(0.0)
            .setDisabledOpacity(0.0);
        QVERIFY(StyleResolverV2::validateSnapshot(*legalZero.snapshot()).isEmpty());

        Theme corrupt = Theme::create(QStringLiteral("CorruptTypes"));
        corrupt.setGlobalProperty(StylePropertyNames::hoverIntensity(), QColor(Qt::red));
        corrupt.setGlobalProperty(StylePropertyNames::pressedIntensity(), QStringLiteral("0.2"));
        corrupt.setGlobalProperty(StylePropertyNames::disabledOpacity(), std::numeric_limits<double>::quiet_NaN());
        corrupt.setGlobalProperty(StylePropertyNames::cornerRadius(), 1.6);
        corrupt.setGlobalProperty(StylePropertyNames::animationDuration(),
                                  QVariant::fromValue(quint64(1ULL << 40)));
        corrupt.setGlobalProperty(StylePropertyNames::borderWidth(), QColor(Qt::blue));
        corrupt.setGlobalProperty(StylePropertyNames::accentColor(), 123);
        corrupt.setGlobalProperty(StylePropertyNames::iconHint(), 1);
        corrupt.setGlobalProperty(QStringLiteral("customRadius"), -5);

        const QVector<StyleValidationError> errs = StyleResolverV2::validateSnapshot(
            *corrupt.snapshot(),
            [](const QString& propName, const QVariant& value, QString* errorOut) {
                if (propName == QLatin1String("customRadius") && value.toInt() < 0) {
                    if (errorOut)
                        *errorOut = QStringLiteral("customRadius must be non-negative.");
                    return false;
                }
                return true;
            });

        auto hasFieldError = [&](const QString& field) {
            for (const StyleValidationError& err : errs) {
                if (err.field == field)
                    return true;
            }
            return false;
        };
        QVERIFY(hasFieldError(StylePropertyNames::hoverIntensity()));
        QVERIFY(hasFieldError(StylePropertyNames::pressedIntensity()));
        QVERIFY(hasFieldError(StylePropertyNames::disabledOpacity()));
        QVERIFY(hasFieldError(StylePropertyNames::cornerRadius()));
        QVERIFY(hasFieldError(StylePropertyNames::animationDuration()));
        QVERIFY(hasFieldError(StylePropertyNames::borderWidth()));
        QVERIFY(hasFieldError(StylePropertyNames::accentColor()));
        QVERIFY(hasFieldError(StylePropertyNames::iconHint()));
        QVERIFY(hasFieldError(QStringLiteral("customRadius")));

        // Runtime defense: corrupt QColor hoverIntensity is ignored (NOT coerced to 0.0 -> Auto preserved!).
        corrupt.setBackgroundColor(QColor(100, 120, 140));
        StyleResolveInputV2 corruptIn;
        corruptIn.typeChain = QStringList{BorderedButtonStyle::staticWidgetType()};
        corruptIn.semanticBindings = StyleResolverV2::standardButtonBindings(BorderedButtonStyle::staticWidgetType());
        corruptIn.globalTheme = corrupt.snapshot();
        const StyleResolveResultV2 corruptRes = StyleResolverV2::resolve(corruptIn);
        QVERIFY(!corruptRes.style.effectiveCoefficients.hoverIntensity.has_value());
        QCOMPARE(corruptRes.style.backgroundFill(StyleState::Hover),
                 SurfaceFill::solid(QColor(100, 120, 140)).adjusted(corruptIn.autoDerivation.hoverDarkerFactor));
    }

    // --- D-029: StyleResolveTrace::find shares exact normalization, filtering, and base fallback ---
    {
        Theme traceTheme = Theme::create(QStringLiteral("TraceSync"));
        traceTheme.setCornerRadius(14).setDisabledOpacity(0.45);
        FilledButtonStyle traceBtn;
        traceBtn.setBackgroundColor(QColor(QStringLiteral("#0ea5e9")));
        traceBtn.pressed().setBackgroundColor(QColor(QStringLiteral("#0369a1")));
        traceBtn.disabled().setBackgroundColor(QColor(QStringLiteral("#94a3b8")));
        traceTheme.add(traceBtn);

        StyleResolveInputV2 traceIn;
        traceIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        traceIn.semanticBindings = StyleResolverV2::standardButtonBindings(FilledButtonStyle::staticWidgetType());
        traceIn.supportedStates = StyleState::Hover | StyleState::Pressed | StyleState::Disabled;
        traceIn.globalTheme = traceTheme.snapshot();
        traceIn.collectTrace = true;

        const StyleResolveResultV2 traceRes = StyleResolverV2::resolve(traceIn);

        // Disabled | Hover normalizes to Disabled in BOTH property() and trace.find().
        const PropertyResolveTrace* dhTrace =
            traceRes.trace.find(StylePropertyNames::backgroundColor(), StyleState::Disabled | StyleState::Hover);
        QVERIFY(dhTrace);
        QCOMPARE(dhTrace->requestedStates, StateSet(StyleState::Disabled));
        QCOMPARE(dhTrace->resolvedValue.value<SurfaceFill>(),
                 traceRes.style.backgroundFill(StyleState::Disabled | StyleState::Hover));

        // Pressed | Hover normalizes to Pressed in BOTH property() and trace.find().
        const PropertyResolveTrace* phTrace =
            traceRes.trace.find(StylePropertyNames::backgroundColor(), StyleState::Pressed | StyleState::Hover);
        QVERIFY(phTrace);
        QCOMPARE(phTrace->requestedStates, StateSet(StyleState::Pressed));
        QCOMPARE(phTrace->resolvedValue.value<SurfaceFill>(),
                 traceRes.style.backgroundFill(StyleState::Pressed | StyleState::Hover));

        // Unsupported state (Checked not in supportedStates) filters to Normal in BOTH property() and trace.find().
        const PropertyResolveTrace* filteredTrace =
            traceRes.trace.find(StylePropertyNames::backgroundColor(), StyleState::Checked);
        QVERIFY(filteredTrace);
        QCOMPARE(filteredTrace->requestedStates, StateSet());
        QCOMPARE(filteredTrace->resolvedValue.value<SurfaceFill>(),
                 traceRes.style.backgroundFill(StyleState::Checked));

        // Static/base property (cornerRadius) queried under Hover falls back to base trace entry.
        const PropertyResolveTrace* radiusTrace =
            traceRes.trace.find(StylePropertyNames::cornerRadius(), StyleState::Hover);
        QVERIFY(radiusTrace);
        QCOMPARE(radiusTrace->requestedStates, StateSet());
        QCOMPARE(radiusTrace->sourceLayer, StyleSourceLayer::SemanticGlobal);
        QCOMPARE(radiusTrace->resolvedValue.toInt(), traceRes.style.cornerRadius());
    }
}

void TstThemeResolver::v2PlanStructuralDiffModeSwitchAndZeroSpeculativeCache() {
    // Non-blocking alignment: AutoDerivationConfig::forButton() default darkerStep matches AnimatedButtonBase (15).
    const AutoDerivationConfig defaultBtnAuto = AutoDerivationConfig::forButton();
    QCOMPARE(defaultBtnAuto.hoverDarkerFactor, 115);
    QCOMPARE(defaultBtnAuto.pressedDarkerFactor, 130);
    QCOMPARE(defaultBtnAuto.pressedFromHoverFactor, 115);
    QCOMPARE(defaultBtnAuto.checkedDarkerFactor, 130);
    QCOMPARE(defaultBtnAuto.checkedFromHoverFactor, 115);

    // --- D-030: Same single-state results but different combined Checked|Focus result ---
    {
        const QColor red(QStringLiteral("#dc2626"));
        const QColor blue(QStringLiteral("#2563eb"));

        Theme themeA = Theme::create(QStringLiteral("LayerA"));
        ButtonStyle familyA;
        familyA.focus().setBorderColor(red);
        familyA.checked().setBorderColor(blue);
        themeA.add(familyA);

        Theme themeB = Theme::create(QStringLiteral("LayerB"));
        ButtonStyle familyB;
        familyB.focus().setBorderColor(red);
        FilledButtonStyle filledB;
        filledB.checked().setBorderColor(blue);
        themeB.add(familyB).add(filledB);

        StyleResolveInputV2 inputA;
        inputA.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        inputA.supportedStates = StyleState::Focus | StyleState::Checked;
        inputA.globalTheme = themeA.snapshot();

        StyleResolveInputV2 inputB = inputA;
        inputB.globalTheme = themeB.snapshot();

        const StyleResolveResultV2 resA = StyleResolverV2::resolve(inputA);
        const StyleResolveResultV2 resB = StyleResolverV2::resolve(inputB);

        // Cold cache: operator== and StyleDiffV2 detect structural plan difference with zero cache warming.
        QCOMPARE(resA.style.cachedStateCount(), 0);
        QCOMPARE(resB.style.cachedStateCount(), 0);
        QVERIFY(resA.style != resB.style);

        const StyleDiffV2 coldDiff = StyleDiffV2::compute(resA.style, resB.style);
        QVERIFY(!coldDiff.isEmpty());
        QVERIFY(coldDiff.statePlanChanged);
        QVERIFY(coldDiff.categories.testFlag(StyleChangeCategory::Color));
        QCOMPARE(resA.style.cachedStateCount(), 0);
        QCOMPARE(resB.style.cachedStateCount(), 0);

        // Caller skipping only empty diffs applies coldDiff and observes the new Checked|Focus border color.
        ResolvedStyleV2 current = resA.style;
        if (!coldDiff.isEmpty())
            coldDiff.applyTo(current);
        QCOMPARE(current, resB.style);
        QCOMPARE(current.borderColor(StyleState::Focus), red);
        QCOMPARE(current.borderColor(StyleState::Checked), blue);
        QCOMPARE(current.borderColor(StyleState::Checked | StyleState::Focus), blue);

        // Warm cache: querying Checked|Focus on A first gives red; applying warmDiff invalidates it to blue.
        QCOMPARE(resA.style.borderColor(StyleState::Focus), red);
        QCOMPARE(resA.style.borderColor(StyleState::Checked), blue);
        QCOMPARE(resA.style.borderColor(StyleState::Checked | StyleState::Focus), red);
        QCOMPARE(resA.style.cachedStateCount(), 3);

        const StyleDiffV2 warmDiff = StyleDiffV2::compute(resA.style, resB.style);
        QVERIFY(!warmDiff.isEmpty());
        QVERIFY(warmDiff.statePlanChanged);
        QVERIFY(warmDiff.categories.testFlag(StyleChangeCategory::Color));
        QVERIFY(warmDiff.updatedStateProperties.contains(StyleState::Checked | StyleState::Focus));

        ResolvedStyleV2 warmCurrent = resA.style;
        if (!warmDiff.isEmpty())
            warmDiff.applyTo(warmCurrent);
        QCOMPARE(warmCurrent, resB.style);
        QCOMPARE(warmCurrent.borderColor(StyleState::Checked | StyleState::Focus), blue);

        // Equivalent plan rebuild short-circuits without filling the newly built cold plan's cache.
        const StyleResolveResultV2 resA2 = StyleResolverV2::resolve(inputA);
        QCOMPARE(resA2.style.cachedStateCount(), 0);
        QCOMPARE(resA.style, resA2.style);
        QVERIFY(StyleDiffV2::compute(resA.style, resA2.style).isEmpty());
        QCOMPARE(resA2.style.cachedStateCount(), 0);
    }

    // --- D-031: All four mode transitions (on-demand <-> explicit) reproduce next identically ---
    {
        const QColor red(QStringLiteral("#dc2626"));
        const QColor blue(QStringLiteral("#2563eb"));
        const QColor green(QStringLiteral("#16a34a"));

        Theme theme = Theme::create(QStringLiteral("ModeSwitch"));
        FilledButtonStyle btn;
        btn.setBackgroundColor(red);
        btn.hover().setBackgroundColor(blue);
        theme.add(btn);

        StyleResolveInputV2 onDemandIn;
        onDemandIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType()};
        onDemandIn.globalTheme = theme.snapshot();

        StyleResolveInputV2 explicitHoverIn = onDemandIn;
        explicitHoverIn.requestedStates = {StyleState::Hover};

        const StyleResolveResultV2 onDemandRes = StyleResolverV2::resolve(onDemandIn);
        const StyleResolveResultV2 explicitHoverRes = StyleResolverV2::resolve(explicitHoverIn);

        // 1. On-demand -> Explicit with identical Hover value preserves blue Hover instead of losing it to red base!
        QVERIFY(onDemandRes.style != explicitHoverRes.style);
        const StyleDiffV2 toExplicit = StyleDiffV2::compute(onDemandRes.style, explicitHoverRes.style);
        QVERIFY(!toExplicit.isEmpty());
        QVERIFY(toExplicit.replaceStates);

        ResolvedStyleV2 state = onDemandRes.style;
        toExplicit.applyTo(state);
        QCOMPARE(state, explicitHoverRes.style);
        QVERIFY(state.isStateResolved(StyleState::Hover));
        QVERIFY(!state.isStateResolved(StyleState::Checked));
        QCOMPARE(state.backgroundFill(StyleState::Hover), SurfaceFill::solid(blue));

        // 2. Explicit -> On-demand restores on-demand plan without warming unvisited cache entries.
        const StyleResolveResultV2 freshOnDemand = StyleResolverV2::resolve(onDemandIn);
        const StyleDiffV2 toOnDemand = StyleDiffV2::compute(state, freshOnDemand.style);
        QVERIFY(!toOnDemand.isEmpty());
        QCOMPARE(freshOnDemand.style.cachedStateCount(), 0);
        toOnDemand.applyTo(state);
        QCOMPARE(state, freshOnDemand.style);
        QVERIFY(state.isStateResolved(StyleState::Checked));
        QCOMPARE(state.backgroundFill(StyleState::Hover), SurfaceFill::solid(blue));

        // 3. On-demand -> Explicit with partial property change + empty state bag (Focus has no declared properties).
        Theme emptyBagTheme = Theme::create(QStringLiteral("EmptyBag"));
        FilledButtonStyle changedBtn;
        changedBtn.setCornerRadius(12);
        changedBtn.hover().setBorderColor(green);
        emptyBagTheme.add(changedBtn);

        StyleResolveInputV2 explicitMultiIn;
        explicitMultiIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType()};
        explicitMultiIn.stateProperties = QStringList{StylePropertyNames::borderColor()};
        explicitMultiIn.derivableProperties = QStringList{};
        explicitMultiIn.requestedStates = {StyleState::Hover, StyleState::Focus};
        explicitMultiIn.globalTheme = emptyBagTheme.snapshot();
        const StyleResolveResultV2 explicitMultiRes = StyleResolverV2::resolve(explicitMultiIn);
        QVERIFY(explicitMultiRes.style.states.contains(StyleState::Focus));
        QVERIFY(explicitMultiRes.style.states.value(StyleState::Focus).properties.isEmpty());

        const StyleDiffV2 toEmptyBagExplicit = StyleDiffV2::compute(state, explicitMultiRes.style);
        toEmptyBagExplicit.applyTo(state);
        QCOMPARE(state, explicitMultiRes.style);
        QVERIFY(state.isStateResolved(StyleState::Focus));
        QVERIFY(state.states.value(StyleState::Focus).properties.isEmpty());
        QCOMPARE(state.borderColor(StyleState::Hover), green);

        // 4. Explicit -> Explicit (state removal + property edit).
        const StyleDiffV2 explicitToExplicit = StyleDiffV2::compute(state, explicitHoverRes.style);
        QVERIFY(!explicitToExplicit.isEmpty());
        QVERIFY(explicitToExplicit.removedStates.contains(StateSet(StyleState::Focus)));
        explicitToExplicit.applyTo(state);
        QCOMPARE(state, explicitHoverRes.style);
        QVERIFY(!state.isStateResolved(StyleState::Focus));
        QCOMPARE(state.backgroundFill(StyleState::Hover), SurfaceFill::solid(blue));
    }

    // --- D-032: Multiple persistent & multi-state bags incur zero speculative combination evaluation ---
    {
        WidgetStyleData richA(StyleTargetKey::make(QStringLiteral("RichWidget")));
        richA.setProperty(StylePropertyNames::backgroundColor(),
                          WidgetStyleData::encodeFillColor(QColor(Qt::white)));
        richA.setStateProperty(StyleState::Checked, StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(QColor(QStringLiteral("#dcfce7"))));
        richA.setStateProperty(StyleState::Selected, StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(QColor(QStringLiteral("#dbeafe"))));
        richA.setStateProperty(StyleState::Error, StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(QColor(QStringLiteral("#fee2e2"))));
        richA.setStateProperty(StyleState::ReadOnly, StylePropertyNames::backgroundColor(),
                               WidgetStyleData::encodeFillColor(QColor(QStringLiteral("#f1f5f9"))));
        richA.setStateProperty(StyleState::Focus | StyleState::Hover, StylePropertyNames::borderColor(),
                               QColor(QStringLiteral("#f59e0b")));
        richA.setStateProperty(StyleState::Error | StyleState::Hover, StylePropertyNames::borderColor(),
                               QColor(QStringLiteral("#ef4444")));
        richA.setStateProperty(StyleState::ReadOnly | StyleState::Hover, StylePropertyNames::borderColor(),
                               QColor(QStringLiteral("#64748b")));
        richA.setStateProperty(StyleState::Selected | StyleState::Hover, StylePropertyNames::borderColor(),
                               QColor(QStringLiteral("#3b82f6")));

        WidgetStyleData richB = richA;
        richB.setStateProperty(StyleState::Error | StyleState::Hover, StylePropertyNames::borderColor(),
                               QColor(QStringLiteral("#b91c1c")));

        Theme tA = Theme::create(QStringLiteral("RichA"));
        tA.addWidgetStyle(richA);
        Theme tB = Theme::create(QStringLiteral("RichB"));
        tB.addWidgetStyle(richB);

        StyleResolveInputV2 inA;
        inA.typeChain = QStringList{QStringLiteral("RichWidget")};
        inA.globalTheme = tA.snapshot();
        StyleResolveInputV2 inB = inA;
        inB.globalTheme = tB.snapshot();

        const StyleResolveResultV2 rA = StyleResolverV2::resolve(inA);
        const StyleResolveResultV2 rB = StyleResolverV2::resolve(inB);

        QVERIFY(rA.style != rB.style);
        const StyleDiffV2 diff = StyleDiffV2::compute(rA.style, rB.style);
        QVERIFY(!diff.isEmpty());
        QVERIFY(diff.categories.testFlag(StyleChangeCategory::Color));
        // Zero unvisited combinations evaluated or cached during resolve(), operator==, or compute()!
        QCOMPARE(rA.style.cachedStateCount(), 0);
        QCOMPARE(rB.style.cachedStateCount(), 0);

        // Querying one combination populates only that single cache entry.
        QCOMPARE(rB.style.borderColor(StyleState::Error | StyleState::Hover), QColor(QStringLiteral("#b91c1c")));
        QCOMPARE(rB.style.cachedStateCount(), 1);
    }
}

void TstThemeResolver::v2EffectsWholeReplacementDisableInheritStableOrderAndGlass() {
    // --- 1. GlassStyle Q_GADGET enum completeness (D-017), fluent API, explicit fields & sanitization ---
    {
        const QMetaEnum algEnum = QMetaEnum::fromType<GlassStyle::BlurAlgorithm>();
        QVERIFY(algEnum.isValid());
        QVERIFY(algEnum.keyToValue("Auto") >= 0);
        QVERIFY(algEnum.keyToValue("OriginalGaussian") >= 0);
        QVERIFY(algEnum.keyToValue("OptimizedGaussian") >= 0);
        QVERIFY(algEnum.keyToValue("BoxGaussian") >= 0);
        QVERIFY(algEnum.keyToValue("SimdGaussian") >= 0);
        QCOMPARE(GlassStyle::defaultBlurAlgorithm(), GlassStyle::BlurAlgorithm::Auto);
        QCOMPARE(GlassStyle::staticEffectId(), QStringLiteral("glass"));

        GlassStyle explicitDefault = GlassStyle().setBlurRadius(6.0);
        QVERIFY(explicitDefault.hasExplicitField(GlassStyle::Field::BlurRadius));
        QVERIFY(explicitDefault.styleData().hasProperty(QStringLiteral("blurRadius")));
        QCOMPARE(explicitDefault.styleData().property(QStringLiteral("blurRadius")).toDouble(), 6.0);

        explicitDefault.setBlurRadius(Inherit);
        QVERIFY(!explicitDefault.hasExplicitField(GlassStyle::Field::BlurRadius));
        QVERIFY(explicitDefault.hasClearedField(GlassStyle::Field::BlurRadius));
        QVERIFY(!explicitDefault.styleData().hasProperty(QStringLiteral("blurRadius")));

        GlassStyle invalidNumbers;
        invalidNumbers.blurRadius = 200.0;
        invalidNumbers.downsampleRatio = 0.01;
        invalidNumbers.saturation = 9.0;
        invalidNumbers.brightness = -2.0;
        invalidNumbers.hueDegrees = std::numeric_limits<double>::quiet_NaN();
        const GlassStyle clean = invalidNumbers.sanitized();
        QCOMPARE(clean.blurRadius, GlassConstraints::maxBlurRadius);
        QCOMPARE(clean.downsampleRatio, GlassConstraints::minDownsampleRatio);
        QCOMPARE(clean.saturation, GlassConstraints::maxSaturation);
        QCOMPARE(clean.brightness, GlassConstraints::minBrightness);
        QCOMPARE(clean.hueDegrees, GlassStyle{}.hueDegrees);
    }

    // --- 2. Whole-replacement semantics & default parameter recovery across layers (D-010) ---
    {
        Theme theme = Theme::create(QStringLiteral("GlassAndEffects"));
        theme.add(GlassStyle()
                      .setBlurRadius(16.0)
                      .setSaturation(1.45)
                      .setEdgeHighlight(true)
                      .setTint(QColor(10, 20, 30, 80)));
        theme.add(SheenStyle().setColor(QColor(Qt::red)).setAngle(45.0).setDuration(400));
        theme.add(SpotlightStyle().setRadius(180.0).setBorderHighlight(false));

        // Higher-priority widget overrides ONLY GlassStyle blurRadius and adds empty SheenStyle().
        // Omitted parameters MUST recover each effect's own defaults (zero cross-layer parameter merging).
        // SpotlightStyle is untouched and resolves independently.
        theme.add(FilledButtonStyle()
                      .add(GlassStyle().setBlurRadius(24.0))
                      .add(SheenStyle()));

        StyleResolveInputV2 input;
        input.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        input.globalTheme = theme.snapshot();

        const StyleResolveResultV2 res = StyleResolverV2::resolve(input);
        QVERIFY2(res.ok, qPrintable(TestThemeFixtures::formatErrors(res.errors)));

        QVERIFY(res.style.glass.enabled);
        QCOMPARE(res.style.glass.blurRadius, 24.0);
        QCOMPARE(res.style.glass.saturation, GlassStyle{}.saturation);
        QCOMPARE(res.style.glass.edgeHighlight, GlassStyle{}.edgeHighlight);
        QCOMPARE(res.style.glass.tint, GlassStyle{}.tint);

        // Glass is resolved into ResolvedStyleV2::glass, NOT resolvedEffects.
        QVERIFY(res.style.findResolvedEffect(GlassStyle::staticEffectId()) == nullptr);
        QCOMPARE(res.style.resolvedEffects.size(), 2);
        QCOMPARE(res.style.resolvedEffects.at(0).effectId, SheenStyle::staticEffectId());
        QCOMPARE(res.style.resolvedEffects.at(1).effectId, SpotlightStyle::staticEffectId());

        const ResolvedEffect* sheen = res.style.findResolvedEffect(SheenStyle::staticEffectId());
        QVERIFY(sheen != nullptr);
        QCOMPARE(sheen->zOrder, 20);
        QCOMPARE(sheen->properties.value(QStringLiteral("color")).value<QColor>(), QColor(255, 255, 255, 115));
        QCOMPARE(sheen->properties.value(QStringLiteral("angle")).toDouble(), 25.0);
        QCOMPARE(sheen->properties.value(QStringLiteral("duration")).toInt(), 750);
        QCOMPARE(sheen->properties.value(QStringLiteral("trigger")).toString(), QStringLiteral("OnHover"));

        const ResolvedEffect* spotlight = res.style.findResolvedEffect(SpotlightStyle::staticEffectId());
        QVERIFY(spotlight != nullptr);
        QCOMPARE(spotlight->zOrder, 10);
        QCOMPARE(spotlight->properties.value(QStringLiteral("radius")).toDouble(), 180.0);
        QCOMPARE(spotlight->properties.value(QStringLiteral("borderHighlight")).toBool(), false);
        QCOMPARE(spotlight->properties.value(QStringLiteral("fadeDuration")).toInt(), 220);

        // Same-layer duplicate add() keeps last complete config only.
        FilledButtonStyle duplicateRule;
        duplicateRule.add(SheenStyle().setColor(QColor(Qt::blue)).setDuration(300));
        duplicateRule.add(SheenStyle().setDuration(900));
        theme.add(duplicateRule);

        input.globalTheme = theme.snapshot();
        const StyleResolveResultV2 dupRes = StyleResolverV2::resolve(input);
        QVERIFY(dupRes.ok);
        const ResolvedEffect* dupSheen = dupRes.style.findResolvedEffect(SheenStyle::staticEffectId());
        QVERIFY(dupSheen != nullptr);
        QCOMPARE(dupSheen->properties.value(QStringLiteral("duration")).toInt(), 900);
        QCOMPARE(dupSheen->properties.value(QStringLiteral("color")).value<QColor>(), QColor(255, 255, 255, 115));
    }

    // --- 3. Disable, remove/inherit restoration, role priority, and Replace scope truncation ---
    {
        Theme theme = Theme::create(QStringLiteral("Frosted"));
        theme.add(GlassStyle().setBlurRadius(16.0));
        theme.add(SheenStyle().setDuration(450));
        theme.add(ButtonStyle().disable<GlassStyle>().disable<SheenStyle>());
        theme.add(FilledButtonStyle().add(GlassStyle().setBlurRadius(24.0)));
        theme.add(ButtonStyle(QStringLiteral("danger")).add(SheenStyle().setColor(QColor(Qt::red))));

        StyleResolveInputV2 baseInput;
        baseInput.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        baseInput.globalTheme = theme.snapshot();

        // Unroled FilledButton: glass re-enabled at 24, sheen blocked by ButtonStyle disable.
        const StyleResolveResultV2 filledRes = StyleResolverV2::resolve(baseInput);
        QVERIFY(filledRes.ok);
        QVERIFY(filledRes.style.glass.enabled);
        QCOMPARE(filledRes.style.glass.blurRadius, 24.0);
        QVERIFY(filledRes.style.findResolvedEffect(SheenStyle::staticEffectId()) == nullptr);

        // Role "danger": ButtonStyle("danger") beats unroled ButtonStyle disable for sheen,
        // while FilledButtonStyle glass (unroled) still applies because ButtonStyle("danger") does not touch glass.
        StyleResolveInputV2 dangerInput = baseInput;
        dangerInput.role = QStringLiteral("danger");
        const StyleResolveResultV2 dangerRes = StyleResolverV2::resolve(dangerInput);
        QVERIFY(dangerRes.ok);
        QVERIFY(dangerRes.style.glass.enabled);
        QCOMPARE(dangerRes.style.glass.blurRadius, 24.0);
        const ResolvedEffect* dangerSheen = dangerRes.style.findResolvedEffect(SheenStyle::staticEffectId());
        QVERIFY(dangerSheen != nullptr);
        QCOMPARE(dangerSheen->properties.value(QStringLiteral("color")).value<QColor>(), QColor(Qt::red));
        QCOMPARE(dangerSheen->properties.value(QStringLiteral("duration")).toInt(), 750);

        // Remove FilledButtonStyle glass -> falls back to ButtonStyle disable.
        FilledButtonStyle filledCleared;
        filledCleared.add(GlassStyle().setBlurRadius(24.0));
        filledCleared.remove<GlassStyle>();
        theme.add(filledCleared);
        baseInput.globalTheme = theme.snapshot();
        const StyleResolveResultV2 disabledAgain = StyleResolverV2::resolve(baseInput);
        QVERIFY(!disabledAgain.style.glass.enabled);

        // Remove ButtonStyle disable -> restores Theme glass (16.0) and sheen (450).
        theme.remove<ButtonStyle>();
        baseInput.globalTheme = theme.snapshot();
        const StyleResolveResultV2 restored = StyleResolverV2::resolve(baseInput);
        QVERIFY(restored.style.glass.enabled);
        QCOMPARE(restored.style.glass.blurRadius, 16.0);
        QCOMPARE(restored.style.findResolvedEffect(SheenStyle::staticEffectId())->properties.value(QStringLiteral("duration")).toInt(), 450);

        // Replace scope truncates outer theme effects completely.
        Theme replacement = Theme::create(QStringLiteral("CleanPanel"));
        ScopeLayerV2 replaceScope;
        replaceScope.mode = ScopeMode::Replace;
        replaceScope.replaceTheme = replacement.snapshot();
        baseInput.scopes = {replaceScope};
        const StyleResolveResultV2 replaced = StyleResolverV2::resolve(baseInput);
        QVERIFY(!replaced.style.glass.enabled);
        QVERIFY(replaced.style.resolvedEffects.isEmpty());
    }

    // --- 4. Stable declaration order: in-place replace, disable slot preservation, remove+re-add append (D-009, D-023) ---
    {
        EffectSchemaTable customSchemas;
        EffectSchema schemaA;
        schemaA.effectId = QStringLiteral("custom.a");
        schemaA.defaultZOrder = 15;
        schemaA.properties = {EffectPropertySchema::integer(QStringLiteral("level"), 1, 0, 10)};
        QVERIFY(customSchemas.registerSchema(schemaA));

        EffectSchema schemaB;
        schemaB.effectId = QStringLiteral("custom.b");
        schemaB.defaultZOrder = 15;
        schemaB.properties = {EffectPropertySchema::integer(QStringLiteral("level"), 2, 0, 10)};
        QVERIFY(customSchemas.registerSchema(schemaB));

        Theme theme = Theme::create(QStringLiteral("OrderTheme"));
        EffectStyleData fxA = EffectStyleData::enabled(QStringLiteral("custom.a"));
        fxA.setProperty(QStringLiteral("level"), 3);
        EffectStyleData fxB = EffectStyleData::enabled(QStringLiteral("custom.b"));
        fxB.setProperty(QStringLiteral("level"), 4);
        theme.addEffect(fxA).addEffect(fxB);

        // ButtonStyle disables A (keeping slot 0), FilledButtonStyle re-enables A with empty config (restores default level=1, stays at slot 0!).
        theme.add(ButtonStyle().disableEffect(QStringLiteral("custom.a")));
        theme.add(FilledButtonStyle().addEffect(EffectStyleData::enabled(QStringLiteral("custom.a"))));

        StyleResolveInputV2 input;
        input.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        input.effectSchemas = &customSchemas;
        input.globalTheme = theme.snapshot();

        const StyleResolveResultV2 res = StyleResolverV2::resolve(input);
        QVERIFY(res.ok);
        QCOMPARE(res.style.resolvedEffects.size(), 2);
        QCOMPARE(res.style.resolvedEffects.at(0).effectId, QStringLiteral("custom.a"));
        QCOMPARE(res.style.resolvedEffects.at(0).properties.value(QStringLiteral("level")).toInt(), 1);
        QCOMPARE(res.style.resolvedEffects.at(1).effectId, QStringLiteral("custom.b"));
        QCOMPARE(res.style.resolvedEffects.at(1).properties.value(QStringLiteral("level")).toInt(), 4);

        // Remove A from theme (and clear widget overrides), then re-add A -> appends after B -> [B, A].
        theme.remove<ButtonStyle>();
        theme.remove<FilledButtonStyle>();
        QVERIFY(theme.removeEffect(QStringLiteral("custom.a")));
        theme.addEffect(fxA);
        input.globalTheme = theme.snapshot();

        const StyleResolveResultV2 readded = StyleResolverV2::resolve(input);
        QCOMPARE(readded.style.resolvedEffects.size(), 2);
        QCOMPARE(readded.style.resolvedEffects.at(0).effectId, QStringLiteral("custom.b"));
        QCOMPARE(readded.style.resolvedEffects.at(1).effectId, QStringLiteral("custom.a"));
    }

    // --- 5. Shadow unification, handlesShadowBuiltIn, StyleDiffV2 category isolation, and validation ---
    {
        Theme themeA = Theme::create(QStringLiteral("ShadowA"));
        themeA.add(ShadowStyle().setColor(QColor(Qt::blue)).setBlurRadius(18.0).setOffset(QPoint(2, 4)));
        themeA.add(GlassStyle().setBlurRadius(12.0));

        Theme themeB = Theme::create(QStringLiteral("ShadowB"));
        themeB.add(ShadowStyle().setColor(QColor(Qt::blue)).setBlurRadius(18.0).setOffset(QPoint(2, 4)));
        themeB.add(GlassStyle().setBlurRadius(24.0));

        StyleResolveInputV2 regularWidgetInput;
        regularWidgetInput.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        regularWidgetInput.handlesShadowBuiltIn = false;
        regularWidgetInput.globalTheme = themeA.snapshot();
        const StyleResolveResultV2 regularRes = StyleResolverV2::resolve(regularWidgetInput);
        QVERIFY(regularRes.ok);
        QVERIFY(regularRes.style.shadow.visible);
        QCOMPARE(regularRes.style.shadow.blurRadius, 18.0);
        QCOMPARE(regularRes.style.shadow.offset, QPointF(2.0, 4.0));
        QVERIFY(regularRes.style.findResolvedEffect(ShadowStyle::staticEffectId()) != nullptr);

        // ShadowWidget host handles built-in protected DropShadowEffect via ResolvedStyleV2::shadow only.
        StyleResolveInputV2 shadowHostInput = regularWidgetInput;
        shadowHostInput.handlesShadowBuiltIn = true;
        shadowHostInput.defaultShadow.visible = true;
        shadowHostInput.defaultShadow.blurRadius = 14.0;
        const StyleResolveResultV2 hostResA = StyleResolverV2::resolve(shadowHostInput);
        QVERIFY(hostResA.ok);
        QVERIFY(hostResA.style.shadow.visible);
        QCOMPARE(hostResA.style.shadow.blurRadius, 18.0);
        QVERIFY(hostResA.style.findResolvedEffect(ShadowStyle::staticEffectId()) == nullptr);

        // Changing ONLY GlassStyle sets Glass category without polluting Effects or Shadow categories.
        shadowHostInput.globalTheme = themeB.snapshot();
        const StyleResolveResultV2 hostResB = StyleResolverV2::resolve(shadowHostInput);
        const StyleDiffV2 glassOnlyDiff = StyleDiffV2::compute(hostResA.style, hostResB.style);
        QVERIFY(!glassOnlyDiff.isEmpty());
        QVERIFY(glassOnlyDiff.categories.testFlag(StyleChangeCategory::Glass));
        QVERIFY(!glassOnlyDiff.categories.testFlag(StyleChangeCategory::Effects));
        QVERIFY(!glassOnlyDiff.categories.testFlag(StyleChangeCategory::Shadow));

        ResolvedStyleV2 replay = hostResA.style;
        glassOnlyDiff.applyTo(replay);
        QCOMPARE(replay, hostResB.style);

        // Disabling ShadowStyle overrides enabled defaultShadow and marks Shadow | Geometry categories.
        Theme themeNoShadow = themeB;
        themeNoShadow.disable<ShadowStyle>();
        shadowHostInput.globalTheme = themeNoShadow.snapshot();
        const StyleResolveResultV2 hostDisabledShadow = StyleResolverV2::resolve(shadowHostInput);
        QVERIFY(!hostDisabledShadow.style.shadow.visible);
        const StyleDiffV2 shadowDiff = StyleDiffV2::compute(hostResB.style, hostDisabledShadow.style);
        QVERIFY(shadowDiff.categories.testFlag(StyleChangeCategory::Shadow));
        QVERIFY(shadowDiff.categories.testFlag(StyleChangeCategory::Geometry));
        QVERIFY(!shadowDiff.categories.testFlag(StyleChangeCategory::Effects));

        // Interactive state queries never alter static resolved effects.
        const auto effectsBeforeQuery = hostResA.style.resolvedEffects;
        const auto glassBeforeQuery = hostResA.style.glass;
        Q_UNUSED(hostResA.style.backgroundFill(StyleState::Hover));
        Q_UNUSED(hostResA.style.backgroundFill(StyleState::Checked | StyleState::Pressed));
        Q_UNUSED(hostResA.style.backgroundFill(StyleState::Disabled));
        QCOMPARE(hostResA.style.resolvedEffects, effectsBeforeQuery);
        QCOMPARE(hostResA.style.glass, glassBeforeQuery);

        // Snapshot validation catches out-of-range glass and visual effect properties.
        Theme invalidTheme = Theme::create(QStringLiteral("InvalidEffects"));
        invalidTheme.add(GlassStyle().setBlurRadius(999.0).setDownsampleRatio(0.01));
        invalidTheme.add(SheenStyle().setDuration(10));
        invalidTheme.add(FilledButtonStyle().add(SpotlightStyle().setRadius(2.0)));
        const QVector<StyleValidationError> validationErrors =
            StyleResolverV2::validateSnapshot(*invalidTheme.snapshot());
        QVERIFY(validationErrors.size() >= 4);
    }

    // --- 6. D-034: Built-in shadow preserves Qt::Edges, fractional blurRadius and QPointF offset ---
    {
        const Qt::Edges leftBottom = Qt::LeftEdge | Qt::BottomEdge;
        const Qt::Edges rightTop = Qt::RightEdge | Qt::TopEdge;

        Theme shadowFrac = Theme::create(QStringLiteral("ShadowFrac"));
        shadowFrac.add(ShadowStyle()
                           .setColor(QColor(12, 24, 36, 180))
                           .setBlurRadius(12.2)
                           .setOffset(QPointF(1.5, 2.5))
                           .setEdges(leftBottom));

        StyleResolveInputV2 genericIn;
        genericIn.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        genericIn.handlesShadowBuiltIn = false;
        genericIn.globalTheme = shadowFrac.snapshot();
        const StyleResolveResultV2 genericRes = StyleResolverV2::resolve(genericIn);
        QVERIFY(genericRes.ok);

        StyleResolveInputV2 hostIn = genericIn;
        hostIn.handlesShadowBuiltIn = true;
        const StyleResolveResultV2 hostRes = StyleResolverV2::resolve(hostIn);
        QVERIFY(hostRes.ok);

        // Built-in shadow and generic VisualEffect carry identical full-fidelity parameters.
        const ResolvedEffect* genericShadow = genericRes.style.findResolvedEffect(ShadowStyle::staticEffectId());
        QVERIFY(genericShadow != nullptr);
        QVERIFY(hostRes.style.findResolvedEffect(ShadowStyle::staticEffectId()) == nullptr);
        QVERIFY(hostRes.style.shadow.visible);
        QCOMPARE(hostRes.style.shadow.color, genericShadow->properties.value(QStringLiteral("color")).value<QColor>());
        QVERIFY(qFuzzyCompare(hostRes.style.shadow.blurRadius, 12.2));
        QVERIFY(qFuzzyCompare(genericShadow->properties.value(QStringLiteral("blurRadius")).toDouble(), 12.2));
        QCOMPARE(hostRes.style.shadow.offset, QPointF(1.5, 2.5));
        QCOMPARE(genericShadow->properties.value(QStringLiteral("offset")).toPointF(), QPointF(1.5, 2.5));
        QCOMPARE(hostRes.style.shadow.edges, leftBottom);
        QCOMPARE(Qt::Edges(genericShadow->properties.value(QStringLiteral("edges")).toInt()), leftBottom);

        // Edge-only change invalidates both Shadow and Geometry and replays losslessly.
        Theme shadowEdgesChanged = Theme::create(QStringLiteral("ShadowEdges"));
        shadowEdgesChanged.add(ShadowStyle()
                                   .setColor(QColor(12, 24, 36, 180))
                                   .setBlurRadius(12.2)
                                   .setOffset(QPointF(1.5, 2.5))
                                   .setEdges(rightTop));
        hostIn.globalTheme = shadowEdgesChanged.snapshot();
        const StyleResolveResultV2 edgeRes = StyleResolverV2::resolve(hostIn);
        QVERIFY(hostRes.style != edgeRes.style);
        const StyleDiffV2 edgeDiff = StyleDiffV2::compute(hostRes.style, edgeRes.style);
        QVERIFY(!edgeDiff.isEmpty());
        QVERIFY(edgeDiff.shadowChanged);
        QVERIFY(edgeDiff.categories.testFlag(StyleChangeCategory::Shadow));
        QVERIFY(edgeDiff.categories.testFlag(StyleChangeCategory::Geometry));
        ResolvedStyleV2 replay = hostRes.style;
        edgeDiff.applyTo(replay);
        QCOMPARE(replay, edgeRes.style);
        QCOMPARE(replay.shadow.edges, rightTop);

        // Fractional blurRadius-only change (12.2 -> 12.6) marks Shadow | Geometry.
        Theme shadowRadiusChanged = Theme::create(QStringLiteral("ShadowRadius"));
        shadowRadiusChanged.add(ShadowStyle()
                                    .setColor(QColor(12, 24, 36, 180))
                                    .setBlurRadius(12.6)
                                    .setOffset(QPointF(1.5, 2.5))
                                    .setEdges(leftBottom));
        hostIn.globalTheme = shadowRadiusChanged.snapshot();
        const StyleResolveResultV2 radiusRes = StyleResolverV2::resolve(hostIn);
        const StyleDiffV2 radiusDiff = StyleDiffV2::compute(hostRes.style, radiusRes.style);
        QVERIFY(radiusDiff.shadowChanged);
        QVERIFY(radiusDiff.categories.testFlag(StyleChangeCategory::Shadow));
        QVERIFY(radiusDiff.categories.testFlag(StyleChangeCategory::Geometry));

        // Fractional offset-only change (1.5 -> 1.75) marks Shadow | Geometry.
        Theme shadowOffsetChanged = Theme::create(QStringLiteral("ShadowOffset"));
        shadowOffsetChanged.add(ShadowStyle()
                                    .setColor(QColor(12, 24, 36, 180))
                                    .setBlurRadius(12.2)
                                    .setOffset(QPointF(1.75, 2.5))
                                    .setEdges(leftBottom));
        hostIn.globalTheme = shadowOffsetChanged.snapshot();
        const StyleResolveResultV2 offsetRes = StyleResolverV2::resolve(hostIn);
        const StyleDiffV2 offsetDiff = StyleDiffV2::compute(hostRes.style, offsetRes.style);
        QVERIFY(offsetDiff.shadowChanged);
        QVERIFY(offsetDiff.categories.testFlag(StyleChangeCategory::Shadow));
        QVERIFY(offsetDiff.categories.testFlag(StyleChangeCategory::Geometry));

        // Color-only change marks Shadow WITHOUT Geometry.
        Theme shadowColorChanged = Theme::create(QStringLiteral("ShadowColor"));
        shadowColorChanged.add(ShadowStyle()
                                   .setColor(QColor(Qt::red))
                                   .setBlurRadius(12.2)
                                   .setOffset(QPointF(1.5, 2.5))
                                   .setEdges(leftBottom));
        hostIn.globalTheme = shadowColorChanged.snapshot();
        const StyleResolveResultV2 colorRes = StyleResolverV2::resolve(hostIn);
        const StyleDiffV2 colorDiff = StyleDiffV2::compute(hostRes.style, colorRes.style);
        QVERIFY(colorDiff.shadowChanged);
        QVERIFY(colorDiff.categories.testFlag(StyleChangeCategory::Shadow));
        QVERIFY(!colorDiff.categories.testFlag(StyleChangeCategory::Geometry));
    }

    // Whole-effect overrides mask the lower layer until removed.
    {
        Theme theme = Theme::create(QStringLiteral("glass-algorithms"));
        theme.add(GlassStyle().setEnabled(true).setBlurRadius(24.0)
                      .setBlurAlgorithm(GlassStyle::BlurAlgorithm::OriginalGaussian)
                      .setBlurOutput(GlassStyle::BlurOutput::FullResolution));
        StyleResolveInputV2 in;
        in.typeChain = QStringList{ButtonStyle::staticWidgetType()};
        in.globalTheme = theme.snapshot();
        in.instanceOverrides.setEffect(GlassStyle().setEnabled(true).setBlurRadius(12.0)
            .setBlurAlgorithm(GlassStyle::BlurAlgorithm::BoxGaussian)
            .setBlurOutput(GlassStyle::BlurOutput::SampledResolution).styleData());
        const auto overridden = StyleResolverV2::resolve(in);
        QVERIFY(overridden.ok);
        QCOMPARE(overridden.style.glass.blurRadius, 12.0);
        QCOMPARE(overridden.style.glass.blurAlgorithm, GlassStyle::BlurAlgorithm::BoxGaussian);
        QCOMPARE(overridden.style.glass.blurOutput, GlassStyle::BlurOutput::SampledResolution);
        in.instanceOverrides = WidgetStyleData{};
        const auto restored = StyleResolverV2::resolve(in);
        QVERIFY(restored.ok);
        QCOMPARE(restored.style.glass.blurRadius, 24.0);
        QCOMPARE(restored.style.glass.blurAlgorithm, GlassStyle::BlurAlgorithm::OriginalGaussian);
        QCOMPARE(restored.style.glass.blurOutput, GlassStyle::BlurOutput::FullResolution);
    }

    // --- 8. D-038: Unified typed/int/string enum validation for BlurAlgorithm & BlurOutput ---
    {
        const auto badAlg = static_cast<GlassStyle::BlurAlgorithm>(99);
        const auto badOut = static_cast<GlassStyle::BlurOutput>(7);

        GlassStyle::BlurAlgorithm parsedAlg = GlassStyle::BlurAlgorithm::BoxGaussian;
        GlassStyle::BlurOutput parsedOut = GlassStyle::BlurOutput::SampledResolution;

        // Invalid values rejected consistently across typed enum, integer, string, bool, and double inputs.
        QVERIFY(!GlassStyle::isValidBlurAlgorithm(badAlg));
        QVERIFY(!GlassStyle::isValidBlurOutput(badOut));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QVariant::fromValue(badAlg), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QVariant(99), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QVariant(-1), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QStringLiteral("UnknownAlg"), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QVariant(true), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurAlgorithm(QVariant(1.5), parsedAlg));
        QVERIFY(!GlassStyle::parseBlurOutput(QVariant::fromValue(badOut), parsedOut));
        QVERIFY(!GlassStyle::parseBlurOutput(QVariant(7), parsedOut));
        QVERIFY(!GlassStyle::parseBlurOutput(QVariant(-1), parsedOut));
        QVERIFY(!GlassStyle::parseBlurOutput(QStringLiteral("HalfResolution"), parsedOut));

        // Valid Auto and SimdGaussian values succeed across all three representations.
        QVERIFY(GlassStyle::parseBlurAlgorithm(QVariant::fromValue(GlassStyle::BlurAlgorithm::Auto), parsedAlg));
        QCOMPARE(parsedAlg, GlassStyle::BlurAlgorithm::Auto);
        QVERIFY(GlassStyle::parseBlurAlgorithm(QVariant::fromValue(GlassStyle::BlurAlgorithm::SimdGaussian), parsedAlg));
        QCOMPARE(parsedAlg, GlassStyle::BlurAlgorithm::SimdGaussian);
        QVERIFY(GlassStyle::parseBlurAlgorithm(QStringLiteral("SimdGaussian"), parsedAlg));
        QCOMPARE(parsedAlg, GlassStyle::BlurAlgorithm::SimdGaussian);
        QVERIFY(GlassStyle::parseBlurAlgorithm(static_cast<int>(GlassStyle::BlurAlgorithm::SimdGaussian), parsedAlg));
        QCOMPARE(parsedAlg, GlassStyle::BlurAlgorithm::SimdGaussian);
        QVERIFY(GlassStyle::parseBlurOutput(QVariant::fromValue(GlassStyle::BlurOutput::SampledResolution), parsedOut));
        QCOMPARE(parsedOut, GlassStyle::BlurOutput::SampledResolution);
        QVERIFY(GlassStyle::parseBlurOutput(QStringLiteral("FullResolution"), parsedOut));
        QCOMPARE(parsedOut, GlassStyle::BlurOutput::FullResolution);

        // Fluent styleData() preserves out-of-range typed enum so validateSnapshot() & resolve() report diagnostics.
        const GlassStyle invalidGlass = GlassStyle().setBlurAlgorithm(badAlg).setBlurOutput(badOut);
        const EffectStyleData encoded = invalidGlass.styleData();
        QVERIFY(encoded.hasProperty(QStringLiteral("blurAlgorithm")));
        QVERIFY(encoded.hasProperty(QStringLiteral("blurOutput")));
        QVERIFY(encoded.property(QStringLiteral("blurAlgorithm")).toString() != QLatin1String("Auto"));
        QVERIFY(encoded.property(QStringLiteral("blurOutput")).toString() != QLatin1String("FullResolution"));

        Theme badEnumTheme = Theme::create(QStringLiteral("BadGlassEnum"));
        badEnumTheme.add(invalidGlass);
        const QVector<StyleValidationError> enumErrors =
            StyleResolverV2::validateSnapshot(*badEnumTheme.snapshot());
        QCOMPARE(enumErrors.size(), 2);
        QCOMPARE(enumErrors.at(0).field, QStringLiteral("effects.glass.blurAlgorithm"));
        QCOMPARE(enumErrors.at(1).field, QStringLiteral("effects.glass.blurOutput"));

        StyleResolveInputV2 badIn;
        badIn.typeChain = QStringList{QStringLiteral("Button")};
        badIn.globalTheme = badEnumTheme.snapshot();
        const StyleResolveResultV2 badRes = StyleResolverV2::resolve(badIn);
        QVERIFY(!badRes.ok);
        QCOMPARE(badRes.errors.size(), 2);
    }
}

void TstThemeResolver::v2NestedReplaceInheritScopesAndInstanceOverrideRestore() {
    // 1. Multi-layer Inherit -> Replace -> Inherit scope chain + truncation + effect whole replacement.
    Theme globalTheme = Theme::create(QStringLiteral("Global"))
        .setCornerRadius(6)
        .setBorderWidth(1.0)
        .setAnimationDuration(180);
    globalTheme.add(ButtonStyle()
                        .setBackgroundColor(QColor(QStringLiteral("#2563eb")))
                        .add(SheenStyle().setColor(QColor(QStringLiteral("#111111"))).setDuration(300)));

    Theme outerInheritPatch = Theme::create(QStringLiteral("__outer__"));
    outerInheritPatch.setCornerRadius(10);
    outerInheritPatch.setBorderWidth(2.0);
    outerInheritPatch.add(ButtonStyle().add(SpotlightStyle().setRadius(90.0)));

    Theme replaceBase = Theme::create(QStringLiteral("PreviewBase"))
        .setCornerRadius(4)
        .setAnimationDuration(260);
    replaceBase.add(ButtonStyle()
                        .setBackgroundColor(QColor(QStringLiteral("#059669")))
                        .add(SheenStyle().setColor(QColor(QStringLiteral("#22c55e"))).setDuration(500)));

    Theme replaceLocalPatch = Theme::create(QStringLiteral("__replace__"));
    replaceLocalPatch.setBorderWidth(3.0);

    Theme innerInheritPatch = Theme::create(QStringLiteral("__inner__"));
    innerInheritPatch.add(FilledButtonStyle().setCornerRadius(14));

    auto makeInput = [&]() {
        StyleResolveInputV2 in;
        in.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        in.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
            | StyleState::Checked | StyleState::Disabled;
        in.defaults.setProperty(StylePropertyNames::backgroundColor(),
                                QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#3478f6")))));
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 8);
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.5);
        in.defaults.setProperty(StylePropertyNames::animationDuration(), 200);
        in.semanticBindings = {
            {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false},
            {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false},
            {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false},
        };
        return in;
    };

    // Multi-layer Inherit without Replace merges global + outerInherit + innerInherit.
    {
        StyleResolveInputV2 in = makeInput();
        in.globalTheme = globalTheme.snapshot();

        ScopeLayerV2 outerLayer;
        outerLayer.mode = ScopeMode::Inherit;
        outerLayer.patch = outerInheritPatch.snapshot();

        ScopeLayerV2 innerLayer;
        innerLayer.mode = ScopeMode::Inherit;
        innerLayer.patch = innerInheritPatch.snapshot();

        in.scopes = {outerLayer, innerLayer};

        const StyleResolveResultV2 res = StyleResolverV2::resolve(in);
        QVERIFY(res.ok);
        QCOMPARE(res.style.cornerRadius(), 14);
        QCOMPARE(res.style.borderWidth(), 2.0);
        QCOMPARE(res.style.animationDuration(), 180);
        QCOMPARE(res.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#2563eb"))));
        QCOMPARE(res.style.resolvedEffects.size(), 2);
    }

    // Replace truncates outer global + outer Inherit, while inner Inherit inherits PreviewBase + replaceLocalPatch.
    {
        StyleResolveInputV2 in = makeInput();
        in.globalTheme = globalTheme.snapshot();

        ScopeLayerV2 outerLayer;
        outerLayer.mode = ScopeMode::Inherit;
        outerLayer.patch = outerInheritPatch.snapshot();

        ScopeLayerV2 replaceLayer;
        replaceLayer.mode = ScopeMode::Replace;
        replaceLayer.replaceTheme = replaceBase.snapshot();
        replaceLayer.patch = replaceLocalPatch.snapshot();

        ScopeLayerV2 innerLayer;
        innerLayer.mode = ScopeMode::Inherit;
        innerLayer.patch = innerInheritPatch.snapshot();

        in.scopes = {outerLayer, replaceLayer, innerLayer};

        const StyleResolveResultV2 res = StyleResolverV2::resolve(in);
        QVERIFY(res.ok);
        QCOMPARE(res.effectiveThemeName, QStringLiteral("PreviewBase"));
        QCOMPARE(res.style.cornerRadius(), 14);
        QCOMPARE(res.style.borderWidth(), 3.0);
        QCOMPARE(res.style.animationDuration(), 260);
        QCOMPARE(res.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#059669"))));
        // Spotlight from truncated outerLayer must NOT leak through Replace boundary.
        QCOMPARE(res.style.resolvedEffects.size(), 1);
        QCOMPARE(res.style.resolvedEffects.first().effectId, SheenStyle::staticEffectId());
        QCOMPARE(res.style.resolvedEffects.first().properties.value(QStringLiteral("duration")).toInt(), 500);
    }

    // 2. D-003 data-layer restore: unthemed instance override clear restores constructor defaults
    //    while keeping untouched explicit overrides intact.
    {
        StyleResolveInputV2 in = makeInput();
        in.instanceOverrides.setProperty(StylePropertyNames::cornerRadius(), 24);
        in.instanceOverrides.setProperty(StylePropertyNames::borderWidth(), 4.0);

        const StyleResolveResultV2 overridden = StyleResolverV2::resolve(in);
        QVERIFY(overridden.ok);
        QCOMPARE(overridden.style.cornerRadius(), 24);
        QCOMPARE(overridden.style.borderWidth(), 4.0);

        // Clear cornerRadius only -> restores default (8), borderWidth stays locked (4.0).
        in.instanceOverrides.clearProperty(StylePropertyNames::cornerRadius());
        const StyleResolveResultV2 partialRestored = StyleResolverV2::resolve(in);
        QVERIFY(partialRestored.ok);
        QCOMPARE(partialRestored.style.cornerRadius(), 8);
        QCOMPARE(partialRestored.style.borderWidth(), 4.0);

        const StyleDiffV2 diff = StyleDiffV2::compute(overridden.style, partialRestored.style);
        QVERIFY(!diff.isEmpty());
        QVERIFY(diff.updatedBaseProperties.contains(StylePropertyNames::cornerRadius()));
        QVERIFY(!diff.updatedBaseProperties.contains(StylePropertyNames::borderWidth()));

        // Clear all remaining overrides -> restores every default cleanly.
        in.instanceOverrides = {};
        const StyleResolveResultV2 fullRestored = StyleResolverV2::resolve(in);
        QVERIFY(fullRestored.ok);
        QCOMPARE(fullRestored.style.cornerRadius(), 8);
        QCOMPARE(fullRestored.style.borderWidth(), 1.5);
    }

    // 3. Preconfigured disabled glass retains blurRadius/tint for lazy enablement, while disable<GlassStyle>() resets.
    {
        EffectStyleData preconfiguredDisabled = EffectStyleData::enabled(GlassStyle::staticEffectId());
        preconfiguredDisabled.setProperty(QStringLiteral("enabled"), false);
        preconfiguredDisabled.setProperty(QStringLiteral("blurRadius"), 22.0);
        preconfiguredDisabled.setProperty(QStringLiteral("tint"), QColor(12, 34, 56, 180));

        QVector<StyleValidationError> errs;
        QVERIFY(GlassStyle::validateEffectData(preconfiguredDisabled, QStringLiteral("T"), QStringLiteral("Button"), errs));
        QVERIFY(errs.isEmpty());

        const ResolvedGlass resolved = GlassStyle::resolveFromEffectData(preconfiguredDisabled);
        QVERIFY(!resolved.enabled);
        QCOMPARE(resolved.blurRadius, 22.0);
        QCOMPARE(resolved.tint, QColor(12, 34, 56, 180));

        const ResolvedGlass hardDisabled =
            GlassStyle::resolveFromEffectData(EffectStyleData::disabled(GlassStyle::staticEffectId()));
        QVERIFY(!hardDisabled.enabled);
        QCOMPARE(hardDisabled.blurRadius, GlassStyle{}.blurRadius);
        QCOMPARE(hardDisabled.tint, GlassStyle{}.tint);
    }
}

void TstThemeResolver::v2DisableEffectClearRendererAndAutoDerivationStep() {
    {
        EffectSchemaTable schemas;
        QVERIFY(TestThemeFixtures::buildEffectSchemas(&schemas));
        Theme theme = Theme::create(QStringLiteral("effect-mask"));
        WidgetStyleData family(StyleTargetKey::make(ButtonStyle::staticWidgetType()));
        family.setEffect(SheenStyle().setDuration(450).styleData());
        family.setEffect(SpotlightStyle().setRadius(110.0).styleData());
        family.setRenderer(RendererRef::byId(QStringLiteral("family.button")));
        theme.addWidgetStyle(family);
        for (const auto& type : {FilledButtonStyle::staticWidgetType(), OutlineButtonStyle::staticWidgetType(),
                                 OutlineIconButtonStyle::staticWidgetType(), HoverButtonStyle::staticWidgetType(),
                                 HoverIconButtonStyle::staticWidgetType()}) {
            WidgetStyleData rule(StyleTargetKey::make(type));
            rule.disableEffect(SheenStyle::staticEffectId());
            if (type == FilledButtonStyle::staticWidgetType())
                rule.setRenderer(RendererRef::none());
            if (type == HoverButtonStyle::staticWidgetType() || type == HoverIconButtonStyle::staticWidgetType())
                rule.setEffect(SheenStyle().setDuration(type == HoverButtonStyle::staticWidgetType() ? 700 : 750).styleData());
            theme.addWidgetStyle(rule);
        }
        const auto projected = theme.snapshot();

        auto resolveVariant = [&](const QStringList& typeChain) {
            StyleResolveInputV2 in;
            in.typeChain = typeChain;
            in.globalTheme = projected;
            in.effectSchemas = &schemas;
            in.defaults.setRenderer(RendererRef::none());
            return StyleResolverV2::resolve(in);
        };

        // FilledButton: sheen blocked (removed), spotlight still inherited, renderer explicitly reset to none().
        const StyleResolveResultV2 filledRes =
            resolveVariant(QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")});
        QVERIFY(filledRes.ok);
        QVERIFY(filledRes.style.findResolvedEffect(QStringLiteral("sheen")) == nullptr);
        QVERIFY(filledRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);
        QVERIFY(filledRes.style.renderer.has_value());
        QVERIFY(filledRes.style.renderer->isNone());

        const StyleResolveResultV2 outlineRes =
            resolveVariant(QStringList{QStringLiteral("OutlineButton"), QStringLiteral("Button")});
        QVERIFY(outlineRes.ok);
        QVERIFY(outlineRes.style.findResolvedEffect(QStringLiteral("sheen")) == nullptr);
        QVERIFY(outlineRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);

        const StyleResolveResultV2 hoverRes =
            resolveVariant(QStringList{QStringLiteral("HoverButton"), QStringLiteral("Button")});
        QVERIFY(hoverRes.ok);
        const auto* hoverSheen = hoverRes.style.findResolvedEffect(QStringLiteral("sheen"));
        QVERIFY(hoverSheen != nullptr);
        QCOMPARE(hoverSheen->properties.value(QStringLiteral("duration")).toInt(), 700);
        QVERIFY(hoverRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);
        QCOMPARE(hoverRes.style.resolvedEffects.size(), 2);

        const StyleResolveResultV2 outlineIconRes =
            resolveVariant(QStringList{QStringLiteral("OutlineIconButton"), QStringLiteral("Button")});
        QVERIFY(outlineIconRes.ok);
        QVERIFY(outlineIconRes.style.findResolvedEffect(QStringLiteral("sheen")) == nullptr);
        QVERIFY(outlineIconRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);

        const StyleResolveResultV2 hoverIconRes =
            resolveVariant(QStringList{QStringLiteral("HoverIconButton"), QStringLiteral("Button")});
        QVERIFY(hoverIconRes.ok);
        const auto* hoverIconSheen = hoverIconRes.style.findResolvedEffect(QStringLiteral("sheen"));
        QVERIFY(hoverIconSheen != nullptr);
        QCOMPARE(hoverIconSheen->properties.value(QStringLiteral("duration")).toInt(), 750);
        QVERIFY(hoverIconRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);
        QCOMPARE(hoverIconRes.style.resolvedEffects.size(), 2);

        // BorderedButton: still inherits both sheen & spotlight and the family.button renderer.
        const StyleResolveResultV2 borderedRes =
            resolveVariant(QStringList{QStringLiteral("BorderedButton"), QStringLiteral("Button")});
        QVERIFY(borderedRes.ok);
        QVERIFY(borderedRes.style.findResolvedEffect(QStringLiteral("sheen")) != nullptr);
        QVERIFY(borderedRes.style.findResolvedEffect(QStringLiteral("spotlight")) != nullptr);
        QVERIFY(borderedRes.style.renderer.has_value());
        QCOMPARE(borderedRes.style.renderer->rendererId(), QStringLiteral("family.button"));

        // Equal z-order keeps declaration order.
        WidgetStyleData reordered(StyleTargetKey::make(FilledButtonStyle::staticWidgetType()));
        reordered.setEffect(SpotlightStyle().styleData());
        reordered.setEffect(SheenStyle().setDuration(700).styleData());
        const auto projectedReorder = Theme::create(QStringLiteral("order")).addWidgetStyle(reordered).snapshot();
        StyleResolveInputV2 reorderIn;
        reorderIn.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
        reorderIn.globalTheme = projectedReorder;
        reorderIn.effectSchemas = &schemas;
        const StyleResolveResultV2 reorderRes = StyleResolverV2::resolve(reorderIn);
        QVERIFY(reorderRes.ok);
        QCOMPARE(reorderRes.style.resolvedEffects.size(), 2);
        QCOMPARE(reorderRes.style.resolvedEffects.at(0).effectId, QStringLiteral("spotlight"));
        QCOMPARE(reorderRes.style.resolvedEffects.at(1).effectId, QStringLiteral("sheen"));
        QCOMPARE(reorderRes.style.resolvedEffects.at(1).properties.value(QStringLiteral("duration")).toInt(), 700);
    }

    // 2. D-054 data-layer check: updating AutoDerivationConfig darkerStep (15 -> 0 -> 30) invalidates
    //    derived Hover/Pressed fills via StyleDiffV2 while preserving explicit state colors and theme coefficients.
    {
        const QColor normalColor(QStringLiteral("#3478f6"));
        auto makeButtonInput = [&](int darkerStep, const ThemeSnapshotPtr& globalTheme = {}) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
            in.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
                | StyleState::Checked | StyleState::Disabled;
            in.defaults.setProperty(StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(SurfaceFill::solid(normalColor)));
            in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
            in.instanceOverrides.setProperty(StylePropertyNames::backgroundColor(),
                                             QVariant::fromValue(SurfaceFill::solid(normalColor)));
            in.autoDerivation = AutoDerivationConfig::forButton(darkerStep);
            in.globalTheme = globalTheme;
            return in;
        };

        const StyleResolveResultV2 step15 = StyleResolverV2::resolve(makeButtonInput(15));
        const StyleResolveResultV2 step0 = StyleResolverV2::resolve(makeButtonInput(0));
        const StyleResolveResultV2 step30 = StyleResolverV2::resolve(makeButtonInput(30));
        QVERIFY(step15.ok && step0.ok && step30.ok);

        QCOMPARE(step15.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(normalColor).adjusted(115));
        QCOMPARE(step0.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(normalColor));
        QCOMPARE(step0.style.backgroundFill(StateSet(StyleState::Pressed)),
                 SurfaceFill::solid(normalColor));
        QCOMPARE(step30.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(normalColor).adjusted(130));

        const StyleDiffV2 diff15To0 = StyleDiffV2::compute(step15.style, step0.style);
        QVERIFY(!diff15To0.isEmpty());
        QVERIFY(diff15To0.statePlanChanged);
        QVERIFY(diff15To0.categories.testFlag(StyleChangeCategory::Fill));

        // Unthemed empty instanceOverrides (state after clearing the last override): 15 -> 0 -> 30 still diffs.
        auto makeUnthemedDefaultsInput = [&](int darkerStep) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{QStringLiteral("FilledButton"), QStringLiteral("Button")};
            in.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
                | StyleState::Checked | StyleState::Disabled;
            in.defaults.setProperty(StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(SurfaceFill::solid(normalColor)));
            in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
            in.autoDerivation = AutoDerivationConfig::forButton(darkerStep);
            return in;
        };
        const StyleResolveResultV2 unthemed15 = StyleResolverV2::resolve(makeUnthemedDefaultsInput(15));
        const StyleResolveResultV2 unthemed0 = StyleResolverV2::resolve(makeUnthemedDefaultsInput(0));
        const StyleResolveResultV2 unthemed30 = StyleResolverV2::resolve(makeUnthemedDefaultsInput(30));
        QVERIFY(unthemed15.ok && unthemed0.ok && unthemed30.ok);
        QCOMPARE(unthemed0.style.backgroundFill(StateSet(StyleState::Hover)), SurfaceFill::solid(normalColor));
        QCOMPARE(unthemed30.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(normalColor).adjusted(130));
        const StyleDiffV2 unthemed15To0 = StyleDiffV2::compute(unthemed15.style, unthemed0.style);
        const StyleDiffV2 unthemed0To30 = StyleDiffV2::compute(unthemed0.style, unthemed30.style);
        QVERIFY(!unthemed15To0.isEmpty() && unthemed15To0.statePlanChanged
                && unthemed15To0.categories.testFlag(StyleChangeCategory::Fill));
        QVERIFY(!unthemed0To30.isEmpty() && unthemed0To30.statePlanChanged
                && unthemed0To30.categories.testFlag(StyleChangeCategory::Fill));

        // Explicit theme hoverIntensity still overrides autoDerivation even when darkerStep == 0.
        Theme coeffTheme = Theme::create(QStringLiteral("Coeff")).setHoverIntensity(-0.2);
        const StyleResolveResultV2 withCoeff = StyleResolverV2::resolve(makeButtonInput(0, coeffTheme.snapshot()));
        QVERIFY(withCoeff.ok);
        QCOMPARE(withCoeff.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(normalColor).withIntensity(-0.2));

        // Explicit instance Hover color still overrides autoDerivation.
        StyleResolveInputV2 explicitHoverIn = makeButtonInput(0);
        explicitHoverIn.instanceOverrides.setStateProperty(
            StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
            QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#ef4444")))));
        const StyleResolveResultV2 explicitHover = StyleResolverV2::resolve(explicitHoverIn);
        QVERIFY(explicitHover.ok);
        QCOMPARE(explicitHover.style.backgroundFill(StateSet(StyleState::Hover)),
                 SurfaceFill::solid(QColor(QStringLiteral("#ef4444"))));
    }
}

void TstThemeResolver::v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates() {
    const StateSet allButtonStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
        | StyleState::Focus | StyleState::Disabled;

    // 1. Complete danger-role FilledIconButton priority trace across defaults, semantic global,
    //    theme rules (unroled vs roled across type chain), inherit scope, replace scope, and instance override.
    {
        const QColor defaultBg(QStringLiteral("#3478f6"));
        const QColor defaultText(QStringLiteral("#ffffff"));
        const QColor accentBg(QStringLiteral("#0ea5e9"));
        const QColor familyBg(QStringLiteral("#6366f1"));
        const QColor filledBg(QStringLiteral("#4f46e5"));
        const QColor filledIconBg(QStringLiteral("#4338ca"));
        const QColor dangerFamilyBg(QStringLiteral("#dc2626"));
        const QColor dangerFilledBg(QStringLiteral("#b91c1c"));
        const QColor dangerIconBg(QStringLiteral("#991b1b"));
        const QColor scopeDangerBg(QStringLiteral("#ea580c"));
        const QColor instanceBg(QStringLiteral("#16a34a"));

        WidgetStyleData filledIconDefaults;
        filledIconDefaults.setProperty(StylePropertyNames::backgroundColor(),
                                       QVariant::fromValue(SurfaceFill::solid(defaultBg)));
        filledIconDefaults.setProperty(StylePropertyNames::textColor(), defaultText);
        filledIconDefaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        filledIconDefaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        filledIconDefaults.setProperty(StylePropertyNames::animationDuration(), 300);
        filledIconDefaults.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(QEasingCurve::OutCubic));
        filledIconDefaults.setProperty(StylePropertyNames::iconHint(), false);

        auto makeDangerInput = [&](const ThemeSnapshotPtr& globalTheme,
                                   const QVector<ScopeLayerV2>& scopes = {},
                                   const WidgetStyleData& overrides = {},
                                   const QString& role = QStringLiteral("danger")) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{FilledIconButtonStyle::staticWidgetType(),
                                       FilledButtonStyle::staticWidgetType(),
                                       ButtonStyle::staticWidgetType()};
            in.role = role;
            in.defaults = filledIconDefaults;
            in.semanticBindings = StyleResolverV2::standardButtonBindings(FilledIconButtonStyle::staticWidgetType());
            in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(),
                                                 StylePropertyNames::borderColor()};
            in.supportedStates = allButtonStates;
            in.globalTheme = globalTheme;
            in.scopes = scopes;
            in.instanceOverrides = overrides;
            in.autoDerivation = AutoDerivationConfig::forButton(15);
            in.collectTrace = true;
            return in;
        };

        // Step A: Unthemed -> widget defaults.
        const StyleResolveResultV2 rDefault = StyleResolverV2::resolve(makeDangerInput({}));
        QCOMPARE(rDefault.style.backgroundFill().solidColor(), defaultBg);
        QCOMPARE(rDefault.style.textColor(), defaultText);
        QCOMPARE(rDefault.trace.find(StylePropertyNames::backgroundColor())->sourceLayer,
                 StyleSourceLayer::WidgetDefault);

        // Step B: Global semantic accentColor maps to FilledIconButton background; white text stays default.
        Theme tSemantic = Theme::create(QStringLiteral("T1"))
            .setAccentColor(accentBg)
            .setCornerRadius(10)
            .setAnimationDuration(220)
            .setEasingCurve(QEasingCurve::InOutQuad);
        const StyleResolveResultV2 rSemantic = StyleResolverV2::resolve(makeDangerInput(tSemantic.snapshot()));
        QCOMPARE(rSemantic.style.backgroundFill().solidColor(), accentBg);
        QCOMPARE(rSemantic.style.textColor(), defaultText);
        QCOMPARE(rSemantic.style.cornerRadius(), 10);
        QCOMPARE(rSemantic.style.animationDuration(), 220);
        QCOMPARE(rSemantic.style.easingCurve(), QEasingCurve::InOutQuad);
        QCOMPARE(rSemantic.trace.find(StylePropertyNames::backgroundColor())->sourceLayer,
                 StyleSourceLayer::SemanticGlobal);

        // Step C: Within same theme, ButtonStyle("danger") beats unroled FilledIconButtonStyle regardless of add order.
        Theme tRoleVsVariant = Theme::create(QStringLiteral("T2"))
            .setAccentColor(accentBg)
            .add(ButtonStyle(QStringLiteral("danger")).setBackgroundColor(dangerFamilyBg).setIconHint(true))
            .add(ButtonStyle().setBackgroundColor(familyBg).setCornerRadius(8))
            .add(FilledButtonStyle().setBackgroundColor(filledBg).setCornerRadius(12))
            .add(FilledIconButtonStyle().setBackgroundColor(filledIconBg).setTextColor(QColor(QStringLiteral("#fef08a"))));
        const StyleResolveResultV2 rRoleWins = StyleResolverV2::resolve(makeDangerInput(tRoleVsVariant.snapshot()));
        QCOMPARE(rRoleWins.style.backgroundFill().solidColor(), dangerFamilyBg);
        QCOMPARE(rRoleWins.style.iconHint(), true);
        // Unspecified fields in ButtonStyle("danger") continue inheriting along unroled type chain.
        QCOMPARE(rRoleWins.style.textColor(), QColor(QStringLiteral("#fef08a")));
        QCOMPARE(rRoleWins.style.cornerRadius(), 12);
        const PropertyResolveTrace* roleBgTrace = rRoleWins.trace.find(StylePropertyNames::backgroundColor());
        QVERIFY(roleBgTrace);
        QCOMPARE(roleBgTrace->sourceLayer, StyleSourceLayer::ThemeRule);
        QCOMPARE(roleBgTrace->matchedRule, StyleTargetKey::make(QStringLiteral("Button"), QStringLiteral("danger")));

        // Step D: Adding FilledButtonStyle("danger") and FilledIconButtonStyle("danger") follows type chain under role.
        Theme tRoleChain = Theme::create(QStringLiteral("T3"), tRoleVsVariant)
            .add(FilledButtonStyle(QStringLiteral("danger")).setBackgroundColor(dangerFilledBg).setCornerRadius(14));
        QCOMPARE(StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot())).style.backgroundFill().solidColor(),
                 dangerFilledBg);
        QCOMPARE(StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot())).style.cornerRadius(), 14);

        tRoleChain.add(FilledIconButtonStyle(QStringLiteral("danger")).setBackgroundColor(dangerIconBg));
        const StyleResolveResultV2 rRoleIcon = StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot()));
        QCOMPARE(rRoleIcon.style.backgroundFill().solidColor(), dangerIconBg);
        QCOMPARE(rRoleIcon.style.cornerRadius(), 14); // Inherited from FilledButtonStyle("danger").

        // Step E: Inherit scope patch overrides theme; instance override beats scope; clearing restores scope.
        Theme scopePatch = Theme::create(QStringLiteral("__scope__"))
            .add(ButtonStyle(QStringLiteral("danger")).setBackgroundColor(scopeDangerBg));
        ScopeLayerV2 inheritScope;
        inheritScope.mode = ScopeMode::Inherit;
        inheritScope.patch = scopePatch.snapshot();

        const StyleResolveResultV2 rScope =
            StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot(), {inheritScope}));
        QCOMPARE(rScope.style.backgroundFill().solidColor(), scopeDangerBg);
        QCOMPARE(rScope.trace.find(StylePropertyNames::backgroundColor())->sourceLayer, StyleSourceLayer::ScopePatch);

        WidgetStyleData inst;
        inst.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(instanceBg)));
        const StyleResolveResultV2 rInst =
            StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot(), {inheritScope}, inst));
        QCOMPARE(rInst.style.backgroundFill().solidColor(), instanceBg);
        QCOMPARE(rInst.trace.find(StylePropertyNames::backgroundColor())->sourceLayer,
                 StyleSourceLayer::InstanceOverride);

        // Removing instance override restores scope layer immediately.
        inst.clearProperty(StylePropertyNames::backgroundColor());
        const StyleResolveResultV2 rRestored =
            StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot(), {inheritScope}, inst));
        QCOMPARE(rRestored.style.backgroundFill().solidColor(), scopeDangerBg);

        // Removing role falls back to unroled FilledIconButtonStyle.
        const StyleResolveResultV2 rNoRole =
            StyleResolverV2::resolve(makeDangerInput(tRoleChain.snapshot(), {inheritScope}, {}, QString()));
        QCOMPARE(rNoRole.style.backgroundFill().solidColor(), filledIconBg);
    }

    // 2. Combined states: Checked|Hover|Focus resolves independent properties from different state rules,
    //    and animateContentColor controls whether textColor auto-derives vs honors only explicit state rules.
    {
        const QColor baseBg(QStringLiteral("#3478f6"));
        const QColor checkedBg(QStringLiteral("#1d4ed8"));
        const QColor checkedHoverBg(QStringLiteral("#1e40af"));
        const QColor focusBorder(QStringLiteral("#93c5fd"));
        const QColor baseText(QStringLiteral("#ffffff"));
        const QColor disabledText(QStringLiteral("#9298a2"));

        Theme comboTheme = Theme::create(QStringLiteral("ComboStates"));
        FilledButtonStyle btn;
        btn.setBackgroundColor(baseBg)
            .setTextColor(baseText)
            .setIconSpacing(10)
            .setIconHint(true)
            .setEasingCurve(QEasingCurve::OutBack);
        btn.checked().setBackgroundColor(checkedBg);
        btn.checked().hover().setBackgroundColor(checkedHoverBg);
        btn.focus().setBorderColor(focusBorder).setBorderWidth(2.5);
        btn.disabled().setTextColor(disabledText);
        comboTheme.add(btn);

        auto resolveCombo = [&](bool deriveText) {
            StyleResolveInputV2 in;
            in.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
            in.semanticBindings = StyleResolverV2::standardButtonBindings(FilledButtonStyle::staticWidgetType());
            in.supportedStates = allButtonStates;
            in.derivableProperties = deriveText
                ? QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor(),
                              StylePropertyNames::textColor()}
                : QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
            in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
            in.defaults.setProperty(StylePropertyNames::iconSpacing(), 6);
            in.defaults.setProperty(StylePropertyNames::iconHint(), false);
            in.globalTheme = comboTheme.snapshot();
            in.autoDerivation = AutoDerivationConfig::forButton(15);
            return StyleResolverV2::resolve(in);
        };

        const StyleResolveResultV2 noTextDerive = resolveCombo(false);
        QVERIFY(noTextDerive.ok);
        QCOMPARE(noTextDerive.style.iconSpacing(), 10);
        QCOMPARE(noTextDerive.style.iconHint(), true);
        QCOMPARE(noTextDerive.style.easingCurve(), QEasingCurve::OutBack);

        // Checked | Hover | Focus: background -> Checked|Hover, border & borderWidth -> Focus, text -> Normal white!
        const StateSet chf = StateSet(StyleState::Checked) | StyleState::Hover | StyleState::Focus;
        QCOMPARE(noTextDerive.style.backgroundFill(chf).solidColor(), checkedHoverBg);
        QCOMPARE(noTextDerive.style.borderColor(chf), focusBorder);
        QCOMPARE(noTextDerive.style.borderWidth(chf, 1.0), 2.5);
        QCOMPARE(noTextDerive.style.textColor(chf), baseText);

        // Checked | Pressed: derives Pressed from Checked (NOT from Normal).
        const StateSet cp = StateSet(StyleState::Checked) | StyleState::Pressed;
        QCOMPARE(noTextDerive.style.backgroundFill(cp), SurfaceFill::solid(checkedBg).adjusted(130));
        QCOMPARE(noTextDerive.style.borderWidth(cp, 1.0), 1.0);

        // Hover | Focus: background derives Hover from Normal; border & width hit Focus.
        const StateSet hf = StateSet(StyleState::Hover) | StyleState::Focus;
        QCOMPARE(noTextDerive.style.backgroundFill(hf), SurfaceFill::solid(baseBg).adjusted(115));
        QCOMPARE(noTextDerive.style.borderColor(hf), focusBorder);
        QCOMPARE(noTextDerive.style.borderWidth(hf, 1.0), 2.5);

        // Disabled | Checked: explicit Disabled textColor honored even when animateContentColor is false;
        // background applies disabledOpacity once to Checked background.
        const StateSet dc = StateSet(StyleState::Disabled) | StyleState::Checked;
        QCOMPARE(noTextDerive.style.textColor(dc), disabledText);
        QCOMPARE(noTextDerive.style.backgroundFill(dc), SurfaceFill::solid(checkedBg).withDisabledOpacity(0.45));

        // When animateContentColor is enabled (textColor in derivableProperties), Hover text derives from Normal.
        const StyleResolveResultV2 withTextDerive = resolveCombo(true);
        QVERIFY(withTextDerive.ok);
        QCOMPARE(withTextDerive.style.textColor(StyleState::Hover),
                 SurfaceFill::solid(baseText).adjusted(115).solidColor());

        // StyleDiffV2 classifies iconHint/iconSpacing as Geometry and easingCurve as Animation.
        Theme altTheme = Theme::create(QStringLiteral("ComboStatesAlt"))
            .add(FilledButtonStyle().setIconSpacing(14).setEasingCurve(QEasingCurve::Linear));
        StyleResolveInputV2 altIn;
        altIn.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        altIn.supportedStates = allButtonStates;
        altIn.globalTheme = altTheme.snapshot();
        const StyleResolveResultV2 altRes = StyleResolverV2::resolve(altIn);
        const StyleDiffV2 diff = StyleDiffV2::compute(noTextDerive.style, altRes.style);
        QVERIFY(diff.categories.testFlag(StyleChangeCategory::Geometry));
        QVERIFY(diff.categories.testFlag(StyleChangeCategory::Animation));
    }

    // 3. Semantic mappings for Outline and Bordered variants (text + icon).
    {
        const QColor bg(QStringLiteral("#f8fafc"));
        const QColor accent(QStringLiteral("#8b5cf6"));
        const QColor border(QStringLiteral("#cbd5e1"));
        const QColor text(QStringLiteral("#0f172a"));

        Theme semantic = Theme::create(QStringLiteral("SemanticButtons"))
            .setBackgroundColor(bg)
            .setAccentColor(accent)
            .setBorderColor(border)
            .setTextColor(text);

        auto resolveType = [&](const QStringList& chain) {
            StyleResolveInputV2 in;
            in.typeChain = chain;
            in.semanticBindings = StyleResolverV2::standardButtonBindings(chain.first());
            in.supportedStates = allButtonStates;
            in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
            in.globalTheme = semantic.snapshot();
            in.autoDerivation = AutoDerivationConfig::forButton(15);
            return StyleResolverV2::resolve(in);
        };

        const StyleResolveResultV2 outlineIcon = resolveType(
            QStringList{OutlineIconButtonStyle::staticWidgetType(), OutlineButtonStyle::staticWidgetType(),
                        ButtonStyle::staticWidgetType()});
        QVERIFY(outlineIcon.ok);
        QCOMPARE(outlineIcon.style.borderColor(), accent);
        QCOMPARE(outlineIcon.style.textColor(), accent);
        QCOMPARE(outlineIcon.style.borderColor(StyleState::Hover),
                 SurfaceFill::solid(accent).adjusted(115).solidColor());

        const StyleResolveResultV2 borderedIcon = resolveType(
            QStringList{BorderedIconButtonStyle::staticWidgetType(), BorderedButtonStyle::staticWidgetType(),
                        ButtonStyle::staticWidgetType()});
        QVERIFY(borderedIcon.ok);
        QCOMPARE(borderedIcon.style.backgroundFill(), SurfaceFill::solid(bg));
        QCOMPARE(borderedIcon.style.borderColor(), border);
        QCOMPARE(borderedIcon.style.textColor(), text);
    }

    // 4. D-058: Combined borderColor, borderWidth, and derivable textColor share general explicit subset priority
    //    (Checked|Focus beats Focus|Hover under Checked|Focus|Hover in both declaration orders),
    //    while backgroundColor preserves S02 interactive derivation precedence.
    {
        const QColor baseBg(QStringLiteral("#334155"));
        const QColor checkedFocusBg(QStringLiteral("#7c3aed"));
        const QColor focusHoverBg(QStringLiteral("#0284c7"));
        const QColor checkedFocusBorder(QStringLiteral("#dc2626"));
        const QColor focusHoverBorder(QStringLiteral("#2563eb"));
        const QColor baseText(QStringLiteral("#f8fafc"));
        const QColor checkedFocusText(QStringLiteral("#facc15"));
        const QColor focusHoverText(QStringLiteral("#22d3ee"));

        const StateSet chf = StateSet(StyleState::Checked) | StyleState::Focus | StyleState::Hover;

        for (const bool checkedFocusFirst : {true, false}) {
            Theme theme = Theme::create(checkedFocusFirst ? QStringLiteral("OrderCF") : QStringLiteral("OrderFH"));
            FilledButtonStyle btn;
            btn.setBackgroundColor(baseBg).setTextColor(baseText);
            if (checkedFocusFirst) {
                btn.checked().focus()
                    .setBackgroundColor(checkedFocusBg)
                    .setBorderColor(checkedFocusBorder)
                    .setBorderWidth(3.0)
                    .setTextColor(checkedFocusText);
                btn.focus().hover()
                    .setBackgroundColor(focusHoverBg)
                    .setBorderColor(focusHoverBorder)
                    .setBorderWidth(1.5)
                    .setTextColor(focusHoverText);
            } else {
                btn.focus().hover()
                    .setBackgroundColor(focusHoverBg)
                    .setBorderColor(focusHoverBorder)
                    .setBorderWidth(1.5)
                    .setTextColor(focusHoverText);
                btn.checked().focus()
                    .setBackgroundColor(checkedFocusBg)
                    .setBorderColor(checkedFocusBorder)
                    .setBorderWidth(3.0)
                    .setTextColor(checkedFocusText);
            }
            theme.add(btn);

            StyleResolveInputV2 in;
            in.typeChain = QStringList{FilledButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
            in.supportedStates = allButtonStates;
            in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(),
                                                 StylePropertyNames::borderColor(),
                                                 StylePropertyNames::textColor()};
            in.globalTheme = theme.snapshot();
            in.autoDerivation = AutoDerivationConfig::forButton(15);

            const StyleResolveResultV2 res = StyleResolverV2::resolve(in);
            QVERIFY(res.ok);

            // Border color, border width, and derivable textColor all select Checked|Focus over Focus|Hover.
            QCOMPARE(res.style.borderColor(chf), checkedFocusBorder);
            QCOMPARE(res.style.borderWidth(chf, 1.0), 3.0);
            QCOMPARE(res.style.textColor(chf), checkedFocusText);

            // Background retains S02 interactive derivation precedence (Focus|Hover explicit interactive subset).
            QCOMPARE(res.style.backgroundFill(chf).solidColor(), focusHoverBg);

            // Missing explicit Hover text/border still derive from base when derivable.
            QCOMPARE(res.style.textColor(StyleState::Hover),
                     SurfaceFill::solid(baseText).adjusted(115).solidColor());
        }
    }

    // 5. D-059: Sparse declaredStatesForProperty enumerates only actual declared state keys without powerset expansion,
    //    allowing background clearing on Focus and combined states while preserving non-background fields and inherit recovery.
    {
        const QColor focusBg(QStringLiteral("#fef3c7"));
        const QColor checkedHoverBg(QStringLiteral("#bbf7d0"));
        const QColor checkedHoverBorder(QStringLiteral("#15803d"));

        const StateSet ch = StateSet(StyleState::Checked) | StyleState::Hover;
        const StateSet cf = StateSet(StyleState::Checked) | StyleState::Focus;

        Theme sparseTheme = Theme::create(QStringLiteral("SparseBg"));
        OutlineButtonStyle btn;
        btn.focus().setBackgroundColor(focusBg);
        btn.checked().hover().setBackgroundColor(checkedHoverBg).setBorderColor(checkedHoverBorder);
        sparseTheme.add(btn);

        StyleResolveInputV2 in;
        in.typeChain = QStringList{OutlineButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()};
        in.supportedStates = allButtonStates;
        in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
        in.globalTheme = sparseTheme.snapshot();

        const StyleResolveResultV2 initial = StyleResolverV2::resolve(in);
        QVERIFY(initial.ok);
        const QVector<StateSet> declaredBgStates =
            initial.style.declaredStatesForProperty(StylePropertyNames::backgroundColor());
        QVERIFY(declaredBgStates.contains(StateSet(StyleState::Focus)));
        QVERIFY(declaredBgStates.contains(ch));
        QVERIFY(!declaredBgStates.contains(cf));
        QCOMPARE(declaredBgStates.size(), 2);

        // Clearing declared background state keys suppresses backgrounds while keeping borderColor intact.
        WidgetStyleData clearedOverrides;
        clearedOverrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
        for (const StateSet& st : declaredBgStates) {
            clearedOverrides.setStateProperty(st, StylePropertyNames::backgroundColor(),
                                              QVariant::fromValue(SurfaceFill::none()));
        }
        in.instanceOverrides = clearedOverrides;
        const StyleResolveResultV2 cleared = StyleResolverV2::resolve(in);
        QVERIFY(cleared.ok);
        QVERIFY(cleared.style.backgroundFill().isEmpty());
        QVERIFY(cleared.style.backgroundFill(StyleState::Focus).isEmpty());
        QVERIFY(cleared.style.backgroundFill(ch).isEmpty());
        QCOMPARE(cleared.style.borderColor(ch), checkedHoverBorder);

        // Clearing Normal + Checked|Hover instance overrides restores theme Checked|Hover while Focus stays cleared.
        in.instanceOverrides.clearProperty(StylePropertyNames::backgroundColor());
        in.instanceOverrides.clearStateProperty(ch, StylePropertyNames::backgroundColor());
        const StyleResolveResultV2 restored = StyleResolverV2::resolve(in);
        QVERIFY(restored.ok);
        QCOMPARE(restored.style.backgroundFill(ch).solidColor(), checkedHoverBg);
        QVERIFY(restored.style.backgroundFill(StyleState::Focus).isEmpty());
        QCOMPARE(restored.style.borderColor(ch), checkedHoverBorder);

        // D-059 (round 2): HoverButton & HoverIconButton derive non-empty Checked background from theme
        // backgroundColor + checkedIntensity even without explicit Checked declaration or Hover/Pressed fills.
        const QColor globalBg(QStringLiteral("#3b82f6"));
        Theme hoverCheckedTheme = Theme::create(QStringLiteral("HoverCheckedDerived"));
        hoverCheckedTheme.setBackgroundColor(globalBg).setCheckedIntensity(0.2);

        const QList<QStringList> hoverChains = {
            QStringList{HoverButtonStyle::staticWidgetType(), ButtonStyle::staticWidgetType()},
            QStringList{HoverIconButtonStyle::staticWidgetType(), HoverButtonStyle::staticWidgetType(),
                        ButtonStyle::staticWidgetType()}
        };
        for (const QStringList& chain : hoverChains) {
            WidgetStyleData hoverDefaults;
            hoverDefaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
            hoverDefaults.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                           QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#3478f6")))));
            hoverDefaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                           QVariant::fromValue(SurfaceFill::none()));

            WidgetStyleData clearedHoverPressed;
            clearedHoverPressed.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                                 QVariant::fromValue(SurfaceFill::none()));
            clearedHoverPressed.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::backgroundColor(),
                                                 QVariant::fromValue(SurfaceFill::none()));

            StyleResolveInputV2 hoverIn;
            hoverIn.typeChain = chain;
            hoverIn.defaults = hoverDefaults;
            hoverIn.semanticBindings = StyleResolverV2::standardButtonBindings(chain.first());
            hoverIn.supportedStates = allButtonStates;
            hoverIn.derivableProperties = QStringList{StylePropertyNames::backgroundColor(),
                                                      StylePropertyNames::borderColor()};
            hoverIn.globalTheme = hoverCheckedTheme.snapshot();
            hoverIn.instanceOverrides = clearedHoverPressed;
            hoverIn.autoDerivation = AutoDerivationConfig::forButton(15);

            const StyleResolveResultV2 hoverRes = StyleResolverV2::resolve(hoverIn);
            QVERIFY(hoverRes.ok);
            QVERIFY(hoverRes.style.backgroundFill().isEmpty());
            QVERIFY(hoverRes.style.backgroundFill(StyleState::Hover).isEmpty());
            QVERIFY(hoverRes.style.backgroundFill(StyleState::Pressed).isEmpty());
            QVERIFY(hoverRes.style.backgroundFill(StyleState::Disabled).isEmpty());
            QVERIFY(!hoverRes.style.declaredStatesForProperty(StylePropertyNames::backgroundColor())
                         .contains(StateSet(StyleState::Checked)));

            const SurfaceFill derivedChecked = hoverRes.style.backgroundFill(StyleState::Checked);
            QVERIFY(!derivedChecked.isEmpty());
            QCOMPARE(derivedChecked, SurfaceFill::solid(globalBg).withIntensity(0.2));

            // Bulk clear suppresses derived Checked background; clearing overrides restores theme derivation.
            WidgetStyleData bulkCleared = clearedHoverPressed;
            bulkCleared.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
            for (const StyleState st : {StyleState::Hover, StyleState::Pressed, StyleState::Checked,
                                        StyleState::Focus, StyleState::Disabled}) {
                bulkCleared.setStateProperty(StateSet(st), StylePropertyNames::backgroundColor(),
                                             QVariant::fromValue(SurfaceFill::none()));
            }
            hoverIn.instanceOverrides = bulkCleared;
            const StyleResolveResultV2 bulkClearedRes = StyleResolverV2::resolve(hoverIn);
            QVERIFY(bulkClearedRes.ok);
            QVERIFY(bulkClearedRes.style.backgroundFill(StyleState::Checked).isEmpty());

            hoverIn.instanceOverrides = clearedHoverPressed;
            const StyleResolveResultV2 restoredHoverRes = StyleResolverV2::resolve(hoverIn);
            QVERIFY(restoredHoverRes.ok);
            QCOMPARE(restoredHoverRes.style.backgroundFill(StyleState::Checked), derivedChecked);
        }
    }
}

void TstThemeResolver::v2Stage7SingleLineInputsChainSemanticsStatesAndOverrides() {
    const StateSet allInputStates = StateSet(StyleState::Hover) | StyleState::Focus
        | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;

    auto makeDefaultInputData = []() {
        WidgetStyleData defaults;
        defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        defaults.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                  QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        defaults.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(),
                                  QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#fff8f8")))));
        defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                  QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f3f5f7")))));
        defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#c8cdd5")));
        defaults.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(),
                                  QColor(QStringLiteral("#8da3c0")));
        defaults.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(),
                                  QColor(QStringLiteral("#3478f6")));
        defaults.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(),
                                  QColor(QStringLiteral("#e5484d")));
        defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(),
                                  QColor(QStringLiteral("#d5dae0")));
        defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#20242a")));
        defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                  QColor(QStringLiteral("#9298a2")));
        defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        defaults.setProperty(StylePropertyNames::contentPadding(), 10);
        defaults.setProperty(StylePropertyNames::animationDuration(), 300);
        defaults.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(QEasingCurve::OutCubic));
        defaults.setProperty(StylePropertyNames::iconSpacing(), 6);
        defaults.setProperty(StylePropertyNames::leadingIconHint(), false);
        defaults.setProperty(StylePropertyNames::trailingIconHint(), false);
        defaults.setProperty(StylePropertyNames::leadingIconColor(), QColor(QStringLiteral("#64748b")));
        defaults.setProperty(StylePropertyNames::trailingIconColor(), QColor(QStringLiteral("#64748b")));
        defaults.setProperty(StylePropertyNames::highlightEnabled(), true);
        defaults.setProperty(StylePropertyNames::highlightColor(), QColor(QStringLiteral("#1778ff")));
        defaults.setProperty(StylePropertyNames::highlightBold(), true);
        return defaults;
    };

    auto makeInputResolve = [&](const QStringList& typeChain,
                                const ThemeSnapshotPtr& globalTheme,
                                const QVector<ScopeLayerV2>& scopes = {},
                                const WidgetStyleData& overrides = {},
                                const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = typeChain;
        in.role = role;
        in.defaults = makeDefaultInputData();
        in.semanticBindings = StyleResolverV2::standardInputBindings(typeChain.first());
        in.supportedStates = allInputStates;
        in.derivableProperties = QStringList{StylePropertyNames::backgroundColor(), StylePropertyNames::borderColor()};
        in.globalTheme = globalTheme;
        in.scopes = scopes;
        in.instanceOverrides = overrides;
        in.autoDerivation = AutoDerivationConfig::forInput();
        in.collectTrace = true;
        return in;
    };

    const QStringList searchChain{
        SearchLineEditStyle::staticWidgetType(),
        IconLineEditStyle::staticWidgetType(),
        LineEditStyle::staticWidgetType(),
        InputStyle::staticWidgetType()
    };
    const QStringList passwordChain{
        PasswordLineEditStyle::staticWidgetType(),
        IconLineEditStyle::staticWidgetType(),
        LineEditStyle::staticWidgetType(),
        InputStyle::staticWidgetType()
    };

    // 1. Static type names, sparse Inherit clear, and strict validation on newly exposed input style properties.
    {
        QCOMPARE(InputStyle::staticWidgetType(), QStringLiteral("Input"));
        QCOMPARE(LineEditStyle::staticWidgetType(), QStringLiteral("LineEdit"));
        QCOMPARE(IconLineEditStyle::staticWidgetType(), QStringLiteral("IconLineEdit"));
        QCOMPARE(PasswordLineEditStyle::staticWidgetType(), QStringLiteral("PasswordLineEdit"));
        QCOMPARE(SearchLineEditStyle::staticWidgetType(), QStringLiteral("SearchLineEdit"));

        SearchLineEditStyle s(QStringLiteral("search"));
        s.setContentPadding(14)
            .setIconSpacing(9)
            .setLeadingIconHint(true)
            .setLeadingIconColor(QColor(QStringLiteral("#0284c7")))
            .setHighlightEnabled(false)
            .setHighlightColor(QColor(QStringLiteral("#f59e0b")))
            .setHighlightBold(false);
        QVERIFY(s.styleData().hasProperty(StylePropertyNames::contentPadding()));
        QVERIFY(s.styleData().hasProperty(StylePropertyNames::highlightColor()));
        s.setContentPadding(Inherit).setHighlightColor(Inherit);
        QVERIFY(!s.styleData().hasProperty(StylePropertyNames::contentPadding()));
        QVERIFY(!s.styleData().hasProperty(StylePropertyNames::highlightColor()));

        // Strict validation catches negative contentPadding and invalid highlightColor / leadingIconColor.
        Theme badTheme = Theme::create(QStringLiteral("BadInput"));
        badTheme.add(SearchLineEditStyle().setContentPadding(-2).setHighlightColor(QColor()));
        const auto errors = StyleResolverV2::validateSnapshot(*badTheme.snapshot());
        QVERIFY(errors.size() >= 2);
    }

    // 2. Semantic default mappings: Normal<-borderColor, Focus<-accentColor, Error<-errorColor,
    //    default preservation when accent/error/disabled text are unset, and dark hover derivation.
    {
        const QColor grayBorder(QStringLiteral("#64748b"));
        const QColor accentTeal(QStringLiteral("#0ea5e9"));
        const QColor errorRed(QStringLiteral("#dc2626"));
        const QColor darkBg(QStringLiteral("#18181b"));
        const QColor lightText(QStringLiteral("#f4f4f5"));

        // Border-only global theme preserves widget default Focus/Error/Disabled border colors.
        Theme borderOnly = Theme::create(QStringLiteral("BorderOnly"))
            .setBorderColor(grayBorder)
            .setTextColor(lightText);
        const StyleResolveResultV2 rBorderOnly =
            StyleResolverV2::resolve(makeInputResolve(searchChain, borderOnly.snapshot()));
        QVERIFY(rBorderOnly.ok);
        QCOMPARE(rBorderOnly.style.borderColor(), grayBorder);
        QCOMPARE(rBorderOnly.style.borderColor(StyleState::ReadOnly), grayBorder);
        QCOMPARE(rBorderOnly.style.borderColor(StyleState::Focus), QColor(QStringLiteral("#3478f6")));
        QCOMPARE(rBorderOnly.style.borderColor(StyleState::Error), QColor(QStringLiteral("#e5484d")));
        QCOMPARE(rBorderOnly.style.borderColor(StyleState::Disabled), QColor(QStringLiteral("#d5dae0")));
        QCOMPARE(rBorderOnly.style.textColor(), lightText);
        QCOMPARE(rBorderOnly.style.textColor(StyleState::Disabled), QColor(QStringLiteral("#9298a2")));

        // Full dark semantic theme with Focus<-accentColor, Error<-errorColor, and negative hoverIntensity.
        Theme darkSemantic = Theme::create(QStringLiteral("DarkInputs"))
            .setBackgroundColor(darkBg)
            .setBorderColor(grayBorder)
            .setAccentColor(accentTeal)
            .setErrorColor(errorRed)
            .setTextColor(lightText)
            .setCornerRadius(10)
            .setBorderWidth(2.0)
            .setAnimationDuration(180)
            .setEasingCurve(QEasingCurve::InOutCubic)
            .setHoverIntensity(-0.12)
            .setDisabledOpacity(0.5);
        darkSemantic.disabled().setTextColor(QColor(QStringLiteral("#71717a")));

        const StyleResolveResultV2 rDark =
            StyleResolverV2::resolve(makeInputResolve(searchChain, darkSemantic.snapshot()));
        QVERIFY(rDark.ok);
        QCOMPARE(rDark.style.backgroundFill(), SurfaceFill::solid(darkBg));
        QCOMPARE(rDark.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(darkBg).withIntensity(-0.12));
        QCOMPARE(rDark.style.backgroundFill(StyleState::Disabled), SurfaceFill::solid(darkBg).withDisabledOpacity(0.5));
        QCOMPARE(rDark.style.borderColor(), grayBorder);
        QCOMPARE(rDark.style.borderColor(StyleState::Hover), SurfaceFill::deriveColor(grayBorder, -0.12));
        QCOMPARE(rDark.style.borderColor(StyleState::Focus), accentTeal);
        QCOMPARE(rDark.style.borderColor(StyleState::Hover | StyleState::Focus), accentTeal);
        QCOMPARE(rDark.style.borderColor(StyleState::Error), errorRed);
        QCOMPARE(rDark.style.borderColor(StyleState::Hover | StyleState::Error), errorRed);
        QCOMPARE(rDark.style.borderColor(StyleState::ReadOnly | StyleState::Focus), accentTeal);
        // Same-layer semantic conflict Focus vs Error follows S02 priority (Focus > Error).
        QCOMPARE(rDark.style.borderColor(StyleState::Focus | StyleState::Error), accentTeal);
        QCOMPARE(rDark.style.borderColor(StyleState::ReadOnly | StyleState::Focus | StyleState::Error), accentTeal);
        // Disabled suppresses interactive states and semantic error border, preserving disabled defaults.
        QCOMPARE(rDark.style.borderColor(StyleState::Disabled | StyleState::Error), QColor(QStringLiteral("#d5dae0")));
        QCOMPARE(rDark.style.borderColor(StyleState::Disabled | StyleState::ReadOnly), QColor(QStringLiteral("#d5dae0")));
        QCOMPARE(rDark.style.textColor(), lightText);
        QCOMPARE(rDark.style.textColor(StyleState::Disabled), QColor(QStringLiteral("#71717a")));
        QCOMPARE(rDark.style.cornerRadius(), 10);
        QCOMPARE(rDark.style.borderWidth(), 2.0);
        QCOMPARE(rDark.style.animationDuration(), 180);
        QCOMPARE(rDark.style.easingCurve(), QEasingCurve::InOutCubic);

        // Blank theme drops previous theme attributes completely and restores widget defaults.
        Theme blank = Theme::create(QStringLiteral("Blank"));
        const StyleResolveResultV2 rBlank =
            StyleResolverV2::resolve(makeInputResolve(searchChain, blank.snapshot()));
        QVERIFY(rBlank.ok);
        QCOMPARE(rBlank.style.backgroundFill(), SurfaceFill::solid(Qt::white));
        QCOMPARE(rBlank.style.backgroundFill(StyleState::Hover), SurfaceFill::solid(Qt::white).adjusted(110));
        QCOMPARE(rBlank.style.borderColor(), QColor(QStringLiteral("#c8cdd5")));
        QCOMPARE(rBlank.style.borderColor(StyleState::Focus), QColor(QStringLiteral("#3478f6")));
        QCOMPARE(rBlank.style.borderColor(StyleState::Error), QColor(QStringLiteral("#e5484d")));
        QCOMPARE(rBlank.style.cornerRadius(), 6);
    }

    // 3. Derived input type chain & role-first priority independent of rule insertion order.
    {
        const QColor roleInputBorder(QStringLiteral("#b91c1c"));
        const QColor roleIconColor(QStringLiteral("#dc2626"));
        const QColor unroledSearchBorder(QStringLiteral("#0284c7"));
        const QColor unroledSearchHighlight(QStringLiteral("#f97316"));

        for (const bool roleFirst : {true, false}) {
            Theme t = Theme::create(roleFirst ? QStringLiteral("RoleFirst") : QStringLiteral("VariantFirst"));
            InputStyle familyDanger(QStringLiteral("danger"));
            familyDanger.setBorderColor(roleInputBorder).setContentPadding(14);
            IconLineEditStyle iconDanger(QStringLiteral("danger"));
            iconDanger.setLeadingIconColor(roleIconColor).setIconSpacing(11);
            SearchLineEditStyle searchUnroled;
            searchUnroled.setBorderColor(unroledSearchBorder)
                .setHighlightColor(unroledSearchHighlight)
                .setCornerRadius(12);

            if (roleFirst)
                t.add(familyDanger).add(iconDanger).add(searchUnroled);
            else
                t.add(searchUnroled).add(iconDanger).add(familyDanger);

            // Role-matched InputStyle("danger") beats unroled SearchLineEditStyle for borderColor;
            // unspecified highlightColor and cornerRadius continue inheriting from unroled SearchLineEditStyle.
            const StyleResolveResultV2 searchDanger = StyleResolverV2::resolve(
                makeInputResolve(searchChain, t.snapshot(), {}, {}, QStringLiteral("danger")));
            QVERIFY(searchDanger.ok);
            QCOMPARE(searchDanger.style.borderColor(), roleInputBorder);
            QCOMPARE(searchDanger.style.contentPadding(), 14);
            QCOMPARE(searchDanger.style.iconSpacing(), 11);
            QCOMPARE(searchDanger.style.property(StylePropertyNames::leadingIconColor()).value<QColor>(), roleIconColor);
            QCOMPARE(searchDanger.style.property(StylePropertyNames::highlightColor()).value<QColor>(),
                     unroledSearchHighlight);
            QCOMPARE(searchDanger.style.cornerRadius(), 12);

            // PasswordLineEdit("danger") inherits IconLineEdit("danger") and Input("danger"), ignoring SearchLineEdit.
            const StyleResolveResultV2 pwdDanger = StyleResolverV2::resolve(
                makeInputResolve(passwordChain, t.snapshot(), {}, {}, QStringLiteral("danger")));
            QVERIFY(pwdDanger.ok);
            QCOMPARE(pwdDanger.style.borderColor(), roleInputBorder);
            QCOMPARE(pwdDanger.style.iconSpacing(), 11);
            QCOMPARE(pwdDanger.style.cornerRadius(), 6);
        }
    }

    // 4. Multi-state same-layer conflict (ReadOnly|Focus vs Focus|Hover) & ReadOnly/Disabled combinations.
    {
        const QColor rfBorder(QStringLiteral("#7c3aed"));
        const QColor fhBorder(QStringLiteral("#0284c7"));
        const QColor rfText(QStringLiteral("#4c1d95"));
        const QColor fhText(QStringLiteral("#075985"));
        const QColor rfBg(QStringLiteral("#f5f3ff"));
        const QColor fhBg(QStringLiteral("#e0f2fe"));
        const QColor deBorder(QStringLiteral("#991b1b"));
        const QColor drBorder(QStringLiteral("#6b7280"));

        const StateSet rfh = StateSet(StyleState::ReadOnly) | StyleState::Focus | StyleState::Hover;
        for (const bool readOnlyFocusFirst : {true, false}) {
            Theme t = Theme::create(readOnlyFocusFirst ? QStringLiteral("RF") : QStringLiteral("FH"));
            LineEditStyle le;
            le.setBackgroundColor(QColor(Qt::white));
            le.disabled().error().setBorderColor(deBorder);
            le.disabled().readOnly().setBorderColor(drBorder);
            if (readOnlyFocusFirst) {
                le.readOnly().focus().setBorderColor(rfBorder).setBorderWidth(2.5).setTextColor(rfText).setBackgroundColor(rfBg);
                le.focus().hover().setBorderColor(fhBorder).setBorderWidth(1.5).setTextColor(fhText).setBackgroundColor(fhBg);
            } else {
                le.focus().hover().setBorderColor(fhBorder).setBorderWidth(1.5).setTextColor(fhText).setBackgroundColor(fhBg);
                le.readOnly().focus().setBorderColor(rfBorder).setBorderWidth(2.5).setTextColor(rfText).setBackgroundColor(rfBg);
            }
            t.add(le);

            const StyleResolveResultV2 res =
                StyleResolverV2::resolve(makeInputResolve(passwordChain, t.snapshot()));
            QVERIFY(res.ok);

            // Border color/width and textColor match ReadOnly|Focus over Focus|Hover (ReadOnly > Hover).
            QCOMPARE(res.style.borderColor(rfh), rfBorder);
            QCOMPARE(res.style.borderWidth(rfh, 1.0), 2.5);
            QCOMPARE(res.style.textColor(rfh), rfText);
            // Background follows S02 interactive background precedence (Focus|Hover explicit interactive subset).
            QCOMPARE(res.style.backgroundFill(rfh), SurfaceFill::solid(fhBg));
            // Disabled preserves ReadOnly and Error while filtering Focus/Hover.
            QCOMPARE(res.style.borderColor(StateSet(StyleState::Disabled) | StyleState::Error | StyleState::Focus),
                     deBorder);
            QCOMPARE(res.style.borderColor(StateSet(StyleState::Disabled) | StyleState::ReadOnly | StyleState::Hover),
                     drBorder);
        }
    }

    // 5. Instance overrides, single-field clear recovery (unthemed + scoped), and StyleDiffV2 categories.
    {
        const QColor scopeBorder(QStringLiteral("#0d9488"));
        const QColor overrideBorder(QStringLiteral("#db2777"));
        const QColor overrideFocusBorder(QStringLiteral("#f59e0b"));

        // Unthemed instance override -> clear single field restores widget default while keeping other overrides.
        WidgetStyleData overrides;
        overrides.setProperty(StylePropertyNames::borderColor(), overrideBorder);
        overrides.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(), overrideFocusBorder);
        overrides.setProperty(StylePropertyNames::contentPadding(), 18);

        const StyleResolveResultV2 unthemedOverridden =
            StyleResolverV2::resolve(makeInputResolve(searchChain, {}, {}, overrides));
        QCOMPARE(unthemedOverridden.style.borderColor(), overrideBorder);
        QCOMPARE(unthemedOverridden.style.borderColor(StyleState::Focus), overrideFocusBorder);
        QCOMPARE(unthemedOverridden.style.contentPadding(), 18);

        overrides.clearProperty(StylePropertyNames::borderColor());
        const StyleResolveResultV2 unthemedPartialClear =
            StyleResolverV2::resolve(makeInputResolve(searchChain, {}, {}, overrides));
        QCOMPARE(unthemedPartialClear.style.borderColor(), QColor(QStringLiteral("#c8cdd5")));
        QCOMPARE(unthemedPartialClear.style.borderColor(StyleState::Focus), overrideFocusBorder);
        QCOMPARE(unthemedPartialClear.style.contentPadding(), 18);

        // Inherit scope patch recovery + StyleDiffV2 category classification.
        Theme scopePatch = Theme::create(QStringLiteral("__scope__"))
            .add(LineEditStyle().setBorderColor(scopeBorder).setContentPadding(16));
        ScopeLayerV2 inheritScope;
        inheritScope.mode = ScopeMode::Inherit;
        inheritScope.patch = scopePatch.snapshot();

        const StyleResolveResultV2 scoped =
            StyleResolverV2::resolve(makeInputResolve(searchChain, {}, {inheritScope}, overrides));
        QCOMPARE(scoped.style.borderColor(), scopeBorder);
        QCOMPARE(scoped.style.contentPadding(), 18);

        overrides.clearProperty(StylePropertyNames::contentPadding());
        const StyleResolveResultV2 restoredPadding =
            StyleResolverV2::resolve(makeInputResolve(searchChain, {}, {inheritScope}, overrides));
        QCOMPARE(restoredPadding.style.contentPadding(), 16);

        const StyleDiffV2 paddingDiff = StyleDiffV2::compute(scoped.style, restoredPadding.style);
        QVERIFY(paddingDiff.categories.testFlag(StyleChangeCategory::Geometry));
    }

    // 6. D-064 & D-066 pure-data regression: fractional border widths (0, 0.4, 1.5, 2.5) stay unrounded,
    //    and explicit host-managed iconHint=false overrides unrelated HoverIconButtonStyle iconHint=true.
    {
        Theme fracTheme = Theme::create(QStringLiteral("FractionalBorder"));
        LineEditStyle fracInput;
        fracInput.setBorderWidth(1.5);
        fracInput.hover().setBorderWidth(0.4);
        fracInput.focus().setBorderWidth(2.5);
        fracInput.disabled().setBorderWidth(0.0);
        fracTheme.add(fracInput);

        const StyleResolveResultV2 fracRes =
            StyleResolverV2::resolve(makeInputResolve(searchChain, fracTheme.snapshot()));
        QVERIFY(fracRes.ok);
        QCOMPARE(fracRes.style.borderWidth({}, 1.0), 1.5);
        QCOMPARE(fracRes.style.borderWidth(StyleState::Hover, 1.0), 0.4);
        QCOMPARE(fracRes.style.borderWidth(StyleState::Focus, 1.0), 2.5);
        QCOMPARE(fracRes.style.borderWidth(StyleState::Disabled, 1.0), 0.0);

        Theme childConflict = Theme::create(QStringLiteral("ChildConflict"))
            .add(IconLineEditStyle().setLeadingIconHint(false).setTrailingIconHint(false))
            .add(HoverIconButtonStyle().setIconHint(true));

        WidgetStyleData hostManaged;
        hostManaged.setProperty(StylePropertyNames::iconHint(), false);

        StyleResolveInputV2 childIn;
        childIn.typeChain = QStringList{HoverIconButtonStyle::staticWidgetType(),
                                        HoverButtonStyle::staticWidgetType(),
                                        ButtonStyle::staticWidgetType()};
        childIn.globalTheme = childConflict.snapshot();
        childIn.instanceOverrides = hostManaged;

        const StyleResolveResultV2 childRes = StyleResolverV2::resolve(childIn);
        QVERIFY(childRes.ok);
        QCOMPARE(childRes.style.iconHint(true), false);
    }
}

void TstThemeResolver::v2Stage7MultilineAndSpinBoxChainSemanticsStatesAndOverrides() {
    auto makeInputResolve = [](const QStringList& chain,
                               const ThemeSnapshotPtr& globalTheme,
                               const QVector<ScopeLayerV2>& scopes = {},
                               const WidgetStyleData& overrides = {},
                               const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = chain;
        in.role = role;
        in.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        in.semanticBindings = StyleResolverV2::standardInputBindings(chain.first());
        in.derivableProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::textColor()
        };
        in.stateProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::borderWidth(),
            StylePropertyNames::textColor()
        };
        in.autoDerivation = AutoDerivationConfig::forInput();
        in.globalTheme = globalTheme;
        in.scopes = scopes;
        in.instanceOverrides = overrides;

        in.defaults.setProperty(StylePropertyNames::backgroundColor(),
                                QVariant::fromValue(SurfaceFill::solid(QColor(Qt::white))));
        in.defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                     QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f5f7fa")))));
        in.defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#c8cdd5")));
        in.defaults.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(),
                                     QColor(QStringLiteral("#8da3c0")));
        in.defaults.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(),
                                     QColor(QStringLiteral("#3478f6")));
        in.defaults.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(),
                                     QColor(QStringLiteral("#e5484d")));
        in.defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(),
                                     QColor(QStringLiteral("#d5dae0")));
        in.defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#20242a")));
        in.defaults.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                     QColor(QStringLiteral("#9298a2")));
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        in.defaults.setProperty(StylePropertyNames::contentPadding(), 10);
        in.defaults.setProperty(StylePropertyNames::animationDuration(), 300);
        in.defaults.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(QEasingCurve::OutCubic));
        in.defaults.setProperty(StylePropertyNames::iconHint(), false);
        in.defaults.setProperty(StylePropertyNames::stepButtonColor(), QColor(QStringLiteral("#202124")));
        in.defaults.setProperty(StylePropertyNames::stepButtonDisabledColor(), QColor(QStringLiteral("#9298a2")));
        in.defaults.setProperty(StylePropertyNames::stepButtonHoverBackground(), QColor(QStringLiteral("#e9f1ff")));
        in.defaults.setProperty(StylePropertyNames::stepButtonDisabledBackground(), QColor(0, 0, 0, 0));
        return in;
    };

    const QStringList plainChain{PlainTextEditStyle::staticWidgetType(), QStringLiteral("MultilineInput"),
                                 InputStyle::staticWidgetType()};
    const QStringList textEditChain{TextEditStyle::staticWidgetType(), QStringLiteral("MultilineInput"),
                                    InputStyle::staticWidgetType()};
    const QStringList textBrowserChain{TextBrowserStyle::staticWidgetType(), QStringLiteral("MultilineInput"),
                                       InputStyle::staticWidgetType()};
    const QStringList spinChain{SpinBoxStyle::staticWidgetType(), InputStyle::staticWidgetType()};
    const QStringList doubleSpinChain{DoubleSpinBoxStyle::staticWidgetType(), InputStyle::staticWidgetType()};

    // 1. Five newly exposed concrete styles expose canonical widget types, role targets, and Inherit clearing.
    {
        QCOMPARE(PlainTextEditStyle::staticWidgetType(), QStringLiteral("PlainTextEdit"));
        QCOMPARE(TextEditStyle::staticWidgetType(), QStringLiteral("TextEdit"));
        QCOMPARE(TextBrowserStyle::staticWidgetType(), QStringLiteral("TextBrowser"));
        QCOMPARE(SpinBoxStyle::staticWidgetType(), QStringLiteral("SpinBox"));
        QCOMPARE(DoubleSpinBoxStyle::staticWidgetType(), QStringLiteral("DoubleSpinBox"));

        SpinBoxStyle spinRole(QStringLiteral("compact"));
        spinRole.setCornerRadius(10)
            .setIconHint(true)
            .setStepButtonColor(QColor(QStringLiteral("#1d4ed8")))
            .setStepButtonHoverBackground(QColor(Qt::transparent))
            .setStepButtonColor(Inherit);
        QCOMPARE(spinRole.role(), QStringLiteral("compact"));
        QVERIFY(!spinRole.styleData().hasProperty(StylePropertyNames::stepButtonColor()));
        QVERIFY(spinRole.styleData().hasProperty(StylePropertyNames::stepButtonHoverBackground()));
        QCOMPARE(spinRole.styleData().property(StylePropertyNames::iconHint()).toBool(), true);
    }

    // 2. Multiline type chains distinguish PlainTextEdit / TextEdit / TextBrowser, honor role-first & order-independence.
    {
        const QColor plainBg(QStringLiteral("#f8fafc"));
        const QColor richBg(QStringLiteral("#fefce8"));
        const QColor browserBg(QStringLiteral("#f0fdf4"));
        const QColor roleBorder(QStringLiteral("#9333ea"));

        Theme orderA = Theme::create(QStringLiteral("MultilineOrderA"))
            .setBackgroundColor(QColor(QStringLiteral("#ffffff")))
            .setBorderColor(QColor(QStringLiteral("#64748b")))
            .setAccentColor(QColor(QStringLiteral("#0284c7")))
            .setErrorColor(QColor(QStringLiteral("#dc2626")))
            .setTextColor(QColor(QStringLiteral("#0f172a")))
            .add(InputStyle(QStringLiteral("code")).setBorderColor(roleBorder).setCornerRadius(12))
            .add(PlainTextEditStyle().setBackgroundColor(plainBg).setCornerRadius(4))
            .add(TextEditStyle().setBackgroundColor(richBg).setCornerRadius(8))
            .add(TextBrowserStyle().setBackgroundColor(browserBg).setCornerRadius(10));

        Theme orderB = Theme::create(QStringLiteral("MultilineOrderB"))
            .setBackgroundColor(QColor(QStringLiteral("#ffffff")))
            .setBorderColor(QColor(QStringLiteral("#64748b")))
            .setAccentColor(QColor(QStringLiteral("#0284c7")))
            .setErrorColor(QColor(QStringLiteral("#dc2626")))
            .setTextColor(QColor(QStringLiteral("#0f172a")))
            .add(TextBrowserStyle().setBackgroundColor(browserBg).setCornerRadius(10))
            .add(TextEditStyle().setBackgroundColor(richBg).setCornerRadius(8))
            .add(PlainTextEditStyle().setBackgroundColor(plainBg).setCornerRadius(4))
            .add(InputStyle(QStringLiteral("code")).setBorderColor(roleBorder).setCornerRadius(12));

        const StyleResolveResultV2 plainResA = StyleResolverV2::resolve(
            makeInputResolve(plainChain, orderA.snapshot(), {}, {}, QStringLiteral("code")));
        const StyleResolveResultV2 plainResB = StyleResolverV2::resolve(
            makeInputResolve(plainChain, orderB.snapshot(), {}, {}, QStringLiteral("code")));
        QCOMPARE(plainResA.style.backgroundFill(), SurfaceFill::solid(plainBg));
        QCOMPARE(plainResA.style.borderColor(), roleBorder);
        QCOMPARE(plainResA.style.cornerRadius(), 12);
        QCOMPARE(plainResB.style.cornerRadius(), 12);
        QCOMPARE(plainResB.style.borderColor(), roleBorder);

        const StyleResolveResultV2 editRes = StyleResolverV2::resolve(makeInputResolve(textEditChain, orderA.snapshot()));
        const StyleResolveResultV2 browserRes = StyleResolverV2::resolve(makeInputResolve(textBrowserChain, orderA.snapshot()));
        QCOMPARE(editRes.style.backgroundFill(), SurfaceFill::solid(richBg));
        QCOMPARE(editRes.style.cornerRadius(), 8);
        QCOMPARE(browserRes.style.backgroundFill(), SurfaceFill::solid(browserBg));
        QCOMPARE(browserRes.style.cornerRadius(), 10);
        // Semantic defaults: Focus -> accentColor, Error -> errorColor.
        QCOMPARE(browserRes.style.borderColor(StyleState::Focus), QColor(QStringLiteral("#0284c7")));
        QCOMPARE(browserRes.style.borderColor(StyleState::Error), QColor(QStringLiteral("#dc2626")));

        Theme multiline = Theme::create(QStringLiteral("multiline"));
        multiline.add(InputStyle().setCornerRadius(9));
        multiline.add(PlainTextEditStyle().setCornerRadius(15))
            .add(TextEditStyle().setCornerRadius(15))
            .add(TextBrowserStyle().setCornerRadius(15));
        const auto projected = multiline.snapshot();
        QVERIFY(projected && projected->isValid());

        QCOMPARE(StyleResolverV2::resolve(makeInputResolve(plainChain, projected)).style.cornerRadius(), 15);
        QCOMPARE(StyleResolverV2::resolve(makeInputResolve(textEditChain, projected)).style.cornerRadius(), 15);
        QCOMPARE(StyleResolverV2::resolve(makeInputResolve(textBrowserChain, projected)).style.cornerRadius(), 15);
        QCOMPARE(StyleResolverV2::resolve(makeInputResolve(spinChain, projected)).style.cornerRadius(), 9);
    }

    // 3. SpinBox / DoubleSpinBox type isolation, step button colors, strict color validation,
    //    and host-managed vs child user-override layering.
    {
        const QColor spinStepColor(QStringLiteral("#0f766e"));
        const QColor spinStepHover(QStringLiteral("#14b8a6"));
        const QColor spinStepHoverBg(QStringLiteral("#ccfbf1"));
        const QColor doubleStepColor(QStringLiteral("#be123c"));

        Theme spinTheme = Theme::create(QStringLiteral("SpinTheme"))
            .setCornerRadius(7)
            .setBorderWidth(1.5)
            .add(InputStyle().setContentPadding(12))
            .add(SpinBoxStyle()
                     .setIconHint(true)
                     .setStepButtonColor(spinStepColor)
                     .setStepButtonHoverColor(spinStepHover)
                     .setStepButtonHoverBackground(spinStepHoverBg))
            .add(DoubleSpinBoxStyle()
                     .setIconHint(false)
                     .setStepButtonColor(doubleStepColor)
                     .setStepButtonHoverBackground(QColor(Qt::transparent)));

        const StyleResolveResultV2 spinRes = StyleResolverV2::resolve(makeInputResolve(spinChain, spinTheme.snapshot()));
        const StyleResolveResultV2 doubleRes = StyleResolverV2::resolve(makeInputResolve(doubleSpinChain, spinTheme.snapshot()));
        QVERIFY(spinRes.ok && doubleRes.ok);

        QCOMPARE(spinRes.style.contentPadding(), 12);
        QCOMPARE(spinRes.style.borderWidth({}, 1.0), 1.5);
        QCOMPARE(spinRes.style.property(StylePropertyNames::iconHint()).toBool(), true);
        QCOMPARE(spinRes.style.property(StylePropertyNames::stepButtonColor()).value<QColor>(), spinStepColor);
        QCOMPARE(spinRes.style.property(StylePropertyNames::stepButtonHoverColor()).value<QColor>(), spinStepHover);
        QCOMPARE(spinRes.style.property(StylePropertyNames::stepButtonHoverBackground()).value<QColor>(), spinStepHoverBg);

        QCOMPARE(doubleRes.style.property(StylePropertyNames::iconHint()).toBool(), false);
        QCOMPARE(doubleRes.style.property(StylePropertyNames::stepButtonColor()).value<QColor>(), doubleStepColor);
        QCOMPARE(doubleRes.style.property(StylePropertyNames::stepButtonHoverBackground()).value<QColor>().alpha(), 0);

        // Strict property validation rejects non-color stepButtonColor.
        Theme invalidSpin = Theme::create(QStringLiteral("BadStepColor"));
        WidgetStyleData badRule(StyleTargetKey::make(SpinBoxStyle::staticWidgetType()));
        badRule.setProperty(StylePropertyNames::stepButtonColor(), 12345);
        invalidSpin.addWidgetStyle(badRule);
        const QVector<StyleValidationError> errs = StyleResolverV2::validateSnapshot(*invalidSpin.snapshot());
        QVERIFY(!errs.isEmpty());

        // Host-managed properties beat external HoverIconButtonStyle, while direct child overrides beat host-managed.
        Theme conflictTheme = Theme::create(QStringLiteral("StepChildConflict"))
            .add(HoverIconButtonStyle().setIconHint(true).setTextColor(QColor(QStringLiteral("#ef4444"))));

        WidgetStyleData hostManaged;
        hostManaged.setProperty(StylePropertyNames::iconHint(), false);
        hostManaged.setProperty(StylePropertyNames::textColor(), spinStepColor);
        hostManaged.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));

        StyleResolveInputV2 childIn;
        childIn.typeChain = QStringList{HoverIconButtonStyle::staticWidgetType(),
                                        HoverButtonStyle::staticWidgetType(),
                                        ButtonStyle::staticWidgetType()};
        childIn.globalTheme = conflictTheme.snapshot();
        childIn.instanceOverrides = hostManaged;

        const StyleResolveResultV2 hostWins = StyleResolverV2::resolve(childIn);
        QCOMPARE(hostWins.style.iconHint(true), false);
        QCOMPARE(hostWins.style.textColor(), spinStepColor);
        QCOMPARE(hostWins.style.backgroundFill(), SurfaceFill::none());

        // User direct override on child button sits above host-managed properties.
        const QColor childUserColor(QStringLiteral("#f59e0b"));
        WidgetStyleData mergedWithChildUser = hostManaged.detachedCopy();
        mergedWithChildUser.setProperty(StylePropertyNames::textColor(), childUserColor);
        childIn.instanceOverrides = mergedWithChildUser;
        const StyleResolveResultV2 childUserWins = StyleResolverV2::resolve(childIn);
        QCOMPARE(childUserWins.style.textColor(), childUserColor);
        QCOMPARE(childUserWins.style.iconHint(true), false);
    }

    // 4. Combined states (ReadOnly|Error|Focus, Disabled|ReadOnly, Disabled|Error), fractional border widths,
    //    and blank-theme / instance-override clear recovery.
    {
        const StateSet ref = StateSet(StyleState::ReadOnly) | StyleState::Error | StyleState::Focus;
        const StateSet dr = StateSet(StyleState::Disabled) | StyleState::ReadOnly;
        const StateSet de = StateSet(StyleState::Disabled) | StyleState::Error;
        const QColor refBorder(QStringLiteral("#be185d"));
        const QColor drBorder(QStringLiteral("#94a3b8"));
        const QColor deBorder(QStringLiteral("#fca5a5"));

        Theme comboTheme = Theme::create(QStringLiteral("MultilineCombos"));
        TextBrowserStyle browser;
        browser.setBorderWidth(0.4);
        browser.readOnly().focus().error().setBorderColor(refBorder).setBorderWidth(2.5);
        browser.disabled().readOnly().setBorderColor(drBorder).setBorderWidth(0.0);
        browser.disabled().error().setBorderColor(deBorder);
        comboTheme.add(browser);

        const StyleResolveResultV2 res = StyleResolverV2::resolve(makeInputResolve(textBrowserChain, comboTheme.snapshot()));
        QVERIFY(res.ok);
        QCOMPARE(res.style.borderWidth({}, 1.0), 0.4);
        QCOMPARE(res.style.borderColor(ref), refBorder);
        QCOMPARE(res.style.borderWidth(ref, 1.0), 2.5);
        QCOMPARE(res.style.borderColor(dr | StyleState::Hover), drBorder);
        QCOMPARE(res.style.borderWidth(dr | StyleState::Focus, 1.0), 0.0);
        QCOMPARE(res.style.borderColor(de | StyleState::Focus), deBorder);

        // Blank theme restores widget defaults; clearing a single override preserves remaining overrides.
        const Theme blankTheme = Theme::create(QStringLiteral("Blank"));
        WidgetStyleData overrides;
        overrides.setProperty(StylePropertyNames::borderWidth(), 2.5);
        overrides.setProperty(StylePropertyNames::cornerRadius(), 14);
        const StyleResolveResultV2 withOverrides =
            StyleResolverV2::resolve(makeInputResolve(spinChain, blankTheme.snapshot(), {}, overrides));
        QCOMPARE(withOverrides.style.borderWidth({}, 1.0), 2.5);
        QCOMPARE(withOverrides.style.cornerRadius(), 14);

        overrides.clearProperty(StylePropertyNames::borderWidth());
        const StyleResolveResultV2 afterClear =
            StyleResolverV2::resolve(makeInputResolve(spinChain, blankTheme.snapshot(), {}, overrides));
        QCOMPARE(afterClear.style.borderWidth({}, 1.0), 1.0);
        QCOMPARE(afterClear.style.cornerRadius(), 14);
    }
}

void TstThemeResolver::v2Stage7CompositeInputsStylesChainsDividersAndManagedOverrides() {
    const StateSet allInputStates = StateSet(StyleState::Hover) | StyleState::Focus
        | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;

    auto makeCompositeDefaults = [] {
        WidgetStyleData d;
        d.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        d.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                           QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        d.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(),
                           QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#fff8f8")))));
        d.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                           QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f3f5f7")))));
        d.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#c8cdd5")));
        d.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(), QColor(QStringLiteral("#8da3c0")));
        d.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(), QColor(QStringLiteral("#3478f6")));
        d.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(), QColor(QStringLiteral("#e5484d")));
        d.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(), QColor(QStringLiteral("#d5dae0")));
        d.setProperty(StylePropertyNames::borderWidth(), 1.0);
        d.setProperty(StylePropertyNames::cornerRadius(), 6);
        d.setProperty(StylePropertyNames::animationDuration(), 300);
        d.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(QEasingCurve::OutCubic));
        return d;
    };

    auto makeResolve = [&](const QStringList& typeChain,
                           const ThemeSnapshotPtr& globalSnap,
                           const QString& role = {},
                           const WidgetStyleData& overrides = {},
                           bool isComposite = true) {
        StyleResolveInputV2 in;
        in.typeChain = typeChain;
        in.role = role;
        in.defaults = makeCompositeDefaults();
        in.semanticBindings = StyleResolverV2::standardInputBindings(typeChain.first());
        in.derivableProperties = isComposite
            ? QStringList{StylePropertyNames::backgroundColor(),
                          StylePropertyNames::borderColor(),
                          StylePropertyNames::dividerColor()}
            : QStringList{StylePropertyNames::backgroundColor(),
                          StylePropertyNames::borderColor(),
                          StylePropertyNames::textColor()};
        in.stateProperties = isComposite
            ? QStringList{StylePropertyNames::backgroundColor(),
                          StylePropertyNames::borderColor(),
                          StylePropertyNames::borderWidth(),
                          StylePropertyNames::dividerColor()}
            : QStringList{StylePropertyNames::backgroundColor(),
                          StylePropertyNames::borderColor(),
                          StylePropertyNames::borderWidth(),
                          StylePropertyNames::textColor()};
        in.supportedStates = allInputStates;
        in.globalTheme = globalSnap;
        in.instanceOverrides = overrides;
        in.autoDerivation = AutoDerivationConfig::forInput();
        return in;
    };

    const QStringList baseChain{QStringLiteral("CompositeInput")};
    const QStringList lineChain{QStringLiteral("CompositeLineEdit"), QStringLiteral("CompositeInput")};
    const QStringList plainChain{QStringLiteral("CompositePlainTextEdit"), QStringLiteral("CompositeInput")};
    const QStringList spinChain{QStringLiteral("CompositeSpinBox"), QStringLiteral("CompositeInput")};
    const QStringList doubleSpinChain{QStringLiteral("CompositeDoubleSpinBox"), QStringLiteral("CompositeInput")};
    const QStringList innerIconLineChain{QStringLiteral("IconLineEdit"), QStringLiteral("LineEdit"), QStringLiteral("Input")};
    const QStringList innerSpinChain{QStringLiteral("SpinBox"), QStringLiteral("Input")};

    // 1. All five public composite style types, role priority over concrete type, dividerColor + ColorOnly validation.
    {
        QCOMPARE(CompositeInputStyle::staticWidgetType(), QStringLiteral("CompositeInput"));
        QCOMPARE(CompositeLineEditStyle::staticWidgetType(), QStringLiteral("CompositeLineEdit"));
        QCOMPARE(CompositePlainTextEditStyle::staticWidgetType(), QStringLiteral("CompositePlainTextEdit"));
        QCOMPARE(CompositeSpinBoxStyle::staticWidgetType(), QStringLiteral("CompositeSpinBox"));
        QCOMPARE(CompositeDoubleSpinBoxStyle::staticWidgetType(), QStringLiteral("CompositeDoubleSpinBox"));

        Theme theme = Theme::create(QStringLiteral("CompositeMatrix"));
        theme.setBackgroundColor(QColor(QStringLiteral("#fafafa")));
        theme.setBorderColor(QColor(QStringLiteral("#cbd5e1")));
        theme.setAccentColor(QColor(QStringLiteral("#0284c7")));
        theme.setErrorColor(QColor(QStringLiteral("#dc2626")));
        theme.setCornerRadius(10);
        theme.setBorderWidth(1.5);
        theme.add(GlassStyle().setEnabled(true).setBlurRadius(12.0));
        theme.add(SheenStyle());

        const QColor baseDivider(QStringLiteral("#94a3b8"));
        const QColor focusDivider(QStringLiteral("#0ea5e9"));
        const QColor lineBg(QStringLiteral("#f0f9ff"));
        const QColor dangerBg(QStringLiteral("#fef2f2"));
        const QColor plainBorder(QStringLiteral("#7c3aed"));
        const QColor spinBorder(QStringLiteral("#059669"));
        const QColor doubleSpinDivider(QStringLiteral("#d97706"));

        CompositeInputStyle baseStyle;
        baseStyle.setDividerColor(baseDivider);
        baseStyle.focus().setDividerColor(focusDivider);
        baseStyle.readOnly().focus().setBorderColor(QColor(QStringLiteral("#475569"))).setBorderWidth(2.5);
        baseStyle.disabled().error().setBorderColor(QColor(QStringLiteral("#fca5a5"))).setBorderWidth(0.0);
        theme.add(baseStyle);

        theme.add(CompositeInputStyle(QStringLiteral("danger")).setBackgroundColor(dangerBg).setCornerRadius(4));
        theme.add(CompositeLineEditStyle().setBackgroundColor(lineBg).setBorderWidth(0.4));
        theme.add(CompositePlainTextEditStyle().setBorderColor(plainBorder));
        theme.add(CompositeSpinBoxStyle().setBorderColor(spinBorder));
        theme.add(CompositeDoubleSpinBoxStyle().setDividerColor(doubleSpinDivider));

        // Inner editor rules are independent from outer composite frame rules.
        theme.add(InputStyle().setTextColor(QColor(QStringLiteral("#111827"))));
        IconLineEditStyle iconLineStyle;
        iconLineStyle.focus().error().setBackgroundColor(QColor(QStringLiteral("#ff00ff")));
        theme.add(iconLineStyle);
        theme.add(SpinBoxStyle().setStepButtonColor(QColor(QStringLiteral("#0f766e"))));

        const ThemeSnapshotPtr snap = theme.snapshot();
        QVERIFY(StyleResolverV2::validateSnapshot(*snap).isEmpty());

        // Direct CompositeInputBase hits CompositeInputStyle + global semantics.
        const StyleResolveResultV2 baseRes = StyleResolverV2::resolve(makeResolve(baseChain, snap));
        QVERIFY(baseRes.ok);
        QCOMPARE(baseRes.style.backgroundFill().solidColor(), QColor(QStringLiteral("#fafafa")));
        QCOMPARE(baseRes.style.borderColor(), QColor(QStringLiteral("#cbd5e1")));
        QCOMPARE(baseRes.style.borderColor(StateSet(StyleState::Focus)), QColor(QStringLiteral("#0284c7")));
        QCOMPARE(baseRes.style.borderColor(StateSet(StyleState::Error)), QColor(QStringLiteral("#dc2626")));
        QCOMPARE(baseRes.style.dividerColor(), baseDivider);
        QCOMPARE(baseRes.style.dividerColor(StateSet(StyleState::Focus)), focusDivider);
        QCOMPARE(baseRes.style.borderWidth({}, 1.0), 1.5);
        QCOMPARE(baseRes.style.borderWidth(StateSet(StyleState::ReadOnly) | StyleState::Focus, 1.0), 2.5);
        QCOMPARE(baseRes.style.borderWidth(StateSet(StyleState::Disabled) | StyleState::Error, 1.0), 0.0);
        QCOMPARE(baseRes.style.cornerRadius(), 10);
        QVERIFY(baseRes.style.glass.enabled);
        QVERIFY(baseRes.style.findResolvedEffect(SheenStyle::staticEffectId()) != nullptr);

        // Concrete derived types inherit from CompositeInputStyle and override their own fields.
        const StyleResolveResultV2 lineRes = StyleResolverV2::resolve(makeResolve(lineChain, snap));
        QCOMPARE(lineRes.style.backgroundFill().solidColor(), lineBg);
        QCOMPARE(lineRes.style.borderWidth({}, 1.0), 0.4);
        QCOMPARE(lineRes.style.dividerColor(), baseDivider);

        // Role rule on CompositeInput beats unroled CompositeLineEdit within the same layer.
        const StyleResolveResultV2 dangerLineRes =
            StyleResolverV2::resolve(makeResolve(lineChain, snap, QStringLiteral("danger")));
        QCOMPARE(dangerLineRes.style.backgroundFill().solidColor(), dangerBg);
        QCOMPARE(dangerLineRes.style.cornerRadius(), 4);
        QCOMPARE(dangerLineRes.style.borderWidth({}, 1.0), 0.4);

        const StyleResolveResultV2 plainRes = StyleResolverV2::resolve(makeResolve(plainChain, snap));
        QCOMPARE(plainRes.style.borderColor(), plainBorder);
        QCOMPARE(plainRes.style.dividerColor(), baseDivider);

        const StyleResolveResultV2 spinRes = StyleResolverV2::resolve(makeResolve(spinChain, snap));
        QCOMPARE(spinRes.style.borderColor(), spinBorder);

        const StyleResolveResultV2 doubleSpinRes = StyleResolverV2::resolve(makeResolve(doubleSpinChain, snap));
        QCOMPARE(doubleSpinRes.style.dividerColor(), doubleSpinDivider);

        // 2. Host-managed transparent background + suppressed duplicate effects block lower-layer combined
        //    backgrounds (Focus|Error, ReadOnly|Focus) & effects while preserving user explicit overrides.
        WidgetStyleData hostManaged;
        hostManaged.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::none()));
        hostManaged.disableEffect(GlassStyle::staticEffectId());
        hostManaged.disableEffect(ShadowStyle::staticEffectId());
        hostManaged.disableEffect(SheenStyle::staticEffectId());
        hostManaged.disableEffect(SpotlightStyle::staticEffectId());

        const StyleResolveResultV2 managedEditorRes =
            StyleResolverV2::resolve(makeResolve(innerIconLineChain, snap, {}, hostManaged, false));
        QVERIFY(managedEditorRes.ok);
        QCOMPARE(managedEditorRes.style.backgroundFill().type(), SurfaceFill::Type::None);
        QCOMPARE(managedEditorRes.style.backgroundFill(StateSet(StyleState::Focus) | StyleState::Error).type(),
                 SurfaceFill::Type::None);
        QCOMPARE(managedEditorRes.style.backgroundFill(StateSet(StyleState::ReadOnly) | StyleState::Focus).type(),
                 SurfaceFill::Type::None);
        QCOMPARE(managedEditorRes.style.textColor(), QColor(QStringLiteral("#111827")));
        QVERIFY(!managedEditorRes.style.glass.enabled);
        QVERIFY(managedEditorRes.style.findResolvedEffect(SheenStyle::staticEffectId()) == nullptr);

        // User explicit override on inner editor beats host-managed transparent fill; clearing restores None.
        WidgetStyleData userOverManaged = hostManaged.detachedCopy();
        const QColor userFocusBg(QStringLiteral("#ecfeff"));
        userOverManaged.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                         QVariant::fromValue(SurfaceFill::solid(userFocusBg)));
        const StyleResolveResultV2 userWinsRes =
            StyleResolverV2::resolve(makeResolve(innerIconLineChain, snap, {}, userOverManaged, false));
        QCOMPARE(userWinsRes.style.backgroundFill(StateSet(StyleState::Focus)).solidColor(), userFocusBg);
        QCOMPARE(userWinsRes.style.backgroundFill().type(), SurfaceFill::Type::None);

        // Nested host (CompositeSpinBox -> SpinBox): SpinBox keeps its own stepButtonColor from SpinBoxStyle.
        const StyleResolveResultV2 innerSpinRes =
            StyleResolverV2::resolve(makeResolve(innerSpinChain, snap, {}, hostManaged, false));
        QCOMPARE(innerSpinRes.style.backgroundFill().type(), SurfaceFill::Type::None);
        QCOMPARE(innerSpinRes.style.property(StylePropertyNames::stepButtonColor()).value<QColor>(),
                 QColor(QStringLiteral("#0f766e")));
        QVERIFY(!innerSpinRes.style.glass.enabled);
    }

    // 3. dividerColor StyleDiffV2 category, explicit transparent, Inherit restore, and invalid-type rejection.
    {
        Theme t1 = Theme::create(QStringLiteral("Div1"));
        t1.add(CompositeInputStyle().setDividerColor(QColor(QStringLiteral("#64748b"))));

        Theme t2 = Theme::create(QStringLiteral("Div2"));
        t2.add(CompositeInputStyle().setDividerColor(QColor(Qt::transparent)));

        Theme t3 = Theme::create(QStringLiteral("Div3"));
        CompositeInputStyle cleared;
        cleared.setDividerColor(QColor(QStringLiteral("#64748b"))).setDividerColor(Inherit);
        t3.add(cleared);

        const StyleResolveResultV2 r1 = StyleResolverV2::resolve(makeResolve(baseChain, t1.snapshot()));
        const StyleResolveResultV2 r2 = StyleResolverV2::resolve(makeResolve(baseChain, t2.snapshot()));
        const StyleResolveResultV2 r3 = StyleResolverV2::resolve(makeResolve(baseChain, t3.snapshot()));

        QCOMPARE(r1.style.dividerColor(), QColor(QStringLiteral("#64748b")));
        QVERIFY(r2.style.dividerColor().isValid());
        QCOMPARE(r2.style.dividerColor().alpha(), 0);
        QVERIFY(!r3.style.dividerColor().isValid());

        const StyleDiffV2 diff = StyleDiffV2::compute(r1.style, r2.style);
        QVERIFY(!diff.isEmpty());
        QVERIFY(diff.categories.testFlag(StyleChangeCategory::Color));

        // Invalid non-color value for dividerColor must be rejected by ColorOnly validation.
        Theme badTheme = Theme::create(QStringLiteral("BadDivider"));
        WidgetStyleData badRule(StyleTargetKey::make(QStringLiteral("CompositeInput")));
        badRule.setProperty(StylePropertyNames::dividerColor(), 123);
        badTheme.addWidgetStyle(badRule);
        QVERIFY(!StyleResolverV2::validateSnapshot(*badTheme.snapshot()).isEmpty());
    }
}

void TstThemeResolver::v2Stage7SelectionsStylesHierarchyStatesFallbacksAndIsolation() {
    static_assert(std::is_same_v<decltype(SelectionStyle().setCheckedIconColor(Qt::blue)), SelectionStyle&&>);
    static_assert(std::is_same_v<decltype(CheckBoxStyle().setCheckedIconColor(Qt::blue).setPartiallyCheckedIconColor(Qt::green)),
                                 CheckBoxStyle&&>);
    static_assert(std::is_same_v<decltype(CheckBoxStyle().setPartiallyCheckedIconColor(Qt::green).setCheckedIconColor(Qt::blue)),
                                 CheckBoxStyle&&>);
    static_assert(std::is_same_v<decltype(RadioButtonStyle().setCheckedIconColor(Qt::blue).setAnimationDuration(120)),
                                 RadioButtonStyle&&>);

    const StateSet selectionSupported = StateSet(StyleState::Hover) | StyleState::Pressed
        | StyleState::Checked | StyleState::Focus | StyleState::Disabled;
    const QStringList checkChain{QStringLiteral("CheckBox"), QStringLiteral("Selection")};
    const QStringList radioChain{QStringLiteral("RadioButton"), QStringLiteral("Selection")};

    auto makeSelectionInput = [&](const QStringList& chain,
                                  bool supportsPartial,
                                  const ThemeSnapshotPtr& globalTheme,
                                  const QString& role = {},
                                  const QVector<ScopeLayerV2>& scopes = {},
                                  const WidgetStyleData& instanceOverrides = {}) {
        StyleResolveInputV2 input;
        input.typeChain = chain;
        input.role = role;
        input.defaults.setProperty(StylePropertyNames::animationDuration(), 300);
        input.defaults.setProperty(StylePropertyNames::iconHint(), false);
        input.semanticBindings = StyleResolverV2::standardSelectionBindings(chain.first());
        input.propertyFallbacks = supportsPartial
            ? StyleResolverV2::standardSelectionPropertyFallbacks(chain.first())
            : QMap<QString, QString>{};
        input.derivableProperties = QStringList{};
        input.stateProperties = QStringList{
            StylePropertyNames::checkedIconColor(),
            StylePropertyNames::uncheckedIconColor(),
            StylePropertyNames::textColor()
        };
        if (supportsPartial)
            input.stateProperties.append(StylePropertyNames::partiallyCheckedIconColor());
        input.supportedStates = selectionSupported;
        input.globalTheme = globalTheme;
        input.scopes = scopes;
        input.instanceOverrides = instanceOverrides;
        return input;
    };

    // 1. Blank theme preserves unthemed defaults (invalid colors for dynamic palette/icon fallback, 300ms, iconHint=false).
    {
        Theme blank = Theme::create(QStringLiteral("Blank"));
        const StyleResolveResultV2 checkBlank =
            StyleResolverV2::resolve(makeSelectionInput(checkChain, true, blank.snapshot()));
        const StyleResolveResultV2 radioBlank =
            StyleResolverV2::resolve(makeSelectionInput(radioChain, false, blank.snapshot()));

        QVERIFY(!checkBlank.style.checkedIconColor(StateSet(StyleState::Checked)).isValid());
        QVERIFY(!checkBlank.style.uncheckedIconColor().isValid());
        QVERIFY(!checkBlank.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)).isValid());
        QVERIFY(!checkBlank.style.textColor().isValid());
        QCOMPARE(checkBlank.style.animationDuration(), 300);
        QCOMPARE(checkBlank.style.iconHint(), false);

        QVERIFY(!radioBlank.style.checkedIconColor(StateSet(StyleState::Checked)).isValid());
        QVERIFY(!radioBlank.style.uncheckedIconColor().isValid());
        QVERIFY(!radioBlank.style.hasProperty(StylePropertyNames::partiallyCheckedIconColor()));
        QVERIFY(!radioBlank.style.textColor().isValid());
        QCOMPARE(radioBlank.style.animationDuration(), 300);
        QCOMPARE(radioBlank.style.iconHint(), false);
    }

    // 2. Global semantic fallbacks: checkedIconColor -> accentColor, uncheckedIconColor -> borderColor,
    //    partiallyCheckedIconColor -> effective checkedIconColor, textColor -> global textColor, animationDuration -> global.
    {
        Theme semantic = Theme::create(QStringLiteral("Semantic"));
        semantic.setAccentColor(QColor(QStringLiteral("#0ea5e9")))
                .setBorderColor(QColor(QStringLiteral("#94a3b8")))
                .setTextColor(QColor(QStringLiteral("#172033")))
                .setAnimationDuration(180);
        const ThemeSnapshotPtr snap = semantic.snapshot();

        const StyleResolveResultV2 checkRes = StyleResolverV2::resolve(makeSelectionInput(checkChain, true, snap));
        const StyleResolveResultV2 radioRes = StyleResolverV2::resolve(makeSelectionInput(radioChain, false, snap));

        QCOMPARE(checkRes.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#0ea5e9")));
        QCOMPARE(checkRes.style.uncheckedIconColor(), QColor(QStringLiteral("#94a3b8")));
        QCOMPARE(checkRes.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)),
                 QColor(QStringLiteral("#0ea5e9")));
        QCOMPARE(checkRes.style.textColor(), QColor(QStringLiteral("#172033")));
        QCOMPARE(checkRes.style.animationDuration(), 180);
        // No button-background auto-derivation on Hover/Pressed.
        QCOMPARE(checkRes.style.checkedIconColor(StateSet(StyleState::Checked) | StyleState::Hover),
                 QColor(QStringLiteral("#0ea5e9")));
        QCOMPARE(checkRes.style.uncheckedIconColor(StateSet(StyleState::Pressed)),
                 QColor(QStringLiteral("#94a3b8")));
        // Base semantic colors must NOT be marked as explicit Disabled matches (avoid double-dimming).
        QVERIFY(!checkRes.style.matchedStatesForProperty(StylePropertyNames::checkedIconColor(),
                                                         StateSet(StyleState::Checked) | StyleState::Disabled)
                     .contains(StyleState::Disabled));
        QVERIFY(!checkRes.style.matchedStatesForProperty(StylePropertyNames::textColor(),
                                                         StateSet(StyleState::Disabled))
                     .contains(StyleState::Disabled));

        // RadioButton inherits accent/border/text/duration and is never polluted by partiallyCheckedIconColor.
        QCOMPARE(radioRes.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#0ea5e9")));
        QCOMPARE(radioRes.style.uncheckedIconColor(), QColor(QStringLiteral("#94a3b8")));
        QCOMPARE(radioRes.style.textColor(), QColor(QStringLiteral("#172033")));
        QCOMPARE(radioRes.style.animationDuration(), 180);
        QVERIFY(!radioRes.style.hasProperty(StylePropertyNames::partiallyCheckedIconColor()));
        QVERIFY(!radioRes.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)).isValid());
    }

    // 3. Type inheritance, same-layer role priority, field-level fallback, combined states, Inherit, and isolation.
    {
        SelectionStyle baseSelection;
        baseSelection.setCheckedIconColor(QColor(QStringLiteral("#10b981")))
                     .setUncheckedIconColor(QColor(QStringLiteral("#64748b")))
                     .setTextColor(QColor(QStringLiteral("#0f172a")))
                     .setIconHint(true);
        baseSelection.hover().setTextColor(QColor(QStringLiteral("#0284c7")));
        baseSelection.disabled().setCheckedIconColor(QColor(QStringLiteral("#a7f3d0")));

        SelectionStyle dangerSelection(QStringLiteral("danger"));
        dangerSelection.setUncheckedIconColor(QColor(QStringLiteral("#fca5a5")));
        dangerSelection.checked().hover().setCheckedIconColor(QColor(QStringLiteral("#b91c1c")));

        CheckBoxStyle baseCheck;
        baseCheck.setUncheckedIconColor(QColor(QStringLiteral("#475569")))
                 .setPartiallyCheckedIconColor(QColor(QStringLiteral("#f59e0b")));
        baseCheck.hover().checked().setPartiallyCheckedIconColor(QColor(QStringLiteral("#d97706")));
        baseCheck.checked().disabled().setPartiallyCheckedIconColor(QColor(QStringLiteral("#fde68a")));

        CheckBoxStyle dangerCheck(QStringLiteral("danger"));
        dangerCheck.setCheckedIconColor(QColor(QStringLiteral("#dc2626")));
        // Order independence check: hover().checked() == checked().hover().
        dangerCheck.hover().checked().setTextColor(QColor(QStringLiteral("#991b1b")));

        RadioButtonStyle baseRadio;
        baseRadio.setCheckedIconColor(QColor(QStringLiteral("#7c3aed")))
                 .setAnimationDuration(150);

        Theme theme = Theme::create(QStringLiteral("SelectionsRich"));
        theme.setAccentColor(QColor(QStringLiteral("#0ea5e9")));
        theme.add(baseSelection)
             .add(dangerSelection)
             .add(baseCheck)
             .add(dangerCheck)
             .add(baseRadio);
        const ThemeSnapshotPtr snap = theme.snapshot();

        // Unroled CheckBox: CheckBoxStyle overrides SelectionStyle per field; keeps SelectionStyle's checked/iconHint.
        const StyleResolveResultV2 checkPlain = StyleResolverV2::resolve(makeSelectionInput(checkChain, true, snap));
        QCOMPARE(checkPlain.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#10b981")));
        QCOMPARE(checkPlain.style.uncheckedIconColor(), QColor(QStringLiteral("#475569")));
        QCOMPARE(checkPlain.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)),
                 QColor(QStringLiteral("#f59e0b")));
        QCOMPARE(checkPlain.style.partiallyCheckedIconColor(StateSet(StyleState::Checked) | StyleState::Hover),
                 QColor(QStringLiteral("#d97706")));
        QCOMPARE(checkPlain.style.partiallyCheckedIconColor(StateSet(StyleState::Checked) | StyleState::Disabled),
                 QColor(QStringLiteral("#fde68a")));
        QVERIFY(checkPlain.style.matchedStatesForProperty(StylePropertyNames::partiallyCheckedIconColor(),
                                                          StateSet(StyleState::Checked) | StyleState::Disabled)
                    .contains(StyleState::Disabled));
        QVERIFY(checkPlain.style.matchedStatesForProperty(StylePropertyNames::checkedIconColor(),
                                                          StateSet(StyleState::Checked) | StyleState::Disabled)
                    .contains(StyleState::Disabled));
        QCOMPARE(checkPlain.style.iconHint(), true);

        // Role "danger" CheckBox:
        // - checkedIconColor from CheckBox.danger (#dc2626), and Checked|Hover from Selection.danger (#b91c1c)
        //   Wait: CheckBox.danger sits above Selection.danger, so its base #dc2626 wins on Checked|Hover unless
        //   CheckBox.danger omitted checkedIconColor; Selection.danger beats unroled CheckBox for uncheckedIconColor!
        const StyleResolveResultV2 checkDanger =
            StyleResolverV2::resolve(makeSelectionInput(checkChain, true, snap, QStringLiteral("danger")));
        QCOMPARE(checkDanger.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#dc2626")));
        QCOMPARE(checkDanger.style.uncheckedIconColor(), QColor(QStringLiteral("#fca5a5")));
        // Field-level fallback: CheckBox.danger did not set partiallyCheckedIconColor, so CheckBox's #f59e0b applies.
        QCOMPARE(checkDanger.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)),
                 QColor(QStringLiteral("#f59e0b")));
        QCOMPARE(checkDanger.style.textColor(StateSet(StyleState::Checked) | StyleState::Hover),
                 QColor(QStringLiteral("#991b1b")));
        QCOMPARE(checkDanger.style.textColor(StateSet(StyleState::Hover)), QColor(QStringLiteral("#0284c7")));

        // RadioButton gets RadioButtonStyle's checkedIconColor and duration, inherits SelectionStyle's unchecked/iconHint,
        // and is completely unaffected by CheckBoxStyle's partiallyCheckedIconColor or uncheckedIconColor.
        const StyleResolveResultV2 radioPlain = StyleResolverV2::resolve(makeSelectionInput(radioChain, false, snap));
        QCOMPARE(radioPlain.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#7c3aed")));
        QCOMPARE(radioPlain.style.uncheckedIconColor(), QColor(QStringLiteral("#64748b")));
        QCOMPARE(radioPlain.style.animationDuration(), 150);
        QCOMPARE(radioPlain.style.iconHint(), true);
        QVERIFY(!radioPlain.style.hasProperty(StylePropertyNames::partiallyCheckedIconColor()));
    }

    // 4. Effective checkedIconColor fallback for partiallyCheckedIconColor (including Inherit, Scope, Instance, and Disabled).
    {
        Theme baseTheme = Theme::create(QStringLiteral("FallbackBase"));
        baseTheme.setAccentColor(QColor(QStringLiteral("#0ea5e9")));
        SelectionStyle sel;
        sel.setCheckedIconColor(QColor(QStringLiteral("#10b981")));
        sel.disabled().setCheckedIconColor(QColor(QStringLiteral("#6ee7b7")));
        CheckBoxStyle clearedPartial;
        clearedPartial.setPartiallyCheckedIconColor(QColor(QStringLiteral("#f59e0b")))
                      .setPartiallyCheckedIconColor(Inherit);
        baseTheme.add(sel).add(clearedPartial);

        const StyleResolveResultV2 res1 =
            StyleResolverV2::resolve(makeSelectionInput(checkChain, true, baseTheme.snapshot()));
        // Clearing partiallyCheckedIconColor with Inherit restores fallback to effective checkedIconColor (#10b981, not accent #0ea5e9).
        QCOMPARE(res1.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)),
                 QColor(QStringLiteral("#10b981")));
        // Explicit Disabled match propagates through partiallyCheckedIconColor -> checkedIconColor fallback.
        QCOMPARE(res1.style.partiallyCheckedIconColor(StateSet(StyleState::Checked) | StyleState::Disabled),
                 QColor(QStringLiteral("#6ee7b7")));
        QVERIFY(res1.style.matchedStatesForProperty(StylePropertyNames::partiallyCheckedIconColor(),
                                                    StateSet(StyleState::Checked) | StyleState::Disabled)
                    .contains(StyleState::Disabled));

        // Scope override of checkedIconColor updates partiallyCheckedIconColor and produces a Color StyleDiffV2.
        Theme scopePatch = Theme::create(QStringLiteral("ScopePatch"));
        scopePatch.add(CheckBoxStyle().setCheckedIconColor(QColor(QStringLiteral("#e11d48"))));
        ScopeLayerV2 scope;
        scope.mode = ScopeMode::Inherit;
        scope.patch = scopePatch.snapshot();

        const StyleResolveResultV2 res2 =
            StyleResolverV2::resolve(makeSelectionInput(checkChain, true, baseTheme.snapshot(), {}, {scope}));
        QCOMPARE(res2.style.checkedIconColor(StateSet(StyleState::Checked)), QColor(QStringLiteral("#e11d48")));
        QCOMPARE(res2.style.partiallyCheckedIconColor(StateSet(StyleState::Checked)),
                 QColor(QStringLiteral("#e11d48")));

        const StyleDiffV2 diff = StyleDiffV2::compute(res1.style, res2.style);
        QVERIFY(!diff.isEmpty());
        QVERIFY(diff.categories.testFlag(StyleChangeCategory::Color));
        QVERIFY(diff.updatedBaseProperties.contains(StylePropertyNames::checkedIconColor()));
        QVERIFY(diff.updatedBaseProperties.contains(StylePropertyNames::partiallyCheckedIconColor()));
    }

    // 5. Validation rejects non-color / invalid QColor values on selection color properties.
    {
        Theme badTheme = Theme::create(QStringLiteral("BadSelection"));
        WidgetStyleData badRule(StyleTargetKey::make(QStringLiteral("CheckBox")));
        badRule.setProperty(StylePropertyNames::checkedIconColor(), 42);
        badRule.setProperty(StylePropertyNames::uncheckedIconColor(), QColor());
        badRule.setProperty(StylePropertyNames::partiallyCheckedIconColor(), QStringLiteral("not-a-color"));
        badTheme.addWidgetStyle(badRule);
        const QVector<StyleValidationError> errors = StyleResolverV2::validateSnapshot(*badTheme.snapshot());
        QCOMPARE(errors.size(), 3);
    }
}

void TstThemeResolver::v2Stage7ContainersShadowCardStylesHierarchyStatesAndEffects() {
    static_assert(std::is_same_v<decltype(std::declval<ShadowWidgetStyle&>().setDisabledOpacity(0.5)), ShadowWidgetStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CardBoxStyle&>().setCornerRadius(12)), CardBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CardBoxStyle&>().setContentPadding(18)), CardBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CardBoxStyle&>().disabled()), CardBoxStateProxy>);

    auto makeCardInput = [&](const ThemeSnapshotPtr& snap, const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = QStringList{QStringLiteral("CardBox"), QStringLiteral("ShadowWidget")};
        in.role = role;
        in.supportedStates = StateSet(StyleState::Disabled);
        in.handlesShadowBuiltIn = true;
        in.semanticBindings = StyleResolverV2::standardContainerBindings(QStringLiteral("CardBox"));
        in.derivableProperties = QStringList{StylePropertyNames::backgroundColor()};
        in.stateProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::borderWidth(),
        };
        in.defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        in.defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#e2e6ec")));
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 12);
        in.defaults.setProperty(StylePropertyNames::contentPadding(), 16);
        in.defaultShadow.visible = true;
        in.defaultShadow.color = QColor(15, 23, 42, 36);
        in.defaultShadow.blurRadius = 14.0;
        in.globalTheme = snap;
        return in;
    };

    // 1. Semantic surfaceColor fallback, CardBox -> ShadowWidget inheritance, Disabled state, and built-in shadow/glass/effect.
    Theme theme = Theme::create(QStringLiteral("ContainersTheme"));
    theme.setSurfaceColor(QColor(QStringLiteral("#f8fafc")))
         .setBorderColor(QColor(QStringLiteral("#cbd5e1")))
         .setCornerRadius(10);

    ShadowWidgetStyle shadowBase;
    shadowBase.add(ShadowStyle()
                       .setColor(QColor(15, 23, 42, 80))
                       .setBlurRadius(18.5)
                       .setOffset(QPointF(0.0, 4.5))
                       .setEdges(Qt::BottomEdge | Qt::RightEdge))
              .add(GlassStyle().setEnabled(true).setBlurRadius(14.0))
              .add(SheenStyle().setDuration(520));

    CardBoxStyle cardRule;
    cardRule.setCornerRadius(16)
            .setBorderWidth(2)
            .setRenderer(RendererRef::byId(QStringLiteral("card.custom")));
    cardRule.disabled()
            .setBackgroundColor(QColor(QStringLiteral("#e2e8f0")))
            .setBorderColor(QColor(QStringLiteral("#94a3b8")))
            .setBorderWidth(1);

    CardBoxStyle elevatedCard(QStringLiteral("elevated"));
    elevatedCard.setContentPadding(24)
                .add(ShadowStyle()
                         .setColor(QColor(37, 99, 235, 96))
                         .setBlurRadius(28.0)
                         .setOffset(QPointF(0.0, 8.0))
                         .setEdges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge));

    theme.add(shadowBase).add(cardRule).add(elevatedCard);

    const StyleResolveResultV2 plainCard = StyleResolverV2::resolve(makeCardInput(theme.snapshot()));
    QVERIFY2(plainCard.ok, qPrintable(TestThemeFixtures::formatErrors(plainCard.errors)));
    QCOMPARE(plainCard.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#f8fafc"))));
    QCOMPARE(plainCard.style.backgroundFill(StateSet(StyleState::Disabled)),
             SurfaceFill::solid(QColor(QStringLiteral("#e2e8f0"))));
    QCOMPARE(plainCard.style.borderColor(), QColor(QStringLiteral("#cbd5e1")));
    QCOMPARE(plainCard.style.borderColor(StateSet(StyleState::Disabled)), QColor(QStringLiteral("#94a3b8")));
    QCOMPARE(plainCard.style.borderWidth(), 2.0);
    QCOMPARE(plainCard.style.borderWidth(StateSet(StyleState::Disabled)), 1.0);
    QCOMPARE(plainCard.style.cornerRadius(), 16);
    QCOMPARE(plainCard.style.contentPadding(), 16);
    QVERIFY(plainCard.style.shadow.visible);
    QCOMPARE(plainCard.style.shadow.blurRadius, 18.5);
    QCOMPARE(plainCard.style.shadow.offset, QPointF(0.0, 4.5));
    QCOMPARE(plainCard.style.shadow.edges, Qt::Edges(Qt::BottomEdge | Qt::RightEdge));
    QVERIFY(plainCard.style.glass.enabled);
    QCOMPARE(plainCard.style.glass.blurRadius, 14.0);
    QCOMPARE(plainCard.style.resolvedEffects.size(), 1);
    QCOMPARE(plainCard.style.resolvedEffects.first().effectId, SheenStyle::staticEffectId());
    QVERIFY(plainCard.style.renderer.has_value());
    QCOMPARE(plainCard.style.renderer->rendererId(), QStringLiteral("card.custom"));

    const StyleResolveResultV2 elevated = StyleResolverV2::resolve(makeCardInput(theme.snapshot(), QStringLiteral("elevated")));
    QVERIFY(elevated.ok);
    QCOMPARE(elevated.style.contentPadding(), 24);
    QCOMPARE(elevated.style.shadow.blurRadius, 28.0);
    QCOMPARE(elevated.style.shadow.edges, Qt::Edges(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge));

    const StyleDiffV2 diff = StyleDiffV2::compute(plainCard.style, elevated.style);
    QVERIFY(!diff.isEmpty());
    QVERIFY(diff.categories.testFlag(StyleChangeCategory::Shadow));
    QVERIFY(diff.categories.testFlag(StyleChangeCategory::Geometry));

    // 2. Inherit clears cornerRadius back to semantic global value and disabling shadow keeps built-in geometry consistent.
    CardBoxStyle resetCard;
    resetCard.setCornerRadius(20).setCornerRadius(Inherit).disable<ShadowStyle>();
    Theme theme2 = Theme::create(QStringLiteral("ContainersInherit"), theme);
    theme2.add(resetCard);
    const StyleResolveResultV2 inherited = StyleResolverV2::resolve(makeCardInput(theme2.snapshot()));
    QVERIFY(inherited.ok);
    QCOMPARE(inherited.style.cornerRadius(), 10);
    QVERIFY(!inherited.style.shadow.visible);
}

void TstThemeResolver::v2Stage7PopupsStylesHierarchySelectedRoleAndValidation() {
    static_assert(std::is_same_v<decltype(std::declval<PopupStyle&>().setCornerRadius(8)), PopupStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<PopupMenuStyle&>().setSeparatorColor(Qt::gray)), PopupMenuStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<SearchPopupMenuStyle&>().setHighlightBold(true)), SearchPopupMenuStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<TreePopupMenuStyle&>().setHighlightColor(Qt::blue)), TreePopupMenuStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CascaderPopupMenuStyle&>().setItemSelectedBold(true)), CascaderPopupMenuStyle&>);

    auto makePopupInput = [&](const QStringList& chain, const ThemeSnapshotPtr& snap, const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = chain;
        in.role = role;
        in.supportedStates = StateSet(StyleState::Hover) | StyleState::Checked
            | StyleState::Selected | StyleState::Disabled;
        in.handlesShadowBuiltIn = true;
        in.semanticBindings = StyleResolverV2::standardPopupBindings(chain.first());
        in.defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        in.defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#dcdfe6")));
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        in.defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#303133")));
        in.defaults.setProperty(StylePropertyNames::separatorColor(), QColor(QStringLiteral("#e5e7eb")));
        in.defaults.setProperty(StylePropertyNames::groupTitleColor(), QColor(QStringLiteral("#64748b")));
        in.defaults.setProperty(StylePropertyNames::itemSelectedBold(), false);
        in.defaults.setProperty(StylePropertyNames::iconHint(), false);
        in.globalTheme = snap;
        return in;
    };

    Theme theme = Theme::create(QStringLiteral("PopupTheme"));
    theme.setSurfaceColor(QColor(QStringLiteral("#1e293b")))
         .setBorderColor(QColor(QStringLiteral("#334155")))
         .setTextColor(QColor(QStringLiteral("#f8fafc")))
         .setAccentColor(QColor(QStringLiteral("#38bdf8")));

    PopupStyle popupBase;
    popupBase.setCornerRadius(10)
             .add(ShadowStyle().setColor(QColor(0, 0, 0, 120)).setBlurRadius(20.0));

    PopupMenuStyle menuRule;
    menuRule.setListBackgroundColor(QColor(QStringLiteral("#0f172a")))
            .setItemBackgroundColor(QColor(QStringLiteral("#1e293b")))
            .setSeparatorColor(QColor(QStringLiteral("#475569")))
            .setGroupTitleColor(QColor(QStringLiteral("#94a3b8")))
            .setItemSelectedBold(true)
            .setIconHint(true);
    menuRule.hover().setBackgroundColor(QColor(QStringLiteral("#334155")));
    menuRule.selected().setBackgroundColor(QColor(QStringLiteral("#0284c7")));
    menuRule.disabled().setTextColor(QColor(QStringLiteral("#64748b")));

    SearchPopupMenuStyle searchRule;
    searchRule.setHighlightEnabled(true)
              .setHighlightColor(QColor(QStringLiteral("#facc15")))
              .setHighlightBold(true);

    PopupMenuStyle roleMenu(QStringLiteral("compact"));
    roleMenu.setCornerRadius(4);

    theme.add(popupBase).add(menuRule).add(searchRule).add(roleMenu);

    const QStringList searchChain{
        QStringLiteral("SearchPopupMenu"), QStringLiteral("PopupMenu"),
        QStringLiteral("Popup"), QStringLiteral("ShadowWidget")
    };
    const StyleResolveResultV2 searchRes = StyleResolverV2::resolve(makePopupInput(searchChain, theme.snapshot()));
    QVERIFY2(searchRes.ok, qPrintable(TestThemeFixtures::formatErrors(searchRes.errors)));
    QCOMPARE(searchRes.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#1e293b"))));
    QCOMPARE(searchRes.style.backgroundFill(StateSet(StyleState::Hover)),
             SurfaceFill::solid(QColor(QStringLiteral("#334155"))));
    QCOMPARE(searchRes.style.backgroundFill(StateSet(StyleState::Selected) | StyleState::Checked),
             SurfaceFill::solid(QColor(QStringLiteral("#0284c7"))));
    QCOMPARE(searchRes.style.textColor(StateSet(StyleState::Selected) | StyleState::Checked),
             QColor(QStringLiteral("#38bdf8")));
    QCOMPARE(searchRes.style.textColor(StateSet(StyleState::Disabled)), QColor(QStringLiteral("#64748b")));
    QCOMPARE(searchRes.style.cornerRadius(), 10);
    QCOMPARE(searchRes.style.property(StylePropertyNames::listBackgroundColor()).value<QColor>(),
             QColor(QStringLiteral("#0f172a")));
    QCOMPARE(searchRes.style.property(StylePropertyNames::separatorColor()).value<QColor>(),
             QColor(QStringLiteral("#475569")));
    QCOMPARE(searchRes.style.property(StylePropertyNames::itemSelectedBold()).toBool(), true);
    QCOMPARE(searchRes.style.property(StylePropertyNames::highlightColor()).value<QColor>(),
             QColor(QStringLiteral("#facc15")));
    QCOMPARE(searchRes.style.property(StylePropertyNames::highlightBold()).toBool(), true);
    QCOMPARE(searchRes.style.iconHint(), true);
    QVERIFY(searchRes.style.shadow.visible);

    // Role on base PopupMenu beats unroled SearchPopupMenu in the same layer.
    const StyleResolveResultV2 compactSearch =
        StyleResolverV2::resolve(makePopupInput(searchChain, theme.snapshot(), QStringLiteral("compact")));
    QVERIFY(compactSearch.ok);
    QCOMPARE(compactSearch.style.cornerRadius(), 4);

    // Plain Popup inherits PopupStyle and is unaffected by PopupMenuStyle rules.
    const QStringList plainPopupChain{QStringLiteral("Popup"), QStringLiteral("ShadowWidget")};
    const StyleResolveResultV2 plainPopup = StyleResolverV2::resolve(makePopupInput(plainPopupChain, theme.snapshot()));
    QVERIFY(plainPopup.ok);
    QCOMPARE(plainPopup.style.cornerRadius(), 10);
    QCOMPARE(plainPopup.style.property(StylePropertyNames::separatorColor()).value<QColor>(),
             QColor(QStringLiteral("#e5e7eb")));
    QCOMPARE(plainPopup.style.iconHint(), false);

    // Validation catches invalid popup property value types.
    Theme badTheme = Theme::create(QStringLiteral("BadPopup"));
    WidgetStyleData badRule(StyleTargetKey::make(QStringLiteral("PopupMenu")));
    badRule.setProperty(StylePropertyNames::separatorColor(), 123);
    badRule.setProperty(StylePropertyNames::itemSelectedBold(), QStringLiteral("yes"));
    badTheme.addWidgetStyle(badRule);
    QCOMPARE(StyleResolverV2::validateSnapshot(*badTheme.snapshot()).size(), 2);
}

void TstThemeResolver::v2Stage7ComboBoxesStylesChainsSemanticsAndIsolation() {
    static_assert(std::is_same_v<decltype(std::declval<ComboBoxStyle&>().setItemIconHint(true)), ComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<SearchComboBoxStyle&>().setHighlightColor(Qt::red)), SearchComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CreatableComboBoxStyle&>().setCreateButtonContentColor(Qt::blue)), CreatableComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<TreeComboBoxStyle&>().setHighlightBold(true)), TreeComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CascaderComboBoxStyle&>().setArrowIconHint(true)), CascaderComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<MultiSelectComboBoxStyle&>().setTagCornerRadius(6)), MultiSelectComboBoxStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CompositeComboBoxStyle&>().setDividerColor(Qt::gray)), CompositeComboBoxStyle&>);

    auto makeComboInput = [&](const QStringList& chain, const ThemeSnapshotPtr& snap, const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = chain;
        in.role = role;
        in.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
            | StyleState::ReadOnly | StyleState::Error | StyleState::Disabled;
        in.semanticBindings = StyleResolverV2::standardComboBoxBindings(chain.first());
        in.derivableProperties = QStringList{StylePropertyNames::backgroundColor()};
        in.stateProperties = QStringList{
            StylePropertyNames::backgroundColor(),
            StylePropertyNames::borderColor(),
            StylePropertyNames::borderWidth(),
            StylePropertyNames::textColor(),
        };
        in.defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        in.defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#dcdfe6")));
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        in.defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#303133")));
        in.defaults.setProperty(StylePropertyNames::itemIconHint(), false);
        in.defaults.setProperty(StylePropertyNames::arrowIconHint(), false);
        in.globalTheme = snap;
        return in;
    };

    Theme theme = Theme::create(QStringLiteral("ComboTheme"));
    theme.setSurfaceColor(QColor(QStringLiteral("#ffffff")))
         .setAccentColor(QColor(QStringLiteral("#2563eb")))
         .setErrorColor(QColor(QStringLiteral("#dc2626")))
         .setBorderColor(QColor(QStringLiteral("#cbd5e1")));

    InputStyle inputRule;
    inputRule.setCornerRadius(8);

    ComboBoxStyle comboRule;
    comboRule.setItemIconHint(true)
             .setArrowIconHint(true);
    comboRule.hover().setBorderColor(QColor(QStringLiteral("#64748b")));

    SearchComboBoxStyle searchRule;
    searchRule.setHighlightEnabled(true)
              .setHighlightColor(QColor(QStringLiteral("#0284c7")))
              .setHighlightBold(true);

    CreatableComboBoxStyle creatableRule;
    creatableRule.setCreateButtonContentColor(QColor(QStringLiteral("#16a34a")))
                 .setCreateButtonHoverBackground(QColor(QStringLiteral("#dcfce7")));

    MultiSelectComboBoxStyle multiRule;
    multiRule.setTagBackgroundColor(QColor(QStringLiteral("#eff6ff")))
             .setTagTextColor(QColor(QStringLiteral("#1d4ed8")))
             .setTagCornerRadius(6)
             .setClearIconHint(true)
             .setPopupIconHint(true);

    CompositeComboBoxStyle compositeComboRule;
    compositeComboRule.setDividerColor(QColor(QStringLiteral("#94a3b8")))
                      .setItemIconHint(false);

    theme.add(inputRule).add(comboRule).add(searchRule).add(creatableRule)
         .add(multiRule).add(compositeComboRule);

    // 1. 4-level chain: CreatableComboBox -> SearchComboBox -> ComboBox -> Input.
    const QStringList creatableChain{
        QStringLiteral("CreatableComboBox"), QStringLiteral("SearchComboBox"),
        QStringLiteral("ComboBox"), QStringLiteral("Input")
    };
    const StyleResolveResultV2 creatable = StyleResolverV2::resolve(makeComboInput(creatableChain, theme.snapshot()));
    QVERIFY2(creatable.ok, qPrintable(TestThemeFixtures::formatErrors(creatable.errors)));
    QCOMPARE(creatable.style.cornerRadius(), 8);
    QCOMPARE(creatable.style.property(StylePropertyNames::itemIconHint()).toBool(), true);
    QCOMPARE(creatable.style.property(StylePropertyNames::arrowIconHint()).toBool(), true);
    QCOMPARE(creatable.style.property(StylePropertyNames::highlightColor()).value<QColor>(),
             QColor(QStringLiteral("#0284c7")));
    QCOMPARE(creatable.style.property(StylePropertyNames::createButtonContentColor()).value<QColor>(),
             QColor(QStringLiteral("#16a34a")));
    QCOMPARE(creatable.style.borderColor(StateSet(StyleState::Focus)), QColor(QStringLiteral("#2563eb")));
    QCOMPARE(creatable.style.borderColor(StateSet(StyleState::Error)), QColor(QStringLiteral("#dc2626")));
    QCOMPARE(creatable.style.borderColor(StateSet(StyleState::Hover)), QColor(QStringLiteral("#64748b")));

    // 2. MultiSelectComboBox -> CompositeInput chain gets tag/clear/popup properties and does not leak Creatable rules.
    const QStringList multiChain{QStringLiteral("MultiSelectComboBox"), QStringLiteral("CompositeInput")};
    const StyleResolveResultV2 multi = StyleResolverV2::resolve(makeComboInput(multiChain, theme.snapshot()));
    QVERIFY2(multi.ok, qPrintable(TestThemeFixtures::formatErrors(multi.errors)));
    QCOMPARE(multi.style.property(StylePropertyNames::tagBackgroundColor()).value<SurfaceFill>(),
             SurfaceFill::solid(QColor(QStringLiteral("#eff6ff"))));
    QCOMPARE(multi.style.property(StylePropertyNames::tagCornerRadius()).toInt(), 6);
    QCOMPARE(multi.style.property(StylePropertyNames::clearIconHint()).toBool(), true);
    QCOMPARE(multi.style.property(StylePropertyNames::popupIconHint()).toBool(), true);
    QCOMPARE(multi.style.property(StylePropertyNames::arrowHoverColor()).value<QColor>(),
             QColor(QStringLiteral("#2563eb")));
    QVERIFY(!multi.style.hasProperty(StylePropertyNames::createButtonHoverBackground()));

    // 3. CompositeComboBox -> CompositeInput resolves dividerColor and overrides itemIconHint.
    const QStringList compositeChain{QStringLiteral("CompositeComboBox"), QStringLiteral("CompositeInput")};
    const StyleResolveResultV2 composite = StyleResolverV2::resolve(makeComboInput(compositeChain, theme.snapshot()));
    QVERIFY2(composite.ok, qPrintable(TestThemeFixtures::formatErrors(composite.errors)));
    QCOMPARE(composite.style.dividerColor(), QColor(QStringLiteral("#94a3b8")));
    QCOMPARE(composite.style.property(StylePropertyNames::itemIconHint()).toBool(), false);
}

void TstThemeResolver::v2Stage7CalendarsStyleHierarchySemanticsStatesAndIsolation() {
    static_assert(std::is_same_v<decltype(std::declval<CalendarStyle&>().setAdjacentMonthTextColor(Qt::gray)), CalendarStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CalendarStyle&>().setTodayBorderWidth(2)), CalendarStyle&>);
    static_assert(std::is_same_v<decltype(std::declval<CalendarStyle&>().setDateCornerRadius(6)), CalendarStyle&>);

    auto makeCalendarInput = [&](bool isPopup, const ThemeSnapshotPtr& snap, const QString& role = {}) {
        StyleResolveInputV2 in;
        in.typeChain = isPopup
            ? QStringList{QStringLiteral("Calendar"), QStringLiteral("Popup"), QStringLiteral("ShadowWidget")}
            : QStringList{QStringLiteral("Calendar")};
        in.role = role;
        in.handlesShadowBuiltIn = isPopup;
        in.supportedStates = StateSet(StyleState::Hover) | StyleState::Selected | StyleState::Disabled;
        in.semanticBindings = StyleResolverV2::standardCalendarBindings(QStringLiteral("Calendar"));
        in.defaults.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(SurfaceFill::solid(Qt::white)));
        in.defaults.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                     QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#f1f5f9")))));
        in.defaults.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(),
                                     QVariant::fromValue(SurfaceFill::solid(QColor(QStringLiteral("#3b82f6")))));
        in.defaults.setProperty(StylePropertyNames::borderColor(), QColor(QStringLiteral("#e2e8f0")));
        in.defaults.setProperty(StylePropertyNames::borderWidth(), 1.0);
        in.defaults.setProperty(StylePropertyNames::cornerRadius(), 6);
        in.defaults.setProperty(StylePropertyNames::textColor(), QColor(QStringLiteral("#0f172a")));
        in.defaults.setProperty(StylePropertyNames::todayBorderColor(), QColor(QStringLiteral("#3b82f6")));
        in.defaults.setProperty(StylePropertyNames::todayBorderWidth(), 1);
        in.defaults.setProperty(StylePropertyNames::dateCornerRadius(), 4);
        in.defaults.setProperty(StylePropertyNames::navigationColor(), QColor(QStringLiteral("#475569")));
        in.defaults.setProperty(StylePropertyNames::navigationHoverColor(), QColor(QStringLiteral("#3b82f6")));
        in.defaults.setProperty(StylePropertyNames::actionBackgroundColor(), QColor(QStringLiteral("#3b82f6")));
        in.defaults.setProperty(StylePropertyNames::actionTextColor(), QColor(Qt::white));
        in.defaults.setProperty(StylePropertyNames::separatorColor(), QColor(QStringLiteral("#e2e8f0")));
        in.defaults.setProperty(StylePropertyNames::iconHint(), false);
        in.globalTheme = snap;
        return in;
    };

    // 1. Semantic global bindings drive calendar colors automatically when no CalendarStyle rule is present.
    Theme semanticTheme = Theme::create(QStringLiteral("CalendarSemantic"));
    semanticTheme.setSurfaceColor(QColor(QStringLiteral("#0f172a")))
                 .setAccentColor(QColor(QStringLiteral("#38bdf8")))
                 .setBorderColor(QColor(QStringLiteral("#334155")))
                 .setTextColor(QColor(QStringLiteral("#f1f5f9")));

    const StyleResolveResultV2 semSelector = StyleResolverV2::resolve(makeCalendarInput(false, semanticTheme.snapshot()));
    QVERIFY2(semSelector.ok, qPrintable(TestThemeFixtures::formatErrors(semSelector.errors)));
    QCOMPARE(semSelector.style.backgroundFill(), SurfaceFill::solid(QColor(QStringLiteral("#0f172a"))));
    QCOMPARE(semSelector.style.backgroundFill(StateSet(StyleState::Selected)),
             SurfaceFill::solid(QColor(QStringLiteral("#38bdf8"))));
    QCOMPARE(semSelector.style.property(StylePropertyNames::todayBorderColor()).value<QColor>(),
             QColor(QStringLiteral("#38bdf8")));
    QCOMPARE(semSelector.style.property(StylePropertyNames::navigationHoverColor()).value<QColor>(),
             QColor(QStringLiteral("#38bdf8")));
    QCOMPARE(semSelector.style.property(StylePropertyNames::actionBackgroundColor()).value<QColor>(),
             QColor(QStringLiteral("#38bdf8")));
    QCOMPARE(semSelector.style.property(StylePropertyNames::separatorColor()).value<QColor>(),
             QColor(QStringLiteral("#334155")));
    QCOMPARE(semSelector.style.property(StylePropertyNames::navigationColor()).value<QColor>(),
             QColor(QStringLiteral("#f1f5f9")));

    // 2. Popup chain inherits PopupStyle glass & shadow, while standalone Calendar selector stays lightweight.
    Theme richTheme = Theme::create(QStringLiteral("CalendarRich"), semanticTheme);
    PopupStyle popupBase;
    popupBase.setCornerRadius(12)
             .add(ShadowStyle().setColor(QColor(0, 0, 0, 90)).setBlurRadius(18.0))
             .add(GlassStyle().setEnabled(true).setBlurRadius(16.0));
    CalendarStyle calRule;
    calRule.setAdjacentMonthTextColor(QColor(QStringLiteral("#64748b")))
           .setWeekdayBackgroundColor(QColor(QStringLiteral("#1e293b")))
           .setWeekdayTextColor(QColor(QStringLiteral("#94a3b8")))
           .setRangeBackgroundColor(QColor(QStringLiteral("#0369a1")))
           .setTodayBorderWidth(2)
           .setDateCornerRadius(8)
           .setActionTextColor(QColor(QStringLiteral("#020617")))
           .setIconHint(true);
    calRule.hover().setBackgroundColor(QColor(QStringLiteral("#1e293b")));
    calRule.disabled().setTextColor(QColor(QStringLiteral("#475569")));

    CalendarStyle compactCal(QStringLiteral("compact"));
    compactCal.setDateCornerRadius(2);

    richTheme.add(popupBase).add(calRule).add(compactCal);

    const StyleResolveResultV2 popupRes = StyleResolverV2::resolve(makeCalendarInput(true, richTheme.snapshot()));
    QVERIFY2(popupRes.ok, qPrintable(TestThemeFixtures::formatErrors(popupRes.errors)));
    QCOMPARE(popupRes.style.cornerRadius(), 12);
    QVERIFY(popupRes.style.shadow.visible);
    QVERIFY(popupRes.style.glass.enabled);
    QCOMPARE(popupRes.style.property(StylePropertyNames::adjacentMonthTextColor()).value<QColor>(),
             QColor(QStringLiteral("#64748b")));
    QCOMPARE(popupRes.style.property(StylePropertyNames::rangeBackgroundColor()).value<QColor>(),
             QColor(QStringLiteral("#0369a1")));
    QCOMPARE(popupRes.style.property(StylePropertyNames::todayBorderWidth()).toInt(), 2);
    QCOMPARE(popupRes.style.property(StylePropertyNames::dateCornerRadius()).toInt(), 8);
    QCOMPARE(popupRes.style.textColor(StateSet(StyleState::Disabled)), QColor(QStringLiteral("#475569")));
    QCOMPARE(popupRes.style.iconHint(), true);

    const StyleResolveResultV2 selectorRes = StyleResolverV2::resolve(makeCalendarInput(false, richTheme.snapshot()));
    QVERIFY(selectorRes.ok);
    QCOMPARE(selectorRes.style.cornerRadius(), 6);
    QVERIFY(!selectorRes.style.glass.enabled);
    QCOMPARE(selectorRes.style.property(StylePropertyNames::dateCornerRadius()).toInt(), 8);

    const StyleResolveResultV2 compactRes =
        StyleResolverV2::resolve(makeCalendarInput(false, richTheme.snapshot(), QStringLiteral("compact")));
    QVERIFY(compactRes.ok);
    QCOMPARE(compactRes.style.property(StylePropertyNames::dateCornerRadius()).toInt(), 2);

    // 3. Inherit clears field back to fallback & validation rejects invalid calendar property types.
    CalendarStyle clearedCal;
    clearedCal.setTodayBorderWidth(3).setTodayBorderWidth(Inherit);
    Theme clearedTheme = Theme::create(QStringLiteral("CalendarCleared"), richTheme);
    clearedTheme.add(clearedCal);
    const StyleResolveResultV2 clearedRes = StyleResolverV2::resolve(makeCalendarInput(false, clearedTheme.snapshot()));
    QVERIFY(clearedRes.ok);
    QCOMPARE(clearedRes.style.property(StylePropertyNames::todayBorderWidth()).toInt(), 1);

    Theme badTheme = Theme::create(QStringLiteral("BadCalendar"));
    WidgetStyleData badRule(StyleTargetKey::make(QStringLiteral("Calendar")));
    badRule.setProperty(StylePropertyNames::dateCornerRadius(), -3);
    badRule.setProperty(StylePropertyNames::rangeBackgroundColor(), 99);
    badTheme.addWidgetStyle(badRule);
    QCOMPARE(StyleResolverV2::validateSnapshot(*badTheme.snapshot()).size(), 2);
}

void TstThemeResolver::v2Stage8ControlStylesAndPresets() {
    const Theme light = ThemePresets::light();
    const Theme dark = ThemePresets::dark();
    QCOMPARE(light.colorScheme(), ColorScheme::Light);
    QCOMPARE(dark.colorScheme(), ColorScheme::Dark);
    QVERIFY(light.snapshot()->globalProperty(StylePropertyNames::hoverIntensity()).toReal() > 0.0);
    QVERIFY(dark.snapshot()->globalProperty(StylePropertyNames::hoverIntensity()).toReal() < 0.0);
    QVERIFY(StyleResolverV2::validateSnapshot(*dark.snapshot()).isEmpty());

    Theme theme = Theme::create(QStringLiteral("custom"), dark);
    theme.setAccentColor(Qt::magenta).setBorderColor(Qt::gray).setSuccessColor(Qt::green);
    QVERIFY(dark.snapshot()->globalProperty(StylePropertyNames::accentColor()).value<QColor>() != QColor(Qt::magenta));
    SliderStyle slider;
    slider.focus().pressed().setTrackColor(Qt::blue);
    slider.focus().setHandleColor(Qt::red);
    slider.setTickColor(Qt::yellow).setTickColor(Inherit);
    theme.add(slider);
    SwitchStyle toggle;
    toggle.checked().hover().setThumbColor(Qt::cyan);
    theme.add(toggle);
    theme.add(LabelStyle(QStringLiteral("muted")).setTextColor(Qt::gray));
    theme.add(MarqueeLabelStyle().setTextColor(Qt::white));
    theme.add(TagStyle().setBorderWidth(2.0));

    StyleResolveInputV2 input;
    input.globalTheme = theme.snapshot();
    input.typeChain = QStringList{QStringLiteral("Slider2"), SliderStyle::staticWidgetType()};
    input.semanticBindings = StyleResolverV2::standardSliderBindings();
    input.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Focus | StyleState::Disabled;
    const auto sliderResult = StyleResolverV2::resolve(input);
    QVERIFY(sliderResult.ok);
    QCOMPARE(sliderResult.style.fill(StylePropertyNames::trackColor()), SurfaceFill::solid(Qt::magenta));
    QCOMPARE(sliderResult.style.fill(StylePropertyNames::trackColor(), StateSet(StyleState::Pressed) | StyleState::Focus),
             SurfaceFill::solid(Qt::blue));
    QCOMPARE(sliderResult.style.fill(StylePropertyNames::handleColor(), StyleState::Focus), SurfaceFill::solid(Qt::red));
    QCOMPARE(sliderResult.style.property(StylePropertyNames::tickColor()).value<QColor>(),
             theme.snapshot()->globalProperty(StylePropertyNames::textColor()).value<QColor>());

    input.typeChain = QStringList{ProgressBarStyle::staticWidgetType()};
    input.semanticBindings = StyleResolverV2::standardProgressBarBindings();
    const auto progress = StyleResolverV2::resolve(input).style;
    QCOMPARE(progress.fill(StylePropertyNames::successProgressColor()), SurfaceFill::solid(Qt::green));
    QCOMPARE(progress.fill(StylePropertyNames::progressColor()), SurfaceFill::solid(Qt::magenta));
    input.typeChain = QStringList{ScrollBarStyle::staticWidgetType()};
    input.semanticBindings = StyleResolverV2::standardScrollBarBindings();
    const auto scroll = StyleResolverV2::resolve(input).style;
    QCOMPARE(scroll.backgroundFill(), SurfaceFill::solid(Qt::gray));
    QCOMPARE(scroll.backgroundFill(StyleState::Pressed), SurfaceFill::solid(Qt::magenta));

    input.typeChain = QStringList{SwitchStyle::staticWidgetType()};
    input.semanticBindings = StyleResolverV2::standardSwitchBindings();
    input.supportedStates |= StyleState::Checked;
    const auto switchStyle = StyleResolverV2::resolve(input).style;
    QCOMPARE(switchStyle.backgroundFill(StyleState::Checked), SurfaceFill::solid(Qt::magenta));
    QCOMPARE(switchStyle.fill(StylePropertyNames::thumbColor(), StateSet(StyleState::Hover) | StyleState::Checked),
             SurfaceFill::solid(Qt::cyan));
    input.role = QStringLiteral("muted");
    input.typeChain = QStringList{MarqueeLabelStyle::staticWidgetType(), LabelStyle::staticWidgetType()};
    input.semanticBindings = StyleResolverV2::standardLabelBindings();
    QCOMPARE(StyleResolverV2::resolve(input).style.textColor(), QColor(Qt::gray));
}

QTEST_APPLESS_MAIN(TstThemeResolver)
#include "tstthemeresolver.moc"
