#include "animatedwidgets/comboboxes/combobox.h"
#include <memory>
#include <optional>
#include <QPointer>
#include <QCompleter>
#include "animatedwidgets/core/valuetransition.h"
#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/comboboxes/internal/comboboxstylepainter.h"
#include "animatedwidgets/effects/internal/pipelineglassutils.h"
#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glasssurface.h"
#include "animatedwidgets/inputs/internal/inputthemesync.h"
#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/theme/effectregistry.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"
#include "animatedwidgets/theme/rendererregistry.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/utils/inputcontextmenu.h"
#include "animatedwidgets/popups/internal/popupdismissfilter.h"

#include <QApplication>
#include <QAbstractItemView>
#include <QEvent>
#include <QFontMetrics>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>

#include "animatedwidgets/utils/colortransitionutils.h"
#include "animatedwidgets/utils/inputsurfacefillstate.h"
#include "animatedwidgets/utils/widgetmarginutils.h"
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QStyle>
#include <QTimer>

namespace animatedwidgets {

struct ComboBox::Private : public IThemeStyleAdapter {
    explicit Private(ComboBox* owner)
        : m_owner(owner)
        , m_borderTransition(owner)
        , m_backgroundFill(owner)
        , m_pipeline(std::make_unique<SurfacePipeline>(owner))
    {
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
        m_owner->refreshGlassBackdrop();
    }

    GlassSurface* ensureGlassInitialized() {
        return PipelineEffectSync::ensureGlassInitialized(m_pipeline.get(), m_themeBinding);
    }

    ResolvedStyle captureThemeDefaults() const override {
        InputThemeDefaultsInput input;
        input.backgroundFill = &m_backgroundFill;
        input.normalBorderColor = m_normalBorderColor;
        input.hoverBorderColor = m_hoverBorderColor;
        input.focusBorderColor = m_focusBorderColor;
        input.errorBorderColor = m_errorBorderColor;
        input.disabledBorderColor = m_disabledBorderColor;
        input.textColor = m_textColor;
        input.disabledTextColor = m_disabledTextColor;
        input.borderWidth = m_borderWidth;
        input.cornerRadius = m_cornerRadius;
        input.animationDuration = m_animationDuration;
        input.pipeline = m_pipeline.get();
        return InputThemeSync::captureDefaults(input);
    }

