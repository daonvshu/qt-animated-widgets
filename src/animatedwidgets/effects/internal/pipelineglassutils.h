#pragma once

#include "animatedwidgets/effects/surfacepipeline.h"
#include "animatedwidgets/glass/glassstyle.h"
#include "animatedwidgets/glass/glasssurface.h"

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

class PipelineGlassUtils final {
public:
    static GlassStyle glassStyle(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->glassStyle() : GlassStyle{};
    }

    static void setGlassStyle(SurfacePipeline* pipeline, const GlassStyle& style) {
        if (!pipeline || (!pipeline->hasGlass() && style == GlassStyle{}))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setGlassStyle(style);
    }

    static bool isGlassEnabled(const SurfacePipeline* pipeline) {
        return pipeline ? pipeline->isGlassEnabled() : false;
    }

    static void setGlassEnabled(SurfacePipeline* pipeline, bool enabled) {
        if (!pipeline || (!enabled && !pipeline->hasGlass()))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setEnabled(enabled);
    }

    static double blurRadius(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->blurRadius() : GlassStyle{}.blurRadius;
    }

    static void setBlurRadius(SurfacePipeline* pipeline, double radius) {
        if (!pipeline || (!pipeline->hasGlass() && qFuzzyCompare(radius + 1.0, GlassStyle{}.blurRadius + 1.0)))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setBlurRadius(radius);
    }

    static double downsampleRatio(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->downsampleRatio() : GlassStyle{}.downsampleRatio;
    }

    static void setDownsampleRatio(SurfacePipeline* pipeline, double ratio) {
        if (!pipeline || (!pipeline->hasGlass() && qFuzzyCompare(ratio + 1.0, GlassStyle{}.downsampleRatio + 1.0)))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setDownsampleRatio(ratio);
    }

    static QColor tint(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->tint() : GlassStyle{}.tint;
    }

    static void setTint(SurfacePipeline* pipeline, const QColor& color) {
        if (!pipeline || (!pipeline->hasGlass() && color == GlassStyle{}.tint))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setTint(color);
    }

    static double saturation(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->saturation() : GlassStyle{}.saturation;
    }

    static void setSaturation(SurfacePipeline* pipeline, double saturation) {
        if (!pipeline || (!pipeline->hasGlass() && qFuzzyCompare(saturation + 1.0, GlassStyle{}.saturation + 1.0)))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setSaturation(saturation);
    }

    static double brightness(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->brightness() : GlassStyle{}.brightness;
    }

    static void setBrightness(SurfacePipeline* pipeline, double brightness) {
        if (!pipeline || (!pipeline->hasGlass() && qFuzzyCompare(brightness + 1.0, GlassStyle{}.brightness + 1.0)))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setBrightness(brightness);
    }

    static double hueDegrees(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->hueDegrees() : GlassStyle{}.hueDegrees;
    }

    static void setHueDegrees(SurfacePipeline* pipeline, double degrees) {
        if (!pipeline || (!pipeline->hasGlass() && qFuzzyCompare(degrees + 1.0, GlassStyle{}.hueDegrees + 1.0)))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setHueDegrees(degrees);
    }

    static bool edgeHighlight(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->edgeHighlight() : GlassStyle{}.edgeHighlight;
    }

    static void setEdgeHighlight(SurfacePipeline* pipeline, bool enabled) {
        if (!pipeline || (!pipeline->hasGlass() && enabled == GlassStyle{}.edgeHighlight))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setEdgeHighlight(enabled);
    }

    static QColor edgeHighlightColor(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->edgeHighlightColor() : GlassStyle{}.edgeHighlightColor;
    }

    static void setEdgeHighlightColor(SurfacePipeline* pipeline, const QColor& color) {
        if (!pipeline || (!pipeline->hasGlass() && color == GlassStyle{}.edgeHighlightColor))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setEdgeHighlightColor(color);
    }

    static bool isRealtime(const SurfacePipeline* pipeline) {
        const GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr;
        return glass ? glass->isRealtime() : GlassStyle{}.realtime;
    }

    static void setRealtime(SurfacePipeline* pipeline, bool realtime) {
        if (!pipeline || (!pipeline->hasGlass() && realtime == GlassStyle{}.realtime))
            return;
        if (GlassSurface* glass = pipeline->glass(true))
            glass->setRealtime(realtime);
    }

    static GlassSurface* glassSurface(const SurfacePipeline* pipeline) {
        return pipeline ? pipeline->glass(true) : nullptr;
    }

    static void refreshBackdrop(SurfacePipeline* pipeline) {
        if (GlassSurface* glass = pipeline ? pipeline->glass(false) : nullptr)
            glass->refreshBackdrop();
    }
};

} // namespace animatedwidgets
