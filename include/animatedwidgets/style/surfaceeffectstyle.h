#pragma once

#include <QColor>
#include <QMetaType>
#include <QObject>

namespace animatedwidgets {

struct SurfaceEffectStyle {
    Q_GADGET

public:
    enum class SheenTrigger {
        Manual,
        OnHover,
        Loop,
    };
    Q_ENUM(SheenTrigger)

    bool sheenEnabled = false;
    SheenTrigger sheenTrigger = SheenTrigger::OnHover;
    QColor sheenColor = QColor(255, 255, 255, 115);
    qreal sheenAngle = 25.0;
    qreal sheenWidth = 0.35;
    int sheenDuration = 750;
    int sheenInterval = 2200;

    bool spotlightEnabled = false;
    QColor spotlightColor = QColor(147, 197, 253, 105);
    qreal spotlightRadius = 120.0;
    bool spotlightBorderHighlight = true;
    QColor spotlightBorderColor = QColor(191, 219, 254, 185);
    int spotlightFadeDuration = 220;

    bool isActive() const {
        return sheenEnabled || spotlightEnabled;
    }

    bool operator==(const SurfaceEffectStyle& other) const {
        return sheenEnabled == other.sheenEnabled
            && sheenTrigger == other.sheenTrigger
            && sheenColor == other.sheenColor
            && qFuzzyCompare(sheenAngle + 1.0, other.sheenAngle + 1.0)
            && qFuzzyCompare(sheenWidth + 1.0, other.sheenWidth + 1.0)
            && sheenDuration == other.sheenDuration
            && sheenInterval == other.sheenInterval
            && spotlightEnabled == other.spotlightEnabled
            && spotlightColor == other.spotlightColor
            && qFuzzyCompare(spotlightRadius + 1.0, other.spotlightRadius + 1.0)
            && spotlightBorderHighlight == other.spotlightBorderHighlight
            && spotlightBorderColor == other.spotlightBorderColor
            && spotlightFadeDuration == other.spotlightFadeDuration;
    }

    bool operator!=(const SurfaceEffectStyle& other) const {
        return !(*this == other);
    }
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::SurfaceEffectStyle)
Q_DECLARE_METATYPE(animatedwidgets::SurfaceEffectStyle::SheenTrigger)