    AdapterApplyResult applyResolvedStyle(const ResolvedStyle& target, const StyleDiff& diff,
                                          bool immediate, bool forceFullSync,
                                          bool forceRendererRebind, bool forceEffectsRebind,
                                          QString* errorOut) override {
        const ThemeApplyContext applyCtx{
            target, diff, immediate, forceFullSync, forceRendererRebind, forceEffectsRebind, errorOut
        };
        bool rendererUpdated = false;
        RendererPtr nextRenderer = m_renderer;
        if (applyCtx.forceFullSync || applyCtx.forceRendererRebind || applyCtx.diff.renderer.has_value()) {
            if (applyCtx.target.renderer.isDefault()) {
                nextRenderer.reset();
                rendererUpdated = true;
            } else if (applyCtx.target.renderer.runtimeIdentity != 0) {
                if (m_explicitRenderer
                    && reinterpret_cast<quintptr>(m_explicitRenderer.data()) == applyCtx.target.renderer.runtimeIdentity) {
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
                const RendererPtr created = ctx->rendererRegistry().createComboBoxRenderer(
                    applyCtx.target.renderer, &ok, applyCtx.errorOut);
                if (!ownerGuard)
                    return AdapterApplyResult::Destroyed;
                if (!ok)
                    return AdapterApplyResult::PrecheckFailed;
                nextRenderer = created;
                rendererUpdated = true;
            }
        }

        const bool shouldSyncEffects =
            applyCtx.forceFullSync || applyCtx.forceEffectsRebind
            || applyCtx.diff.categories.testFlag(StyleChangeCategory::Effects);
        PipelineEffectSync::EffectSyncPlan effectPlan;
        if (shouldSyncEffects) {
            if (!m_effectSync.prepareSyncPlan(m_pipeline.get(), applyCtx.target.effects, effectRegistry(),
                                              &effectPlan, applyCtx.errorOut)) {
                return AdapterApplyResult::PrecheckFailed;
            }
        }

        QPointer<ComboBox> ownerGuard(m_owner);
        ThemeApplyChanges changes;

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

            InputThemeStateRefs stateRefs{
                m_backgroundFill, m_borderTransition, m_normalBorderColor, m_hoverBorderColor,
                m_focusBorderColor, m_errorBorderColor, m_disabledBorderColor, m_textColor,
                m_disabledTextColor, m_borderWidth, m_cornerRadius, m_animationDuration
            };
            InputThemeSync::applySurfaceFields(applyCtx, stateRefs, changes);

            if (applyCtx.forceFullSync || applyCtx.diff.categories.testFlag(StyleChangeCategory::Glass)) {
                if (PipelineEffectSync::applyGlass(m_pipeline.get(), applyCtx.target.glass, applyCtx.forceFullSync)) {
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

        if (changes.paletteChanged)
            m_owner->updateEditorPalette();
        if (changes.geometryChanged) {
            m_owner->updateEditorMargins();
            m_owner->updateGeometry();
        }
        if (changes.stateRefreshNeeded)
            m_owner->refreshState(applyCtx.immediate || !m_owner->isVisible() || m_animationDuration == 0);
        if (changes.glassChanged && m_popup) {
            m_popup->setInheritedGlassBase(m_owner->glassStyle());
            if (!ownerGuard)
                return AdapterApplyResult::Destroyed;
        }
        if (changes.visualChanged || changes.geometryChanged)
            m_owner->update();

        return changes.anyApplied() ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
    }

    static DefaultPopupMenuStyle mergePopupStyle(const DefaultPopupMenuStyle& target, const PopupMenuStyle* existing) {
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
    RendererPtr m_renderer;
    RendererPtr m_explicitRenderer;
    ThemeBinding* m_themeBinding = nullptr;
    QPointer<QLineEdit> m_editor;
    QPointer<ComboListPopup> m_popup;
    QPointer<QCompleter> m_inlineCompleter;
    QCompleter::CompletionMode m_savedCompletionMode = QCompleter::PopupCompletion;
    QColor m_normalBorderColor = QColor(QStringLiteral("#c8cdd5"));
    QColor m_hoverBorderColor = QColor(QStringLiteral("#8da3c0"));
    QColor m_focusBorderColor = QColor(QStringLiteral("#3478f6"));
    QColor m_errorBorderColor = QColor(QStringLiteral("#e5484d"));
    QColor m_disabledBorderColor = QColor(QStringLiteral("#d5dae0"));
    QColor m_textColor = QColor(QStringLiteral("#20242a"));
    QColor m_disabledTextColor = QColor(QStringLiteral("#9298a2"));
    QIcon m_arrowIcon;
    QSize m_arrowIconSize = QSize(14, 14);
    std::optional<DefaultPopupMenuStyle> m_popupStyle;
    std::optional<DefaultPopupMenuListStyle> m_popupListStyle;
    std::optional<ScrollBarStyle> m_popupScrollBarStyle;
    QString m_popupScrollBarStyleSheet;
    int m_borderWidth = 1;
    int m_cornerRadius = 6;
    int m_contentPadding = 10;
    int m_animationDuration = 300;
    int m_arrowRightMargin = 10;
    int m_popupWidth = 0;
    Qt::Alignment m_popupAlign = Qt::AlignLeft;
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
    d->m_borderTransition.setEasingCurve(QEasingCurve::OutCubic);
    connect(&d->m_borderTransition, &ValueTransition::valueChanged, this, [this] { update(); });
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* current) {
        if (old == this || current == this || (old && isAncestorOf(old)) || (current && isAncestorOf(current)))
            refreshState();
    });
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (!d->m_fitPopupItems)
            updateGeometry();
    });
    refreshState(true);
    d->m_themeBinding = new ThemeBinding(this, StyleSelector::make(QStringLiteral("combobox")), d.get());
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

void ComboBox::setComboBoxRenderer(const RendererPtr& renderer) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_explicitRenderer = renderer;
        d->m_themeBinding->editExplicitOverrides(
            [&renderer](StyleRulePatch& patch) {
                if (renderer) {
                    patch.setRenderer(
                        RendererSpec::runtimeHandle(reinterpret_cast<quintptr>(renderer.data())));
                } else {
                    patch.setRenderer(RendererSpec::defaultRenderer());
                }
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
    if (d->m_themeBinding)
        d->m_themeBinding->setRole(role);
}

ThemeContext* ComboBox::themeContext() const {
    return d->m_themeBinding ? d->m_themeBinding->context() : &ThemeContext::defaultContext();
}

void ComboBox::setThemeContext(ThemeContext* context) {
    if (d->m_themeBinding)
        d->m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* ComboBox::themeBinding() const {
    return d->m_themeBinding;
}

void ComboBox::resetThemeOverrides() {
    const bool hadRenderer = !d->m_explicitRenderer.isNull();
    d->m_explicitRenderer.reset();
    const bool hadEffectOverrides = d->m_effectSync.resetAllOverrides(d->m_pipeline.get());
    QPointer<ComboBox> selfGuard(this);
    if (d->m_themeBinding) {
        if (hadEffectOverrides)
            d->m_themeBinding->markEffectsDirty();
        const bool hadPatchOverrides = !d->m_themeBinding->explicitOverrides().isEmpty();
        if (hadPatchOverrides) {
            d->m_themeBinding->resetExplicitOverrides();
        } else if ((hadRenderer || hadEffectOverrides) && d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->markLocalDirty();
            d->m_themeBinding->syncNow(true);
        }
        if (!selfGuard)
            return;
    }
    if (hadEffectOverrides && (!d->m_themeBinding || !d->m_themeBinding->hasAppliedStyle())) {
        const QVector<VisualEffect*> current = d->m_pipeline->effects();
        for (VisualEffect* effect : current) {
            if (effect && d->m_pipeline->isThemeManagedEffect(effect->effectId()))
                d->m_pipeline->removeThemeManagedEffect(effect->effectId());
        }
    }
}

void ComboBox::clearCornerRadiusOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().cornerRadius = StylePatchValue<int>::inherit(); }, true);
    }
}

