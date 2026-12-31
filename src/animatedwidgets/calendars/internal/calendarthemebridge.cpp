#include "animatedwidgets/calendars/internal/calendarthemebridge.h"

#include "animatedwidgets/calendars/calendartimeselector.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/popups/basepopupdlg.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themecontext.h"
#include "animatedwidgets/theme/thememanager.h"

#include <QHash>
#include <QWidget>
#include <QtMath>

namespace animatedwidgets {

namespace {

QHash<const QWidget*, CalendarSelectorThemeAdapter*>& selectorAdapterRegistry() {
    static QHash<const QWidget*, CalendarSelectorThemeAdapter*> registry;
    return registry;
}

QColor extractSolidColor(const SurfaceFill& fill, const QColor& fallback) {
    if (fill.type() == SurfaceFill::Type::Solid && fill.solidColor().isValid())
        return fill.solidColor();
    if (fill.type() == SurfaceFill::Type::None)
        return Qt::transparent;
    return fallback;
}

} // namespace

WidgetThemeSpec CalendarThemeBridge::buildSelectorSpec() {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("Calendar")};
    spec.handlesShadowBuiltIn = false;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Selected | StyleState::Disabled;
    spec.semanticBindings = StyleResolverV2::standardCalendarBindings(QStringLiteral("Calendar"));
    spec.derivableProperties = QStringList{};
    return spec;
}

WidgetThemeSpec CalendarThemeBridge::buildPopupSpec() {
    WidgetThemeSpec spec;
    spec.typeChain = QStringList{QStringLiteral("Calendar"), QStringLiteral("Popup"), QStringLiteral("ShadowWidget")};
    spec.handlesShadowBuiltIn = true;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Selected | StyleState::Disabled;
    spec.semanticBindings = StyleResolverV2::standardCalendarBindings(QStringLiteral("Calendar"));
    spec.derivableProperties = QStringList{};
    return spec;
}

void CalendarThemeBridge::captureDefaults(const CalendarAppearance& appearance,
                                          bool isPopup,
                                          ThemeWidgetDefaults& defaults) {
    const QColor baseBg = isPopup ? appearance.popupBackground : appearance.background;
    const QColor baseBorder = isPopup ? appearance.popupBorder : appearance.border;
    const int baseBorderWidth = isPopup ? appearance.popupBorderWidth : appearance.borderWidth;
    const int baseRadius = isPopup ? appearance.popupCornerRadius : appearance.cornerRadius;

    defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                               QVariant::fromValue(baseBg.isValid() ? SurfaceFill::solid(baseBg) : SurfaceFill::none()));
    defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(SurfaceFill::solid(appearance.dateHoverBackground)));
    defaults.style.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(SurfaceFill::solid(appearance.dateSelectedBackground)));
    defaults.style.setProperty(StylePropertyNames::borderColor(), baseBorder);
    defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(baseBorderWidth));
    defaults.style.setProperty(StylePropertyNames::cornerRadius(), baseRadius);
    defaults.style.setProperty(StylePropertyNames::textColor(), appearance.content);
    defaults.style.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor(),
                                    appearance.dateSelectedContent);
    defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(),
                                    appearance.disabledContent);
    defaults.style.setProperty(StylePropertyNames::adjacentMonthTextColor(), appearance.adjacentMonthContent);
    defaults.style.setProperty(StylePropertyNames::weekdayBackgroundColor(), appearance.weekdayBackground);
    defaults.style.setProperty(StylePropertyNames::weekdayTextColor(), appearance.weekdayContent);
    defaults.style.setProperty(StylePropertyNames::rangeBackgroundColor(), appearance.dateRangeBackground);
    defaults.style.setProperty(StylePropertyNames::todayBorderColor(), appearance.todayBorder);
    defaults.style.setProperty(StylePropertyNames::todayBorderWidth(), appearance.todayBorderWidth);
    defaults.style.setProperty(StylePropertyNames::dateCornerRadius(), appearance.dateCornerRadius);
    defaults.style.setProperty(StylePropertyNames::navigationColor(), appearance.navigationContent);
    defaults.style.setProperty(StylePropertyNames::navigationHoverColor(), appearance.navigationHoverContent);
    defaults.style.setProperty(StylePropertyNames::actionBackgroundColor(), appearance.actionBackground);
    defaults.style.setProperty(StylePropertyNames::actionTextColor(), appearance.actionContent);
    defaults.style.setProperty(StylePropertyNames::separatorColor(), appearance.separator);
    defaults.style.setProperty(StylePropertyNames::iconHint(), appearance.iconHint);

    if (isPopup) {
        defaults.shadow.visible = appearance.shadowVisible;
        defaults.shadow.color = appearance.shadowColor;
        defaults.shadow.blurRadius = qreal(appearance.shadowRadius);
    }
}

void CalendarThemeBridge::setPopupOverrides(ThemeBinding& binding, const CalendarAppearance& style) {
    ShadowFieldOverrides shadowSnapshot = binding.explicitShadowOverrides();
    binding.editExplicitOverrides(
        [&style, &shadowSnapshot](WidgetStyleData& overrides) {
            recordExplicitOverrides(style, true, overrides, &shadowSnapshot);
        }, false);
    // Apply both override sets in one pass, including a change to appearance-only fields.
    binding.editExplicitShadowOverrides(
        [&shadowSnapshot](ShadowFieldOverrides& shadow) { shadow = shadowSnapshot; }, true);
}

void CalendarThemeBridge::recordExplicitOverrides(const CalendarAppearance& style,
                                                  bool isPopup,
                                                  WidgetStyleData& overrides,
                                                  ShadowFieldOverrides* shadowOverrides) {
    const CalendarAppearance def;

    const QColor curBg = isPopup ? style.popupBackground : style.background;
    const QColor defBg = isPopup ? def.popupBackground : def.background;
    if (curBg != defBg) {
        overrides.setProperty(StylePropertyNames::backgroundColor(),
                              QVariant::fromValue(curBg.isValid() ? SurfaceFill::solid(curBg) : SurfaceFill::none()));
    } else {
        overrides.clearProperty(StylePropertyNames::backgroundColor());
    }

    if (style.dateHoverBackground != def.dateHoverBackground) {
        overrides.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(SurfaceFill::solid(style.dateHoverBackground)));
    } else {
        overrides.clearStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor());
    }

    if (style.dateSelectedBackground != def.dateSelectedBackground) {
        overrides.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(SurfaceFill::solid(style.dateSelectedBackground)));
    } else {
        overrides.clearStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor());
    }

    const QColor curBorder = isPopup ? style.popupBorder : style.border;
    const QColor defBorder = isPopup ? def.popupBorder : def.border;
    if (curBorder != defBorder)
        overrides.setProperty(StylePropertyNames::borderColor(), curBorder);
    else
        overrides.clearProperty(StylePropertyNames::borderColor());

    const int curBorderWidth = isPopup ? style.popupBorderWidth : style.borderWidth;
    const int defBorderWidth = isPopup ? def.popupBorderWidth : def.borderWidth;
    if (curBorderWidth != defBorderWidth)
        overrides.setProperty(StylePropertyNames::borderWidth(), qreal(qMax(0, curBorderWidth)));
    else
        overrides.clearProperty(StylePropertyNames::borderWidth());

    const int curRadius = isPopup ? style.popupCornerRadius : style.cornerRadius;
    const int defRadius = isPopup ? def.popupCornerRadius : def.cornerRadius;
    if (curRadius != defRadius)
        overrides.setProperty(StylePropertyNames::cornerRadius(), qMax(0, curRadius));
    else
        overrides.clearProperty(StylePropertyNames::cornerRadius());

    auto syncColor = [&](const QString& prop, const QColor& cur, const QColor& base) {
        if (cur != base)
            overrides.setProperty(prop, cur);
        else
            overrides.clearProperty(prop);
    };

    syncColor(StylePropertyNames::textColor(), style.content, def.content);
    if (style.hoverContent.isValid())
        overrides.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::textColor(), style.hoverContent);
    else
        overrides.clearStateProperty(StateSet(StyleState::Hover), StylePropertyNames::textColor());

    if (style.dateSelectedContent != def.dateSelectedContent)
        overrides.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor(), style.dateSelectedContent);
    else
        overrides.clearStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor());

    if (style.disabledContent != def.disabledContent)
        overrides.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), style.disabledContent);
    else
        overrides.clearStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor());

    syncColor(StylePropertyNames::adjacentMonthTextColor(), style.adjacentMonthContent, def.adjacentMonthContent);
    syncColor(StylePropertyNames::weekdayBackgroundColor(), style.weekdayBackground, def.weekdayBackground);
    syncColor(StylePropertyNames::weekdayTextColor(), style.weekdayContent, def.weekdayContent);
    syncColor(StylePropertyNames::rangeBackgroundColor(), style.dateRangeBackground, def.dateRangeBackground);
    syncColor(StylePropertyNames::todayBorderColor(), style.todayBorder, def.todayBorder);
    syncColor(StylePropertyNames::navigationColor(), style.navigationContent, def.navigationContent);
    syncColor(StylePropertyNames::navigationHoverColor(), style.navigationHoverContent, def.navigationHoverContent);
    syncColor(StylePropertyNames::actionBackgroundColor(), style.actionBackground, def.actionBackground);
    syncColor(StylePropertyNames::actionTextColor(), style.actionContent, def.actionContent);
    syncColor(StylePropertyNames::separatorColor(), style.separator, def.separator);

    if (style.todayBorderWidth != def.todayBorderWidth)
        overrides.setProperty(StylePropertyNames::todayBorderWidth(), qMax(0, style.todayBorderWidth));
    else
        overrides.clearProperty(StylePropertyNames::todayBorderWidth());

    if (style.dateCornerRadius != def.dateCornerRadius)
        overrides.setProperty(StylePropertyNames::dateCornerRadius(), qMax(0, style.dateCornerRadius));
    else
        overrides.clearProperty(StylePropertyNames::dateCornerRadius());

    if (style.iconHint != def.iconHint)
        overrides.setProperty(StylePropertyNames::iconHint(), style.iconHint);
    else
        overrides.clearProperty(StylePropertyNames::iconHint());

    if (isPopup && shadowOverrides) {
        if (style.shadowVisible != def.shadowVisible)
            shadowOverrides->visible = style.shadowVisible;
        else
            shadowOverrides->visible.reset();
        if (style.shadowColor != def.shadowColor)
            shadowOverrides->color = style.shadowColor;
        else
            shadowOverrides->color.reset();
        if (style.shadowRadius != def.shadowRadius)
            shadowOverrides->blurRadius = qreal(qMax(0, style.shadowRadius));
        else
            shadowOverrides->blurRadius.reset();
    }
}

