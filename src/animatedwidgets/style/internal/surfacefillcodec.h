#pragma once

#include "animatedwidgets/style/surfacefill.h"

#include <QString>

namespace animatedwidgets {

class SurfaceFillCodec final {
public:
    static QString encode(const SurfaceFill& fill);
    static SurfaceFill decode(const QString& text, bool* ok = nullptr);
};

} // namespace animatedwidgets
