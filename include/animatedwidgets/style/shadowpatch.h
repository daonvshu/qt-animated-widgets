#pragma once

#include "animatedwidgets/style/patchvalue.h"

#include <QColor>
#include <QPoint>

namespace animatedwidgets {

struct ResolvedShadow {
    bool visible = false;
    QColor color = QColor(0, 0, 0, 48);
    int radius = 12;
    QPoint offset = QPoint(0, 0);

    bool operator==(const ResolvedShadow& other) const {
        return visible == other.visible && color == other.color
            && radius == other.radius && offset == other.offset;
    }

    bool operator!=(const ResolvedShadow& other) const {
        return !(*this == other);
    }
};

struct ShadowPatch {
    StylePatchValue<bool> visible;
    StylePatchValue<QColor> color;
    StylePatchValue<int> radius;
    StylePatchValue<QPoint> offset;

    static ShadowPatch replace(const ResolvedShadow& shadow) {
        ShadowPatch patch;
        patch.visible = StylePatchValue<bool>::set(shadow.visible);
        patch.color = StylePatchValue<QColor>::set(shadow.color);
        patch.radius = StylePatchValue<int>::set(shadow.radius);
        patch.offset = StylePatchValue<QPoint>::set(shadow.offset);
        return patch;
    }

    bool isEmpty() const {
        return visible.isInherit() && color.isInherit() && radius.isInherit() && offset.isInherit();
    }

    void mergeFrom(const ShadowPatch& other) {
        if (this == &other)
            return;
        if (!other.visible.isInherit()) visible = other.visible;
        if (!other.color.isInherit()) color = other.color;
        if (!other.radius.isInherit()) radius = other.radius;
        if (!other.offset.isInherit()) offset = other.offset;
    }

    bool operator==(const ShadowPatch& other) const {
        return visible == other.visible && color == other.color
            && radius == other.radius && offset == other.offset;
    }

    bool operator!=(const ShadowPatch& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets
