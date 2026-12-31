#include "animatedwidgets/sliders/internal/sliderthemesync.h"

#include <QWidget>

namespace animatedwidgets {

StateSet SliderThemeSync::interactionStates(const QWidget& widget, StateSet states) {
    if (!widget.isEnabled())
        return StateSet(StyleState::Disabled);
    return widget.hasFocus() ? states.with(StyleState::Focus) : states;
}

void SliderThemeSync::applyMarkStates(const ResolvedStyleV2& target, StateSet states, SliderAppearance& style) {
    if (states.isEmpty() || states.contains(StyleState::Disabled))
        return;
    const auto assign = [&](const QString& name, QColor& normal, QColor* active) {
        if (!target.matchedStatesForProperty(name, states).isEmpty())
            normal = target.property(name, states).value<QColor>();
        const StateSet activeStates = states.with(StyleState::Checked);
        if (active && !target.matchedStatesForProperty(name, activeStates).isEmpty())
            *active = target.property(name, activeStates).value<QColor>();
    };
    assign(StylePropertyNames::markDotColor(), style.mark.dotNormal, &style.mark.dotActive);
    assign(StylePropertyNames::markDotBorderColor(), style.mark.dotBorderNormal, &style.mark.dotBorderActive);
    assign(StylePropertyNames::textColor(), style.mark.labelColor, &style.mark.activeLabelColor);
    assign(StylePropertyNames::tickColor(), style.tick.normal, nullptr);
}

WidgetThemeSpec SliderThemeSync::buildWidgetSpec(const QStringList& typeChain) {
    WidgetThemeSpec spec;
    spec.typeChain = typeChain;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
        | StyleState::Focus | StyleState::Checked | StyleState::Disabled;
    spec.semanticBindings = StyleResolverV2::standardSliderBindings();
    spec.derivableProperties << StylePropertyNames::trackColor() << StylePropertyNames::handleColor();
    spec.stateProperties << StylePropertyNames::trackColor() << StylePropertyNames::handleColor();
    return spec;
}

ThemeWidgetDefaults SliderThemeSync::captureDefaults(const SliderAppearance& style, const SurfacePipeline* pipeline) {
    ThemeWidgetDefaults defaults;
    const StateSet hover(StyleState::Hover);
    const StateSet pressed(StyleState::Pressed);
    const StateSet checked(StyleState::Checked);
    const StateSet disabled(StyleState::Disabled);

    defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                               QVariant::fromValue(style.rail.resolvedNormalFill()));
    defaults.style.setStateProperty(hover, StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(style.rail.resolveStateFill(true, true)));
    defaults.style.setStateProperty(disabled, StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(style.rail.resolvedDisabledFill()));

    defaults.style.setProperty(StylePropertyNames::borderColor(), style.handle.borderNormal);
    defaults.style.setStateProperty(hover, StylePropertyNames::borderColor(), style.handle.resolveBorderColor(true, true, false));
    defaults.style.setStateProperty(pressed, StylePropertyNames::borderColor(), style.handle.resolveBorderColor(true, false, true));
    defaults.style.setStateProperty(disabled, StylePropertyNames::borderColor(), style.handle.borderDisabled);

    defaults.style.setProperty(StylePropertyNames::markDotColor(), style.mark.dotNormal);
    defaults.style.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotColor(), style.mark.dotActive);
    defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::markDotColor(), style.mark.dotDisabled);
    defaults.style.setProperty(StylePropertyNames::markDotBorderColor(), style.mark.dotBorderNormal);
    defaults.style.setStateProperty(StateSet(StyleState::Checked), StylePropertyNames::markDotBorderColor(), style.mark.dotBorderActive);
    defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::markDotBorderColor(), style.mark.dotBorderDisabled);
    if (style.tick.normal.isValid())
        defaults.style.setProperty(StylePropertyNames::tickColor(), style.tick.normal);
    if (style.tick.disabled.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::tickColor(), style.tick.disabled);
    defaults.style.setProperty(StylePropertyNames::textColor(), style.mark.labelColor);
    defaults.style.setStateProperty(checked, StylePropertyNames::textColor(), style.mark.activeLabelColor);
    defaults.style.setStateProperty(disabled, StylePropertyNames::textColor(), style.mark.disabledLabelColor);
    defaults.style.setProperty(StylePropertyNames::animationDuration(), style.stateAnimationDuration);

    defaults.style.setProperty(StylePropertyNames::trackColor(), QVariant::fromValue(style.track.resolvedNormalFill()));
    defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::trackColor(), QVariant::fromValue(style.track.resolveStateFill(true, true, false)));
    defaults.style.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::trackColor(), QVariant::fromValue(style.track.resolveStateFill(true, false, true)));
    defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::trackColor(), QVariant::fromValue(style.track.resolvedDisabledFill()));
    defaults.style.setProperty(StylePropertyNames::handleColor(), QVariant::fromValue(style.handle.resolvedNormalFill()));
    defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::handleColor(), QVariant::fromValue(style.handle.resolveStateFill(true, true, false)));
    defaults.style.setStateProperty(StateSet(StyleState::Pressed), StylePropertyNames::handleColor(), QVariant::fromValue(style.handle.resolveStateFill(true, false, true)));
    defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::handleColor(), QVariant::fromValue(style.handle.resolvedDisabledFill()));
    defaults.style.setProperty(StylePropertyNames::focusRingColor(), style.handle.focusRingColor);
    defaults.style.setProperty(StylePropertyNames::tooltipBackgroundColor(), QVariant::fromValue(style.tooltip.resolvedBackgroundFill()));
    defaults.style.setProperty(StylePropertyNames::tooltipTextColor(), style.tooltip.textColor);

    defaults.style.setRenderer(RendererRef::none());
    defaults.glass = PipelineEffectSync::captureGlassDefaults(pipeline);
    return defaults;
}

