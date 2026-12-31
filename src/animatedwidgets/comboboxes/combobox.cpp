#include "animatedwidgets/comboboxes/combobox.h"

#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/comboboxes/internal/comboboxstylepainter.h"
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/effects/internal/surfaceeffectsbridge.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/inputs/internal/inputpalettesync.h"
#include "animatedwidgets/popups/internal/popupdismissfilter.h"
#include "animatedwidgets/popups/ipopupmenustyle.h"
#include "animatedwidgets/style/resolvedstylev2.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/widgetmarginutils.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCompleter>
#include <QEvent>
#include <QFontMetrics>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QStyle>
#include <QTimer>

#include <memory>
#include <optional>

namespace animatedwidgets {

namespace {

struct ComboBoxDefaults {
    SurfaceFill normalBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill focusBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill errorBackground = SurfaceFill::solid(Qt::white);
    SurfaceFill disabledBackground = SurfaceFill::solid(QColor(QStringLiteral("#f5f7fa")));
    QColor normalBorder = QColor(QStringLiteral("#c8cdd5"));
    QColor hoverBorder = QColor(QStringLiteral("#8da3c0"));
    QColor focusBorder = QColor(QStringLiteral("#3478f6"));
    QColor errorBorder = QColor(QStringLiteral("#e5484d"));
    QColor disabledBorder = QColor(QStringLiteral("#d5dae0"));
    QColor textColor = QColor(QStringLiteral("#20242a"));
    QColor disabledTextColor = QColor(QStringLiteral("#9298a2"));
    int borderWidth = 1;
    int cornerRadius = 6;
    int contentPadding = 10;
    int animationDuration = 300;
    QEasingCurve::Type easingCurve = QEasingCurve::OutCubic;
    bool itemIconHint = false;
    bool arrowIconHint = false;
};

constexpr StateSet kComboSupportedStates =
    StateSet(StyleState::Hover) | StyleState::Focus | StyleState::ReadOnly
    | StyleState::Error | StyleState::Disabled;

} // namespace

struct ComboBox::Private : public IThemeStyleAdapter {
    explicit Private(ComboBox* owner)
        : m_owner(owner)
        , m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
        , m_effects(SurfaceEffectsBridge::create(m_pipeline.get(), owner))
        , m_paletteSync(owner, InputPaletteSync::TargetMode::PrimaryAndSecondary,
                        [this]() -> QWidget* { return m_editor.data(); })
    {
        SurfaceEffectsBridge::Options opts;
        opts.effectSync = &m_effectSync;
        opts.effectRegistry = [this]() -> const EffectRegistry& { return effectRegistry(); };
        opts.onGlassChanged = [this] {
            if (m_popup && m_effects)
                m_popup->setInheritedGlassBase(m_effects->glassStyle());
        };
        SurfaceEffectsBridge::configure(m_effects.get(), std::move(opts));
    }

    const EffectRegistry& effectRegistry() const {
        ThemeContext* ctx = m_themeBinding && m_themeBinding->context()
            ? m_themeBinding->context()
            : &ThemeContext::defaultContext();
        return ctx->effectRegistry();
    }

    quint64 pipelineTopologyVersion() const override {
        return m_pipeline ? m_pipeline->effectTopologyVersion() : 0;
    }

    bool hasActiveGlass() const override {
        return m_pipeline && m_pipeline->isGlassEnabled();
    }

    void refreshGlassBackdrop() override {
        if (m_effects)
            m_effects->refreshGlassBackdrop();
    }

