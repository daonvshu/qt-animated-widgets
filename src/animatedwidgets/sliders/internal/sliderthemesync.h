#pragma once

#include "animatedwidgets/sliders/sliderappearance.h"
#include "animatedwidgets/theme/internal/pipelineeffectsync.h"

namespace animatedwidgets {

// Tracks themeable fields contributed by setSliderStyle() separately from direct single-field setters.
struct SliderStyleFieldTracker {
    LayeredOverrideSlot<SurfaceFill> railNormal;
    LayeredOverrideSlot<SurfaceFill> railHover;
    LayeredOverrideSlot<SurfaceFill> railDisabled;
    LayeredOverrideSlot<SurfaceFill> trackNormal;
    LayeredOverrideSlot<SurfaceFill> trackHover;
    LayeredOverrideSlot<SurfaceFill> trackPressed;
    LayeredOverrideSlot<SurfaceFill> trackDisabled;
    LayeredOverrideSlot<SurfaceFill> handleNormal;
    LayeredOverrideSlot<SurfaceFill> handleHover;
    LayeredOverrideSlot<SurfaceFill> handlePressed;
    LayeredOverrideSlot<SurfaceFill> handleDisabled;
    LayeredOverrideSlot<QColor> handleBorderNormal;
    LayeredOverrideSlot<QColor> handleBorderHover;
    LayeredOverrideSlot<QColor> handleBorderPressed;
    LayeredOverrideSlot<QColor> handleBorderDisabled;
    LayeredOverrideSlot<QColor> handleFocusRing;
    LayeredOverrideSlot<QColor> markDotNormal;
    LayeredOverrideSlot<QColor> markDotActive;
    LayeredOverrideSlot<QColor> markDotDisabled;
    LayeredOverrideSlot<QColor> markDotBorderNormal;
    LayeredOverrideSlot<QColor> markDotBorderActive;
    LayeredOverrideSlot<QColor> markDotBorderDisabled;
    LayeredOverrideSlot<QColor> tickNormal;
    LayeredOverrideSlot<QColor> tickDisabled;
    LayeredOverrideSlot<QColor> markLabelColor;
    LayeredOverrideSlot<QColor> markActiveLabelColor;
    LayeredOverrideSlot<QColor> markDisabledLabelColor;
    LayeredOverrideSlot<SurfaceFill> tooltipBackground;
    LayeredOverrideSlot<QColor> tooltipTextColor;
    LayeredOverrideSlot<int> stateAnimationDuration;

    void clearAll() {
        *this = {};
    }
};

// Shared theme default capture, override recording, and diff application for Slider2 and RangeSlider.
class SliderThemeSync final {
public:
    static StateSet interactionStates(const QWidget& widget, StateSet states);
    static void applyMarkStates(const ResolvedStyleV2& target, StateSet states, SliderAppearance& style);
    static WidgetThemeSpec buildWidgetSpec(const QStringList& typeChain);

    static ThemeWidgetDefaults captureDefaults(const SliderAppearance& style, const SurfacePipeline* pipeline);

    static void applyStyleFields(const ThemeApplyContext& context,
                                 SliderAppearance& style,
                                 ThemeApplyChanges& changes);

    // Reconciles layered direct vs style-object overrides and immediately merges active theme values.
    static ThemeBinding::SyncOutcome syncStyleObjectOverrides(SliderAppearance& style,
                                                              SliderStyleFieldTracker& tracker,
                                                              ThemeBinding* binding);
};

} // namespace animatedwidgets
