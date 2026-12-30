#include "animatedwidgets/style/stylederivation.h"

#include <QMetaType>

namespace animatedwidgets {

namespace {

class DerivationCompareHelpers final {
public:
    static bool optionalRealEqual(const std::optional<qreal>& lhs, const std::optional<qreal>& rhs) {
        if (lhs.has_value() != rhs.has_value())
            return false;
        if (!lhs.has_value())
            return true;
        return qFuzzyCompare(*lhs + 1.0, *rhs + 1.0);
    }

    static QString formatIntensityNote(const char* name, qreal value) {
        return QStringLiteral("derived(%1=%2)").arg(QLatin1String(name)).arg(value, 0, 'g', 4);
    }

    static QString formatAutoNote(const char* name) {
        return QStringLiteral("derived(auto:%1)").arg(QLatin1String(name));
    }
};

} // namespace

AutoDerivationConfig AutoDerivationConfig::forButton(int darkerStep, qreal disabledOpacityValue) {
    const int step = qMax(0, darkerStep);
    AutoDerivationConfig config;
    config.hoverDarkerFactor = 100 + step;
    config.pressedDarkerFactor = 100 + step * 2;
    config.pressedFromHoverFactor = 100 + step;
    config.checkedDarkerFactor = 100 + step * 2;
    config.checkedFromHoverFactor = 100 + step;
    config.disabledOpacity = qBound(0.0, disabledOpacityValue, 1.0);
    config.fallbackPolicy = AutoFallbackPolicy::ButtonLegacy;
    return config;
}

AutoDerivationConfig AutoDerivationConfig::forInput(int hoverDarkerFactorValue, qreal disabledOpacityValue) {
    AutoDerivationConfig config;
    config.hoverDarkerFactor = qMax(100, hoverDarkerFactorValue);
    config.pressedDarkerFactor = config.hoverDarkerFactor;
    config.pressedFromHoverFactor = 100;
    config.checkedDarkerFactor = config.hoverDarkerFactor;
    config.checkedFromHoverFactor = 100;
    config.disabledOpacity = qBound(0.0, disabledOpacityValue, 1.0);
    config.fallbackPolicy = AutoFallbackPolicy::BaseOnly;
    return config;
}

bool AutoDerivationConfig::operator==(const AutoDerivationConfig& other) const {
    return hoverDarkerFactor == other.hoverDarkerFactor
        && pressedDarkerFactor == other.pressedDarkerFactor
        && pressedFromHoverFactor == other.pressedFromHoverFactor
        && checkedDarkerFactor == other.checkedDarkerFactor
        && checkedFromHoverFactor == other.checkedFromHoverFactor
        && qFuzzyCompare(disabledOpacity + 1.0, other.disabledOpacity + 1.0)
        && fallbackPolicy == other.fallbackPolicy;
}

bool AutoDerivationConfig::operator!=(const AutoDerivationConfig& other) const {
    return !(*this == other);
}

bool DerivationCoefficients::operator==(const DerivationCoefficients& other) const {
    return DerivationCompareHelpers::optionalRealEqual(hoverIntensity, other.hoverIntensity)
        && DerivationCompareHelpers::optionalRealEqual(pressedIntensity, other.pressedIntensity)
        && DerivationCompareHelpers::optionalRealEqual(checkedIntensity, other.checkedIntensity)
        && DerivationCompareHelpers::optionalRealEqual(disabledOpacity, other.disabledOpacity);
}

bool DerivationCoefficients::operator!=(const DerivationCoefficients& other) const {
    return !(*this == other);
}

SurfaceFill StyleDerivationUtils::deriveFill(const SurfaceFill& base,
                                             StyleState interaction,
                                             const DerivationCoefficients& coefficients,
                                             const AutoDerivationConfig& autoConfig,
                                             QString* derivationNoteOut) {
    switch (interaction) {
        case StyleState::Hover:
            if (coefficients.hoverIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("hoverIntensity", *coefficients.hoverIntensity);
                return base.withIntensity(*coefficients.hoverIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("hover");
            return base.adjusted(autoConfig.hoverDarkerFactor);

        case StyleState::Pressed:
            if (coefficients.pressedIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("pressedIntensity", *coefficients.pressedIntensity);
                return base.withIntensity(*coefficients.pressedIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("pressed");
            return base.adjusted(autoConfig.pressedDarkerFactor);

        case StyleState::Checked:
            if (coefficients.checkedIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("checkedIntensity", *coefficients.checkedIntensity);
                return base.withIntensity(*coefficients.checkedIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("checked");
            return base.adjusted(autoConfig.checkedDarkerFactor);

        case StyleState::Disabled: {
            const qreal mult = coefficients.disabledOpacity.value_or(autoConfig.disabledOpacity);
            if (derivationNoteOut) {
                *derivationNoteOut = coefficients.disabledOpacity.has_value()
                    ? DerivationCompareHelpers::formatIntensityNote("disabledOpacity", mult)
                    : DerivationCompareHelpers::formatAutoNote("disabled");
            }
            return base.withDisabledOpacity(mult);
        }

        default:
            break;
    }

    if (derivationNoteOut)
        derivationNoteOut->clear();
    return base;
}

QColor StyleDerivationUtils::deriveColorValue(const QColor& base,
                                              StyleState interaction,
                                              const DerivationCoefficients& coefficients,
                                              const AutoDerivationConfig& autoConfig,
                                              QString* derivationNoteOut) {
    if (!base.isValid())
        return base;

    switch (interaction) {
        case StyleState::Hover:
            if (coefficients.hoverIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("hoverIntensity", *coefficients.hoverIntensity);
                return SurfaceFill::deriveColor(base, *coefficients.hoverIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("hover");
            return SurfaceFill::solid(base).adjusted(autoConfig.hoverDarkerFactor).solidColor();

        case StyleState::Pressed:
            if (coefficients.pressedIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("pressedIntensity", *coefficients.pressedIntensity);
                return SurfaceFill::deriveColor(base, *coefficients.pressedIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("pressed");
            return SurfaceFill::solid(base).adjusted(autoConfig.pressedDarkerFactor).solidColor();

        case StyleState::Checked:
            if (coefficients.checkedIntensity.has_value()) {
                if (derivationNoteOut)
                    *derivationNoteOut = DerivationCompareHelpers::formatIntensityNote("checkedIntensity", *coefficients.checkedIntensity);
                return SurfaceFill::deriveColor(base, *coefficients.checkedIntensity);
            }
            if (derivationNoteOut)
                *derivationNoteOut = DerivationCompareHelpers::formatAutoNote("checked");
            return SurfaceFill::solid(base).adjusted(autoConfig.checkedDarkerFactor).solidColor();

        case StyleState::Disabled: {
            const qreal mult = coefficients.disabledOpacity.value_or(autoConfig.disabledOpacity);
            if (derivationNoteOut) {
                *derivationNoteOut = coefficients.disabledOpacity.has_value()
                    ? DerivationCompareHelpers::formatIntensityNote("disabledOpacity", mult)
                    : DerivationCompareHelpers::formatAutoNote("disabled");
            }
            return SurfaceFill::applyDisabledOpacity(base, mult);
        }

        default:
            break;
    }

    if (derivationNoteOut)
        derivationNoteOut->clear();
    return base;
}

QVariant StyleDerivationUtils::derivePropertyValue(const QVariant& baseValue,
                                                   StyleState interaction,
                                                   const DerivationCoefficients& coefficients,
                                                   const AutoDerivationConfig& autoConfig,
                                                   QString* derivationNoteOut) {
    if (!baseValue.isValid())
        return baseValue;

    if (baseValue.userType() == qMetaTypeId<SurfaceFill>()) {
        return QVariant::fromValue(
            deriveFill(baseValue.value<SurfaceFill>(), interaction, coefficients, autoConfig, derivationNoteOut));
    }

    if (baseValue.userType() == QMetaType::QColor) {
        return QVariant::fromValue(
            deriveColorValue(baseValue.value<QColor>(), interaction, coefficients, autoConfig, derivationNoteOut));
    }

    if (derivationNoteOut)
        derivationNoteOut->clear();
    return baseValue;
}

QVariant StyleDerivationUtils::deriveAutoFactor(const QVariant& baseValue, int darkerFactor) {
    if (!baseValue.isValid())
        return baseValue;

    if (baseValue.userType() == qMetaTypeId<SurfaceFill>())
        return QVariant::fromValue(baseValue.value<SurfaceFill>().adjusted(darkerFactor));

    if (baseValue.userType() == QMetaType::QColor) {
        const QColor color = baseValue.value<QColor>();
        if (!color.isValid())
            return baseValue;
        return QVariant::fromValue(SurfaceFill::solid(color).adjusted(darkerFactor).solidColor());
    }

    return baseValue;
}

} // namespace animatedwidgets