    ThemeWidgetDefaults captureThemeDefaults() const override {
        ThemeWidgetDefaults defaults;
        defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(m_defaults.normalBackground));
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.focusBackground));
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.errorBackground));
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(m_defaults.disabledBackground));

        defaults.style.setProperty(StylePropertyNames::borderColor(), m_defaults.normalBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(),
                                        m_defaults.hoverBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(),
                                        m_defaults.focusBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(),
                                        m_defaults.errorBorder);
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(),
                                        m_defaults.disabledBorder);

        defaults.style.setProperty(StylePropertyNames::textColor(), m_defaults.textColor);
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                        m_defaults.disabledTextColor);

        defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(m_defaults.borderWidth));
        defaults.style.setProperty(StylePropertyNames::cornerRadius(), m_defaults.cornerRadius);
        defaults.style.setProperty(StylePropertyNames::contentPadding(), m_defaults.contentPadding);
        defaults.style.setProperty(StylePropertyNames::animationDuration(), m_defaults.animationDuration);
        defaults.style.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(m_defaults.easingCurve));

        if (m_owner)
            m_owner->captureComboThemeDefaults(defaults.style);

        defaults.glass = PipelineEffectSync::captureGlassDefaults(m_pipeline.get());
        return defaults;
    }

    void syncScalarPropertiesFromStyle(const ResolvedStyleV2& style, bool& geometryChanged,
                                       bool& visualChanged, bool& paddingChanged) {
        const int nextDuration = qMax(0, style.animationDuration(m_defaults.animationDuration));
        if (m_animationDuration != nextDuration) {
            m_animationDuration = nextDuration;
            m_borderTransition.setDuration(m_animationDuration);
            m_backgroundFill.setAnimationDuration(m_animationDuration);
        }

        const QEasingCurve::Type nextCurve = style.easingCurve(m_defaults.easingCurve);
        if (m_easingCurve != nextCurve) {
            m_easingCurve = nextCurve;
            m_borderTransition.setEasingCurve(m_easingCurve);
            m_backgroundFill.setEasingCurve(m_easingCurve);
        }

        const int nextBorderWidth = qMax(0, qRound(style.borderWidth({}, qreal(m_defaults.borderWidth))));
        if (m_borderWidth != nextBorderWidth) {
            m_borderWidth = nextBorderWidth;
            geometryChanged = true;
            visualChanged = true;
        }

        const int nextRadius = qMax(0, style.cornerRadius(m_defaults.cornerRadius));
        if (m_cornerRadius != nextRadius) {
            m_cornerRadius = nextRadius;
            geometryChanged = true;
            visualChanged = true;
        }

        const int nextPadding = qMax(0, style.contentPadding(m_defaults.contentPadding));
        if (m_contentPadding != nextPadding) {
            m_contentPadding = nextPadding;
            geometryChanged = true;
            visualChanged = true;
            paddingChanged = true;
        }

        const bool nextItemHint = style.hasProperty(StylePropertyNames::itemIconHint())
            ? style.property(StylePropertyNames::itemIconHint()).toBool()
            : style.iconHint(m_defaults.itemIconHint);
        visualChanged |= m_itemIconHint != nextItemHint;
        m_itemIconHint = nextItemHint;
        if (ThemeBinding* popupBinding = ThemeBinding::find(m_popup)) {
            popupBinding->editHostManagedProperties([&](WidgetStyleData& props) {
                if (style.hasProperty(StylePropertyNames::itemIconHint()) || style.hasProperty(StylePropertyNames::iconHint()))
                    props.setProperty(StylePropertyNames::iconHint(), nextItemHint);
                else
                    props.clearProperty(StylePropertyNames::iconHint());
            }, true);
        }

        const bool nextArrowHint = style.hasProperty(StylePropertyNames::arrowIconHint())
            ? style.property(StylePropertyNames::arrowIconHint()).toBool()
            : style.iconHint(m_defaults.arrowIconHint);
        if (m_arrowIconHint != nextArrowHint) {
            m_arrowIconHint = nextArrowHint;
            visualChanged = true;
        }
    }

    QColor resolveBorderForState(StateSet states) const {
        if (m_hasResolvedStyle) {
            const QColor resolved = m_resolvedStyle.borderColor(states);
            if (resolved.isValid())
                return resolved;
        }
        if (states.contains(StyleState::Disabled))
            return m_defaults.disabledBorder;
        if (states.contains(StyleState::Error))
            return m_defaults.errorBorder;
        if (states.contains(StyleState::Focus))
            return m_defaults.focusBorder;
        if (states.contains(StyleState::Hover))
            return m_defaults.hoverBorder;
        return m_defaults.normalBorder;
    }

    SurfaceFill resolveBackgroundForState(StateSet states) const {
        if (m_hasResolvedStyle)
            return m_resolvedStyle.backgroundFill(states);
        if (states.contains(StyleState::Disabled))
            return m_defaults.disabledBackground;
        return m_defaults.normalBackground;
    }

    QColor resolveTextForState(StateSet states) const {
        if (m_hasResolvedStyle) {
            const QColor resolved = m_resolvedStyle.textColor(states);
            if (resolved.isValid())
                return resolved;
        }
        return states.contains(StyleState::Disabled) ? m_defaults.disabledTextColor : m_defaults.textColor;
    }

    int resolveBorderWidthForState(StateSet states) const {
        if (m_hasResolvedStyle)
            return qMax(0, qRound(m_resolvedStyle.borderWidth(states, qreal(m_borderWidth))));
        return m_borderWidth;
    }

    void recomputeLocalResolvedStyle(bool immediate = false) {
        if (!m_themeBinding || !m_owner)
            return;

        QPointer<ComboBox> ownerGuard(m_owner);
        const ResolvedStyleV2 nextStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        const StyleDiffV2 diff = StyleDiffV2::compute(m_resolvedStyle, nextStyle);
        m_resolvedStyle = nextStyle;
        m_hasResolvedStyle = true;

        bool geometryChanged = false;
        bool visualChanged = false;
        bool paddingChanged = false;
        syncScalarPropertiesFromStyle(m_resolvedStyle, geometryChanged, visualChanged, paddingChanged);
        if (!ownerGuard)
            return;

        m_owner->applyComboThemeStyle(m_resolvedStyle, diff, geometryChanged, visualChanged);
        if (!ownerGuard)
            return;

        const bool immediateRefresh = immediate || !m_owner->isVisible() || m_animationDuration == 0;
        m_owner->updateEditorPalette();
        if (!ownerGuard)
            return;
        if (geometryChanged) {
            m_owner->updateEditorMargins();
            if (!ownerGuard)
                return;
            m_owner->updateGeometry();
        }
        m_owner->refreshState(immediateRefresh);
        if (!ownerGuard)
            return;
        if (paddingChanged) {
            emit m_owner->contentPaddingChanged(m_contentPadding);
            if (!ownerGuard)
                return;
        }
        if (visualChanged || geometryChanged)
            m_owner->update();
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                          const StyleApplyOptions& options, QString* errorOut) override {
        const ThemeApplyContext applyCtx{target, diff, options, errorOut};
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (applyCtx.forceFullSync() || applyCtx.forceRendererRebind() || applyCtx.diff.rendererChanged) {
            const RendererRef ref = applyCtx.target.renderer.value_or(RendererRef::none());
            if (ref.isNone()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (ref.isRuntimeHandle()) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == ref.runtimeIdentity()) {
                    nextRenderer = m_explicitRenderer;
                    rendererUpdated = true;
                } else {
                    if (applyCtx.errorOut)
                        *applyCtx.errorOut = QStringLiteral("Runtime combobox renderer handle is no longer available");
                    return AdapterApplyResult::PrecheckFailed;
                }
            } else {
                ThemeContext* ctx = m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
                QPointer<ComboBox> ownerGuard(m_owner);
                bool ok = false;
                const RendererPtr created = ctx->rendererRegistry().createComboBoxRenderer(ref, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        const bool shouldSyncEffects =
            applyCtx.forceFullSync() || applyCtx.forceEffectsRebind()
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.resolvedEffects, effectRegistry(),
                                              &effectPlan, applyCtx.errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
        }

        QPointer<ComboBox> ownerGuard(m_owner);
        ThemeApplyChanges changes;
        bool paddingChanged = false;
        const bool firstApply = !m_hasResolvedStyle;
        const ResolvedStyleV2 previousStyle = m_resolvedStyle;
        m_resolvedStyle = applyCtx.target;
        m_hasResolvedStyle = true;

        {
            SurfacePipeline::BatchGuard batch(m_pipeline.get());

            if (shouldSyncEffects) {
                bool effectsChanged = false;
                const AdapterApplyResult effectResult = m_effectSync.commitSyncPlan(
                    m_pipeline.get(), effectPlan, effectRegistry(), &effectsChanged, applyCtx.errorOut);
                if (effectResult == AdapterApplyResult::PrecheckFailed
                    || effectResult == AdapterApplyResult::ApplyFailed
                    || effectResult == AdapterApplyResult::Destroyed) {
                    return effectResult;
                }
                if (effectsChanged)
                    changes.visualChanged = true;
            }

            if (applyCtx.forceFullSync() || firstApply
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Color)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)) {
                syncScalarPropertiesFromStyle(applyCtx.target, changes.geometryChanged,
                                              changes.visualChanged, paddingChanged);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
            }

            m_owner->applyComboThemeStyle(applyCtx.target, applyCtx.diff,
                                          changes.geometryChanged, changes.visualChanged);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;

            if (applyCtx.forceFullSync() || firstApply
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Fill)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Color)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Geometry)
                || applyCtx.diff.categories.testFlag(StyleChangeCategory::Animation)
                || applyCtx.diff.statePlanChanged
                || previousStyle != applyCtx.target) {
                changes.stateRefreshNeeded = true;
                changes.paletteChanged = true;
                changes.visualChanged = true;
            }

            if (applyCtx.forceFullSync() || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync())) {
                    changes.visualChanged = true;
                    changes.glassChanged = true;
                }
            }

            if (rendererUpdated) {
                const RendererPtr previousRenderer = m_owner->comboBoxRenderer();
                m_renderer = nextRenderer;
                if (previousRenderer != m_owner->comboBoxRenderer()) {
                    changes.geometryChanged = true;
                    changes.visualChanged = true;
                }
            }
        }

        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;

        if (changes.paletteChanged) {
            m_owner->updateEditorPalette();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.geometryChanged) {
            m_owner->updateEditorMargins();
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
            m_owner->updateGeometry();
        }
        if (changes.stateRefreshNeeded) {
            m_owner->refreshState(applyCtx.immediate() || !m_owner->isVisible() || m_animationDuration == 0);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.glassChanged && m_popup) {
            m_popup->setInheritedGlassBase(m_effects->glassStyle());
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (paddingChanged) {
            emit m_owner->contentPaddingChanged(m_contentPadding);
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    static DefaultPopupMenuStyle mergePopupStyle(const DefaultPopupMenuStyle& target, const IPopupMenuStyle* existing) {
        DefaultPopupMenuStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        if (!merged.hasPopupBackgroundFill && merged.popupBackground == defaults.popupBackground
            && (current->hasPopupBackgroundFill || current->popupBackground != defaults.popupBackground)) {
            merged.popupBackground = current->popupBackground;
            merged.popupBackgroundFill = current->popupBackgroundFill;
            merged.hasPopupBackgroundFill = current->hasPopupBackgroundFill;
        }
        keepQss(&DefaultPopupMenuStyle::popupBorder);
        keepQss(&DefaultPopupMenuStyle::shadowColor);
        keepQss(&DefaultPopupMenuStyle::popupBorderWidth);
        keepQss(&DefaultPopupMenuStyle::popupCornerRadius);
        keepQss(&DefaultPopupMenuStyle::shadowRadius);
        keepQss(&DefaultPopupMenuStyle::shadowVisible);
        keepQss(&DefaultPopupMenuStyle::borderVisible);
        return merged;
    }

    static DefaultPopupMenuListStyle mergePopupListStyle(const DefaultPopupMenuListStyle& target, const PopupMenuListStyle* existing) {
        DefaultPopupMenuListStyle merged = target;
        const auto* current = dynamic_cast<const DefaultPopupMenuListStyle*>(existing);
        if (!current)
            return merged;
        const DefaultPopupMenuListStyle defaults;
        const auto keepQss = [&](auto member) {
            if (merged.*member == defaults.*member && current->*member != defaults.*member)
                merged.*member = current->*member;
        };
        keepQss(&DefaultPopupMenuListStyle::background);
        keepQss(&DefaultPopupMenuListStyle::itemBackground);
        keepQss(&DefaultPopupMenuListStyle::itemHoverBackground);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBackground);
        keepQss(&DefaultPopupMenuListStyle::itemText);
        keepQss(&DefaultPopupMenuListStyle::itemHoverText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedText);
        keepQss(&DefaultPopupMenuListStyle::itemDisabledText);
        keepQss(&DefaultPopupMenuListStyle::itemSelectedBold);
        keepQss(&DefaultPopupMenuListStyle::separator);
        keepQss(&DefaultPopupMenuListStyle::groupTitleText);
        return merged;
    }

    ComboBox* m_owner = nullptr;
    ValueTransition m_borderTransition;
    InputSurfaceFillState m_backgroundFill;
    std::unique_ptr<SurfacePipeline> m_pipeline;
    PipelineEffectSync m_effectSync;
    std::unique_ptr<SurfaceEffects> m_effects;
    InputPaletteSync m_paletteSync;
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    ComboBoxDefaults m_defaults;
    ResolvedStyleV2 m_resolvedStyle;
    bool m_hasResolvedStyle = false;
    QPointer<QLineEdit> m_editor;
    QPointer<ComboListPopup> m_popup;
    QPointer<QCompleter> m_inlineCompleter;
    QCompleter::CompletionMode m_savedCompletionMode = QCompleter::PopupCompletion;
    QIcon m_arrowIcon;
    QSize m_arrowIconSize = QSize(14, 14);
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarAppearance> m_popupScrollBarStyle;
    QString m_popupScrollBarStyleSheet;
    int m_borderWidth = 1;
    int m_activeBorderWidth = 1;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    QEasingCurve::Type m_easingCurve = QEasingCurve::OutCubic;
    int m_arrowRightMargin = 10;
    int m_popupWidth = 0;
    Qt::Alignment m_popupAlign = Qt::AlignLeft;
    quint64 m_errorEpoch = 0;
    bool m_borderVisible = true;
    bool m_arrowVisible = true;
    bool m_itemIconHint = false;
    bool m_arrowIconHint = false;
    bool m_hasError = false;
    bool m_hovered = false;
    bool m_popupOpen = false;
    bool m_popupOnEdit = true;
    bool m_fitPopupItems = true;
    bool m_popupNavigation = false;
    bool m_preediting = false;
};

