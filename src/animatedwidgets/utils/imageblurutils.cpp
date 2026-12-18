#include "animatedwidgets/utils/imageblurutils.h"

#include "animatedwidgets/glass/internal/blurprocessor.h"

namespace animatedwidgets {

QImage ImageBlurUtils::blur(const QImage& source, qreal radius, qreal downsampleRatio,
                            GlassStyle::BlurAlgorithm algorithm) {
    if (source.isNull() || radius <= 0.0)
        return source;

    glassdetail::BlurOptions options;
    options.radius = radius;
    options.downsampleRatio = downsampleRatio;
    options.algorithm = algorithm;
    options.output = GlassStyle::BlurOutput::FullResolution;

    glassdetail::CpuGaussianBlur processor;
    return processor.process(source, options);
}

} // namespace animatedwidgets
