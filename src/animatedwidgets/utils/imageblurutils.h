#pragma once

#include "animatedwidgets/glass/glassstyle.h"

#include <QImage>

namespace animatedwidgets {

class ImageBlurUtils final {
public:
    static QImage blur(const QImage& source, qreal radius, qreal downsampleRatio = 0.5,
                       GlassStyle::BlurAlgorithm algorithm = GlassStyle::defaultBlurAlgorithm());
};

} // namespace animatedwidgets