ComboBox::ComboBox(QWidget* parent)
    : ComboBox(InitMode::Standalone, parent)
{
}

ComboBox::ComboBox(InitMode initMode, QWidget* parent)
    : QComboBox(parent)
    , d(new Private(this))
{
    setFrame(false);
    setFocusPolicy(Qt::ClickFocus);
    QSizePolicy policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Preferred);
    setSizePolicy(policy);
    // Qt can deliver editable-combo keyboard events directly to the focus proxy.
    installEventFilter(this);
    setAttribute(Qt::WA_Hover, true);
    Q_INIT_RESOURCE(comboboxes);
    d->m_arrowIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/dropdown.svg"));

    ColorTransitionUtils::configure(d->m_borderTransition);
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_borderTransition.setEasingCurve(d->m_easingCurve);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    d->m_backgroundFill.setEasingCurve(d->m_easingCurve);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* current) {
        if (old == this || current == this || (old && isAncestorOf(old)) || (current && isAncestorOf(current)))
            refreshState();
    });
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (!d->m_fitPopupItems)
            updateGeometry();
    });
    if (initMode == InitMode::Standalone)
        initThemeBinding();
}

ComboBox::~ComboBox() {
    if (d && d->m_themeBinding) {
        delete d->m_themeBinding;
        d->m_themeBinding = nullptr;
    }
    disconnect(qApp, nullptr, this, nullptr);
    removeEventFilter(this);
    if (d->m_editor) {
        d->m_editor->removeEventFilter(this);
        disconnect(d->m_editor, nullptr, this, nullptr);
    }
    for (auto* popup : findChildren<ComboListPopup*>(QString(), Qt::FindDirectChildrenOnly))
        disconnect(popup, nullptr, this, nullptr);
}

void ComboBox::initThemeBinding() {
    if (d->m_themeBinding)
        return;

    WidgetThemeSpec spec;
    spec.typeChain = themeTypeChain();
    spec.supportedStates = kComboSupportedStates;
    spec.semanticBindings = themeSemanticBindings();
    spec.derivableProperties = QStringList{
        StylePropertyNames::backgroundColor(),
        StylePropertyNames::borderColor()
    };
    spec.autoDerivation = AutoDerivationConfig::forInput();

    d->m_themeBinding = new ThemeBinding(this, std::move(spec), d.get());
    SurfaceEffectsBridge::setThemeBinding(d->m_effects.get(), d->m_themeBinding);
    d->m_resolvedStyle = d->m_themeBinding->resolveStyleForCurrentOverrides();
    d->m_hasResolvedStyle = true;
    refreshState(true);
}

ThemeBinding* ComboBox::mutableThemeBinding() const {
    return d->m_themeBinding;
}

bool ComboBox::isApplyingTheme() const {
    return d->m_themeBinding && d->m_themeBinding->isApplying();
}

void ComboBox::recomputeLocalResolvedStyle(bool immediate) {
    d->recomputeLocalResolvedStyle(immediate);
}

QStringList ComboBox::themeTypeChain() const {
    return QStringList{QStringLiteral("ComboBox"), QStringLiteral("Input")};
}

QVector<SemanticPropertyBinding> ComboBox::themeSemanticBindings() const {
    const QStringList chain = themeTypeChain();
    return StyleResolverV2::standardComboBoxBindings(chain.isEmpty() ? QStringLiteral("ComboBox") : chain.first());
}

void ComboBox::captureComboThemeDefaults(WidgetStyleData&) const {
}

void ComboBox::applyComboThemeStyle(const ResolvedStyleV2&, const StyleDiffV2&, bool&, bool&) {
}

void ComboBox::onThemeContextChanged(ThemeContext*) {
}

void ComboBox::setComboBoxRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides(
            [&renderer](WidgetStyleData& overrides) {
                if (renderer)
                    overrides.setRenderer(RendererRef::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                else
                    overrides.setRenderer(RendererRef::none());
            },
            false);
    }

    const auto previous = comboBoxRenderer();
    d->m_renderer = renderer;
    if (previous != comboBoxRenderer()) {
        updateEditorMargins();
        updateGeometry();
        update();
    }
}

ComboBox::RendererPtr ComboBox::comboBoxRenderer() const {
    return d->m_renderer ? d->m_renderer : ComboBoxStylePainter::defaultRenderer();
}

void ComboBox::resetComboBoxRenderer() {
    setComboBoxRenderer({});
}

QString ComboBox::styleRole() const {
    return d->m_themeBinding ? d->m_themeBinding->role() : QString();
}

