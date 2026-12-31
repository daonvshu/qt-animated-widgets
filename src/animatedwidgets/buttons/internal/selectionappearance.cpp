#include "animatedwidgets/buttons/internal/selectionappearance.h"

#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"
#include "animatedwidgets/utils/iconpainter.h"

#include <QEvent>
#include <QPainter>
#include <QPointer>
#include <QtMath>

#include <utility>

namespace animatedwidgets {

namespace {

constexpr int kDefaultAnimationDuration = 300;
constexpr bool kDefaultIconHint = false;
constexpr qreal kDefaultDisabledOpacity = 0.45;

} // namespace

SelectionAppearance::SelectionAppearance(QAbstractButton* owner, Config config)
    : m_owner(owner)
    , m_config(std::move(config))
    , m_supportedStates(StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
                        | StyleState::Focus | StyleState::Disabled)
    , m_animator(owner)
{
    m_owner->setAttribute(Qt::WA_Hover, true);
    QObject::connect(&m_animator, &CheckableIconAnimator::changed, m_owner, [owner = m_owner] {
        if (owner)
            owner->update();
    });

    m_themeBinding = new ThemeBinding(m_owner, buildSelectionSpec(m_config), this);
    if (!m_hasResolvedStyle) {
        m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
        m_hasResolvedStyle = true;
    }

    bool ignoredVisualChanged = false;
    bool ignoredDurationChanged = false;
    syncScalarPropertiesFromStyle(m_resolvedStyle, ignoredVisualChanged, ignoredDurationChanged);
    syncVisualAppearanceFromCachedStyle(false);
}

SelectionAppearance::~SelectionAppearance() {
    delete m_themeBinding;
    m_themeBinding = nullptr;
}

WidgetThemeSpec SelectionAppearance::buildSelectionSpec(const Config& config) {
    WidgetThemeSpec spec;
    spec.typeChain = config.typeChain.isEmpty()
        ? QStringList{QStringLiteral("Selection")}
        : config.typeChain;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed | StyleState::Checked
        | StyleState::Focus | StyleState::Disabled;
    const QString primaryType = spec.typeChain.first();
    spec.semanticBindings = StyleResolverV2::standardSelectionBindings(primaryType);
    spec.propertyFallbacks = config.supportsPartiallyChecked
        ? StyleResolverV2::standardSelectionPropertyFallbacks(primaryType)
        : QMap<QString, QString>{};
    // Selections do not apply button-background auto-derivation to indicator/text colors.
    spec.derivableProperties = QStringList{};
    spec.stateProperties = QStringList{
        StylePropertyNames::checkedIconColor(),
        StylePropertyNames::uncheckedIconColor(),
        StylePropertyNames::textColor()
    };
    if (config.supportsPartiallyChecked)
        spec.stateProperties.append(StylePropertyNames::partiallyCheckedIconColor());
    return spec;
}

QString SelectionAppearance::styleRole() const {
    return m_themeBinding ? m_themeBinding->role() : QString();
}

void SelectionAppearance::setStyleRole(const QString& role) {
    if (m_themeBinding)
        m_themeBinding->setRole(role);
}

ThemeContext* SelectionAppearance::themeContext() const {
    return m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
}

void SelectionAppearance::setThemeContext(ThemeContext* context) {
    if (m_themeBinding)
        m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* SelectionAppearance::themeBinding() const {
    return m_themeBinding;
}

const ResolvedStyleV2& SelectionAppearance::resolvedStyle() const {
    return m_resolvedStyle;
}

StateSet SelectionAppearance::currentInteractionStates() const {
    if (!m_owner)
        return {};
    StateSet states;
    if (!m_owner->isEnabled())
        states |= StyleState::Disabled;
    if (m_owner->isDown())
        states |= StyleState::Pressed;
    if (m_owner->hasFocus())
        states |= StyleState::Focus;
    if (m_hovered)
        states |= StyleState::Hover;
    return states;
}

int SelectionAppearance::currentAnimatorCheckState() const {
    if (m_config.checkStateProvider)
        return m_config.checkStateProvider();
    return (m_owner && m_owner->isChecked()) ? CheckableIconAnimator::Checked : CheckableIconAnimator::Unchecked;
}

StateSet SelectionAppearance::currentStyleStates() const {
    StateSet states = currentInteractionStates();
    // Qt::Checked and Qt::PartiallyChecked both match StyleState::Checked in V2 state resolution.
    if (currentAnimatorCheckState() != CheckableIconAnimator::Unchecked)
        states |= StyleState::Checked;
    return ResolvedStyleV2::normalizeStates(states, m_supportedStates);
}

QColor SelectionAppearance::resolvedCheckedIconColor(StateSet states) const {
    return m_resolvedStyle.checkedIconColor(states);
}

QColor SelectionAppearance::resolvedUncheckedIconColor(StateSet states) const {
    return m_resolvedStyle.uncheckedIconColor(states);
}

QColor SelectionAppearance::resolvedPartiallyCheckedIconColor(StateSet states) const {
    if (!m_config.supportsPartiallyChecked)
        return {};
    return m_resolvedStyle.partiallyCheckedIconColor(states);
}

QColor SelectionAppearance::resolvedTextColor(StateSet states) const {
    return m_resolvedStyle.textColor(states);
}

void SelectionAppearance::setColorOverride(const QString& propertyName, StateSet states, const QColor& color) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [propertyName, states, color](WidgetStyleData& overrides) {
                if (states.isEmpty()) {
                    if (color.isValid())
                        overrides.setProperty(propertyName, color);
                    else
                        overrides.clearProperty(propertyName);
                } else {
                    if (color.isValid())
                        overrides.setStateProperty(states, propertyName, color);
                    else
                        overrides.clearStateProperty(states, propertyName);
                }
            },
            false);
    }
    recomputeLocalResolvedStyle();
}

