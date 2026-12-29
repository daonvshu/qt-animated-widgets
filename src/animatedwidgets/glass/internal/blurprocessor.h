#pragma once

#include "animatedwidgets/style/glassstyle.h"

#include <QImage>

namespace animatedwidgets::glassdetail {

struct BlurOptions {
    qreal radius = 24.0;
    qreal downsampleRatio = 0.5;
    GlassStyle::BlurAlgorithm algorithm = GlassStyle::defaultBlurAlgorithm();
    GlassStyle::BlurOutput output = GlassStyle::BlurOutput::FullResolution;
};

struct BlurTimings {
    qint64 formatNs = 0;
    qint64 downsampleNs = 0;
    qint64 kernelNs = 0;
    qint64 horizontalNs = 0;
    qint64 verticalNs = 0;
    qint64 upsampleNs = 0;
    qint64 totalNs = 0;
    qint64 scratchBytes = 0;
    int imageAllocations = 0;
    bool usedAvx2 = false;
};

class BlurProcessor {
public:
    static bool hasSimdGaussianSupport();

    virtual ~BlurProcessor() = default;
    virtual QImage process(const QImage& source, const BlurOptions& options) = 0;
    virtual QImage processProfiled(const QImage& source, const BlurOptions& options, BlurTimings& timings);
};

class CpuGaussianBlur final : public BlurProcessor {
public:
    QImage process(const QImage& source, const BlurOptions& options) override;
    QImage processProfiled(const QImage& source, const BlurOptions& options, BlurTimings& timings) override;
};

class GlassColorProcessor final {
public:
    static QImage adjustColor(const QImage& image, qreal saturation, qreal brightness, qreal hueDegrees);
};

} // namespace animatedwidgets::glassdetail
