#include "animatedwidgets/inputs/internal/inputthemesync.h"

#include "animatedwidgets/core/valuetransition.h"

namespace animatedwidgets {

WidgetThemeSpec InputThemeSync::buildWidgetSpec(const QStringList& typeChain) {
    WidgetThemeSpec spec;
    spec.typeChain = typeChain;
    spec.supportedStates = StateSet(StyleState::Hover) | StyleState::Focus
        | StyleState::Error | StyleState::ReadOnly | StyleState::Disabled;
    spec.semanticBindings = {
        {StylePropertyNames::backgroundColor(), StylePropertyNames::backgroundColor(), {}, true},
        {StylePropertyNames::borderColor(), StylePropertyNames::borderColor(), {}, false},
        {StylePropertyNames::textColor(), StylePropertyNames::textColor(), {}, false},
        {StylePropertyNames::borderWidth(), StylePropertyNames::borderWidth(), {}, false},
        {StylePropertyNames::cornerRadius(), StylePropertyNames::cornerRadius(), {}, false},
        {StylePropertyNames::animationDuration(), StylePropertyNames::animationDuration(), {}, false},
    };
    return spec;
}

ThemeWidgetDefaults InputThemeSync::captureDefaults(const InputThemeDefaultsInput& input) {
    ThemeWidgetDefaults defaults;
    if (input.backgroundFill) {
        defaults.style.setProperty(StylePropertyNames::backgroundColor(),
                                   QVariant::fromValue(input.backgroundFill->fill(InputSurfaceFillState::State::Normal)));
        defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(input.backgroundFill->fill(InputSurfaceFillState::State::Hover)));
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(input.backgroundFill->fill(InputSurfaceFillState::State::Focus)));
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(input.backgroundFill->fill(InputSurfaceFillState::State::Error)));
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::backgroundColor(),
                                        QVariant::fromValue(input.backgroundFill->fill(InputSurfaceFillState::State::Disabled)));
    }
    if (input.normalBorderColor.isValid())
        defaults.style.setProperty(StylePropertyNames::borderColor(), input.normalBorderColor);
    if (input.hoverBorderColor.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Hover), StylePropertyNames::borderColor(), input.hoverBorderColor);
    if (input.focusBorderColor.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Focus), StylePropertyNames::borderColor(), input.focusBorderColor);
    if (input.errorBorderColor.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Error), StylePropertyNames::borderColor(), input.errorBorderColor);
    if (input.disabledBorderColor.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::borderColor(), input.disabledBorderColor);
    if (input.textColor.isValid())
        defaults.style.setProperty(StylePropertyNames::textColor(), input.textColor);
    if (input.disabledTextColor.isValid())
        defaults.style.setStateProperty(StateSet(StyleState::Disabled), StylePropertyNames::textColor(), input.disabledTextColor);
    defaults.style.setProperty(StylePropertyNames::borderWidth(), qreal(input.borderWidth));
    defaults.style.setProperty(StylePropertyNames::cornerRadius(), input.cornerRadius);
    defaults.style.setProperty(StylePropertyNames::animationDuration(), input.animationDuration);
    defaults.glass = PipelineEffectSync::captureGlassDefaults(input.pipeline);
    return defaults;
}

void InputThemeSync::applySurfaceFields(const ThemeApplyContext& context,
                                        InputThemeStateRefs& state,
                                        ThemeApplyChanges& changes) {
    if (context.forceFullSync() || context.diff.categories.testFlag(StyleChangeCategory::Animation)) {
        const int clamped = qMax(0, context.target.animationDuration(state.animationDuration));
        if (state.animationDuration != clamped) {
            state.animationDuration = clamped;
            state.borderTransition.setDuration(state.animationDuration);
            state.backgroundFill.setAnimationDuration(state.animationDuration);
            changes.stateRefreshNeeded = true;
        }
    }

    if (context.forceFullSync() || context.diff.categories.testFlag(StyleChangeCategory::Fill)) {
        auto applyFill = [&](InputSurfaceFillState::State slot, const SurfaceFill& next) {
            if (!ResolvedSurface::fillsEqual(state.backgroundFill.fill(slot), next)) {
                state.backgroundFill.setFill(slot, next);
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
            }
        };
        applyFill(InputSurfaceFillState::State::Normal, context.target.backgroundFill());
        applyFill(InputSurfaceFillState::State::Hover, context.target.backgroundFill(StateSet(StyleState::Hover)));
        applyFill(InputSurfaceFillState::State::Focus, context.target.backgroundFill(StateSet(StyleState::Focus)));
        applyFill(InputSurfaceFillState::State::Error, context.target.backgroundFill(StateSet(StyleState::Error)));
        applyFill(InputSurfaceFillState::State::Disabled, context.target.backgroundFill(StateSet(StyleState::Disabled)));
    }

    if (context.forceFullSync() || context.diff.categories.testFlag(StyleChangeCategory::Color)) {
        auto applyColor = [&](QColor& member, const QColor& next, bool affectsPalette) {
            if (next.isValid() && member != next) {
                member = next;
                changes.stateRefreshNeeded = true;
                changes.visualChanged = true;
                if (affectsPalette)
                    changes.paletteChanged = true;
            }
        };
        applyColor(state.normalBorderColor, context.target.borderColor(), false);
        applyColor(state.hoverBorderColor, context.target.borderColor(StateSet(StyleState::Hover)), false);
        applyColor(state.focusBorderColor, context.target.borderColor(StateSet(StyleState::Focus)), false);
        applyColor(state.errorBorderColor, context.target.borderColor(StateSet(StyleState::Error)), false);
        applyColor(state.disabledBorderColor, context.target.borderColor(StateSet(StyleState::Disabled)), false);
        applyColor(state.textColor, context.target.textColor(), true);
        applyColor(state.disabledTextColor, context.target.textColor(StateSet(StyleState::Disabled)), true);
    }

    if (context.forceFullSync() || context.diff.categories.testFlag(StyleChangeCategory::Geometry)) {
        const int nextWidth = qMax(0, qRound(context.target.borderWidth({}, qreal(state.borderWidth))));
        if (state.borderWidth != nextWidth) {
            state.borderWidth = nextWidth;
            changes.geometryChanged = true;
            changes.scrollBarLayoutChanged = true;
            changes.visualChanged = true;
        }

        const int nextRadius = qMax(0, context.target.cornerRadius(state.cornerRadius));
        if (state.cornerRadius != nextRadius) {
            state.cornerRadius = nextRadius;
            changes.geometryChanged = true;
            changes.scrollBarLayoutChanged = true;
            changes.visualChanged = true;
        }
    }
}

} // namespace animatedwidgets