void SelectionAppearance::clearPropertyOverride(const QString& propertyName, StateSet states) {
    if (!m_themeBinding)
        return;
    m_themeBinding->editExplicitOverrides(
        [propertyName, states](WidgetStyleData& overrides) {
            if (states.isEmpty())
                overrides.clearProperty(propertyName);
            else
                overrides.clearStateProperty(states, propertyName);
        },
        true);
}

void SelectionAppearance::setCheckedIconColor(StateSet states, const QColor& color) {
    setColorOverride(StylePropertyNames::checkedIconColor(), states, color);
}

void SelectionAppearance::setUncheckedIconColor(StateSet states, const QColor& color) {
    setColorOverride(StylePropertyNames::uncheckedIconColor(), states, color);
}

void SelectionAppearance::setPartiallyCheckedIconColor(StateSet states, const QColor& color) {
    if (!m_config.supportsPartiallyChecked)
        return;
    setColorOverride(StylePropertyNames::partiallyCheckedIconColor(), states, color);
}

void SelectionAppearance::setTextColor(StateSet states, const QColor& color) {
    setColorOverride(StylePropertyNames::textColor(), states, color);
}

void SelectionAppearance::resetThemeOverrides() {
    if (m_themeBinding)
        m_themeBinding->resetExplicitOverrides();
}

void SelectionAppearance::clearCheckedIconColorOverride(StateSet states) {
    clearPropertyOverride(StylePropertyNames::checkedIconColor(), states);
}

void SelectionAppearance::clearUncheckedIconColorOverride(StateSet states) {
    clearPropertyOverride(StylePropertyNames::uncheckedIconColor(), states);
}

void SelectionAppearance::clearPartiallyCheckedIconColorOverride(StateSet states) {
    if (!m_config.supportsPartiallyChecked)
        return;
    clearPropertyOverride(StylePropertyNames::partiallyCheckedIconColor(), states);
}

void SelectionAppearance::clearTextColorOverride(StateSet states) {
    clearPropertyOverride(StylePropertyNames::textColor(), states);
}

void SelectionAppearance::clearAnimationDurationOverride() {
    clearPropertyOverride(StylePropertyNames::animationDuration(), {});
}

void SelectionAppearance::clearIconHintOverride() {
    clearPropertyOverride(StylePropertyNames::iconHint(), {});
}

QPixmap SelectionAppearance::icon(CheckableIconAnimator::State state) const {
    return m_animator.icon(state);
}

void SelectionAppearance::setIcon(CheckableIconAnimator::State state, const QPixmap& icon) {
    m_animator.setIcon(state, icon);
    if (m_owner)
        m_owner->updateGeometry();
}

void SelectionAppearance::setIcon(CheckableIconAnimator::State state, const QIcon& icon) {
    m_animator.setIcon(state, icon);
    if (m_owner)
        m_owner->updateGeometry();
}

bool SelectionAppearance::iconHint() const {
    return m_animator.iconHint();
}

void SelectionAppearance::setIconHint(bool enabled) {
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [enabled](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::iconHint(), enabled);
            },
            false);
    }
    recomputeLocalResolvedStyle();
}