bool CalendarThemeBridge::applyResolvedStyle(const ResolvedStyleV2& target,
                                             const StyleDiffV2&,
                                             bool,
                                             bool isPopup,
                                             CalendarAppearance& style,
                                             bool& geometryChanged) {
    bool changed = false;

    const QColor nextBg = extractSolidColor(target.backgroundFill(), isPopup ? style.popupBackground : style.background);
    if (isPopup) {
        if (style.popupBackground != nextBg) {
            style.popupBackground = nextBg;
            changed = true;
        }
    } else if (style.background != nextBg) {
        style.background = nextBg;
        changed = true;
    }

    const QColor nextHoverBg = extractSolidColor(target.backgroundFill(StateSet(StyleState::Hover)),
                                                 style.dateHoverBackground);
    if (nextHoverBg.isValid()) {
        if (style.dateHoverBackground != nextHoverBg) {
            style.dateHoverBackground = nextHoverBg;
            changed = true;
        }
        if (style.buttonHoverBackground != nextHoverBg) {
            style.buttonHoverBackground = nextHoverBg;
            changed = true;
        }
    }

    const QColor nextSelectedBg = extractSolidColor(target.backgroundFill(StateSet(StyleState::Selected)),
                                                    style.dateSelectedBackground);
    if (nextSelectedBg.isValid()) {
        if (style.dateSelectedBackground != nextSelectedBg) {
            style.dateSelectedBackground = nextSelectedBg;
            changed = true;
        }
        if (style.buttonSelectedBackground != nextSelectedBg) {
            style.buttonSelectedBackground = nextSelectedBg;
            changed = true;
        }
    }

    const QColor nextBorder = target.borderColor();
    if (nextBorder.isValid()) {
        if (isPopup) {
            if (style.popupBorder != nextBorder) {
                style.popupBorder = nextBorder;
                changed = true;
            }
        } else if (style.border != nextBorder) {
            style.border = nextBorder;
            changed = true;
        }
    }

    const int nextBorderWidth = qMax(0, qRound(target.borderWidth({}, qreal(isPopup ? style.popupBorderWidth : style.borderWidth))));
    if (isPopup) {
        if (style.popupBorderWidth != nextBorderWidth) {
            style.popupBorderWidth = nextBorderWidth;
            geometryChanged = true;
            changed = true;
        }
    } else if (style.borderWidth != nextBorderWidth) {
        style.borderWidth = nextBorderWidth;
        geometryChanged = true;
        changed = true;
    }

    const int nextRadius = qMax(0, target.cornerRadius(isPopup ? style.popupCornerRadius : style.cornerRadius));
    if (isPopup) {
        if (style.popupCornerRadius != nextRadius) {
            style.popupCornerRadius = nextRadius;
            geometryChanged = true;
            changed = true;
        }
    } else if (style.cornerRadius != nextRadius) {
        style.cornerRadius = nextRadius;
        geometryChanged = true;
        changed = true;
    }

    const QColor nextText = target.textColor();
    if (nextText.isValid() && style.content != nextText) {
        style.content = nextText;
        changed = true;
    }

    const StateSet hover(StyleState::Hover);
    const QColor nextHoverText = target.matchedStatesForProperty(StylePropertyNames::textColor(), hover).contains(StyleState::Hover)
        ? target.textColor(hover) : QColor();
    if (style.hoverContent != nextHoverText) {
        style.hoverContent = nextHoverText;
        changed = true;
    }

    const QColor nextSelectedText = target.textColor(StateSet(StyleState::Selected));
    if (nextSelectedText.isValid()) {
        if (style.dateSelectedContent != nextSelectedText) {
            style.dateSelectedContent = nextSelectedText;
            changed = true;
        }
        if (style.buttonSelectedContent != nextSelectedText) {
            style.buttonSelectedContent = nextSelectedText;
            changed = true;
        }
    }

    const QColor nextDisabledText = target.textColor(StateSet(StyleState::Disabled));
    if (nextDisabledText.isValid() && style.disabledContent != nextDisabledText) {
        style.disabledContent = nextDisabledText;
        changed = true;
    }

    auto readColor = [&](const QString& prop, QColor& field) {
        const QColor next = target.property(prop).value<QColor>();
        if (next.isValid() && field != next) {
            field = next;
            changed = true;
        }
    };

    readColor(StylePropertyNames::adjacentMonthTextColor(), style.adjacentMonthContent);
    readColor(StylePropertyNames::weekdayBackgroundColor(), style.weekdayBackground);
    readColor(StylePropertyNames::weekdayTextColor(), style.weekdayContent);
    readColor(StylePropertyNames::rangeBackgroundColor(), style.dateRangeBackground);
    readColor(StylePropertyNames::todayBorderColor(), style.todayBorder);
    readColor(StylePropertyNames::navigationColor(), style.navigationContent);
    readColor(StylePropertyNames::navigationHoverColor(), style.navigationHoverContent);
    readColor(StylePropertyNames::actionBackgroundColor(), style.actionBackground);
    readColor(StylePropertyNames::actionTextColor(), style.actionContent);
    readColor(StylePropertyNames::separatorColor(), style.separator);

    if (target.hasProperty(StylePropertyNames::todayBorderWidth())) {
        const int next = qMax(0, target.property(StylePropertyNames::todayBorderWidth()).toInt());
        if (style.todayBorderWidth != next) {
            style.todayBorderWidth = next;
            changed = true;
        }
    }
    if (target.hasProperty(StylePropertyNames::dateCornerRadius())) {
        const int next = qMax(0, target.property(StylePropertyNames::dateCornerRadius()).toInt());
        if (style.dateCornerRadius != next) {
            style.dateCornerRadius = next;
            changed = true;
        }
    }
    const bool nextIconHint = target.iconHint(style.iconHint);
    if (style.iconHint != nextIconHint) {
        style.iconHint = nextIconHint;
        changed = true;
    }

    if (isPopup) {
        const int nextShadowRadius = qMax(0, qRound(target.shadow.blurRadius));
        if (style.shadowVisible != target.shadow.visible
            || style.shadowColor != target.shadow.color
            || style.shadowRadius != nextShadowRadius) {
            style.shadowVisible = target.shadow.visible;
            style.shadowColor = target.shadow.color;
            style.shadowRadius = nextShadowRadius;
            geometryChanged = true;
            changed = true;
        }
    }

    return changed;
}