void SliderThemeSync::applyStyleFields(const ThemeApplyContext& context,
                                       SliderAppearance& style,
                                       ThemeApplyChanges& changes) {
    const bool full = context.options.forceFullSync || context.diff.statePlanChanged
        || context.diff.replaceStates;
    const auto propChanged = [&](const QString& name) {
        return full || context.diff.updatedBaseProperties.contains(name)
            || context.diff.removedBaseProperties.contains(name);
    };
    const auto statePropChanged = [&](const StateSet& state, const QString& name) {
        if (propChanged(name) || context.diff.removedStates.contains(state))
            return true;
        const auto updIt = context.diff.updatedStateProperties.constFind(state);
        if (updIt != context.diff.updatedStateProperties.constEnd() && updIt.value().contains(name))
            return true;
        const auto remIt = context.diff.removedStateProperties.constFind(state);
        return remIt != context.diff.removedStateProperties.constEnd() && remIt.value().contains(name);
    };

    const auto applyFill = [&](bool dirty, const SurfaceFill& current, const SurfaceFill& next, auto setter) {
        if (!dirty)
            return;
        if (!ResolvedSurface::fillsEqual(current, next)) {
            setter(next);
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;
        }
    };
    const auto applyColor = [&](bool dirty, QColor& current, const QColor& next) {
        if (!dirty)
            return;
        if (current != next) {
            current = next;
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;
        }
    };

    const StateSet hover(StyleState::Hover);
    const StateSet pressed(StyleState::Pressed);
    const StateSet checked(StyleState::Checked);
    const StateSet disabled(StyleState::Disabled);

    applyFill(propChanged(StylePropertyNames::backgroundColor()),
              style.rail.resolvedNormalFill(), context.target.backgroundFill(),
              [&](const SurfaceFill& f) { style.rail.setNormalFillValue(f); });
    applyFill(statePropChanged(hover, StylePropertyNames::backgroundColor()),
              style.rail.resolvedHoverFill(), context.target.backgroundFill(hover),
              [&](const SurfaceFill& f) { style.rail.setHoverFillValue(f); });
    applyFill(statePropChanged(disabled, StylePropertyNames::backgroundColor()),
              style.rail.resolvedDisabledFill(), context.target.backgroundFill(disabled),
              [&](const SurfaceFill& f) { style.rail.setDisabledFillValue(f); });

    applyColor(propChanged(StylePropertyNames::borderColor()),
               style.handle.borderNormal, context.target.borderColor());
    applyColor(statePropChanged(hover, StylePropertyNames::borderColor()),
               style.handle.borderHover, context.target.borderColor(hover));
    applyColor(statePropChanged(pressed, StylePropertyNames::borderColor()),
               style.handle.borderPressed, context.target.borderColor(pressed));
    applyColor(statePropChanged(disabled, StylePropertyNames::borderColor()),
               style.handle.borderDisabled, context.target.borderColor(disabled));

    const bool colorsChanged = full || context.diff.categories.testFlag(StyleChangeCategory::Color);
    applyColor(colorsChanged, style.mark.dotNormal,
               context.target.property(StylePropertyNames::markDotColor()).value<QColor>());
    applyColor(colorsChanged, style.mark.dotActive,
               context.target.property(StylePropertyNames::markDotColor(), checked).value<QColor>());
    applyColor(colorsChanged, style.mark.dotDisabled,
               context.target.property(StylePropertyNames::markDotColor(), disabled).value<QColor>());
    applyColor(colorsChanged, style.mark.dotBorderNormal,
               context.target.property(StylePropertyNames::markDotBorderColor()).value<QColor>());
    applyColor(colorsChanged, style.mark.dotBorderActive,
               context.target.property(StylePropertyNames::markDotBorderColor(), checked).value<QColor>());
    applyColor(colorsChanged, style.mark.dotBorderDisabled,
               context.target.property(StylePropertyNames::markDotBorderColor(), disabled).value<QColor>());
    applyColor(colorsChanged, style.tick.normal,
               context.target.property(StylePropertyNames::tickColor()).value<QColor>());
    applyColor(colorsChanged, style.tick.disabled,
               context.target.property(StylePropertyNames::tickColor(), disabled).value<QColor>());
    applyColor(propChanged(StylePropertyNames::textColor()),
               style.mark.labelColor, context.target.textColor());
    applyColor(statePropChanged(checked, StylePropertyNames::textColor()),
               style.mark.activeLabelColor, context.target.textColor(checked));
    applyColor(statePropChanged(disabled, StylePropertyNames::textColor()),
               style.mark.disabledLabelColor, context.target.textColor(disabled));

    if (propChanged(StylePropertyNames::animationDuration())) {
        const int dur = qMax(0, context.target.animationDuration());
        if (style.stateAnimationDuration != dur) {
            style.stateAnimationDuration = dur;
            changes.stateRefreshNeeded = true;
        }
    }

    const auto applyFillProperty = [&](const QString& key, StateSet states, auto getCurrent, auto setFill) {
        if (statePropChanged(states, key))
            applyFill(true, getCurrent(), context.target.fill(key, states), setFill);
    };
    applyFillProperty(StylePropertyNames::trackColor(), {},
                   [&] { return style.track.resolvedNormalFill(); },
                   [&](const SurfaceFill& f) { style.track.setNormalFillValue(f); });
    applyFillProperty(StylePropertyNames::trackColor(), StateSet(StyleState::Hover),
                   [&] { return style.track.resolvedHoverFill(); },
                   [&](const SurfaceFill& f) { style.track.setHoverFillValue(f); });
    applyFillProperty(StylePropertyNames::trackColor(), StateSet(StyleState::Pressed),
                   [&] { return style.track.resolvedPressedFill(); },
                   [&](const SurfaceFill& f) { style.track.setPressedFillValue(f); });
    applyFillProperty(StylePropertyNames::trackColor(), StateSet(StyleState::Disabled),
                   [&] { return style.track.resolvedDisabledFill(); },
                   [&](const SurfaceFill& f) { style.track.setDisabledFillValue(f); });

    applyFillProperty(StylePropertyNames::handleColor(), {},
                   [&] { return style.handle.resolvedNormalFill(); },
                   [&](const SurfaceFill& f) { style.handle.setNormalFillValue(f); });
    applyFillProperty(StylePropertyNames::handleColor(), StateSet(StyleState::Hover),
                   [&] { return style.handle.resolvedHoverFill(); },
                   [&](const SurfaceFill& f) { style.handle.setHoverFillValue(f); });
    applyFillProperty(StylePropertyNames::handleColor(), StateSet(StyleState::Pressed),
                   [&] { return style.handle.resolvedPressedFill(); },
                   [&](const SurfaceFill& f) { style.handle.setPressedFillValue(f); });
    applyFillProperty(StylePropertyNames::handleColor(), StateSet(StyleState::Disabled),
                   [&] { return style.handle.resolvedDisabledFill(); },
                   [&](const SurfaceFill& f) { style.handle.setDisabledFillValue(f); });

    applyColor(propChanged(StylePropertyNames::focusRingColor()), style.handle.focusRingColor, context.target.property(StylePropertyNames::focusRingColor()).value<QColor>());
    applyFillProperty(StylePropertyNames::tooltipBackgroundColor(), {},
                   [&] { return style.tooltip.resolvedBackgroundFill(); },
                   [&](const SurfaceFill& f) { style.tooltip.setBackgroundFillValue(f); });
    applyColor(propChanged(StylePropertyNames::tooltipTextColor()), style.tooltip.textColor, context.target.property(StylePropertyNames::tooltipTextColor()).value<QColor>());
}