void ComboBox::clearBorderWidthOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().borderWidth = StylePatchValue<qreal>::inherit(); }, true);
    }
}

void ComboBox::clearAnimationDurationOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.surface().animationDuration = StylePatchValue<int>::inherit(); }, true);
    }
}

void ComboBox::clearGlassOverride() {
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.glass() = GlassPatch{}; }, true);
    }
}

void ComboBox::clearRendererOverride() {
    d->m_explicitRenderer.reset();
    if (d->m_themeBinding) {
        d->m_themeBinding->editExplicitOverrides(
            [](StyleRulePatch& patch) { patch.renderer() = PatchValue<RendererSpec>::inherit(); }, true);
    }
}

void ComboBox::resetEffectOverrides(const QString& effectId) {
    const bool cleared = d->m_effectSync.resetEffectOverrides(d->m_pipeline.get(), effectId);
    QPointer<ComboBox> selfGuard(this);
    if (d->m_themeBinding && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty() || cleared)) {
        if (cleared)
            d->m_themeBinding->markEffectsDirty();
        if (d->m_themeBinding->hasAppliedStyle()) {
            d->m_themeBinding->syncNow(true);
            return;
        }
        if (d->m_themeBinding->isDirty()) {
            const ThemeBinding::SyncOutcome outcome = d->m_themeBinding->syncNow(true);
            if (outcome == ThemeBinding::SyncOutcome::Destroyed || !selfGuard)
                return;
            if (d->m_themeBinding->hasAppliedStyle())
                return;
        }
    }
    if (cleared && d->m_pipeline && d->m_pipeline->isThemeManagedEffect(effectId))
        d->m_pipeline->removeThemeManagedEffect(effectId);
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
    if (d->m_itemIconHint == enabled)
        return;
    d->m_itemIconHint = enabled;
    if (d->m_popup)
        d->m_popup->setIconHint(enabled);
    update();
}

bool ComboBox::arrowIconHint() const {
    return d->m_arrowIconHint;
}

void ComboBox::setArrowIconHint(bool enabled) {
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
    refreshState();
    emit hasErrorChanged(error);
}

QColor ComboBox::borderNormal() const {
    return d->m_normalBorderColor;
}

void ComboBox::setBorderNormal(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.normal = color; }, false);
    }
    d->m_normalBorderColor = color;
    refreshState();
}

QColor ComboBox::borderHover() const {
    return d->m_hoverBorderColor;
}