void CalendarThemeBridge::configureHostedSelector(QWidget* selector,
                                                  const CalendarAppearance& appearance,
                                                  QWidget* hostAnchor,
                                                  ThemeContext* hostContext) {
    if (!selector)
        return;

    if (CalendarSelectorThemeAdapter* adapter = selectorAdapterRegistry().value(selector, nullptr)) {
        adapter->applyHostedAppearance(appearance, hostAnchor, hostContext);
        return;
    }

    if (ThemeBinding* binding = ThemeBinding::find(selector)) {
        binding->setExplicitContext(hostContext);
        binding->setAnchorWidget(hostAnchor);
        WidgetStyleData managed;
        recordExplicitOverrides(appearance, false, managed, nullptr);
        managed.clearProperty(StylePropertyNames::backgroundColor());
        binding->setHostManagedProperties(managed, true);
    }
}

void CalendarThemeBridge::propagateSubPopup(BasePopupDlg* parentPopup,
                                            BasePopupDlg* childPopup,
                                            const CalendarAppearance& appearance,
                                            bool hasExplicitOverrides,
                                            QWidget* anchor) {
    if (!parentPopup || !childPopup)
        return;

    childPopup->effects()->setGlassBackdropOwner(
        parentPopup->effects()->glassBackdropOwner()
            ? parentPopup->effects()->glassBackdropOwner()
            : parentPopup->parentWidget());
    if (const ThemeBinding* parentBinding = parentPopup->themeBinding(); parentBinding && parentBinding->explicitContext())
        childPopup->setThemeContext(parentBinding->explicitContext());
    if (parentPopup->effects()->isGlassEnabled())
        childPopup->setInheritedGlassBase(parentPopup->effects()->glassStyle());
    if (hasExplicitOverrides) {
        if (ThemeBinding* childBinding = ThemeBinding::find(childPopup)) {
            WidgetStyleData managed;
            recordExplicitOverrides(appearance, true, managed, nullptr);
            childBinding->setHostManagedProperties(managed, false);
        }
    }
    QWidget* themeAnchor = parentPopup->anchorWidget();
    childPopup->setAnchorWidget(themeAnchor ? themeAnchor : (anchor ? anchor : parentPopup));
    ThemeBinding::ensureCurrentOutcome(childPopup, childPopup->anchorWidget(), true);
}

