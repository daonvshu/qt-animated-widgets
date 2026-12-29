#pragma once

#include "animatedwidgets/style/effectstyledata.h"

#include <QColor>
#include <QMetaType>

namespace animatedwidgets {

class SheenStyle : public EffectStyleBase<SheenStyle> {
public:
    enum class Trigger {
        Manual,
        OnHover,
        Loop
    };

    SheenStyle();

    static QString staticEffectId();

    SheenStyle& setTrigger(Trigger trigger) &;
    SheenStyle&& setTrigger(Trigger trigger) &&;
    SheenStyle& setTrigger(InheritTag) &;
    SheenStyle&& setTrigger(InheritTag) &&;

    SheenStyle& setColor(const QColor& color) &;
    SheenStyle&& setColor(const QColor& color) &&;
    SheenStyle& setColor(InheritTag) &;
    SheenStyle&& setColor(InheritTag) &&;

    SheenStyle& setAngle(qreal degrees) &;
    SheenStyle&& setAngle(qreal degrees) &&;
    SheenStyle& setAngle(InheritTag) &;
    SheenStyle&& setAngle(InheritTag) &&;

    SheenStyle& setWidth(qreal normalizedWidth) &;
    SheenStyle&& setWidth(qreal normalizedWidth) &&;
    SheenStyle& setWidth(InheritTag) &;
    SheenStyle&& setWidth(InheritTag) &&;

    SheenStyle& setDuration(int milliseconds) &;
    SheenStyle&& setDuration(int milliseconds) &&;
    SheenStyle& setDuration(InheritTag) &;
    SheenStyle&& setDuration(InheritTag) &&;

    SheenStyle& setInterval(int milliseconds) &;
    SheenStyle&& setInterval(int milliseconds) &&;
    SheenStyle& setInterval(InheritTag) &;
    SheenStyle&& setInterval(InheritTag) &&;

private:
    static QString triggerName(Trigger trigger);
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::SheenStyle::Trigger)
