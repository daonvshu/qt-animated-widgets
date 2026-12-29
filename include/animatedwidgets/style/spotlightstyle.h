#pragma once

#include "animatedwidgets/style/effectstyledata.h"

#include <QColor>

namespace animatedwidgets {

class SpotlightStyle : public EffectStyleBase<SpotlightStyle> {
public:
    SpotlightStyle();

    static QString staticEffectId();

    SpotlightStyle& setColor(const QColor& color) &;
    SpotlightStyle&& setColor(const QColor& color) &&;
    SpotlightStyle& setColor(InheritTag) &;
    SpotlightStyle&& setColor(InheritTag) &&;

    SpotlightStyle& setRadius(qreal radius) &;
    SpotlightStyle&& setRadius(qreal radius) &&;
    SpotlightStyle& setRadius(InheritTag) &;
    SpotlightStyle&& setRadius(InheritTag) &&;

    SpotlightStyle& setBorderHighlight(bool enabled) &;
    SpotlightStyle&& setBorderHighlight(bool enabled) &&;
    SpotlightStyle& setBorderHighlight(InheritTag) &;
    SpotlightStyle&& setBorderHighlight(InheritTag) &&;

    SpotlightStyle& setBorderColor(const QColor& color) &;
    SpotlightStyle&& setBorderColor(const QColor& color) &&;
    SpotlightStyle& setBorderColor(InheritTag) &;
    SpotlightStyle&& setBorderColor(InheritTag) &&;

    SpotlightStyle& setFadeDuration(int milliseconds) &;
    SpotlightStyle&& setFadeDuration(int milliseconds) &&;
    SpotlightStyle& setFadeDuration(InheritTag) &;
    SpotlightStyle&& setFadeDuration(InheritTag) &&;
};

} // namespace animatedwidgets