CalendarSelectorThemeAdapter::CalendarSelectorThemeAdapter(QWidget* owner,
                                                           CalendarAppearance* appearance,
                                                           ApplyCallback applyVisual)
    : m_owner(owner)
    , m_appearance(appearance)
    , m_applyVisual(std::move(applyVisual))
{
    if (owner)
        selectorAdapterRegistry().insert(owner, this);
    m_themeBinding = new ThemeBinding(owner, CalendarThemeBridge::buildSelectorSpec(), this);
    m_resolvedStyle = m_themeBinding->resolveStyleForCurrentOverrides();
}

CalendarSelectorThemeAdapter::~CalendarSelectorThemeAdapter() {
    if (m_owner)
        selectorAdapterRegistry().remove(m_owner);
    if (m_themeBinding) {
        delete m_themeBinding;
        m_themeBinding = nullptr;
    }
}

QString CalendarSelectorThemeAdapter::styleRole() const {
    return m_themeBinding ? m_themeBinding->role() : QString();
}

void CalendarSelectorThemeAdapter::setStyleRole(const QString& role) {
    if (m_themeBinding)
        m_themeBinding->setRole(role);
}

ThemeContext* CalendarSelectorThemeAdapter::themeContext() const {
    return m_themeBinding ? m_themeBinding->context() : &ThemeContext::defaultContext();
}

