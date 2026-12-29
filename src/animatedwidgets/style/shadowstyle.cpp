#include "animatedwidgets/style/shadowstyle.h"

#include <utility>

namespace animatedwidgets {

ShadowStyle::ShadowStyle()
    : EffectStyleBase<ShadowStyle>(staticEffectId())
{
}

QString ShadowStyle::staticEffectId() {
    return QStringLiteral("animatedwidgets.dropshadow");
}

ShadowStyle& ShadowStyle::setColor(const QColor& color) & {
    return setEffectProperty(QStringLiteral("color"), color);
}

ShadowStyle&& ShadowStyle::setColor(const QColor& color) && {
    setColor(color);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setColor(InheritTag) & {
    return clearEffectProperty(QStringLiteral("color"));
}

ShadowStyle&& ShadowStyle::setColor(InheritTag) && {
    setColor(Inherit);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setBlurRadius(qreal radius) & {
    return setEffectProperty(QStringLiteral("blurRadius"), radius);
}

ShadowStyle&& ShadowStyle::setBlurRadius(qreal radius) && {
    setBlurRadius(radius);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setBlurRadius(InheritTag) & {
    return clearEffectProperty(QStringLiteral("blurRadius"));
}

ShadowStyle&& ShadowStyle::setBlurRadius(InheritTag) && {
    setBlurRadius(Inherit);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setOffset(const QPointF& offset) & {
    return setEffectProperty(QStringLiteral("offset"), offset);
}

ShadowStyle&& ShadowStyle::setOffset(const QPointF& offset) && {
    setOffset(offset);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setOffset(const QPoint& offset) & {
    return setEffectProperty(QStringLiteral("offset"), QPointF(offset));
}

ShadowStyle&& ShadowStyle::setOffset(const QPoint& offset) && {
    setOffset(offset);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setOffset(InheritTag) & {
    return clearEffectProperty(QStringLiteral("offset"));
}

ShadowStyle&& ShadowStyle::setOffset(InheritTag) && {
    setOffset(Inherit);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setEdges(Qt::Edges edges) & {
    return setEffectProperty(QStringLiteral("edges"), static_cast<int>(edges));
}

ShadowStyle&& ShadowStyle::setEdges(Qt::Edges edges) && {
    setEdges(edges);
    return std::move(*this);
}

ShadowStyle& ShadowStyle::setEdges(InheritTag) & {
    return clearEffectProperty(QStringLiteral("edges"));
}

ShadowStyle&& ShadowStyle::setEdges(InheritTag) && {
    setEdges(Inherit);
    return std::move(*this);
}

} // namespace animatedwidgets
