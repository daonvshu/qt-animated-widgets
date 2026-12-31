#include "animatedwidgets/style/styleprimitives.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"

#include <QStringList>

namespace animatedwidgets {

namespace {

struct StateTokenEntry {
    StyleState state;
    const char* name;
};

constexpr StateTokenEntry kCanonicalStateOrder[] = {
    {StyleState::Disabled, "disabled"},
    {StyleState::Pressed, "pressed"},
    {StyleState::Focus, "focus"},
    {StyleState::Error, "error"},
    {StyleState::ReadOnly, "readonly"},
    {StyleState::Checked, "checked"},
    {StyleState::Selected, "selected"},
    {StyleState::Hover, "hover"}
};

} // namespace

int StateSet::count() const {
    quint16 bits = m_mask;
    int total = 0;
    while (bits != 0) {
        total += static_cast<int>(bits & 1u);
        bits >>= 1;
    }
    return total;
}

QString StateSet::toKey() const {
    if (m_mask == 0)
        return {};

    QStringList parts;
    for (const StateTokenEntry& entry : kCanonicalStateOrder) {
        if (contains(entry.state))
            parts.append(QString::fromLatin1(entry.name));
    }
    return parts.join(QLatin1Char(':'));
}

StateSet StateSet::fromKey(const QString& key, bool* ok) {
    const QString trimmed = key.trimmed();
    if (trimmed.isEmpty()) {
        if (ok)
            *ok = true;
        return {};
    }

    const QStringList tokens = trimmed.split(QLatin1Char(':'), Qt::KeepEmptyParts);
    StateSet result;
    for (const QString& rawToken : tokens) {
        const QString token = rawToken.trimmed().toLower();
        if (token.isEmpty()) {
            if (ok)
                *ok = false;
            return {};
        }

        bool matched = false;
        for (const StateTokenEntry& entry : kCanonicalStateOrder) {
            if (token == QLatin1String(entry.name)) {
                result |= entry.state;
                matched = true;
                break;
            }
        }
        if (!matched) {
            if (ok)
                *ok = false;
            return {};
        }
    }

    if (ok)
        *ok = true;
    return result;
}

StyleTargetKey StyleTargetKey::make(const QString& widgetType, const QString& role) {
    StyleTargetKey key;
    key.widgetType = StyleSnapshotUtils::detachedString(widgetType.trimmed());
    key.role = StyleSnapshotUtils::detachedString(role.trimmed());
    return key;
}

bool StyleTargetKey::isValid() const {
    return !widgetType.isEmpty();
}

QString StyleTargetKey::toKey() const {
    if (role.isEmpty())
        return widgetType;
    return widgetType + QLatin1Char('.') + role;
}

bool StyleTargetKey::operator==(const StyleTargetKey& other) const {
    return widgetType == other.widgetType && role == other.role;
}

bool StyleTargetKey::operator!=(const StyleTargetKey& other) const {
    return !(*this == other);
}

bool StyleTargetKey::operator<(const StyleTargetKey& other) const {
    if (widgetType != other.widgetType)
        return widgetType < other.widgetType;
    return role < other.role;
}

QString StylePropertyNames::backgroundColor() { return QStringLiteral("backgroundColor"); }
QString StylePropertyNames::surfaceColor() { return QStringLiteral("surfaceColor"); }
QString StylePropertyNames::accentColor() { return QStringLiteral("accentColor"); }
QString StylePropertyNames::textColor() { return QStringLiteral("textColor"); }
QString StylePropertyNames::borderColor() { return QStringLiteral("borderColor"); }
QString StylePropertyNames::successColor() { return QStringLiteral("successColor"); }
QString StylePropertyNames::warningColor() { return QStringLiteral("warningColor"); }
QString StylePropertyNames::errorColor() { return QStringLiteral("errorColor"); }
QString StylePropertyNames::cornerRadius() { return QStringLiteral("cornerRadius"); }
QString StylePropertyNames::borderWidth() { return QStringLiteral("borderWidth"); }
QString StylePropertyNames::animationDuration() { return QStringLiteral("animationDuration"); }
QString StylePropertyNames::easingCurve() { return QStringLiteral("easingCurve"); }
QString StylePropertyNames::hoverIntensity() { return QStringLiteral("hoverIntensity"); }
QString StylePropertyNames::pressedIntensity() { return QStringLiteral("pressedIntensity"); }
QString StylePropertyNames::checkedIntensity() { return QStringLiteral("checkedIntensity"); }
QString StylePropertyNames::disabledOpacity() { return QStringLiteral("disabledOpacity"); }
QString StylePropertyNames::iconHint() { return QStringLiteral("iconHint"); }
QString StylePropertyNames::iconSpacing() { return QStringLiteral("iconSpacing"); }
QString StylePropertyNames::contentPadding() { return QStringLiteral("contentPadding"); }
QString StylePropertyNames::leadingIconHint() { return QStringLiteral("leadingIconHint"); }
QString StylePropertyNames::trailingIconHint() { return QStringLiteral("trailingIconHint"); }
QString StylePropertyNames::leadingIconColor() { return QStringLiteral("leadingIconColor"); }
QString StylePropertyNames::leadingIconHoverColor() { return QStringLiteral("leadingIconHoverColor"); }
QString StylePropertyNames::leadingIconPressedColor() { return QStringLiteral("leadingIconPressedColor"); }
QString StylePropertyNames::leadingIconDisabledColor() { return QStringLiteral("leadingIconDisabledColor"); }
QString StylePropertyNames::leadingIconHoverBackground() { return QStringLiteral("leadingIconHoverBackground"); }
QString StylePropertyNames::leadingIconPressedBackground() { return QStringLiteral("leadingIconPressedBackground"); }
QString StylePropertyNames::leadingIconDisabledBackground() { return QStringLiteral("leadingIconDisabledBackground"); }
QString StylePropertyNames::trailingIconColor() { return QStringLiteral("trailingIconColor"); }
QString StylePropertyNames::trailingIconHoverColor() { return QStringLiteral("trailingIconHoverColor"); }
QString StylePropertyNames::trailingIconPressedColor() { return QStringLiteral("trailingIconPressedColor"); }
QString StylePropertyNames::trailingIconDisabledColor() { return QStringLiteral("trailingIconDisabledColor"); }
QString StylePropertyNames::trailingIconHoverBackground() { return QStringLiteral("trailingIconHoverBackground"); }
QString StylePropertyNames::trailingIconPressedBackground() { return QStringLiteral("trailingIconPressedBackground"); }
QString StylePropertyNames::trailingIconDisabledBackground() { return QStringLiteral("trailingIconDisabledBackground"); }
QString StylePropertyNames::highlightEnabled() { return QStringLiteral("highlightEnabled"); }
QString StylePropertyNames::highlightColor() { return QStringLiteral("highlightColor"); }
QString StylePropertyNames::highlightBold() { return QStringLiteral("highlightBold"); }
QString StylePropertyNames::stepButtonColor() { return QStringLiteral("stepButtonColor"); }
QString StylePropertyNames::stepButtonHoverColor() { return QStringLiteral("stepButtonHoverColor"); }
QString StylePropertyNames::stepButtonPressedColor() { return QStringLiteral("stepButtonPressedColor"); }
QString StylePropertyNames::stepButtonDisabledColor() { return QStringLiteral("stepButtonDisabledColor"); }
QString StylePropertyNames::stepButtonHoverBackground() { return QStringLiteral("stepButtonHoverBackground"); }
QString StylePropertyNames::stepButtonPressedBackground() { return QStringLiteral("stepButtonPressedBackground"); }
QString StylePropertyNames::stepButtonDisabledBackground() { return QStringLiteral("stepButtonDisabledBackground"); }
QString StylePropertyNames::dividerColor() { return QStringLiteral("dividerColor"); }
QString StylePropertyNames::checkedIconColor() { return QStringLiteral("checkedIconColor"); }
QString StylePropertyNames::uncheckedIconColor() { return QStringLiteral("uncheckedIconColor"); }
QString StylePropertyNames::partiallyCheckedIconColor() { return QStringLiteral("partiallyCheckedIconColor"); }
QString StylePropertyNames::listBackgroundColor() { return QStringLiteral("listBackgroundColor"); }
QString StylePropertyNames::itemBackgroundColor() { return QStringLiteral("itemBackgroundColor"); }
QString StylePropertyNames::itemSelectedBold() { return QStringLiteral("itemSelectedBold"); }
QString StylePropertyNames::separatorColor() { return QStringLiteral("separatorColor"); }
QString StylePropertyNames::groupTitleColor() { return QStringLiteral("groupTitleColor"); }
QString StylePropertyNames::itemIconHint() { return QStringLiteral("itemIconHint"); }
QString StylePropertyNames::arrowIconHint() { return QStringLiteral("arrowIconHint"); }
QString StylePropertyNames::createButtonContentColor() { return QStringLiteral("createButtonContentColor"); }
QString StylePropertyNames::createButtonHoverContentColor() { return QStringLiteral("createButtonHoverContentColor"); }
QString StylePropertyNames::createButtonPressedContentColor() { return QStringLiteral("createButtonPressedContentColor"); }
QString StylePropertyNames::createButtonHoverBackground() { return QStringLiteral("createButtonHoverBackground"); }
QString StylePropertyNames::createButtonPressedBackground() { return QStringLiteral("createButtonPressedBackground"); }
QString StylePropertyNames::createButtonCornerRadius() { return QStringLiteral("createButtonCornerRadius"); }
QString StylePropertyNames::tagBackgroundColor() { return QStringLiteral("tagBackgroundColor"); }
QString StylePropertyNames::tagBorderColor() { return QStringLiteral("tagBorderColor"); }
QString StylePropertyNames::tagTextColor() { return QStringLiteral("tagTextColor"); }
QString StylePropertyNames::tagCornerRadius() { return QStringLiteral("tagCornerRadius"); }
QString StylePropertyNames::tagBorderWidth() { return QStringLiteral("tagBorderWidth"); }
QString StylePropertyNames::tagIconHint() { return QStringLiteral("tagIconHint"); }
QString StylePropertyNames::clearButtonColor() { return QStringLiteral("clearButtonColor"); }
QString StylePropertyNames::clearButtonHoverColor() { return QStringLiteral("clearButtonHoverColor"); }
QString StylePropertyNames::clearButtonPressedColor() { return QStringLiteral("clearButtonPressedColor"); }
QString StylePropertyNames::clearButtonHoverBackground() { return QStringLiteral("clearButtonHoverBackground"); }
QString StylePropertyNames::clearButtonPressedBackground() { return QStringLiteral("clearButtonPressedBackground"); }
QString StylePropertyNames::clearIconHint() { return QStringLiteral("clearIconHint"); }
QString StylePropertyNames::arrowColor() { return QStringLiteral("arrowColor"); }
QString StylePropertyNames::arrowHoverColor() { return QStringLiteral("arrowHoverColor"); }
QString StylePropertyNames::arrowHoverBackground() { return QStringLiteral("arrowHoverBackground"); }
QString StylePropertyNames::popupIconHint() { return QStringLiteral("popupIconHint"); }
QString StylePropertyNames::adjacentMonthTextColor() { return QStringLiteral("adjacentMonthTextColor"); }
QString StylePropertyNames::weekdayBackgroundColor() { return QStringLiteral("weekdayBackgroundColor"); }
QString StylePropertyNames::weekdayTextColor() { return QStringLiteral("weekdayTextColor"); }
QString StylePropertyNames::rangeBackgroundColor() { return QStringLiteral("rangeBackgroundColor"); }
QString StylePropertyNames::todayBorderColor() { return QStringLiteral("todayBorderColor"); }
QString StylePropertyNames::todayBorderWidth() { return QStringLiteral("todayBorderWidth"); }
QString StylePropertyNames::dateCornerRadius() { return QStringLiteral("dateCornerRadius"); }
QString StylePropertyNames::navigationColor() { return QStringLiteral("navigationColor"); }
QString StylePropertyNames::navigationHoverColor() { return QStringLiteral("navigationHoverColor"); }
QString StylePropertyNames::actionBackgroundColor() { return QStringLiteral("actionBackgroundColor"); }
QString StylePropertyNames::actionTextColor() { return QStringLiteral("actionTextColor"); }

QString StylePropertyNames::trackColor() { return QStringLiteral("trackColor"); }
QString StylePropertyNames::handleColor() { return QStringLiteral("handleColor"); }
QString StylePropertyNames::tooltipBackgroundColor() { return QStringLiteral("tooltipBackgroundColor"); }
QString StylePropertyNames::progressColor() { return QStringLiteral("progressColor"); }
QString StylePropertyNames::successProgressColor() { return QStringLiteral("successProgressColor"); }
QString StylePropertyNames::warningProgressColor() { return QStringLiteral("warningProgressColor"); }
QString StylePropertyNames::errorProgressColor() { return QStringLiteral("errorProgressColor"); }
QString StylePropertyNames::bufferColor() { return QStringLiteral("bufferColor"); }
QString StylePropertyNames::thumbColor() { return QStringLiteral("thumbColor"); }
QString StylePropertyNames::focusRingColor() { return QStringLiteral("focusRingColor"); }
QString StylePropertyNames::markDotColor() { return QStringLiteral("markDotColor"); }
QString StylePropertyNames::markDotBorderColor() { return QStringLiteral("markDotBorderColor"); }
QString StylePropertyNames::tickColor() { return QStringLiteral("tickColor"); }
QString StylePropertyNames::tooltipTextColor() { return QStringLiteral("tooltipTextColor"); }
QString StylePropertyNames::insideTextColor() { return QStringLiteral("insideTextColor"); }

} // namespace animatedwidgets