bool SelectionAppearance::iconVisible() const {
    return m_iconVisible;
}

void SelectionAppearance::setIconVisible(bool visible) {
    if (m_iconVisible == visible)
        return;
    m_iconVisible = visible;
    if (m_owner) {
        m_owner->updateGeometry();
        m_owner->update();
    }
}

double SelectionAppearance::iconRotation() const {
    return m_iconRotation;
}

void SelectionAppearance::setIconRotation(double degrees) {
    if (!qIsFinite(degrees) || m_iconRotation == degrees)
        return;
    m_iconRotation = degrees;
    if (m_owner)
        m_owner->update();
}

bool SelectionAppearance::iconRotating() const {
    return m_iconSpin.isEnabled();
}

void SelectionAppearance::setIconRotating(bool rotating) {
    if (m_owner)
        m_iconSpin.setEnabled(*m_owner, rotating, m_iconVisible);
}

double SelectionAppearance::iconRotationSpeed() const {
    return m_iconSpin.speed();
}

void SelectionAppearance::setIconRotationSpeed(double revolutionsPerSecond) {
    m_iconSpin.setSpeed(revolutionsPerSecond);
}

QSize SelectionAppearance::iconSize() const {
    return m_animator.iconSize();
}

void SelectionAppearance::setIconSize(const QSize& size) {
    m_animator.setIconSize(size);
    if (m_owner)
        m_owner->updateGeometry();
}

int SelectionAppearance::iconSpacing() const {
    return m_iconSpacing;
}

void SelectionAppearance::setIconSpacing(int spacing) {
    const int clamped = qMax(0, spacing);
    if (m_iconSpacing == clamped)
        return;
    m_iconSpacing = clamped;
    if (m_owner) {
        m_owner->updateGeometry();
        m_owner->update();
    }
}

Qt::Alignment SelectionAppearance::contentAlignment() const {
    return m_contentAlignment;
}

void SelectionAppearance::setContentAlignment(Qt::Alignment alignment) {
    if (m_contentAlignment == alignment)
        return;
    m_contentAlignment = alignment;
    if (m_owner)
        m_owner->update();
}

int SelectionAppearance::animationDuration() const {
    return m_animator.duration();
}

void SelectionAppearance::setAnimationDuration(int duration) {
    const int clamped = qMax(0, duration);
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [clamped](WidgetStyleData& overrides) {
                overrides.setProperty(StylePropertyNames::animationDuration(), clamped);
            },
            false);
    }
    recomputeLocalResolvedStyle();
}

CheckableLayoutOptions SelectionAppearance::layoutOptions() const {
    CheckableLayoutOptions options;
    if (!m_owner)
        return options;
    options.indicatorSize = m_iconVisible ? m_animator.iconSize() : QSize(0, 0);
    options.spacing = m_iconVisible ? m_iconSpacing : 0;
    options.font = m_owner->font();
    options.text = m_owner->text();
    options.direction = m_owner->layoutDirection();
    options.alignment = m_contentAlignment;
    return options;
}

bool SelectionAppearance::ensureThemeCurrent(bool immediate) const {
    if (!m_themeBinding)
        return true;
    return m_themeBinding->ensureCurrentOutcome(immediate) != ThemeBinding::SyncOutcome::Destroyed;
}

bool SelectionAppearance::syncCheckStateIfOutOfSync(bool immediate) {
    const int actualState = currentAnimatorCheckState();
    if (m_animator.state() == actualState)
        return false;
    if (immediate)
        m_animator.setStateImmediate(actualState);
    else
        m_animator.setState(actualState);
    return true;
}

void SelectionAppearance::syncCheckState(int animatorState) {
    m_animator.setState(animatorState);
    refreshVisualState();
}

void SelectionAppearance::refreshVisualState() {
    syncVisualAppearanceFromCachedStyle(true);
}

void SelectionAppearance::ensureVisualStateFresh() {
    const bool checkStateCorrected = syncCheckStateIfOutOfSync(false);
    if (checkStateCorrected || !m_hasAppliedVisualStates || m_appliedVisualStates != currentStyleStates())
        syncVisualAppearanceFromCachedStyle(false);
}

void SelectionAppearance::handleEventBeforeBase(QEvent* event) {
    if (!event)
        return;
    if (event->type() == QEvent::Enter)
        m_hovered = true;
    else if (event->type() == QEvent::Leave)
        m_hovered = false;
}

