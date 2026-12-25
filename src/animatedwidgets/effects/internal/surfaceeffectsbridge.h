#pragma once

#include "animatedwidgets/effects/surfaceeffects.h"

#include <QSet>
#include <QString>

#include <functional>
#include <memory>

namespace animatedwidgets {

class EffectRegistry;
class PipelineEffectSync;
class SurfacePipeline;
class ThemeBinding;

// Internal factory and wiring bridge so SurfaceEffects stays free of theme/pipeline implementation details.
class SurfaceEffectsBridge final {
public:
    struct Options {
        ThemeBinding* themeBinding = nullptr;
        PipelineEffectSync* effectSync = nullptr;
        std::function<const EffectRegistry&()> effectRegistry;
        std::function<void()> onGlassChanged;
        QSet<QString> protectedEffectIds;
        bool glassSupported = true;
    };

    static std::unique_ptr<SurfaceEffects> create(SurfacePipeline* pipeline, QObject* parent = nullptr);
    static void configure(SurfaceEffects* effects, Options options);
    static void setThemeBinding(SurfaceEffects* effects, ThemeBinding* binding);
};

} // namespace animatedwidgets