ThemeBinding::SyncOutcome SliderThemeSync::syncStyleObjectOverrides(SliderAppearance& style,
                                                                    SliderStyleFieldTracker& tracker,
                                                                    ThemeBinding* binding) {
    const SliderAppearance defaults;
    const int clampedAnimDuration = qMax(0, style.stateAnimationDuration);
    style.stateAnimationDuration = clampedAnimDuration;

    const auto railNormal = style.rail.resolvedNormalFill();
    const auto railHover = style.rail.resolvedHoverFill();
    const auto railDisabled = style.rail.resolvedDisabledFill();
    const auto trackNormal = style.track.resolvedNormalFill();
    const auto trackHover = style.track.resolvedHoverFill();
    const auto trackPressed = style.track.resolvedPressedFill();
    const auto trackDisabled = style.track.resolvedDisabledFill();
    const auto handleNormal = style.handle.resolvedNormalFill();
    const auto handleHover = style.handle.resolvedHoverFill();
    const auto handlePressed = style.handle.resolvedPressedFill();
    const auto handleDisabled = style.handle.resolvedDisabledFill();
    const auto tooltipBg = style.tooltip.resolvedBackgroundFill();

    tracker.railNormal.setFromStyle(railNormal, !ResolvedSurface::fillsEqual(railNormal, defaults.rail.resolvedNormalFill()));
    tracker.railHover.setFromStyle(railHover, !ResolvedSurface::fillsEqual(railHover, defaults.rail.resolvedHoverFill()));
    tracker.railDisabled.setFromStyle(railDisabled, !ResolvedSurface::fillsEqual(railDisabled, defaults.rail.resolvedDisabledFill()));

    tracker.handleBorderNormal.setFromStyle(style.handle.borderNormal, style.handle.borderNormal != defaults.handle.borderNormal);
    tracker.handleBorderHover.setFromStyle(style.handle.borderHover, style.handle.borderHover != defaults.handle.borderHover);
    tracker.handleBorderPressed.setFromStyle(style.handle.borderPressed, style.handle.borderPressed != defaults.handle.borderPressed);
    tracker.handleBorderDisabled.setFromStyle(style.handle.borderDisabled, style.handle.borderDisabled != defaults.handle.borderDisabled);

    tracker.markDotNormal.setFromStyle(style.mark.dotNormal, style.mark.dotNormal != defaults.mark.dotNormal);
    tracker.markDotActive.setFromStyle(style.mark.dotActive, style.mark.dotActive != defaults.mark.dotActive);
    tracker.markDotDisabled.setFromStyle(style.mark.dotDisabled, style.mark.dotDisabled != defaults.mark.dotDisabled);
    tracker.markDotBorderNormal.setFromStyle(style.mark.dotBorderNormal, style.mark.dotBorderNormal != defaults.mark.dotBorderNormal);
    tracker.markDotBorderActive.setFromStyle(style.mark.dotBorderActive, style.mark.dotBorderActive != defaults.mark.dotBorderActive);
    tracker.markDotBorderDisabled.setFromStyle(style.mark.dotBorderDisabled, style.mark.dotBorderDisabled != defaults.mark.dotBorderDisabled);
    tracker.tickNormal.setFromStyle(style.tick.normal, style.tick.normal != defaults.tick.normal);
    tracker.tickDisabled.setFromStyle(style.tick.disabled, style.tick.disabled != defaults.tick.disabled);
    tracker.markLabelColor.setFromStyle(style.mark.labelColor, style.mark.labelColor != defaults.mark.labelColor);
    tracker.markActiveLabelColor.setFromStyle(style.mark.activeLabelColor, style.mark.activeLabelColor != defaults.mark.activeLabelColor);
    tracker.markDisabledLabelColor.setFromStyle(style.mark.disabledLabelColor, style.mark.disabledLabelColor != defaults.mark.disabledLabelColor);
    tracker.stateAnimationDuration.setFromStyle(clampedAnimDuration, clampedAnimDuration != defaults.stateAnimationDuration);

    tracker.trackNormal.setFromStyle(trackNormal, !ResolvedSurface::fillsEqual(trackNormal, defaults.track.resolvedNormalFill()));
    tracker.trackHover.setFromStyle(trackHover, !ResolvedSurface::fillsEqual(trackHover, defaults.track.resolvedHoverFill()));
    tracker.trackPressed.setFromStyle(trackPressed, !ResolvedSurface::fillsEqual(trackPressed, defaults.track.resolvedPressedFill()));
    tracker.trackDisabled.setFromStyle(trackDisabled, !ResolvedSurface::fillsEqual(trackDisabled, defaults.track.resolvedDisabledFill()));

    tracker.handleNormal.setFromStyle(handleNormal, !ResolvedSurface::fillsEqual(handleNormal, defaults.handle.resolvedNormalFill()));
    tracker.handleHover.setFromStyle(handleHover, !ResolvedSurface::fillsEqual(handleHover, defaults.handle.resolvedHoverFill()));
    tracker.handlePressed.setFromStyle(handlePressed, !ResolvedSurface::fillsEqual(handlePressed, defaults.handle.resolvedPressedFill()));
    tracker.handleDisabled.setFromStyle(handleDisabled, !ResolvedSurface::fillsEqual(handleDisabled, defaults.handle.resolvedDisabledFill()));

    tracker.handleFocusRing.setFromStyle(style.handle.focusRingColor, style.handle.focusRingColor != defaults.handle.focusRingColor);
    tracker.tooltipBackground.setFromStyle(tooltipBg, !ResolvedSurface::fillsEqual(tooltipBg, defaults.tooltip.resolvedBackgroundFill()));
    tracker.tooltipTextColor.setFromStyle(style.tooltip.textColor, style.tooltip.textColor != defaults.tooltip.textColor);

    // Apply surviving direct locks immediately for non-themed widgets.
    if (const auto eff = tracker.railNormal.effective())
        style.rail.setNormalFillValue(*eff);
    if (const auto eff = tracker.railHover.effective())
        style.rail.setHoverFillValue(*eff);
    if (const auto eff = tracker.railDisabled.effective())
        style.rail.setDisabledFillValue(*eff);
    if (const auto eff = tracker.handleBorderNormal.effective())
        style.handle.borderNormal = *eff;
    if (const auto eff = tracker.handleBorderHover.effective())
        style.handle.borderHover = *eff;
    if (const auto eff = tracker.handleBorderPressed.effective())
        style.handle.borderPressed = *eff;
    if (const auto eff = tracker.handleBorderDisabled.effective())
        style.handle.borderDisabled = *eff;
    if (const auto eff = tracker.markDotNormal.effective())
        style.mark.dotNormal = *eff;
    if (const auto eff = tracker.markDotActive.effective())
        style.mark.dotActive = *eff;
    if (const auto eff = tracker.markDotDisabled.effective())
        style.mark.dotDisabled = *eff;
    if (const auto eff = tracker.markDotBorderNormal.effective())
        style.mark.dotBorderNormal = *eff;
    if (const auto eff = tracker.markDotBorderActive.effective())
        style.mark.dotBorderActive = *eff;
    if (const auto eff = tracker.markDotBorderDisabled.effective())
        style.mark.dotBorderDisabled = *eff;
    if (const auto eff = tracker.tickNormal.effective())
        style.tick.normal = *eff;
    if (const auto eff = tracker.tickDisabled.effective())
        style.tick.disabled = *eff;
    if (const auto eff = tracker.markLabelColor.effective())
        style.mark.labelColor = *eff;
    if (const auto eff = tracker.markActiveLabelColor.effective())
        style.mark.activeLabelColor = *eff;
    if (const auto eff = tracker.markDisabledLabelColor.effective())
        style.mark.disabledLabelColor = *eff;
    if (const auto eff = tracker.stateAnimationDuration.effective())
        style.stateAnimationDuration = *eff;
    if (const auto eff = tracker.trackNormal.effective())
        style.track.setNormalFillValue(*eff);
    if (const auto eff = tracker.trackHover.effective())
        style.track.setHoverFillValue(*eff);
    if (const auto eff = tracker.trackPressed.effective())
        style.track.setPressedFillValue(*eff);
    if (const auto eff = tracker.trackDisabled.effective())
        style.track.setDisabledFillValue(*eff);
    if (const auto eff = tracker.handleNormal.effective())
        style.handle.setNormalFillValue(*eff);
    if (const auto eff = tracker.handleHover.effective())
        style.handle.setHoverFillValue(*eff);
    if (const auto eff = tracker.handlePressed.effective())
        style.handle.setPressedFillValue(*eff);
    if (const auto eff = tracker.handleDisabled.effective())
        style.handle.setDisabledFillValue(*eff);
    if (const auto eff = tracker.handleFocusRing.effective())
        style.handle.focusRingColor = *eff;
    if (const auto eff = tracker.tooltipBackground.effective())
        style.tooltip.setBackgroundFillValue(*eff);
    if (const auto eff = tracker.tooltipTextColor.effective())
        style.tooltip.textColor = *eff;

    if (!binding || binding->isApplying())
        return ThemeBinding::SyncOutcome::Unchanged;

    return binding->editExplicitOverrides([&](WidgetStyleData& patch) {
        const auto writeBaseFill = [&](const QString& name, const std::optional<SurfaceFill>& eff) {
            if (eff.has_value())
                patch.setProperty(name, QVariant::fromValue(*eff));
            else
                patch.clearProperty(name);
        };
        const auto writeStateFill = [&](const StateSet& state, const QString& name, const std::optional<SurfaceFill>& eff) {
            if (eff.has_value())
                patch.setStateProperty(state, name, QVariant::fromValue(*eff));
            else
                patch.clearStateProperty(state, name);
        };
        const auto writeBaseColor = [&](const QString& name, const std::optional<QColor>& eff) {
            if (eff.has_value())
                patch.setProperty(name, *eff);
            else
                patch.clearProperty(name);
        };
        const auto writeStateColor = [&](const StateSet& state, const QString& name, const std::optional<QColor>& eff) {
            if (eff.has_value())
                patch.setStateProperty(state, name, *eff);
            else
                patch.clearStateProperty(state, name);
        };

        const StateSet hover(StyleState::Hover);
        const StateSet pressed(StyleState::Pressed);
        const StateSet checked(StyleState::Checked);
        const StateSet disabled(StyleState::Disabled);

        writeBaseFill(StylePropertyNames::backgroundColor(), tracker.railNormal.effective());
        writeStateFill(hover, StylePropertyNames::backgroundColor(), tracker.railHover.effective());
        writeStateFill(disabled, StylePropertyNames::backgroundColor(), tracker.railDisabled.effective());

        writeBaseColor(StylePropertyNames::borderColor(), tracker.handleBorderNormal.effective());
        writeStateColor(hover, StylePropertyNames::borderColor(), tracker.handleBorderHover.effective());
        writeStateColor(pressed, StylePropertyNames::borderColor(), tracker.handleBorderPressed.effective());
        writeStateColor(disabled, StylePropertyNames::borderColor(), tracker.handleBorderDisabled.effective());

        writeBaseColor(StylePropertyNames::markDotColor(), tracker.markDotNormal.effective());
        writeStateColor(StateSet(StyleState::Checked), StylePropertyNames::markDotColor(), tracker.markDotActive.effective());
        writeStateColor(StateSet(StyleState::Disabled), StylePropertyNames::markDotColor(), tracker.markDotDisabled.effective());
        writeBaseColor(StylePropertyNames::markDotBorderColor(), tracker.markDotBorderNormal.effective());
        writeStateColor(StateSet(StyleState::Checked), StylePropertyNames::markDotBorderColor(), tracker.markDotBorderActive.effective());
        writeStateColor(StateSet(StyleState::Disabled), StylePropertyNames::markDotBorderColor(), tracker.markDotBorderDisabled.effective());
        writeBaseColor(StylePropertyNames::tickColor(), tracker.tickNormal.effective());
        writeStateColor(StateSet(StyleState::Disabled), StylePropertyNames::tickColor(), tracker.tickDisabled.effective());
        writeBaseColor(StylePropertyNames::textColor(), tracker.markLabelColor.effective());
        writeStateColor(checked, StylePropertyNames::textColor(), tracker.markActiveLabelColor.effective());
        writeStateColor(disabled, StylePropertyNames::textColor(), tracker.markDisabledLabelColor.effective());
        if (tracker.stateAnimationDuration.effective().has_value())
            patch.setProperty(StylePropertyNames::animationDuration(), *tracker.stateAnimationDuration.effective());
        else
            patch.clearProperty(StylePropertyNames::animationDuration());

        writeBaseFill(StylePropertyNames::trackColor(), tracker.trackNormal.effective());
        writeStateFill(StateSet(StyleState::Hover), StylePropertyNames::trackColor(), tracker.trackHover.effective());
        writeStateFill(StateSet(StyleState::Pressed), StylePropertyNames::trackColor(), tracker.trackPressed.effective());
        writeStateFill(StateSet(StyleState::Disabled), StylePropertyNames::trackColor(), tracker.trackDisabled.effective());

        writeBaseFill(StylePropertyNames::handleColor(), tracker.handleNormal.effective());
        writeStateFill(StateSet(StyleState::Hover), StylePropertyNames::handleColor(), tracker.handleHover.effective());
        writeStateFill(StateSet(StyleState::Pressed), StylePropertyNames::handleColor(), tracker.handlePressed.effective());
        writeStateFill(StateSet(StyleState::Disabled), StylePropertyNames::handleColor(), tracker.handleDisabled.effective());

        writeBaseColor(StylePropertyNames::focusRingColor(), tracker.handleFocusRing.effective());
        writeBaseFill(StylePropertyNames::tooltipBackgroundColor(), tracker.tooltipBackground.effective());
        writeBaseColor(StylePropertyNames::tooltipTextColor(), tracker.tooltipTextColor.effective());
    }, true);
}

} // namespace animatedwidgets