void ComboBox::setBorderHover(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.hover = color; }, false);
    }
    d->m_hoverBorderColor = color;
    refreshState();
}

QColor ComboBox::borderFocus() const {
    return d->m_focusBorderColor;
}

void ComboBox::setBorderFocus(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.pressed = color; }, false);
    }
    d->m_focusBorderColor = color;
    refreshState();
}

QColor ComboBox::borderError() const {
    return d->m_errorBorderColor;
}

void ComboBox::setBorderError(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.checked = color; }, false);
    }
    d->m_errorBorderColor = color;
    refreshState();
}

QColor ComboBox::borderDisabled() const {
    return d->m_disabledBorderColor;
}

void ComboBox::setBorderDisabled(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().border.disabled = color; }, false);
    }
    d->m_disabledBorderColor = color;
    refreshState();
}

QString ComboBox::backgroundNormal() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Normal);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.normal = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Normal, fill))
        refreshState();
}

QString ComboBox::backgroundHover() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Hover);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.hover = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Hover, fill))
        refreshState();
}

QString ComboBox::backgroundFocus() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Focus);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.pressed = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Focus, fill))
        refreshState();
}

QString ComboBox::backgroundError() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Error);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.checked = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Error, fill))
        refreshState();
}

QString ComboBox::backgroundDisabled() const {
    return d->m_backgroundFill.css(InputSurfaceFillState::State::Disabled);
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
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [fill](StyleRulePatch& patch) { patch.surface().background.disabled = fill; }, false);
    }
    if (d->m_backgroundFill.setFill(InputSurfaceFillState::State::Disabled, fill))
        refreshState();
}

QColor ComboBox::textColor() const {
    return d->m_textColor;
}

void ComboBox::setTextColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.normal = color; }, false);
    }
    d->m_textColor = color;
    updateEditorPalette();
    update();
}

QColor ComboBox::disabledTextColor() const {
    return d->m_disabledTextColor;
}

void ComboBox::setDisabledTextColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.surface().content.disabled = color; }, false);
    }
    d->m_disabledTextColor = color;
    updateEditorPalette();
    update();
}

int ComboBox::borderWidth() const {
    return d->m_borderWidth;
}

void ComboBox::setBorderWidth(int width) {
    const int clamped = qMax(0, width);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().borderWidth = qreal(clamped); }, false);
    }
    d->m_borderWidth = clamped;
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
            [clamped](StyleRulePatch& patch) { patch.surface().cornerRadius = clamped; }, false);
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
    d->m_contentPadding = qMax(0, padding);
    updateEditorMargins();
    updateGeometry();
    update();
}

int ComboBox::animationDuration() const {
    return d->m_animationDuration;
}

void ComboBox::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.surface().animationDuration = clamped; }, false);
    }
    d->m_animationDuration = clamped;
    d->m_borderTransition.setDuration(d->m_animationDuration);
    d->m_backgroundFill.setAnimationDuration(d->m_animationDuration);
    if (d->m_animationDuration == 0)
        refreshState(true);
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
        popup->setIconHint(d->m_itemIconHint);
    }
}

ScrollBarStyle ComboBox::popupScrollBarStyle() const {
    return d->m_popupScrollBarStyle.value_or(ScrollBarStyle{});
}

void ComboBox::setPopupScrollBarStyle(const ScrollBarStyle& style) {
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

GlassStyle ComboBox::glassStyle() const {
    return PipelineGlassUtils::glassStyle(d->m_pipeline.get());
}

void ComboBox::setGlassStyle(const GlassStyle& style) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const ResolvedGlass sanitized = PipelineEffectSync::sanitizedResolvedGlass(style);
        d->m_themeBinding->editExplicitOverrides(
            [sanitized](StyleRulePatch& patch) { patch.glass() = GlassPatch::replace(sanitized); }, false);
    }
    PipelineGlassUtils::setGlassStyle(d->m_pipeline.get(), style);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(style);
}

bool ComboBox::isGlassEnabled() const {
    return PipelineGlassUtils::isGlassEnabled(d->m_pipeline.get());
}