void CalendarSelectorThemeAdapter::setThemeContext(ThemeContext* context) {
    if (m_themeBinding)
        m_themeBinding->setExplicitContext(context);
}

const ThemeBinding* CalendarSelectorThemeAdapter::themeBinding() const {
    return m_themeBinding;
}

ThemeBinding* CalendarSelectorThemeAdapter::mutableThemeBinding() const {
    return m_themeBinding;
}

const ResolvedStyleV2& CalendarSelectorThemeAdapter::resolvedStyle() const {
    return m_resolvedStyle;
}

void CalendarSelectorThemeAdapter::recordSelectorOverrides(const CalendarAppearance& style,
                                                           WidgetStyleData& overrides) const {
    CalendarThemeBridge::recordExplicitOverrides(style, false, overrides);
    if (!qobject_cast<CalendarTimeSelector*>(m_owner.data()))
        return;

    const CalendarAppearance defaults;
    if (style.timeHoverBackground != defaults.timeHoverBackground)
        overrides.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(SurfaceFill::solid(style.timeHoverBackground)));
    if (style.timeSelectedBackground != defaults.timeSelectedBackground)
        overrides.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(SurfaceFill::solid(style.timeSelectedBackground)));
    if (style.timeSelectedContent != defaults.timeSelectedContent)
        overrides.setStateProperty(StateSet(StyleState::Selected), StylePropertyNames::textColor(), style.timeSelectedContent);
}

void CalendarSelectorThemeAdapter::setUserAppearance(const CalendarAppearance& style) {
    if (!m_appearance)
        return;
    *m_appearance = style;
    if (m_themeBinding && !m_themeBinding->isApplying()) {
        m_themeBinding->editExplicitOverrides(
            [this, &style](WidgetStyleData& overrides) {
                recordSelectorOverrides(style, overrides);
            },
            true);
        return;
    }
    if (m_applyVisual)
        m_applyVisual(*m_appearance);
}

