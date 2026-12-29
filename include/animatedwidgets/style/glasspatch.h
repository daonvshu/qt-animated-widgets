#pragma once

#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/patchvalue.h"

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

struct GlassPatch {
    StylePatchValue<bool> enabled;
    StylePatchValue<qreal> blurRadius;
    StylePatchValue<qreal> downsampleRatio;
    StylePatchValue<QColor> tint;
    StylePatchValue<qreal> saturation;
    StylePatchValue<qreal> brightness;
    StylePatchValue<qreal> hueDegrees;
    StylePatchValue<bool> edgeHighlight;
    StylePatchValue<QColor> edgeHighlightColor;
    StylePatchValue<bool> realtime;
    StylePatchValue<GlassStyle::BlurAlgorithm> blurAlgorithm;
    StylePatchValue<GlassStyle::BlurOutput> blurOutput;

    static GlassPatch replace(const ResolvedGlass& glass) {
        GlassPatch patch;
        patch.enabled = StylePatchValue<bool>::set(glass.enabled);
        patch.blurRadius = StylePatchValue<qreal>::set(glass.blurRadius);
        patch.downsampleRatio = StylePatchValue<qreal>::set(glass.downsampleRatio);
        patch.tint = StylePatchValue<QColor>::set(glass.tint);
        patch.saturation = StylePatchValue<qreal>::set(glass.saturation);
        patch.brightness = StylePatchValue<qreal>::set(glass.brightness);
        patch.hueDegrees = StylePatchValue<qreal>::set(glass.hueDegrees);
        patch.edgeHighlight = StylePatchValue<bool>::set(glass.edgeHighlight);
        patch.edgeHighlightColor = StylePatchValue<QColor>::set(glass.edgeHighlightColor);
        patch.realtime = StylePatchValue<bool>::set(glass.realtime);
        patch.blurAlgorithm = StylePatchValue<GlassStyle::BlurAlgorithm>::set(glass.blurAlgorithm);
        patch.blurOutput = StylePatchValue<GlassStyle::BlurOutput>::set(glass.blurOutput);
        return patch;
    }

    bool isEmpty() const {
        return enabled.isInherit() && blurRadius.isInherit() && downsampleRatio.isInherit()
            && tint.isInherit() && saturation.isInherit() && brightness.isInherit()
            && hueDegrees.isInherit() && edgeHighlight.isInherit()
            && edgeHighlightColor.isInherit() && realtime.isInherit()
            && blurAlgorithm.isInherit() && blurOutput.isInherit();
    }

    void mergeFrom(const GlassPatch& other) {
        if (this == &other)
            return;
        if (!other.enabled.isInherit()) enabled = other.enabled;
        if (!other.blurRadius.isInherit()) blurRadius = other.blurRadius;
        if (!other.downsampleRatio.isInherit()) downsampleRatio = other.downsampleRatio;
        if (!other.tint.isInherit()) tint = other.tint;
        if (!other.saturation.isInherit()) saturation = other.saturation;
        if (!other.brightness.isInherit()) brightness = other.brightness;
        if (!other.hueDegrees.isInherit()) hueDegrees = other.hueDegrees;
        if (!other.edgeHighlight.isInherit()) edgeHighlight = other.edgeHighlight;
        if (!other.edgeHighlightColor.isInherit()) edgeHighlightColor = other.edgeHighlightColor;
        if (!other.realtime.isInherit()) realtime = other.realtime;
        if (!other.blurAlgorithm.isInherit()) blurAlgorithm = other.blurAlgorithm;
        if (!other.blurOutput.isInherit()) blurOutput = other.blurOutput;
    }

    bool operator==(const GlassPatch& other) const {
        return enabled == other.enabled && blurRadius == other.blurRadius
            && downsampleRatio == other.downsampleRatio && tint == other.tint
            && saturation == other.saturation && brightness == other.brightness
            && hueDegrees == other.hueDegrees && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor && realtime == other.realtime
            && blurAlgorithm == other.blurAlgorithm && blurOutput == other.blurOutput;
    }

    bool operator!=(const GlassPatch& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets
