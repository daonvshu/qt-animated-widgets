#pragma once

#include "animatedwidgets/style/glasspatch.h"

#include <QColor>
#include <QMetaType>
#include <QObject>

namespace animatedwidgets {

struct GlassStyle {
    Q_GADGET

public:
    enum class BlurAlgorithm {
        OriginalGaussian,
        OptimizedGaussian,
        BoxGaussian,
#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
        SimdGaussian,
#endif
    };
    Q_ENUM(BlurAlgorithm)

    enum class BlurOutput {
        FullResolution,
        SampledResolution,
    };
    Q_ENUM(BlurOutput)

    enum class BackdropMode {
        Widget,
        Window,
        Image,
    };
    Q_ENUM(BackdropMode)

    static constexpr int maxBlurRadius = static_cast<int>(GlassConstraints::maxBlurRadius);

    static constexpr BlurAlgorithm defaultBlurAlgorithm() {
#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
        return BlurAlgorithm::SimdGaussian;
#else
        return BlurAlgorithm::OptimizedGaussian;
#endif
    }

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
    BlurAlgorithm blurAlgorithm = defaultBlurAlgorithm();
    BlurOutput blurOutput = BlurOutput::FullResolution;

    bool operator==(const GlassStyle& other) const {
        return enabled == other.enabled
            && qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            && qFuzzyCompare(downsampleRatio + 1.0, other.downsampleRatio + 1.0)
            && tint == other.tint
            && qFuzzyCompare(saturation + 1.0, other.saturation + 1.0)
            && qFuzzyCompare(brightness + 1.0, other.brightness + 1.0)
            && qFuzzyCompare(hueDegrees + 1.0, other.hueDegrees + 1.0)
            && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor
            && realtime == other.realtime
            && blurAlgorithm == other.blurAlgorithm
            && blurOutput == other.blurOutput;
    }

    bool operator!=(const GlassStyle& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::GlassStyle)