void ComboBox::setStyleRole(const QString& role) {
    if (!d->m_themeBinding)
        return;
    const QString previous = d->m_themeBinding->role();
    d->m_themeBinding->setRole(role);
    if (d->m_themeBinding->role() != previous && !isVisible())
        d->recomputeLocalResolvedStyle(true);
}

ThemeContext* ComboBox::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void ComboBox::setThemeContext(ThemeContext* context) {
    QPointer<ComboBox> selfGuard(this);
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
    if (!selfGuard)
        return;
    if (d->m_popup)
        d->m_popup->setThemeContext(context);
    if (selfGuard)
        onThemeContextChanged(context);
}

const ThemeBinding* ComboBox::themeBinding() const {
    return d->m_themeBinding;
}

const ResolvedStyleV2& ComboBox::resolvedStyle() const {
    return d->m_resolvedStyle;
}

StateSet ComboBox::currentStyleStates() const {
    StateSet raw;
    if (!isEnabled())
        raw |= StyleState::Disabled;
    if (d->m_hasError)
        raw |= StyleState::Error;
    if (isEditable() && lineEdit() && lineEdit()->isReadOnly())
        raw |= StyleState::ReadOnly;
    QWidget* focused = QApplication::focusWidget();
    if (d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused)))
        raw |= StyleState::Focus;
    if (d->m_hovered)
        raw |= StyleState::Hover;
    return ResolvedStyleV2::normalizeStates(raw, kComboSupportedStates);
}

SurfaceFill ComboBox::resolvedBackgroundFill(StateSet states) const {
    return d->resolveBackgroundForState(ResolvedStyleV2::normalizeStates(states, kComboSupportedStates));
}

QColor ComboBox::resolvedBorderColor(StateSet states) const {
    return d->resolveBorderForState(ResolvedStyleV2::normalizeStates(states, kComboSupportedStates));
}

qreal ComboBox::resolvedBorderWidth(StateSet states) const {
    return qreal(d->resolveBorderWidthForState(ResolvedStyleV2::normalizeStates(states, kComboSupportedStates)));
}

QColor ComboBox::resolvedTextColor(StateSet states) const {
    return d->resolveTextForState(ResolvedStyleV2::normalizeStates(states, kComboSupportedStates));
}

void ComboBox::setBackgroundFill(StateSet states, const SurfaceFill& fill) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized, fill](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(fill));
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::backgroundColor(),
                                               QVariant::fromValue(fill));
            },
            false);
        d->recomputeLocalResolvedStyle();
    }
}

void ComboBox::setBorderColor(StateSet states, const QColor& color) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized, color](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::borderColor(), color);
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::borderColor(), color);
            },
            false);
        d->recomputeLocalResolvedStyle();
    }
}

void ComboBox::setTextColor(StateSet states, const QColor& color) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized, color](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.setProperty(StylePropertyNames::textColor(), color);
                else
                    overrides.setStateProperty(normalized, StylePropertyNames::textColor(), color);
            },
            false);
        d->recomputeLocalResolvedStyle();
    }
}

void ComboBox::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<ComboBox> selfGuard(this);
    if (d->m_themeBinding) {
        if (hadEffectOverrides)
            d->m_themeBinding->markEffectsDirty();
        const bool hadOverrides = d->m_themeBinding->hasManagedProperties()
            || !d->m_themeBinding->explicitOverrides().isEmpty()
            || !d->m_themeBinding->explicitGlassOverrides().isEmpty();
        if (hadOverrides) {
            d->m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->markLocalDirty();
            d->m_themeBinding->syncNow(true);
        } else if (hadRenderer) {
            d->m_renderer.reset();
            updateEditorMargins();
            updateGeometry();
            update();
        }
        if (!selfGuard)
            return;
        if (!d->m_themeBinding->hasAppliedStyle())
            d->recomputeLocalResolvedStyle(true);
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle()))
        d->m_pipeline->clearThemeManagedEffects();
}

void ComboBox::clearBackgroundOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::backgroundColor());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::backgroundColor());
            },
            true);
    }
}

void ComboBox::clearBorderOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderColor());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::borderColor());
            },
            true);
    }
}

void ComboBox::clearTextOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::textColor());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::textColor());
            },
            true);
    }
}

void ComboBox::clearCornerRadiusOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::cornerRadius()); }, true);
    }
}

void ComboBox::clearBorderWidthOverride(StateSet states) {
    const StateSet normalized = ResolvedStyleV2::normalizeStates(states, kComboSupportedStates);
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [normalized](WidgetStyleData& overrides) {
                if (normalized.isEmpty())
                    overrides.clearProperty(StylePropertyNames::borderWidth());
                else
                    overrides.clearStateProperty(normalized, StylePropertyNames::borderWidth());
            },
            true);
    }
}

void ComboBox::clearContentPaddingOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::contentPadding()); }, true);
    }
}

void ComboBox::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::animationDuration()); }, true);
    }
}

void ComboBox::clearEasingCurveOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::easingCurve()); }, true);
    }
}

void ComboBox::clearItemIconHintOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::itemIconHint()); }, true);
    }
}

void ComboBox::clearArrowIconHintOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearProperty(StylePropertyNames::arrowIconHint()); }, true);
    }
}

void ComboBox::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](WidgetStyleData& overrides) { overrides.clearRenderer(); }, true);
    }
}

SurfaceEffects* ComboBox::effects() const {
    return d->m_effects.get();
}

bool ComboBox::addGroupTitle(const QString& text) {
    return insertGroupTitle(count(), text);
}

bool ComboBox::insertGroupTitle(int index, const QString& text) {
    auto* items = qobject_cast<QStandardItemModel*>(model());
    if (!items)
        return false;

    QStandardItem* root = rootModelIndex().isValid()
        ? items->itemFromIndex(rootModelIndex()) : items->invisibleRootItem();
    if (!root)
        return false;

    QList<QStandardItem*> row;
    for (int column = 0; column <= modelColumn(); ++column) {
        auto* item = new QStandardItem(column == modelColumn() ? text : QString());
        item->setData(QStringLiteral("groupTitle"), Qt::AccessibleDescriptionRole);
        item->setFlags(Qt::NoItemFlags);
        row.append(item);
    }

    // Do not let QComboBox select a heading when inserting into an empty model.
    const bool hadSelection = currentIndex() >= 0;
    QSignalBlocker blocker(this);
    if (hadSelection)
        blocker.unblock();
    root->insertRow(qBound(0, index, count()), row);
    if (!hadSelection)
        setCurrentIndex(-1);
    return true;
}

bool ComboBox::isGroupTitle(int index) const {
    return index >= 0 && index < count()
        && itemData(index, Qt::AccessibleDescriptionRole).toString() == QStringLiteral("groupTitle");
}

bool ComboBox::popupOnEdit() const {
    return d->m_popupOnEdit;
}

void ComboBox::setPopupOnEdit(bool enabled) {
    d->m_popupOnEdit = enabled;
    updateCompleter();
}

bool ComboBox::iconHint() const {
    return itemIconHint() && arrowIconHint();
}

void ComboBox::setIconHint(bool enabled) {
    setItemIconHint(enabled);
    setArrowIconHint(enabled);
}

bool ComboBox::itemIconHint() const {
    return d->m_itemIconHint;
}

void ComboBox::setItemIconHint(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::itemIconHint(), enabled);
            },
            false);
    }
    if (d->m_itemIconHint == enabled)
        return;
    d->m_itemIconHint = enabled;
    if (d->m_popup) {
        if (ThemeBinding* popupBinding = ThemeBinding::find(d->m_popup)) {
            popupBinding->editHostManagedProperties(
                [enabled](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::iconHint(), enabled);
                },
                true);
        } else {
            d->m_popup->setIconHint(enabled);
        }
    }
    update();
}

