#pragma once

#include "animatedwidgets/sliders/sliderstyle.h"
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
    static WidgetThemeSpec buildWidgetSpec(const QStringList& typeChain);

    static ThemeWidgetDefaults captureDefaults(const SliderStyle& style, const SurfacePipeline* pipeline);

    static void applyStyleFields(const ThemeApplyContext& context,
                                 SliderStyle& style,
                                 ThemeApplyChanges& changes);

    // Reconciles layered direct vs style-object overrides and immediately merges active theme values.
    static ThemeBinding::SyncOutcome syncStyleObjectOverrides(SliderStyle& style,
                                                              SliderStyleFieldTracker& tracker,
                                                              ThemeBinding* binding);
};

} // namespace animatedwidgets
