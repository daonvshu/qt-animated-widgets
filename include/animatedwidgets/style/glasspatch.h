#pragma once

#include "animatedwidgets/style/patchvalue.h"

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

// Shared numeric bounds enforced by both theme resolution and GlassSurface sanitization.
struct GlassConstraints {
    static constexpr qreal minBlurRadius = 0.0;
    static constexpr qreal maxBlurRadius = 48.0;
    static constexpr qreal minDownsampleRatio = 0.125;
    static constexpr qreal maxDownsampleRatio = 1.0;
    static constexpr qreal minSaturation = 0.0;
    static constexpr qreal maxSaturation = 3.0;
    static constexpr qreal minBrightness = 0.0;
    static constexpr qreal maxBrightness = 3.0;
    static constexpr qreal minHueDegrees = -360.0;
    static constexpr qreal maxHueDegrees = 360.0;
};

struct ResolvedGlass {
    bool enabled = false;
    qreal blurRadius = 6.0;
    qreal downsampleRatio = 0.5;
    QColor tint = Qt::transparent;
    qreal saturation = 1.15;
    qreal brightness = 1.0;
    qreal hueDegrees = 0.0;
    bool edgeHighlight = false;
    QColor edgeHighlightColor = QColor(255, 255, 255, 84);
    bool realtime = true;

    bool operator==(const ResolvedGlass& other) const {
        return enabled == other.enabled
            && qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            && qFuzzyCompare(downsampleRatio + 1.0, other.downsampleRatio + 1.0)
            && tint == other.tint
            && qFuzzyCompare(saturation + 1.0, other.saturation + 1.0)
            && qFuzzyCompare(brightness + 1.0, other.brightness + 1.0)
            && qFuzzyCompare(hueDegrees + 1.0, other.hueDegrees + 1.0)
            && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor
            && realtime == other.realtime;
    }

    bool operator!=(const ResolvedGlass& other) const {
        return !(*this == other);
    }
};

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
        return patch;
    }

    bool isEmpty() const {
        return enabled.isInherit() && blurRadius.isInherit() && downsampleRatio.isInherit()
            && tint.isInherit() && saturation.isInherit() && brightness.isInherit()
            && hueDegrees.isInherit() && edgeHighlight.isInherit()
            && edgeHighlightColor.isInherit() && realtime.isInherit();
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
    }

    bool operator==(const GlassPatch& other) const {
        return enabled == other.enabled && blurRadius == other.blurRadius
            && downsampleRatio == other.downsampleRatio && tint == other.tint
            && saturation == other.saturation && brightness == other.brightness
            && hueDegrees == other.hueDegrees && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor && realtime == other.realtime;
    }

    bool operator!=(const GlassPatch& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets
