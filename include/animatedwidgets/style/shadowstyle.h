#pragma once

#include "animatedwidgets/style/effectstyledata.h"

#include <QColor>
#include <QPoint>
#include <QPointF>
#include <Qt>

namespace animatedwidgets {

class ShadowStyle : public EffectStyleBase<ShadowStyle> {
public:
    ShadowStyle();

    static QString staticEffectId();

    ShadowStyle& setColor(const QColor& color) &;
    ShadowStyle&& setColor(const QColor& color) &&;
    ShadowStyle& setColor(InheritTag) &;
    ShadowStyle&& setColor(InheritTag) &&;

    ShadowStyle& setBlurRadius(qreal radius) &;
    ShadowStyle&& setBlurRadius(qreal radius) &&;
    ShadowStyle& setBlurRadius(InheritTag) &;
    ShadowStyle&& setBlurRadius(InheritTag) &&;

    ShadowStyle& setOffset(const QPointF& offset) &;
    ShadowStyle&& setOffset(const QPointF& offset) &&;
    ShadowStyle& setOffset(const QPoint& offset) &;
    ShadowStyle&& setOffset(const QPoint& offset) &&;
    ShadowStyle& setOffset(InheritTag) &;
    ShadowStyle&& setOffset(InheritTag) &&;

    ShadowStyle& setEdges(Qt::Edges edges) &;
    ShadowStyle&& setEdges(Qt::Edges edges) &&;
    ShadowStyle& setEdges(InheritTag) &;
    ShadowStyle&& setEdges(InheritTag) &&;
};

} // namespace animatedwidgets