bool ComboBox::arrowIconHint() const {
    return d->m_arrowIconHint;
}

void ComboBox::setArrowIconHint(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::arrowIconHint(), enabled);
            },
            false);
    }
    if (d->m_arrowIconHint == enabled)
        return;
    d->m_arrowIconHint = enabled;
    update();
}

bool ComboBox::hasError() const {
    return d->m_hasError;
}

void ComboBox::setHasError(bool error) {
    if (d->m_hasError == error)
        return;
    d->m_hasError = error;
    const quint64 epoch = ++d->m_errorEpoch;
    QPointer<ComboBox> selfGuard(this);
    refreshState();
    if (!selfGuard || d->m_errorEpoch != epoch || d->m_hasError != error)
        return;
    emit hasErrorChanged(error);
}

QColor ComboBox::borderNormal() const {
    return resolvedBorderColor();
}

void ComboBox::setBorderNormal(const QColor& color) {
    setBorderColor(StateSet(), color);
}

QColor ComboBox::borderHover() const {
    return resolvedBorderColor(StateSet(StyleState::Hover));
}

void ComboBox::setBorderHover(const QColor& color) {
    setBorderColor(StateSet(StyleState::Hover), color);
}

QColor ComboBox::borderFocus() const {
    return resolvedBorderColor(StateSet(StyleState::Focus));
}

void ComboBox::setBorderFocus(const QColor& color) {
    setBorderColor(StateSet(StyleState::Focus), color);
}

QColor ComboBox::borderError() const {
    return resolvedBorderColor(StateSet(StyleState::Error));
}

void ComboBox::setBorderError(const QColor& color) {
    setBorderColor(StateSet(StyleState::Error), color);
}

QColor ComboBox::borderDisabled() const {
    return resolvedBorderColor(StateSet(StyleState::Disabled));
}

void ComboBox::setBorderDisabled(const QColor& color) {
    setBorderColor(StateSet(StyleState::Disabled), color);
}

QString ComboBox::backgroundNormal() const {
    return resolvedBackgroundFill().toCssString();
}

void ComboBox::setBackgroundNormal(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundNormal(fill);
}

void ComboBox::setBackgroundNormal(const QColor& color) {
    setBackgroundNormal(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void ComboBox::setBackgroundNormal(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(), fill);
}

QString ComboBox::backgroundHover() const {
    return resolvedBackgroundFill(StateSet(StyleState::Hover)).toCssString();
}

void ComboBox::setBackgroundHover(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundHover(fill);
}

void ComboBox::setBackgroundHover(const QColor& color) {
    setBackgroundHover(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void ComboBox::setBackgroundHover(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Hover), fill);
}

QString ComboBox::backgroundFocus() const {
    return resolvedBackgroundFill(StateSet(StyleState::Focus)).toCssString();
}

void ComboBox::setBackgroundFocus(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundFocus(fill);
}

void ComboBox::setBackgroundFocus(const QColor& color) {
    setBackgroundFocus(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void ComboBox::setBackgroundFocus(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Focus), fill);
}

QString ComboBox::backgroundError() const {
    return resolvedBackgroundFill(StateSet(StyleState::Error)).toCssString();
}

void ComboBox::setBackgroundError(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundError(fill);
}

void ComboBox::setBackgroundError(const QColor& color) {
    setBackgroundError(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void ComboBox::setBackgroundError(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Error), fill);
}

QString ComboBox::backgroundDisabled() const {
    return resolvedBackgroundFill(StateSet(StyleState::Disabled)).toCssString();
}

void ComboBox::setBackgroundDisabled(const QString& css) {
    bool ok = false;
    const SurfaceFill fill = SurfaceFill::fromCssString(css, &ok);
    if (ok)
        setBackgroundDisabled(fill);
}

void ComboBox::setBackgroundDisabled(const QColor& color) {
    setBackgroundDisabled(color.isValid() ? SurfaceFill::solid(color) : SurfaceFill::none());
}

void ComboBox::setBackgroundDisabled(const SurfaceFill& fill) {
    setBackgroundFill(StateSet(StyleState::Disabled), fill);
}

QColor ComboBox::textColor() const {
    return resolvedTextColor();
}

void ComboBox::setTextColor(const QColor& color) {
    setTextColor(StateSet(), color);
}

QColor ComboBox::disabledTextColor() const {
    return resolvedTextColor(StateSet(StyleState::Disabled));
}

void ComboBox::setDisabledTextColor(const QColor& color) {
    setTextColor(StateSet(StyleState::Disabled), color);
}

int ComboBox::borderWidth() const {
    return d->m_borderWidth;
}

void ComboBox::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::borderWidth(), qreal(clamped));
            },
            false);
        d->recomputeLocalResolvedStyle();
        return;
    }
    d->m_borderWidth = clamped;
    d->m_activeBorderWidth = clamped;
    updateEditorMargins();
    updateGeometry();
    update();
}

bool ComboBox::isBorderVisible() const {
    return d->m_borderVisible;
}

void ComboBox::setBorderVisible(bool visible) {
    if (d->m_borderVisible == visible)
        return;
    d->m_borderVisible = visible;
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::cornerRadius() const {
    return d->m_cornerRadius;
}

void ComboBox::setCornerRadius(int radius) {
    const int clamped = qMax(0, radius);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::cornerRadius(), clamped); },
            false);
        d->recomputeLocalResolvedStyle();
        return;
    }
    d->m_cornerRadius = clamped;
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::contentPadding() const {
    return d->m_contentPadding;
}

void ComboBox::setContentPadding(int padding) {
    const int clamped = qMax(0, padding);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) { overrides.setProperty(StylePropertyNames::contentPadding(), clamped); },
            false);
        d->recomputeLocalResolvedStyle();
        return;
    }
    const bool changed = d->m_contentPadding != clamped;
    d->m_contentPadding = clamped;
    updateEditorMargins();
    updateGeometry();
    update();
    if (changed)
        emit contentPaddingChanged(clamped);
}

int ComboBox::animationDuration() const {
    return d->m_animationDuration;
}

void ComboBox::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::animationDuration(), clamped);
            },
            false);
        d->recomputeLocalResolvedStyle(clamped == 0);
        return;
    }
    d->m_animationDuration = clamped;
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshState(true);
}

QEasingCurve::Type ComboBox::easingCurve() const {
    return d->m_easingCurve;
}

void ComboBox::setEasingCurve(QEasingCurve::Type curve) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [curve](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::easingCurve(), static_cast<int>(curve));
            },
            false);
        d->recomputeLocalResolvedStyle();
        return;
    }
    d->m_easingCurve = curve;
    d->m_borderTransition.setEasingCurve(curve);
    d->m_backgroundFill.setEasingCurve(curve);
}

QIcon ComboBox::arrowIcon() const {
    return d->m_arrowIcon;
}

void ComboBox::setArrowIcon(const QIcon& icon) {
    d->m_arrowIcon = icon;
    update();
}

QSize ComboBox::arrowIconSize() const {
    return d->m_arrowIconSize;
}