void SelectionAppearance::handleEventAfterBase(QEvent::Type eventType) {
    if (!m_owner)
        return;
    switch (eventType) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
            refreshVisualState();
            break;
        case QEvent::Show: {
            const bool checkStateCorrected = syncCheckStateIfOutOfSync(true);
            if (checkStateCorrected || !m_hasAppliedVisualStates || m_appliedVisualStates != currentStyleStates())
                refreshVisualState();
            break;
        }
        case QEvent::ParentChange:
            if (m_themeBinding)
                ThemeManager::notifySubtreeTopologyChanged(m_owner);
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseMove:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
            if (!m_hasAppliedVisualStates || m_appliedVisualStates.contains(StyleState::Pressed) != m_owner->isDown())
                refreshVisualState();
            break;
        default:
            break;
    }
}

void SelectionAppearance::handleChangeEvent(QEvent::Type eventType) {
    if (!m_owner)
        return;
    switch (eventType) {
        case QEvent::EnabledChange:
            refreshVisualState();
            m_owner->updateGeometry();
            m_owner->update();
            break;
        case QEvent::FontChange:
        case QEvent::StyleChange:
        case QEvent::LayoutDirectionChange:
            m_owner->updateGeometry();
            m_owner->update();
            break;
        case QEvent::PaletteChange:
            m_owner->update();
            break;
        default:
            break;
    }
}

void SelectionAppearance::preparePaint() {
    m_iconSpin.setIconVisible(m_iconVisible);
    ensureVisualStateFresh();
}

void SelectionAppearance::paintIndicator(QPainter& painter, const QRectF& indicatorRect) {
    painter.save();
    IconPainter::rotateAroundCenter(painter, indicatorRect, m_iconSpin.angle(m_iconRotation));
    m_animator.paint(painter, indicatorRect, 1.0);
    painter.restore();
}

