#include "animatedwidgets/style/spotlightstyle.h"

#include <utility>

namespace animatedwidgets {

SpotlightStyle::SpotlightStyle()
    : EffectStyleBase<SpotlightStyle>(staticEffectId())
{
}

QString SpotlightStyle::staticEffectId() {
    return QStringLiteral("spotlight");
}

SpotlightStyle& SpotlightStyle::setColor(const QColor& color) & {
    return setEffectProperty(QStringLiteral("color"), color);
}

SpotlightStyle&& SpotlightStyle::setColor(const QColor& color) && {
    setColor(color);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setColor(InheritTag) & {
    return clearEffectProperty(QStringLiteral("color"));
}

SpotlightStyle&& SpotlightStyle::setColor(InheritTag) && {
    setColor(Inherit);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setRadius(qreal radius) & {
    return setEffectProperty(QStringLiteral("radius"), radius);
}

SpotlightStyle&& SpotlightStyle::setRadius(qreal radius) && {
    setRadius(radius);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setRadius(InheritTag) & {
    return clearEffectProperty(QStringLiteral("radius"));
}

SpotlightStyle&& SpotlightStyle::setRadius(InheritTag) && {
    setRadius(Inherit);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setBorderHighlight(bool enabled) & {
    return setEffectProperty(QStringLiteral("borderHighlight"), enabled);
}

SpotlightStyle&& SpotlightStyle::setBorderHighlight(bool enabled) && {
    setBorderHighlight(enabled);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setBorderHighlight(InheritTag) & {
    return clearEffectProperty(QStringLiteral("borderHighlight"));
}

SpotlightStyle&& SpotlightStyle::setBorderHighlight(InheritTag) && {
    setBorderHighlight(Inherit);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setBorderColor(const QColor& color) & {
    return setEffectProperty(QStringLiteral("borderColor"), color);
}

SpotlightStyle&& SpotlightStyle::setBorderColor(const QColor& color) && {
    setBorderColor(color);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setBorderColor(InheritTag) & {
    return clearEffectProperty(QStringLiteral("borderColor"));
}

SpotlightStyle&& SpotlightStyle::setBorderColor(InheritTag) && {
    setBorderColor(Inherit);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setFadeDuration(int milliseconds) & {
    return setEffectProperty(QStringLiteral("fadeDuration"), milliseconds);
}

SpotlightStyle&& SpotlightStyle::setFadeDuration(int milliseconds) && {
    setFadeDuration(milliseconds);
    return std::move(*this);
}

SpotlightStyle& SpotlightStyle::setFadeDuration(InheritTag) & {
    return clearEffectProperty(QStringLiteral("fadeDuration"));
}

SpotlightStyle&& SpotlightStyle::setFadeDuration(InheritTag) && {
    setFadeDuration(Inherit);
    return std::move(*this);
}

} // namespace animatedwidgets
