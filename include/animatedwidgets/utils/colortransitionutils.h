#pragma once

#include <QColor>
#include <QtGlobal>

namespace animatedwidgets {

class ValueTransition;

class ColorTransitionUtils final {
public:
    static QColor interpolate(const QColor& start, const QColor& end, qreal progress);
    static void configure(ValueTransition& transition);
    static void setTarget(ValueTransition& transition, const QColor& target, bool immediate = false);
};

} // namespace animatedwidgets