void SelectionAppearance::paintText(QPainter& painter, const QRectF& textRect) {
    if (!m_owner)
        return;

    QColor penColor;
    if (m_resolvedTextColor.isValid()) {
        penColor = m_resolvedTextColor;
        if (!m_owner->isEnabled() && !m_textHasExplicitDisabled)
            penColor.setAlphaF(penColor.alphaF() * effectiveDisabledOpacity());
    } else {
        const QPalette::ColorGroup group = m_owner->isEnabled() ? QPalette::Active : QPalette::Disabled;
        penColor = m_owner->palette().color(group, QPalette::ButtonText);
    }

    painter.setPen(penColor);
    painter.setFont(m_owner->font());
    const int textAlignment =
        Qt::AlignVCenter | (m_owner->layoutDirection() == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    painter.drawText(textRect, textAlignment, m_owner->text());
}

ThemeWidgetDefaults SelectionAppearance::captureThemeDefaults() const {
    ThemeWidgetDefaults defaults;
    defaults.style.setProperty(StylePropertyNames::animationDuration(), kDefaultAnimationDuration);
    defaults.style.setProperty(StylePropertyNames::iconHint(), kDefaultIconHint);
    return defaults;
}

qreal SelectionAppearance::effectiveDisabledOpacity() const {
    return qBound<qreal>(0.0,
                         m_resolvedStyle.effectiveCoefficients.disabledOpacity.value_or(kDefaultDisabledOpacity),
                         1.0);
}

void SelectionAppearance::syncScalarPropertiesFromStyle(const ResolvedStyleV2& style,
                                                        bool& visualChanged,
                                                        bool& durationChanged) {
    const int nextDuration = qMax(0, style.animationDuration(kDefaultAnimationDuration));
    if (m_animator.duration() != nextDuration) {
        m_animator.setDuration(nextDuration);
        durationChanged = true;
    }

    const bool nextIconHint = style.iconHint(kDefaultIconHint);
    if (m_animator.iconHint() != nextIconHint) {
        m_animator.setIconHint(nextIconHint);
        visualChanged = true;
    }
}

void SelectionAppearance::recomputeLocalResolvedStyle() {
    if (!m_themeBinding || !m_owner)
        return;

    m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
    m_hasResolvedStyle = true;

    bool visualChanged = false;
    bool durationChanged = false;
    syncScalarPropertiesFromStyle(m_resolvedStyle, visualChanged, durationChanged);
    syncVisualAppearanceFromCachedStyle(true);
    if (visualChanged && m_owner)
        m_owner->update();
}

void SelectionAppearance::syncVisualAppearanceFromCachedStyle(bool emitUpdate) {
    if (!m_owner)
        return;

    const bool checkStateCorrected = syncCheckStateIfOutOfSync(false);

    const StateSet interactionStates = currentInteractionStates();
    const StateSet uncheckedStates = ResolvedStyleV2::normalizeStates(interactionStates, m_supportedStates);
    const StateSet checkedStates = ResolvedStyleV2::normalizeStates(
        interactionStates | StyleState::Checked, m_supportedStates);
    const StateSet activeStates = currentStyleStates();

    const bool enabled = m_owner->isEnabled();
    const qreal disabledOpacity = effectiveDisabledOpacity();
    const bool hint = m_animator.iconHint();

    auto updateSlot = [&](CheckableIconAnimator::State animState,
                          const QString& propName,
                          StateSet queryStates) -> bool {
        const QColor color = m_resolvedStyle.property(propName, queryStates).value<QColor>();
        // Avoid double-dimming when the active tinted indicator color already targets Disabled explicitly.
        const bool explicitDisabled = !enabled && hint && color.isValid()
            && m_resolvedStyle.matchedStatesForProperty(propName, queryStates).contains(StyleState::Disabled);
        const qreal opacity = enabled ? 1.0 : (explicitDisabled ? 1.0 : disabledOpacity);
        return m_animator.setStateAppearance(animState, color, opacity);
    };

    bool visualChanged = false;
    visualChanged |= updateSlot(CheckableIconAnimator::Unchecked,
                                StylePropertyNames::uncheckedIconColor(), uncheckedStates);
    visualChanged |= updateSlot(CheckableIconAnimator::Checked,
                                StylePropertyNames::checkedIconColor(), checkedStates);
    if (m_config.supportsPartiallyChecked) {
        visualChanged |= updateSlot(CheckableIconAnimator::PartiallyChecked,
                                    StylePropertyNames::partiallyCheckedIconColor(), checkedStates);
    }

    const QColor nextTextColor = m_resolvedStyle.textColor(activeStates);
    const bool nextTextExplicitDisabled = !enabled && nextTextColor.isValid()
        && m_resolvedStyle.matchedStatesForProperty(StylePropertyNames::textColor(), activeStates)
               .contains(StyleState::Disabled);
    if (m_resolvedTextColor != nextTextColor || m_textHasExplicitDisabled != nextTextExplicitDisabled) {
        m_resolvedTextColor = nextTextColor;
        m_textHasExplicitDisabled = nextTextExplicitDisabled;
        visualChanged = true;
    }

    m_appliedVisualStates = activeStates;
    m_hasAppliedVisualStates = true;

    if (emitUpdate && (visualChanged || checkStateCorrected) && m_owner)
        m_owner->update();
}

AdapterApplyResult SelectionAppearance::applyResolvedStyle(const ResolvedStyleV2& target,
                                                           const StyleDiffV2& diff,
                                                           const StyleApplyOptions& options,
                                                           QString* /*errorOut*/) {
    QPointer<QAbstractButton> ownerGuard(m_owner);
    const bool firstApply = !m_hasResolvedStyle;
    const ResolvedStyleV2 previousStyle = m_resolvedStyle;
    m_resolvedStyle = target;
    m_hasResolvedStyle = true;

    bool visualChanged = false;
    bool durationChanged = false;
    if (options.forceFullSync || firstApply
        || diff.categories.testFlag(StyleChangeCategory::Geometry)
        || diff.categories.testFlag(StyleChangeCategory::Animation)
        || previousStyle != target) {
        syncScalarPropertiesFromStyle(target, visualChanged, durationChanged);
    }

    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    const bool stateRefreshNeeded = options.forceFullSync || firstApply
        || diff.categories.testFlag(StyleChangeCategory::Color)
        || diff.categories.testFlag(StyleChangeCategory::Fill)
        || diff.categories.testFlag(StyleChangeCategory::Geometry)
        || diff.categories.testFlag(StyleChangeCategory::Animation)
        || diff.statePlanChanged
        || previousStyle != target;

    if (stateRefreshNeeded) {
        syncVisualAppearanceFromCachedStyle(true);
        visualChanged = true;
    }

    if (!ownerGuard)
        return AdapterApplyResult::Destroyed;

    if (visualChanged)
        m_owner->update();

    return (visualChanged || durationChanged) ? AdapterApplyResult::Applied : AdapterApplyResult::Unchanged;
}

} // namespace animatedwidgets