void ComboBox::setGlassEnabled(bool enabled) {
    const bool needsInitialSync =
        enabled && !d->m_pipeline->hasGlass()
        && d->m_themeBinding && !d->m_themeBinding->isApplying()
        && (d->m_themeBinding->hasAppliedStyle() || d->m_themeBinding->isDirty());
    QPointer<ComboBox> selfGuard(this);
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().enabled = enabled; },
            needsInitialSync);
        if (!selfGuard)
            return;
    }
    if (!enabled && !d->m_pipeline->hasGlass())
        return;
    if (!(needsInitialSync && d->m_pipeline->hasGlass() && d->m_pipeline->isGlassEnabled() == enabled)) {
        GlassSurface* glass = d->ensureGlassInitialized();
        if (!glass)
            return;
        glass->setEnabled(enabled);
    }
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

double ComboBox::glassBlurRadius() const {
    return PipelineGlassUtils::blurRadius(d->m_pipeline.get());
}

void ComboBox::setGlassBlurRadius(double radius) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassBlurRadius(radius);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().blurRadius = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(radius + 1.0, GlassStyle{}.blurRadius + 1.0))
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBlurRadius(radius);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

double ComboBox::glassDownsampleRatio() const {
    return PipelineGlassUtils::downsampleRatio(d->m_pipeline.get());
}

void ComboBox::setGlassDownsampleRatio(double ratio) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassDownsampleRatio(ratio);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().downsampleRatio = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(ratio + 1.0, GlassStyle{}.downsampleRatio + 1.0))
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setDownsampleRatio(ratio);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

QColor ComboBox::glassTint() const {
    return PipelineGlassUtils::tint(d->m_pipeline.get());
}

void ComboBox::setGlassTint(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().tint = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.tint)
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setTint(color);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

double ComboBox::glassSaturation() const {
    return PipelineGlassUtils::saturation(d->m_pipeline.get());
}

void ComboBox::setGlassSaturation(double saturation) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassSaturation(saturation);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().saturation = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(saturation + 1.0, GlassStyle{}.saturation + 1.0))
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setSaturation(saturation);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

double ComboBox::glassBrightness() const {
    return PipelineGlassUtils::brightness(d->m_pipeline.get());
}

void ComboBox::setGlassBrightness(double brightness) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassBrightness(brightness);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().brightness = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(brightness + 1.0, GlassStyle{}.brightness + 1.0))
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setBrightness(brightness);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

double ComboBox::glassHue() const {
    return PipelineGlassUtils::hueDegrees(d->m_pipeline.get());
}

void ComboBox::setGlassHue(double degrees) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        const qreal clamped = PipelineEffectSync::clampGlassHueDegrees(degrees);
        d->m_themeBinding->editExplicitOverrides(
            [clamped](StyleRulePatch& patch) { patch.glass().hueDegrees = clamped; }, false);
    }
    if (!d->m_pipeline->hasGlass() && qFuzzyCompare(degrees + 1.0, GlassStyle{}.hueDegrees + 1.0))
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setHueDegrees(degrees);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

bool ComboBox::glassEdgeHighlight() const {
    return PipelineGlassUtils::edgeHighlight(d->m_pipeline.get());
}

void ComboBox::setGlassEdgeHighlight(bool enabled) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [enabled](StyleRulePatch& patch) { patch.glass().edgeHighlight = enabled; }, false);
    }
    if (!d->m_pipeline->hasGlass() && enabled == GlassStyle{}.edgeHighlight)
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlight(enabled);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

QColor ComboBox::glassEdgeHighlightColor() const {
    return PipelineGlassUtils::edgeHighlightColor(d->m_pipeline.get());
}

void ComboBox::setGlassEdgeHighlightColor(const QColor& color) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [color](StyleRulePatch& patch) { patch.glass().edgeHighlightColor = color; }, false);
    }
    if (!d->m_pipeline->hasGlass() && color == GlassStyle{}.edgeHighlightColor)
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setEdgeHighlightColor(color);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

bool ComboBox::isGlassRealtime() const {
    return PipelineGlassUtils::isRealtime(d->m_pipeline.get());
}

void ComboBox::setGlassRealtime(bool realtime) {
    if (d->m_themeBinding && !d->m_themeBinding->isApplying()) {
        d->m_themeBinding->editExplicitOverrides(
            [realtime](StyleRulePatch& patch) { patch.glass().realtime = realtime; }, false);
    }
    if (!d->m_pipeline->hasGlass() && realtime == GlassStyle{}.realtime)
        return;
    GlassSurface* glass = d->ensureGlassInitialized();
    if (!glass)
        return;
    glass->setRealtime(realtime);
    if (d->m_popup)
        d->m_popup->setInheritedGlassBase(glassStyle());
}