void ComboBox::setArrowIconSize(const QSize& size) {
    d->m_arrowIconSize = QSize(qMax(1, size.width()), qMax(1, size.height()));
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::arrowRightMargin() const {
    return d->m_arrowRightMargin;
}

void ComboBox::setArrowRightMargin(int margin) {
    d->m_arrowRightMargin = qMax(0, margin);
    updateEditorMargins();
    updateGeometry();
    update();
}

bool ComboBox::arrowVisible() const {
    return d->m_arrowVisible;
}

int ComboBox::popupWidth() const {
    return d->m_popupWidth;
}

void ComboBox::setPopupWidth(int width) {
    d->m_popupWidth = qMax(0, width);
}

bool ComboBox::fitPopupItems() const {
    return d->m_fitPopupItems;
}

void ComboBox::setFitPopupItems(bool enabled) {
    if (d->m_fitPopupItems == enabled)
        return;
    d->m_fitPopupItems = enabled;
    updateGeometry();
}

Qt::Alignment ComboBox::popupAlign() const {
    return d->m_popupAlign;
}

void ComboBox::setPopupAlign(Qt::Alignment align) {
    d->m_popupAlign = align;
}

DefaultPopupMenuStyle ComboBox::popupStyle() const {
    return d->m_popupStyle.value_or(DefaultPopupMenuStyle{});
}

void ComboBox::setPopupStyle(const DefaultPopupMenuStyle& style) {
    d->m_popupStyle = style;
    if (d->m_popup)
        d->m_popup->setPopupStyle(new DefaultPopupMenuStyle(style));
}

DefaultPopupMenuListStyle ComboBox::popupListStyle() const {
    if (d->m_popupListStyle)
        return *d->m_popupListStyle;

    DefaultPopupMenuListStyle style;
    style.checkedIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/checked.svg"));
    style.checkedIconAlignment = Qt::AlignRight;
    return style;
}

void ComboBox::setPopupListStyle(const DefaultPopupMenuListStyle& style) {
    d->m_popupListStyle = style;
    if (d->m_popup) {
        const QPointer<ComboBox> selfGuard(this);
        const QPointer<ComboListPopup> popup(d->m_popup);
        popup->setListStyle(new DefaultPopupMenuListStyle(style));
        if (!selfGuard || !popup || d->m_popup != popup)
            return;
        if (d->m_itemIconHint) {
            if (ThemeBinding* popupBinding = ThemeBinding::find(popup)) {
                popupBinding->editHostManagedProperties(
                    [](WidgetStyleData& props) {
                        props.setProperty(StylePropertyNames::iconHint(), true);
                    },
                    true);
            }
        }
    }
}

ScrollBarAppearance ComboBox::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarAppearance{});
}

void ComboBox::setPopupScrollBarStyle(const ScrollBarAppearance& style) {
    d->m_popupScrollBarStyle = style;
    if (d->m_popup)
        d->m_popup->setScrollBarStyle(style);
}

QString ComboBox::popupScrollBarStyleSheet() const {
    return d->m_popupScrollBarStyleSheet;
}

void ComboBox::setPopupScrollBarStyleSheet(const QString& styleSheet) {
    d->m_popupScrollBarStyleSheet = styleSheet;
    if (d->m_popup)
        d->m_popup->setScrollBarStyleSheet(styleSheet);
}

void ComboBox::setArrowVisible(bool visible) {
    d->m_arrowVisible = visible;
    updateEditorMargins();
    updateGeometry();
    update();
}

QSize ComboBox::sizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const QFontMetrics metrics(font());
    int contentWidth = 0;
    const auto measure = [&](const QString& text, const QIcon& icon) {
        int width = text.isEmpty() ? 0 : metrics.horizontalAdvance(text);
        if (!isEditable() && !icon.isNull())
            width += iconSize().width() + (text.isEmpty() ? 0 : 6);
        contentWidth = qMax(contentWidth, width);
    };

    if (d->m_fitPopupItems) {
        const QString currentLabel = displayText();
        const QIcon currentItemIcon = !isEditable() && currentIndex() >= 0 ? itemIcon(currentIndex()) : QIcon();
        measure(currentLabel, currentItemIcon);

        if (currentLabel.isEmpty() && isEditable() && lineEdit())
            measure(lineEdit()->placeholderText(), QIcon());
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
        else if (currentLabel.isEmpty() && !placeholderText().isEmpty())
            measure(placeholderText(), QIcon());
#endif

        const int itemCount = qMin(count(), 256);
        for (int row = 0; row < itemCount; ++row)
            measure(itemText(row), itemIcon(row));
    } else if (!isEditable() && currentIndex() >= 0 && !itemIcon(currentIndex()).isNull()) {
        contentWidth = iconSize().width();
    }

    const QMargins extra = rendererInsets();
    const int border = d->m_borderVisible ? 2 * d->m_activeBorderWidth : 0;
    const int width = contentWidth + 2 * d->m_contentPadding + arrowButtonWidth() + border
        + margins.left() + margins.right() + extra.left() + extra.right()
        + (d->m_fitPopupItems && contentWidth > 0 ? 4 : 0);
    const int requiredHeight = qMax(metrics.height(), d->m_arrowVisible ? d->m_arrowIconSize.height() : 0)
        + margins.top() + margins.bottom() + extra.top() + extra.bottom();
    const int height = qMax(QComboBox::sizeHint().height() + extra.top() + extra.bottom(), requiredHeight);
    return QSize(qMax(1, width), height);
}

QSize ComboBox::minimumSizeHint() const {
    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return {};
    }
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const QMargins extra = rendererInsets();
    const int border = d->m_borderVisible ? 2 * d->m_activeBorderWidth : 0;
    const int width = 2 * d->m_contentPadding + arrowButtonWidth() + border
        + margins.left() + margins.right() + extra.left() + extra.right();
    const int requiredHeight = qMax(QFontMetrics(font()).height(), d->m_arrowVisible ? d->m_arrowIconSize.height() : 0)
        + margins.top() + margins.bottom() + extra.top() + extra.bottom();
    const int height = qMax(QComboBox::minimumSizeHint().height() + extra.top() + extra.bottom(), requiredHeight);
    return QSize(qMax(1, width), height);
}

bool ComboBox::eventFilter(QObject* watched, QEvent* event) {
    if (isEditable() && (watched == lineEdit() || watched == this)) {
        if (event->type() == QEvent::InputMethod)
            d->m_preediting = !static_cast<QInputMethodEvent*>(event)->preeditString().isEmpty();
        if (watched == lineEdit() && event->type() == QEvent::MouseButtonRelease
            && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
            // Preserve the editor's cursor and selection handling before opening the popup.
            QTimer::singleShot(0, this, [this] {
                if (d->m_popupOnEdit && isEditable() && isEnabled() && lineEdit()
                    && lineEdit()->hasFocus() && !lineEdit()->isReadOnly() && !currentPopup())
                    showPopup();
            });
        }
        if (event->type() == QEvent::FocusOut) {
            d->m_preediting = false;
            QTimer::singleShot(0, this, [this] {
                if (lineEdit() && !lineEdit()->hasFocus() && currentPopup())
                    hidePopup();
            });
        }
        if (watched == lineEdit() && event->type() == QEvent::ReadOnlyChange)
            refreshState();
        if (event->type() == QEvent::KeyPress && d->m_popup) {
            const auto* key = static_cast<QKeyEvent*>(event);
            if (d->m_preediting)
                return false;
            if (key->key() == Qt::Key_Escape) {
                hidePopup();
                return true;
            }
            if (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down) {
                d->m_popupNavigation = true;
                d->m_popup->moveSelection(key->key() == Qt::Key_Down ? 1 : -1);
                return true;
            }
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
                if (d->m_popupNavigation) {
                    commitCurrentPopupItem();
                    return true;
                }
                hidePopup();
            } else if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
                hidePopup();
            }
        }
    }
    return QComboBox::eventFilter(watched, event);
}

