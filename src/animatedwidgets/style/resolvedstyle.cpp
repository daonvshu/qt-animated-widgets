#include "animatedwidgets/style/resolvedstyle.h"
#include "animatedwidgets/style/internal/stylesnapshotutils.h"

namespace animatedwidgets {

bool ResolvedSurface::fillsEqual(const SurfaceFill& a, const SurfaceFill& b) {
    if (a.type() != b.type())
        return false;

    if (a.type() == SurfaceFill::Type::Image) {
        if (!qFuzzyCompare(a.opacity() + 1.0, b.opacity() + 1.0)
            || !qFuzzyCompare(a.grainStrength() + 1.0, b.grainStrength() + 1.0)
            || !qFuzzyCompare(a.grainScale() + 1.0, b.grainScale() + 1.0)
            || a.imageFillMode() != b.imageFillMode()
            || a.ninePatchMargins() != b.ninePatchMargins()
            || a.imageOverlay() != b.imageOverlay()) {
            return false;
        }
        if (!a.imageSource().isEmpty() || !b.imageSource().isEmpty())
            return a.imageSource() == b.imageSource();
        return a == b;
    }

    return a == b;
}

bool ResolvedEffect::operator==(const ResolvedEffect& other) const {
    return effectId == other.effectId && enabled == other.enabled && zOrder == other.zOrder
        && StyleSnapshotUtils::mapsEqual(properties, other.properties);
}

bool ResolvedEffect::operator!=(const ResolvedEffect& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