GlassSurface* ComboBox::glassSurface() const {
    return d->ensureGlassInitialized();
}

SurfacePipeline* ComboBox::surfacePipeline() const {
    return d->m_pipeline.get();
}

void ComboBox::refreshGlassBackdrop() {
    PipelineGlassUtils::refreshBackdrop(d->m_pipeline.get());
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
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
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
    const int border = d->m_borderVisible ? 2 * d->m_borderWidth : 0;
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
    popup->setGlassBackdropOwner(this);
    if (d->m_themeBinding && d->m_themeBinding->explicitContext())
        popup->setThemeContext(d->m_themeBinding->explicitContext());
    if (d->m_pipeline->hasGlass() && isGlassEnabled())
        popup->setInheritedGlassBase(glassStyle());
    if (d->m_popupStyle)
        popup->setPopupStyle(new DefaultPopupMenuStyle(Private::mergePopupStyle(*d->m_popupStyle, popup->popupStyle())));
    if (d->m_popupListStyle)
        popup->setListStyle(new DefaultPopupMenuListStyle(Private::mergePopupListStyle(*d->m_popupListStyle, popup->listStyle())));
    popup->setIconHint(d->m_itemIconHint);
    if (d->m_popupScrollBarStyle)
        popup->setScrollBarStyle(*d->m_popupScrollBarStyle);
    if (!d->m_popupScrollBarStyleSheet.isNull())
        popup->setScrollBarStyleSheet(d->m_popupScrollBarStyleSheet);
    // Synchronize popup theme against this anchor before measuring items and positioning (§5.2).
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
    if (!isEnabled())
        return d->m_disabledBorderColor;
    if (d->m_hasError)
        return d->m_errorBorderColor;
    QWidget* focused = QApplication::focusWidget();
    if (d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused)))
        return d->m_focusBorderColor;
    if (d->m_hovered)
        return d->m_hoverBorderColor;
    return d->m_normalBorderColor;
}

void ComboBox::refreshState(bool immediate) {
    ColorTransitionUtils::setTarget(d->m_borderTransition, targetBorderColor(), immediate || !isVisible());
    QWidget* focused = QApplication::focusWidget();
    const bool isFocused = d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused));
    d->m_backgroundFill.refresh(isEnabled(), d->m_hasError, isFocused, d->m_hovered, immediate);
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
    QPalette colors = d->m_editor->palette();
    const QColor transparent(0, 0, 0, 0);
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled})
        colors.setColor(group, QPalette::Base, transparent);
    colors.setColor(QPalette::Active, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Inactive, QPalette::Text, d->m_textColor);
    colors.setColor(QPalette::Disabled, QPalette::Text, d->m_disabledTextColor);
    d->m_editor->setPalette(colors);
}

void ComboBox::updateEditorMargins() {
    if (!d->m_editor)
        return;

    const int inset = d->m_borderVisible ? d->m_borderWidth : 0;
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
    if (event->type() == QEvent::Enter)
        d->m_hovered = true;
    if (event->type() == QEvent::Leave)
        d->m_hovered = false;

    const bool handled = QComboBox::event(event);
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
            refreshState();
            break;
        case QEvent::StyleChange:
        case QEvent::Polish:
            syncEditor();
            updateEditorPalette();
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
    option.borderWidth = d->m_borderWidth;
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
    QWidget* focused = QApplication::focusWidget();
    const bool isFocused = d->m_popupOpen || hasFocus() || (focused && isAncestorOf(focused));
    option.state = ComboBoxStylePainter::resolveState(isEnabled(), d->m_hasError, isFocused, d->m_hovered);
    option.popupOpen = d->m_popupOpen;
    option.surface.border = animatedBorderColor();
    option.surface.drawBorder = d->m_borderVisible;
    option.content.icon = (!isEditable() && currentIndex() >= 0) ? itemIcon(currentIndex()) : QIcon();
    option.content.text = isEditable() ? QString() : displayText();
    option.content.textColor = isEnabled() ? d->m_textColor : d->m_disabledTextColor;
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