void ComboBox::showPopup() {
    if (d->m_popup || !canShowPopup() || !isEnabled())
        return;

    if (d->m_themeBinding
        && d->m_themeBinding->ensureCurrentOutcome(true) == ThemeBinding::SyncOutcome::Destroyed) {
        return;
    }

    d->m_popupNavigation = false;
    auto* popup = createPopup();
    if (!popup)
        return;
    d->m_popup = popup;
    popup->effects()->setGlassBackdropOwner(this);
    if (d->m_themeBinding && d->m_themeBinding->explicitContext())
        popup->setThemeContext(d->m_themeBinding->explicitContext());
    if (d->m_pipeline->hasGlass() && d->m_effects->isGlassEnabled())
        popup->setInheritedGlassBase(d->m_effects->glassStyle());
    if (d->m_popupStyle)
        popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, popup->popupStyle())));
    if (d->m_popupListStyle)
        popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, popup->listStyle())));
    if (d->m_itemIconHint || d->m_resolvedStyle.hasProperty(StylePropertyNames::itemIconHint())
        || d->m_resolvedStyle.hasProperty(StylePropertyNames::iconHint())
        || (d->m_themeBinding && d->m_themeBinding->explicitOverrides().hasProperty(StylePropertyNames::itemIconHint()))) {
        if (ThemeBinding* popupBinding = ThemeBinding::find(popup)) {
            const bool hint = d->m_itemIconHint;
            popupBinding->editHostManagedProperties(
                [hint](WidgetStyleData& props) {
                    props.setProperty(StylePropertyNames::iconHint(), hint);
                },
                false);
        }
    }
    if (d->m_popupScrollBarStyle)
        popup->setScrollBarStyle(*d->m_popupScrollBarStyle);
    if (!d->m_popupScrollBarStyleSheet.isNull())
        popup->setScrollBarStyleSheet(d->m_popupScrollBarStyleSheet);

    // Synchronize popup theme against this anchor before measuring items and positioning.
    const QPointer<ComboBox> selfGuard(this);
    const QPointer<ComboListPopup> popupGuard(popup);
    if (ThemeBinding::ensureCurrentOutcome(popup, this, true) == ThemeBinding::SyncOutcome::Destroyed
        || !selfGuard || !popupGuard || d->m_popup != popupGuard) {
        return;
    }

    connect(popup, &ComboListPopup::modelIndexChosen, this, [this](const QModelIndex& index) {
        QPointer<ComboBox> guard(this);
        choosePopupIndex(index);
        if (!guard)
            return;
        emit activated(currentIndex());
        if (!guard)
            return;
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        emit textActivated(currentText());
        if (!guard)
            return;
#endif
        hidePopup();
    });
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), popup, [this, popup](int row) {
        popup->setCurrentModelIndex(model()->index(row, modelColumn(), rootModelIndex()));
    });
    connect(popup, &BasePopupDlg::closeRequested, this, [this, popup] {
        if (d->m_popup == popup) {
            d->m_popup = nullptr;
            d->m_popupOpen = false;
            popupClosed();
            refreshState();
        }
    });
    connect(popup, &QObject::destroyed, this, [this] {
        if (!d->m_popup) {
            d->m_popupOpen = false;
            refreshState();
        }
    });

    QPointer<ComboBox> guard(this);
    emit popupAboutToShow(popup);
    if (!guard || d->m_popup != popup)
        return;
    popup->view()->setIconSize(iconSize());
    popup->setItems(model(), popupRootModelIndex(), modelColumn(), currentIndex(), maxVisibleItems(), resolvedPopupWidth());
    configurePopup(popup);
    popup->moveToTargetBottom(this, d->m_popupAlign);
    d->m_popupOpen = true;
    refreshState();
    popup->show();
}

void ComboBox::hidePopup() {
    d->m_popupNavigation = false;
    if (d->m_popup) {
        ComboListPopup* popup = d->m_popup;
        d->m_popup = nullptr;
        popupClosed();
        popup->close();
    }
    d->m_popupOpen = false;
    refreshState();
}

QMargins ComboBox::rendererInsets() const {
    const auto renderer = comboBoxRenderer();
    ComboBoxLayoutOption option;
    initLayoutOption(option);
    return ComboBoxStylePainter::roundedInsets(ComboBoxStylePainter::contentInsets(option, *renderer));
}

QColor ComboBox::targetBorderColor() const {
    return resolvedBorderColor(currentStyleStates());
}

void ComboBox::refreshState(bool immediate) {
    const StateSet activeStates = currentStyleStates();
    const bool instant = immediate || !isVisible() || d->m_animationDuration == 0;

    const int nextBorderWidth = d->resolveBorderWidthForState(activeStates);
    if (d->m_activeBorderWidth != nextBorderWidth) {
        d->m_activeBorderWidth = nextBorderWidth;
        updateEditorMargins();
        updateGeometry();
    }

    ColorTransitionUtils::setTarget(d->m_borderTransition, d->resolveBorderForState(activeStates), instant);
    d->m_backgroundFill.setTargetFill(d->resolveBackgroundForState(activeStates), instant);
    updateEditorPalette();
}

void ComboBox::syncEditor() {
    updateCompleter();
    QLineEdit* editor = lineEdit();
    if (editor == d->m_editor)
        return;
    if (d->m_editor) {
        d->m_editor->removeEventFilter(this);
        disconnect(d->m_editor, &QLineEdit::textEdited, this, nullptr);
    }
    d->m_editor = editor;
    d->m_preediting = false;
    if (!d->m_editor)
        return;
    InputContextMenu::install(d->m_editor);
    d->m_editor->setFrame(false);
    d->m_editor->setAutoFillBackground(false);
    d->m_editor->installEventFilter(this);
    connect(editor, &QLineEdit::returnPressed, this, [this, editor = QPointer<QLineEdit>(editor)] {
        if (editor && editor == lineEdit() && !editor->isReadOnly())
            clearFocus();
    }, Qt::QueuedConnection);
    connect(d->m_editor.data(), &QLineEdit::textEdited, this, [this] {
        d->m_popupNavigation = false;
        // Run after textEdited handlers so derived controls can update their query first.
        QTimer::singleShot(0, this, [this] {
            if (d->m_popupOnEdit && isEditable() && isEnabled() && lineEdit()
                && lineEdit()->hasFocus() && !lineEdit()->isReadOnly() && !currentPopup())
                showPopup();
        });
    });
    updateEditorPalette();
    updateEditorMargins();
}

void ComboBox::updateCompleter() {
    QCompleter* current = completer();
    if (d->m_inlineCompleter && (!d->m_popupOnEdit || current != d->m_inlineCompleter)) {
        d->m_inlineCompleter->setCompletionMode(d->m_savedCompletionMode);
        d->m_inlineCompleter = nullptr;
    }
    if (d->m_popupOnEdit && current && !d->m_inlineCompleter) {
        d->m_inlineCompleter = current;
        d->m_savedCompletionMode = current->completionMode();
        current->setCompletionMode(QCompleter::InlineCompletion);
    }
}

void ComboBox::updateEditorPalette() {
    if (!d->m_editor)
        return;
    d->m_paletteSync.sync([this]() -> InputPaletteSync::Targets {
        const StateSet activeStates = currentStyleStates();
        return InputPaletteSync::Targets{
            d->resolveTextForState(activeStates.without(StyleState::Disabled)),
            d->resolveTextForState(activeStates | StyleState::Disabled)
        };
    });
}

