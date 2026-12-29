#include "animatedwidgets/style/sheenstyle.h"

#include <utility>

namespace animatedwidgets {

SheenStyle::SheenStyle()
    : EffectStyleBase<SheenStyle>(staticEffectId())
{
}

QString SheenStyle::staticEffectId() {
    return QStringLiteral("sheen");
}

SheenStyle& SheenStyle::setTrigger(Trigger trigger) & {
    return setEffectProperty(QStringLiteral("trigger"), triggerName(trigger));
}

SheenStyle&& SheenStyle::setTrigger(Trigger trigger) && {
    setTrigger(trigger);
    return std::move(*this);
}

SheenStyle& SheenStyle::setTrigger(InheritTag) & {
    return clearEffectProperty(QStringLiteral("trigger"));
}

SheenStyle&& SheenStyle::setTrigger(InheritTag) && {
    setTrigger(Inherit);
    return std::move(*this);
}

SheenStyle& SheenStyle::setColor(const QColor& color) & {
    return setEffectProperty(QStringLiteral("color"), color);
}

SheenStyle&& SheenStyle::setColor(const QColor& color) && {
    setColor(color);
    return std::move(*this);
}

SheenStyle& SheenStyle::setColor(InheritTag) & {
    return clearEffectProperty(QStringLiteral("color"));
}

SheenStyle&& SheenStyle::setColor(InheritTag) && {
    setColor(Inherit);
    return std::move(*this);
}

SheenStyle& SheenStyle::setAngle(qreal degrees) & {
    return setEffectProperty(QStringLiteral("angle"), degrees);
}

SheenStyle&& SheenStyle::setAngle(qreal degrees) && {
    setAngle(degrees);
    return std::move(*this);
}

SheenStyle& SheenStyle::setAngle(InheritTag) & {
    return clearEffectProperty(QStringLiteral("angle"));
}

SheenStyle&& SheenStyle::setAngle(InheritTag) && {
    setAngle(Inherit);
    return std::move(*this);
}

SheenStyle& SheenStyle::setWidth(qreal normalizedWidth) & {
    return setEffectProperty(QStringLiteral("width"), normalizedWidth);
}

SheenStyle&& SheenStyle::setWidth(qreal normalizedWidth) && {
    setWidth(normalizedWidth);
    return std::move(*this);
}

SheenStyle& SheenStyle::setWidth(InheritTag) & {
    return clearEffectProperty(QStringLiteral("width"));
}

SheenStyle&& SheenStyle::setWidth(InheritTag) && {
    setWidth(Inherit);
    return std::move(*this);
}

SheenStyle& SheenStyle::setDuration(int milliseconds) & {
    return setEffectProperty(QStringLiteral("duration"), milliseconds);
}

SheenStyle&& SheenStyle::setDuration(int milliseconds) && {
    setDuration(milliseconds);
    return std::move(*this);
}

SheenStyle& SheenStyle::setDuration(InheritTag) & {
    return clearEffectProperty(QStringLiteral("duration"));
}

SheenStyle&& SheenStyle::setDuration(InheritTag) && {
    setDuration(Inherit);
    return std::move(*this);
}

SheenStyle& SheenStyle::setInterval(int milliseconds) & {
    return setEffectProperty(QStringLiteral("interval"), milliseconds);
}

SheenStyle&& SheenStyle::setInterval(int milliseconds) && {
    setInterval(milliseconds);
    return std::move(*this);
}

SheenStyle& SheenStyle::setInterval(InheritTag) & {
    return clearEffectProperty(QStringLiteral("interval"));
}

SheenStyle&& SheenStyle::setInterval(InheritTag) && {
    setInterval(Inherit);
    return std::move(*this);
}

QString SheenStyle::triggerName(Trigger trigger) {
    switch (trigger) {
        case Trigger::Manual:
            return QStringLiteral("Manual");
        case Trigger::Loop:
            return QStringLiteral("Loop");
        case Trigger::OnHover:
            break;
    }
    return QStringLiteral("OnHover");
}

} // namespace animatedwidgets
