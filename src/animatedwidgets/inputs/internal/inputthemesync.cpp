#include "animatedwidgets/inputs/internal/inputthemesync.h"

#include "animatedwidgets/core/valuetransition.h"

namespace animatedwidgets {

ResolvedStyle InputThemeSync::captureDefaults(const InputThemeDefaultsInput& input) {
    ResolvedStyle defaults;
    if (input.backgroundFill) {
        defaults.surface.background.normal = input.backgroundFill->fill(InputSurfaceFillState::State::Normal);
        defaults.surface.background.hover = input.backgroundFill->fill(InputSurfaceFillState::State::Hover);
        defaults.surface.background.pressed = input.backgroundFill->fill(InputSurfaceFillState::State::Focus);
        defaults.surface.background.checked = input.backgroundFill->fill(InputSurfaceFillState::State::Error);
        defaults.surface.background.disabled = input.backgroundFill->fill(InputSurfaceFillState::State::Disabled);
    }
    defaults.surface.border.normal = input.normalBorderColor;
    defaults.surface.border.hover = input.hoverBorderColor;
    defaults.surface.border.pressed = input.focusBorderColor;
    defaults.surface.border.checked = input.errorBorderColor;
    defaults.surface.border.disabled = input.disabledBorderColor;
    defaults.surface.content.normal = input.textColor;
    defaults.surface.content.disabled = input.disabledTextColor;
    defaults.surface.borderWidth = qreal(input.borderWidth);
    defaults.surface.cornerRadius = input.cornerRadius;
    defaults.surface.animationDuration = input.animationDuration;
    defaults.glass = PipelineEffectSync::captureGlassDefaults(input.pipeline);
    defaults.renderer = RendererSpec::defaultRenderer();
    return defaults;
}

void InputThemeSync::applySurfaceFields(const ThemeApplyContext& context,
                                        InputThemeStateRefs& state,
                                        ThemeApplyChanges& changes) {
    if (context.forceFullSync || context.diff.animationDuration.has_value()) {
        const int clamped = qMax(0, context.target.surface.animationDuration);
        if (state.animationDuration != clamped) {
            state.animationDuration = clamped;
            state.borderTransition.setDuration(state.animationDuration);
            state.backgroundFill.setAnimationDuration(state.animationDuration);
            changes.stateRefreshNeeded = true;
        }
    }

    if (context.forceFullSync || context.diff.categories.testFlag(StyleChangeCategory::Fill)) {
        auto applyFill = [&](InputSurfaceFillState::State slot, const SurfaceFill& next) {
            if (!ResolvedSurface::fillsEqual(state.backgroundFill.fill(slot), next)) {
                state.backgroundFill.setFill(slot, next);
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }
        };
        applyFill(InputSurfaceFillState::State::Normal, context.target.surface.background.normal);
        applyFill(InputSurfaceFillState::State::Hover, context.target.surface.background.hover);
        applyFill(InputSurfaceFillState::State::Focus, context.target.surface.background.pressed);
        applyFill(InputSurfaceFillState::State::Error, context.target.surface.background.checked);
        applyFill(InputSurfaceFillState::State::Disabled, context.target.surface.background.disabled);
    }

    if (context.forceFullSync || context.diff.categories.testFlag(StyleChangeCategory::Color)) {
        auto applyColor = [&](QColor& member, const QColor& next, bool affectsPalette) {
            if (next.isValid() && member != next) {
                member = next;
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
                if (affectsPalette)
                    changes.paletteChanged = true;
            }
        };
        applyColor(state.normalBorderColor, context.target.surface.border.normal, false);
        applyColor(state.hoverBorderColor, context.target.surface.border.hover, false);
        applyColor(state.focusBorderColor, context.target.surface.border.pressed, false);
        applyColor(state.errorBorderColor, context.target.surface.border.checked, false);
        applyColor(state.disabledBorderColor, context.target.surface.border.disabled, false);
        applyColor(state.textColor, context.target.surface.content.normal, true);
        applyColor(state.disabledTextColor, context.target.surface.content.disabled, true);
    }

    if (context.forceFullSync || context.diff.borderWidth.has_value()) {
        const int nextWidth = qMax(0, qRound(context.target.surface.borderWidth));
        if (state.borderWidth != nextWidth) {
            state.borderWidth = nextWidth;
            changes.geometryChanged = true;
            changes.scrollBarLayoutChanged = true;
            changes.visualChanged = true;
        }
    }

    if (context.forceFullSync || context.diff.cornerRadius.has_value()) {
        const int nextRadius = qMax(0, context.target.surface.cornerRadius);
        if (state.cornerRadius != nextRadius) {
            state.cornerRadius = nextRadius;
            changes.geometryChanged = true;
            changes.scrollBarLayoutChanged = true;
            changes.visualChanged = true;
        }
    }
}

} // namespace animatedwidgets
