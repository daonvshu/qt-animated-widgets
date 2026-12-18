#pragma once

#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfacepipeline.h"

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

class PipelineEffectUtils final {
public:
    static bool isSheenEnabled(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->isEnabled() : false;
    }

    static void setSheenEnabled(SurfacePipeline* pipeline, bool enabled) {
        if (!pipeline || (!enabled && !pipeline->effect<SheenEffect>()))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setEnabled(enabled);
    }

    static SheenEffect::Trigger sheenTrigger(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->trigger() : SheenEffect::defaultTrigger();
    }

    static void setSheenTrigger(SurfacePipeline* pipeline, SheenEffect::Trigger trigger) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && trigger == SheenEffect::defaultTrigger()))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setTrigger(trigger);
    }

    static QColor sheenColor(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->color() : SheenEffect::defaultColor();
    }

    static void setSheenColor(SurfacePipeline* pipeline, const QColor& color) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && color == SheenEffect::defaultColor()))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setColor(color);
    }

    static double sheenAngle(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->angle() : SheenEffect::defaultAngle();
    }

    static void setSheenAngle(SurfacePipeline* pipeline, double degrees) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && qFuzzyCompare(degrees + 1.0, SheenEffect::defaultAngle() + 1.0)))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setAngle(degrees);
    }

    static double sheenWidth(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->width() : SheenEffect::defaultWidth();
    }

    static void setSheenWidth(SurfacePipeline* pipeline, double normalizedWidth) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && qFuzzyCompare(normalizedWidth + 1.0, SheenEffect::defaultWidth() + 1.0)))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setWidth(normalizedWidth);
    }

    static int sheenDuration(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->duration() : SheenEffect::defaultDuration();
    }

    static void setSheenDuration(SurfacePipeline* pipeline, int milliseconds) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && milliseconds == SheenEffect::defaultDuration()))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setDuration(milliseconds);
    }

    static int sheenInterval(const SurfacePipeline* pipeline) {
        const SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr;
        return sheen ? sheen->interval() : SheenEffect::defaultInterval();
    }

    static void setSheenInterval(SurfacePipeline* pipeline, int milliseconds) {
        if (!pipeline || (!pipeline->effect<SheenEffect>() && milliseconds == SheenEffect::defaultInterval()))
            return;
        if (SheenEffect* sheen = pipeline->ensureEffect<SheenEffect>())
            sheen->setInterval(milliseconds);
    }

    static void playSheen(SurfacePipeline* pipeline) {
        if (SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr)
            sheen->play();
    }

    static void stopSheen(SurfacePipeline* pipeline) {
        if (SheenEffect* sheen = pipeline ? pipeline->effect<SheenEffect>() : nullptr)
            sheen->stop();
    }

    static bool isSpotlightEnabled(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->isEnabled() : false;
    }

    static void setSpotlightEnabled(SurfacePipeline* pipeline, bool enabled) {
        if (!pipeline || (!enabled && !pipeline->effect<SpotlightEffect>()))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setEnabled(enabled);
    }

    static QColor spotlightColor(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->color() : SpotlightEffect::defaultColor();
    }

    static void setSpotlightColor(SurfacePipeline* pipeline, const QColor& color) {
        if (!pipeline || (!pipeline->effect<SpotlightEffect>() && color == SpotlightEffect::defaultColor()))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setColor(color);
    }

    static double spotlightRadius(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->radius() : SpotlightEffect::defaultRadius();
    }

    static void setSpotlightRadius(SurfacePipeline* pipeline, double radius) {
        if (!pipeline || (!pipeline->effect<SpotlightEffect>() && qFuzzyCompare(radius + 1.0, SpotlightEffect::defaultRadius() + 1.0)))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setRadius(radius);
    }

    static bool spotlightBorderHighlight(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->borderHighlight() : SpotlightEffect::defaultBorderHighlight();
    }

    static void setSpotlightBorderHighlight(SurfacePipeline* pipeline, bool enabled) {
        if (!pipeline || (!pipeline->effect<SpotlightEffect>() && enabled == SpotlightEffect::defaultBorderHighlight()))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setBorderHighlight(enabled);
    }

    static QColor spotlightBorderColor(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->borderColor() : SpotlightEffect::defaultBorderColor();
    }

    static void setSpotlightBorderColor(SurfacePipeline* pipeline, const QColor& color) {
        if (!pipeline || (!pipeline->effect<SpotlightEffect>() && color == SpotlightEffect::defaultBorderColor()))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setBorderColor(color);
    }

    static int spotlightFadeDuration(const SurfacePipeline* pipeline) {
        const SpotlightEffect* spotlight = pipeline ? pipeline->effect<SpotlightEffect>() : nullptr;
        return spotlight ? spotlight->fadeDuration() : SpotlightEffect::defaultFadeDuration();
    }

    static void setSpotlightFadeDuration(SurfacePipeline* pipeline, int milliseconds) {
        if (!pipeline || (!pipeline->effect<SpotlightEffect>() && milliseconds == SpotlightEffect::defaultFadeDuration()))
            return;
        if (SpotlightEffect* spotlight = pipeline->ensureEffect<SpotlightEffect>())
            spotlight->setFadeDuration(milliseconds);
    }
};

} // namespace animatedwidgets
