#pragma once

#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QFlags>
#include <QVariantMap>

namespace animatedwidgets {

class ResolvedSurface final {
public:
    static bool fillsEqual(const SurfaceFill& a, const SurfaceFill& b);
};

struct ResolvedEffect {
    QString effectId;
    bool enabled = true;
    int zOrder = 0;
    QVariantMap properties;

    bool operator==(const ResolvedEffect& other) const;
    bool operator!=(const ResolvedEffect& other) const;
};

enum class StyleChangeCategory : quint32 {
    None = 0,
    Geometry = 1u << 0,
    Color = 1u << 1,
    Fill = 1u << 2,
    Glass = 1u << 3,
    Shadow = 1u << 4,
    Effects = 1u << 5,
    Renderer = 1u << 6,
    Animation = 1u << 7,
    Extras = 1u << 8
};
Q_DECLARE_FLAGS(StyleChangeCategories, StyleChangeCategory)
Q_DECLARE_OPERATORS_FOR_FLAGS(StyleChangeCategories)

} // namespace animatedwidgets
