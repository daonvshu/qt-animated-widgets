#include "animatedwidgets/sliders/internal/sliderthemesync.h"

namespace animatedwidgets {

namespace {

bool extractSliderFillExtra(const QVariant& value, SurfaceFill* out) {
    if (value.userType() == qMetaTypeId<SurfaceFill>()) {
        *out = value.value<SurfaceFill>();
        return true;
    }
    if (value.userType() == QMetaType::QColor) {
        const QColor c = value.value<QColor>();
        *out = c.isValid() ? SurfaceFill::solid(c) : SurfaceFill::none();
        return true;
    }
    return false;
}

bool extractSliderColorExtra(const QVariant& value, QColor* out) {
    if (value.userType() == QMetaType::QColor) {
        *out = value.value<QColor>();
        return true;
    }
    return false;
}

} // namespace

WidgetThemeSpec SliderThemeSync::buildWidgetSpec(const QStringList& typeChain) {
    WidgetThemeSpec spec;
    spec.typeChain = typeChain;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Pressed
        | StyleState::Checked | StyleState::Disabled;
    return spec;
}

ThemeWidgetDefaults SliderThemeSync::captureDefaults(const SliderStyle& style, const SurfacePipeline* pipeline) {
    ThemeWidgetDefaults defaults;
    const StateSet hover(StyleState::Hover);
    const StateSet pressed(StyleState::Pressed);
    const StateSet checked(StyleState::Checked);
    const StateSet disabled(StyleState::Disabled);

    defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                               QVariant::fromValue(style.rail.resolvedNormalFill()));
    defaults.style.setStateProperty(hover, StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(style.rail.resolvedHoverFill()));
    defaults.style.setStateProperty(disabled, StylePropertyNames::backgroundColor(),
                                    QVariant::fromValue(style.rail.resolvedDisabledFill()));

    defaults.style.setProperty(StylePropertyNames::borderColor(), style.handle.borderNormal);
    defaults.style.setStateProperty(hover, StylePropertyNames::borderColor(), style.handle.borderHover);
    defaults.style.setStateProperty(pressed, StylePropertyNames::borderColor(), style.handle.borderPressed);
    defaults.style.setStateProperty(disabled, StylePropertyNames::borderColor(), style.handle.borderDisabled);

    defaults.style.setProperty(StylePropertyNames::textColor(), style.mark.labelColor);
    defaults.style.setStateProperty(checked, StylePropertyNames::textColor(), style.mark.activeLabelColor);
    defaults.style.setStateProperty(disabled, StylePropertyNames::textColor(), style.mark.disabledLabelColor);
    defaults.style.setProperty(StylePropertyNames::animationDuration(), style.stateAnimationDuration);

    defaults.style.setProperty(QStringLiteral("trackNormal"), QVariant::fromValue(style.track.resolvedNormalFill()));
    defaults.style.setProperty(QStringLiteral("trackHover"), QVariant::fromValue(style.track.resolvedHoverFill()));
    defaults.style.setProperty(QStringLiteral("trackPressed"), QVariant::fromValue(style.track.resolvedPressedFill()));
    defaults.style.setProperty(QStringLiteral("trackDisabled"), QVariant::fromValue(style.track.resolvedDisabledFill()));
    defaults.style.setProperty(QStringLiteral("handleNormal"), QVariant::fromValue(style.handle.resolvedNormalFill()));
    defaults.style.setProperty(QStringLiteral("handleHover"), QVariant::fromValue(style.handle.resolvedHoverFill()));
    defaults.style.setProperty(QStringLiteral("handlePressed"), QVariant::fromValue(style.handle.resolvedPressedFill()));
    defaults.style.setProperty(QStringLiteral("handleDisabled"), QVariant::fromValue(style.handle.resolvedDisabledFill()));
    defaults.style.setProperty(QStringLiteral("handleFocusRing"), style.handle.focusRingColor);
    defaults.style.setProperty(QStringLiteral("tooltipBackground"), QVariant::fromValue(style.tooltip.resolvedBackgroundFill()));
    defaults.style.setProperty(QStringLiteral("tooltipText"), style.tooltip.textColor);

    defaults.style.setRenderer(RendererRef::none());
    defaults.glass = PipelineEffectSync::captureGlassDefaults(pipeline);
    return defaults;
}

