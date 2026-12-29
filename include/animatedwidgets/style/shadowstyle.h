#pragma once

#include "animatedwidgets/style/effectstyledata.h"

#include <QColor>
#include <QPoint>
#include <QPointF>
#include <Qt>

namespace animatedwidgets {

// Full-fidelity resolved drop shadow preserving fractional geometry and enabled edges for V2 hosts.
struct ResolvedShadowV2 {
    bool visible = false;
    QColor color = QColor(QStringLiteral("#a9acb6"));
    qreal blurRadius = 12.0;
    QPointF offset = QPointF(0.0, 0.0);
    Qt::Edges edges = Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge;

    bool affectsGeometryComparedTo(const ResolvedShadowV2& other) const {
        return visible != other.visible
            || !qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            || !qFuzzyCompare(offset.x() + 1.0, other.offset.x() + 1.0)
            || !qFuzzyCompare(offset.y() + 1.0, other.offset.y() + 1.0)
            || edges != other.edges;
    }

    bool operator==(const ResolvedShadowV2& other) const {
        return visible == other.visible
            && color == other.color
            && qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            && qFuzzyCompare(offset.x() + 1.0, other.offset.x() + 1.0)
            && qFuzzyCompare(offset.y() + 1.0, other.offset.y() + 1.0)
            && edges == other.edges;
    }

    bool operator!=(const ResolvedShadowV2& other) const {
        return !(*this == other);
    }
};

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