void ComboBox::updateEditorMargins() {
    if (!d->m_editor)
        return;

    const int inset = d->m_borderVisible ? d->m_activeBorderWidth : 0;
    const QMargins margins = WidgetMarginUtils::contentMargins(*this);
    const QMargins extra = rendererInsets();
    QRect editorRect = rect().adjusted(qMax(inset, margins.left()) + extra.left(),
                                       qMax(inset, margins.top()) + extra.top(),
                                       -(qMax(inset, margins.right()) + extra.right()),
                                       -(qMax(inset, margins.bottom()) + extra.bottom()));
    const QRect buttonRect = arrowButtonRect();
    if (!buttonRect.isEmpty()) {
        if (layoutDirection() == Qt::RightToLeft)
            editorRect.setLeft(qMax(editorRect.left(), buttonRect.right() + 1));
        else
            editorRect.setRight(qMin(editorRect.right(), buttonRect.left() - 1));
    }

    d->m_editor->setGeometry(editorRect);
    d->m_editor->setTextMargins(d->m_contentPadding, 0, d->m_contentPadding, 0);
}

int ComboBox::arrowButtonWidth() const {
    return d->m_arrowVisible ? d->m_arrowIconSize.width() + d->m_arrowRightMargin : 0;
}

QRect ComboBox::arrowButtonRect() const {
    if (!d->m_arrowVisible)
        return QRect();

    const QMargins extra = rendererInsets();
    const QRect inner = WidgetMarginUtils::contentRect(*this).adjusted(
        extra.left(), extra.top(), -extra.right(), -extra.bottom());
    const int buttonWidth = qMin(inner.width(), arrowButtonWidth());
    if (buttonWidth <= 0 || inner.height() <= 0)
        return QRect();
    if (layoutDirection() == Qt::RightToLeft)
        return QRect(inner.left(), inner.top(), buttonWidth, inner.height());
    return QRect(inner.right() + 1 - buttonWidth, inner.top(), buttonWidth, inner.height());
}

void ComboBox::mousePressEvent(QMouseEvent* event) {
    if (isEditable() && event->button() == Qt::LeftButton && arrowButtonRect().contains(event->pos())) {
        event->accept();
        if (d->m_popup)
            hidePopup();
        else
            showPopup();
        return;
    }

    QComboBox::mousePressEvent(event);
}

bool ComboBox::event(QEvent* event) {
    const QEvent::Type eventType = event->type();
    if (eventType == QEvent::Enter)
        d->m_hovered = true;
    if (eventType == QEvent::Leave)
        d->m_hovered = false;

    QPointer<ComboBox> selfGuard(this);
    const bool handled = QComboBox::event(event);
    if (!selfGuard || !d)
        return handled;

    switch (eventType) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshState();
            break;
        case QEvent::ParentChange:
            ThemeManager::notifySubtreeTopologyChanged(this);
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            syncEditor();
            updateEditorPalette();
            if (!selfGuard)
                return handled;
            updateEditorMargins();
            updateGeometry();
            break;
        case QEvent::ContentsRectChange:
        case QEvent::LayoutDirectionChange:
            syncEditor();
            updateEditorMargins();
            updateGeometry();
            break;
        case QEvent::Resize:
        case QEvent::FontChange:
        case QEvent::LayoutRequest:
        case QEvent::Show:
            syncEditor();
            updateEditorMargins();
            break;
        default:
            break;
    }
    return handled;
}

void ComboBox::paintEvent(QPaintEvent*) {
    syncEditor();
    updateEditorMargins();

    const auto renderer = comboBoxRenderer();
    ComboBoxPaintOption option;
    initLayoutOption(option);
    option.contentInsets = ComboBoxStylePainter::contentInsets(option, *renderer);
    initPaintOption(option);

    QPainter painter(this);
    const ComboBoxPaintResources resources{*this, *d->m_pipeline, d->m_backgroundFill};
    ComboBoxStylePainter::draw(painter, option, *renderer, resources);
}

void ComboBox::initLayoutOption(ComboBoxLayoutOption& option) const {
    option.borderWidth = d->m_activeBorderWidth;
    option.borderVisible = d->m_borderVisible;
    option.cornerRadius = d->m_cornerRadius;
    option.contentPadding = d->m_contentPadding;
    option.editable = isEditable();
    option.arrowVisible = d->m_arrowVisible;
    option.arrowIconSize = d->m_arrowIconSize;
    option.arrowRightMargin = d->m_arrowRightMargin;
    option.iconSize = iconSize();
    option.font = font();
    option.direction = layoutDirection();
}

void ComboBox::initPaintOption(ComboBoxPaintOption& option) const {
    option.rect = QRectF(rect());
    option.contentRect = WidgetMarginUtils::contentRectF(*this);
    const StateSet activeStates = currentStyleStates();
    QWidget* focused = QApplication::focusWidget();
    const bool isFocused = d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused));
    option.state = ComboBoxStylePainter::resolveState(isEnabled(), d->m_hasError, isFocused, d->m_hovered);
    option.popupOpen = d->m_popupOpen;
    option.surface.border = animatedBorderColor();
    option.surface.drawBorder = d->m_borderVisible && d->m_activeBorderWidth > 0;
    option.content.icon = (!isEditable() && currentIndex() >= 0) ? itemIcon(currentIndex()) : QIcon();
    option.content.text = isEditable() ? QString() : displayText();
    option.content.textColor = d->resolveTextForState(activeStates);
    option.content.itemIconHint = d->m_itemIconHint;
    option.content.arrowIcon = d->m_arrowIcon;
    option.content.arrowIconHint = d->m_arrowIconHint;
    option.content.enabled = isEnabled();
}

QColor ComboBox::animatedBorderColor() const {
    return d->m_borderTransition.current().value<QColor>();
}

QColor ComboBox::animatedBackgroundColor() const {
    return d->m_backgroundFill.currentSolidColor();
}

ComboListPopup* ComboBox::currentPopup() const {
    return d->m_popup;
}

int ComboBox::resolvedPopupWidth() const {
    if (d->m_popupWidth > 0)
        return d->m_popupWidth;
    return d->m_fitPopupItems ? width() : 0;
}

bool ComboBox::editorIsComposing() const {
    return d->m_preediting;
}

void ComboBox::commitCurrentPopupItem() {
    if (!d->m_popup)
        return;

    const QPointer<ComboBox> guard(this);
    d->m_popup->triggerCurrentItem();
    if (guard && !d->m_popup)
        clearFocus();
}

ComboListPopup* ComboBox::createPopup() {
    return new ComboListPopup(this);
}

bool ComboBox::canShowPopup() const {
    return model()->rowCount(popupRootModelIndex()) > 0;
}

QString ComboBox::displayText() const {
    return currentText();
}

QModelIndex ComboBox::popupRootModelIndex() const {
    return rootModelIndex();
}

void ComboBox::choosePopupIndex(const QModelIndex& index) {
    setCurrentIndex(index.row());
}

void ComboBox::configurePopup(ComboListPopup* popup) {
    if (!isEditable())
        return;

    // Editable combos keep keyboard and IME input in their editor.
    popup->setWindowFlags((popup->windowFlags() & ~Qt::WindowFlags(Qt::WindowType_Mask)) | Qt::Tool | Qt::WindowDoesNotAcceptFocus);
    popup->setAttribute(Qt::WA_ShowWithoutActivating);
    popup->setFocusProxy(nullptr);
    popup->setFocusPolicy(Qt::NoFocus);
    popup->view()->setFocusPolicy(Qt::NoFocus);

    auto* dismissFilter = new PopupDismissFilter(popup, this);
    connect(dismissFilter, &PopupDismissFilter::dismissRequested, popup, &QWidget::close);
    connect(popup, &BasePopupDlg::closeRequested, dismissFilter, &PopupDismissFilter::stop);
}

void ComboBox::popupClosed() {
}

} // namespace animatedwidgets
