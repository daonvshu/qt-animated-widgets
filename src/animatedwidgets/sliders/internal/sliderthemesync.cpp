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

ResolvedStyle SliderThemeSync::captureDefaults(const SliderStyle& style, const SurfacePipeline* pipeline) {
    ResolvedStyle defaults;
    defaults.surface.background.normal = style.rail.resolvedNormalFill();
    defaults.surface.background.hover = style.rail.resolvedHoverFill();
    defaults.surface.background.disabled = style.rail.resolvedDisabledFill();
    defaults.surface.border.normal = style.handle.borderNormal;
    defaults.surface.border.hover = style.handle.borderHover;
    defaults.surface.border.pressed = style.handle.borderPressed;
    defaults.surface.border.disabled = style.handle.borderDisabled;
    defaults.surface.content.normal = style.mark.labelColor;
    defaults.surface.content.checked = style.mark.activeLabelColor;
    defaults.surface.content.disabled = style.mark.disabledLabelColor;
    defaults.surface.animationDuration = style.stateAnimationDuration;

    defaults.extras.insert(QStringLiteral("trackNormal"), QVariant::fromValue(style.track.resolvedNormalFill()));
    defaults.extras.insert(QStringLiteral("trackHover"), QVariant::fromValue(style.track.resolvedHoverFill()));
    defaults.extras.insert(QStringLiteral("trackPressed"), QVariant::fromValue(style.track.resolvedPressedFill()));
    defaults.extras.insert(QStringLiteral("trackDisabled"), QVariant::fromValue(style.track.resolvedDisabledFill()));
    defaults.extras.insert(QStringLiteral("handleNormal"), QVariant::fromValue(style.handle.resolvedNormalFill()));
    defaults.extras.insert(QStringLiteral("handleHover"), QVariant::fromValue(style.handle.resolvedHoverFill()));
    defaults.extras.insert(QStringLiteral("handlePressed"), QVariant::fromValue(style.handle.resolvedPressedFill()));
    defaults.extras.insert(QStringLiteral("handleDisabled"), QVariant::fromValue(style.handle.resolvedDisabledFill()));
    defaults.extras.insert(QStringLiteral("handleFocusRing"), style.handle.focusRingColor);
    defaults.extras.insert(QStringLiteral("tooltipBackground"), QVariant::fromValue(style.tooltip.resolvedBackgroundFill()));
    defaults.extras.insert(QStringLiteral("tooltipText"), style.tooltip.textColor);

    defaults.glass = PipelineEffectSync::captureGlassDefaults(pipeline);
    defaults.renderer = RendererSpec::defaultRenderer();
    return defaults;
}

void SliderThemeSync::applyStyleFields(const ThemeApplyContext& context,
                                       SliderStyle& style,
                                       ThemeApplyChanges& changes) {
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

    applyFill(context.forceFullSync || context.diff.background.normal.has_value(),
              style.rail.resolvedNormalFill(), context.target.surface.background.normal,
              [&](const SurfaceFill& f) { style.rail.setNormalFillValue(f); });
    applyFill(context.forceFullSync || context.diff.background.hover.has_value(),
              style.rail.resolvedHoverFill(), context.target.surface.background.hover,
              [&](const SurfaceFill& f) { style.rail.setHoverFillValue(f); });
    applyFill(context.forceFullSync || context.diff.background.disabled.has_value(),
              style.rail.resolvedDisabledFill(), context.target.surface.background.disabled,
              [&](const SurfaceFill& f) { style.rail.setDisabledFillValue(f); });

    applyColor(context.forceFullSync || context.diff.border.normal.has_value(),
               style.handle.borderNormal, context.target.surface.border.normal);
    applyColor(context.forceFullSync || context.diff.border.hover.has_value(),
               style.handle.borderHover, context.target.surface.border.hover);
    applyColor(context.forceFullSync || context.diff.border.pressed.has_value(),
               style.handle.borderPressed, context.target.surface.border.pressed);
    applyColor(context.forceFullSync || context.diff.border.disabled.has_value(),
               style.handle.borderDisabled, context.target.surface.border.disabled);

    applyColor(context.forceFullSync || context.diff.content.normal.has_value(),
               style.mark.labelColor, context.target.surface.content.normal);
    applyColor(context.forceFullSync || context.diff.content.checked.has_value(),
               style.mark.activeLabelColor, context.target.surface.content.checked);
    applyColor(context.forceFullSync || context.diff.content.disabled.has_value(),
               style.mark.disabledLabelColor, context.target.surface.content.disabled);

    if (context.forceFullSync || context.diff.animationDuration.has_value()) {
        const int dur = qMax(0, context.target.surface.animationDuration);
        if (style.stateAnimationDuration != dur) {
            style.stateAnimationDuration = dur;
            changes.stateRefreshNeeded = true;
        }
    }

    const auto applyExtraFill = [&](const QString& key, auto getCurrent, auto setFill) {
        if (!context.forceFullSync && !context.diff.updatedExtras.contains(key)
            && !context.diff.removedExtras.contains(key)) {
            return;
        }
        const auto it = context.target.extras.constFind(key);
        if (it != context.target.extras.cend()) {
            SurfaceFill parsed;
            if (extractSliderFillExtra(it.value(), &parsed)
                && !ResolvedSurface::fillsEqual(getCurrent(), parsed)) {
                setFill(parsed);
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }
        }
    };
    const auto applyExtraColor = [&](const QString& key, QColor& dest) {
        if (!context.forceFullSync && !context.diff.updatedExtras.contains(key)
            && !context.diff.removedExtras.contains(key)) {
            return;
        }
        const auto it = context.target.extras.constFind(key);
        if (it != context.target.extras.cend()) {
            QColor parsed;
            if (extractSliderColorExtra(it.value(), &parsed) && dest != parsed) {
                dest = parsed;
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }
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

    if (!binding)
        return ThemeBinding::SyncOutcome::Unchanged;

    binding->editExplicitOverrides([&](StyleRulePatch& patch) {
        const auto writeFill = [](StylePatchValue<SurfaceFill>& slot, const std::optional<SurfaceFill>& eff) {
            slot = eff.has_value() ? StylePatchValue<SurfaceFill>::set(*eff) : StylePatchValue<SurfaceFill>::inherit();
        };
        const auto writeColor = [](StylePatchValue<QColor>& slot, const std::optional<QColor>& eff) {
            slot = eff.has_value() ? StylePatchValue<QColor>::set(*eff) : StylePatchValue<QColor>::inherit();
        };
        const auto writeExtraFill = [&](const QString& key, const std::optional<SurfaceFill>& eff) {
            if (eff.has_value())
                patch.setExtraValue(key, QVariant::fromValue(*eff));
            else
                patch.setExtra(key, StylePatchValue<QVariant>::inherit());
        };
        const auto writeExtraColor = [&](const QString& key, const std::optional<QColor>& eff) {
            if (eff.has_value())
                patch.setExtraValue(key, *eff);
            else
                patch.setExtra(key, StylePatchValue<QVariant>::inherit());
        };

        writeFill(patch.surface().background.normal, tracker.railNormal.effective());
        writeFill(patch.surface().background.hover, tracker.railHover.effective());
        writeFill(patch.surface().background.disabled, tracker.railDisabled.effective());

        writeColor(patch.surface().border.normal, tracker.handleBorderNormal.effective());
        writeColor(patch.surface().border.hover, tracker.handleBorderHover.effective());
        writeColor(patch.surface().border.pressed, tracker.handleBorderPressed.effective());
        writeColor(patch.surface().border.disabled, tracker.handleBorderDisabled.effective());

        writeColor(patch.surface().content.normal, tracker.markLabelColor.effective());
        writeColor(patch.surface().content.checked, tracker.markActiveLabelColor.effective());
        writeColor(patch.surface().content.disabled, tracker.markDisabledLabelColor.effective());
        patch.surface().animationDuration = tracker.stateAnimationDuration.effective().has_value()
            ? StylePatchValue<int>::set(*tracker.stateAnimationDuration.effective())
            : StylePatchValue<int>::inherit();

        writeExtraFill(QStringLiteral("trackNormal"), tracker.trackNormal.effective());
        writeExtraFill(QStringLiteral("trackHover"), tracker.trackHover.effective());
        writeExtraFill(QStringLiteral("trackPressed"), tracker.trackPressed.effective());
        writeExtraFill(QStringLiteral("trackDisabled"), tracker.trackDisabled.effective());

        writeExtraFill(QStringLiteral("handleNormal"), tracker.handleNormal.effective());
        writeExtraFill(QStringLiteral("handleHover"), tracker.handleHover.effective());
        writeExtraFill(QStringLiteral("handlePressed"), tracker.handlePressed.effective());
        writeExtraFill(QStringLiteral("handleDisabled"), tracker.handleDisabled.effective());

        writeExtraColor(QStringLiteral("handleFocusRing"), tracker.handleFocusRing.effective());
        writeExtraFill(QStringLiteral("tooltipBackground"), tracker.tooltipBackground.effective());
        writeExtraColor(QStringLiteral("tooltipText"), tracker.tooltipTextColor.effective());
    });

    if (binding->hasAppliedStyle() || binding->isDirty()) {
        binding->markLocalDirty();
        return binding->syncNow(true);
    }
    return ThemeBinding::SyncOutcome::Unchanged;
}

} // namespace animatedwidgets