void CalendarSelectorThemeAdapter::applyHostedAppearance(const CalendarAppearance& style,
                                                         QWidget* hostAnchor,
                                                         ThemeContext* hostContext) {
    if (!m_owner || !m_appearance)
        return;

    QPointer<QWidget> ownerGuard(m_owner);
    *m_appearance = style;
    m_appearance->background = Qt::transparent;
    m_hosted = true;

    ThemeBinding::SyncOutcome outcome = ThemeBinding::SyncOutcome::Unchanged;
    if (m_themeBinding) {
        m_themeBinding->setExplicitContext(hostContext);
        if (!ownerGuard)
            return;
        m_themeBinding->setAnchorWidget(hostAnchor);
        WidgetStyleData managed;
        recordSelectorOverrides(style, managed);
        managed.clearProperty(StylePropertyNames::backgroundColor());
        outcome = m_themeBinding->setHostManagedProperties(managed, true);
        if (!ownerGuard || outcome == ThemeBinding::SyncOutcome::Destroyed)
            return;
        if (outcome != ThemeBinding::SyncOutcome::Applied && m_themeBinding->hasAppliedStyle()) {
            updateAppearance(m_resolvedStyle, StyleDiffV2{}, true);
        }
    }

    if (outcome != ThemeBinding::SyncOutcome::Applied && ownerGuard && m_applyVisual)
        m_applyVisual(*m_appearance);
}

void CalendarSelectorThemeAdapter::resetThemeOverrides() {
    if (m_themeBinding)
        m_themeBinding->resetExplicitOverrides();
}

void CalendarSelectorThemeAdapter::handleParentChange() {
    if (m_owner)
        ThemeManager::notifySubtreeTopologyChanged(m_owner);
}

ThemeWidgetDefaults CalendarSelectorThemeAdapter::captureThemeDefaults() const {
    ThemeWidgetDefaults defaults;
    CalendarAppearance appearance = m_appearance ? *m_appearance : CalendarAppearance{};
    if (qobject_cast<CalendarTimeSelector*>(m_owner.data())) {
        appearance.dateHoverBackground = appearance.timeHoverBackground;
        appearance.dateSelectedBackground = appearance.timeSelectedBackground;
        appearance.dateSelectedContent = appearance.timeSelectedContent;
    }
    CalendarThemeBridge::captureDefaults(appearance, false, defaults);
    return defaults;
}

bool CalendarSelectorThemeAdapter::updateAppearance(const ResolvedStyleV2& target, const StyleDiffV2& diff,
                                                     bool forceFullSync) {
    bool geometryChanged = false;
    bool changed = CalendarThemeBridge::applyResolvedStyle(
        target, diff, forceFullSync, false, *m_appearance, geometryChanged);
    // Keep the shell transparent without masking inherited hover or selection fills in the resolver.
    if (m_hosted && !m_themeBinding->explicitOverrides().hasProperty(StylePropertyNames::backgroundColor()))
        m_appearance->background = Qt::transparent;
    if (qobject_cast<CalendarTimeSelector*>(m_owner.data())) {
        changed |= m_appearance->timeHoverBackground != m_appearance->dateHoverBackground
            || m_appearance->timeSelectedBackground != m_appearance->dateSelectedBackground
            || m_appearance->timeSelectedContent != m_appearance->dateSelectedContent;
        m_appearance->timeHoverBackground = m_appearance->dateHoverBackground;
        m_appearance->timeSelectedBackground = m_appearance->dateSelectedBackground;
        m_appearance->timeSelectedContent = m_appearance->dateSelectedContent;
    }
    return changed;
}

AdapterApplyResult CalendarSelectorThemeAdapter::applyResolvedStyle(const ResolvedStyleV2& target,
                                                                    const StyleDiffV2& diff,
                                                                    const StyleApplyOptions& options,
                                                                    QString*) {
    if (!m_owner || !m_appearance)
        return AdapterApplyResult::Destroyed;

    m_resolvedStyle = target;
    const bool changed = updateAppearance(target, diff, options.forceFullSync);
    if (changed || options.forceFullSync) {
        QPointer<QWidget> ownerGuard(m_owner);
        if (m_applyVisual)
            m_applyVisual(*m_appearance);
        if (!ownerGuard)
            return AdapterApplyResult::Destroyed;
        return AdapterApplyResult::Applied;
    }
    return AdapterApplyResult::Unchanged;
}

} // namespace animatedwidgets