void SliderThemeSync::applyStyleFields(const ThemeApplyContext& context,
                                       SliderStyle& style,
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

    const auto applyExtraFill = [&](const QString& key, auto getCurrent, auto setFill) {
        if (!propChanged(key))
            return;
        const QVariant val = context.target.property(key);
        SurfaceFill parsed;
        if (val.isValid() && extractSliderFillExtra(val, &parsed)
            && !ResolvedSurface::fillsEqual(getCurrent(), parsed)) {
            setFill(parsed);
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;
        }
    };
    const auto applyExtraColor = [&](const QString& key, QColor& dest) {
        if (!propChanged(key))
            return;
        const QVariant val = context.target.property(key);
        QColor parsed;
        if (val.isValid() && extractSliderColorExtra(val, &parsed) && dest != parsed) {
            dest = parsed;
            changes.stateRefreshNeeded = true;
            changes.visualChanged = true;
        }
    };

    applyExtraFill(QStringLiteral("trackNormal"),
                   [&] { return style.track.resolvedNormalFill(); },
                   [&](const SurfaceFill& f) { style.track.setNormalFillValue(f); });
    applyExtraFill(QStringLiteral("trackHover"),
                   [&] { return style.track.resolvedHoverFill(); },
                   [&](const SurfaceFill& f) { style.track.setHoverFillValue(f); });
    applyExtraFill(QStringLiteral("trackPressed"),
                   [&] { return style.track.resolvedPressedFill(); },
                   [&](const SurfaceFill& f) { style.track.setPressedFillValue(f); });
    applyExtraFill(QStringLiteral("trackDisabled"),
                   [&] { return style.track.resolvedDisabledFill(); },
                   [&](const SurfaceFill& f) { style.track.setDisabledFillValue(f); });

    applyExtraFill(QStringLiteral("handleNormal"),
                   [&] { return style.handle.resolvedNormalFill(); },
                   [&](const SurfaceFill& f) { style.handle.setNormalFillValue(f); });
    applyExtraFill(QStringLiteral("handleHover"),
                   [&] { return style.handle.resolvedHoverFill(); },
                   [&](const SurfaceFill& f) { style.handle.setHoverFillValue(f); });
    applyExtraFill(QStringLiteral("handlePressed"),
                   [&] { return style.handle.resolvedPressedFill(); },
                   [&](const SurfaceFill& f) { style.handle.setPressedFillValue(f); });
    applyExtraFill(QStringLiteral("handleDisabled"),
                   [&] { return style.handle.resolvedDisabledFill(); },
                   [&](const SurfaceFill& f) { style.handle.setDisabledFillValue(f); });

    applyExtraColor(QStringLiteral("handleFocusRing"), style.handle.focusRingColor);
    applyExtraFill(QStringLiteral("tooltipBackground"),
                   [&] { return style.tooltip.resolvedBackgroundFill(); },
                   [&](const SurfaceFill& f) { style.tooltip.setBackgroundFillValue(f); });
    applyExtraColor(QStringLiteral("tooltipText"), style.tooltip.textColor);
}

ThemeBinding::SyncOutcome SliderThemeSync::syncStyleObjectOverrides(SliderStyle& style,
                                                                    SliderStyleFieldTracker& tracker,
                                                                    ThemeBinding* binding) {
    const SliderStyle defaults;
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

    binding->editExplicitOverrides([&](WidgetStyleData& patch) {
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

        writeBaseColor(StylePropertyNames::textColor(), tracker.markLabelColor.effective());
        writeStateColor(checked, StylePropertyNames::textColor(), tracker.markActiveLabelColor.effective());
        writeStateColor(disabled, StylePropertyNames::textColor(), tracker.markDisabledLabelColor.effective());
        if (tracker.stateAnimationDuration.effective().has_value())
            patch.setProperty(StylePropertyNames::animationDuration(), *tracker.stateAnimationDuration.effective());
        else
            patch.clearProperty(StylePropertyNames::animationDuration());

        writeBaseFill(QStringLiteral("trackNormal"), tracker.trackNormal.effective());
        writeBaseFill(QStringLiteral("trackHover"), tracker.trackHover.effective());
        writeBaseFill(QStringLiteral("trackPressed"), tracker.trackPressed.effective());
        writeBaseFill(QStringLiteral("trackDisabled"), tracker.trackDisabled.effective());

        writeBaseFill(QStringLiteral("handleNormal"), tracker.handleNormal.effective());
        writeBaseFill(QStringLiteral("handleHover"), tracker.handleHover.effective());
        writeBaseFill(QStringLiteral("handlePressed"), tracker.handlePressed.effective());
        writeBaseFill(QStringLiteral("handleDisabled"), tracker.handleDisabled.effective());

        writeBaseColor(QStringLiteral("handleFocusRing"), tracker.handleFocusRing.effective());
        writeBaseFill(QStringLiteral("tooltipBackground"), tracker.tooltipBackground.effective());
        writeBaseColor(QStringLiteral("tooltipText"), tracker.tooltipTextColor.effective());
    });

    if (binding->hasAppliedStyle() || binding->isDirty()) {
        binding->markLocalDirty();
        return binding->syncNow(true);
    }
    return ThemeBinding::SyncOutcome::Unchanged;
}

} // namespace animatedwidgets
