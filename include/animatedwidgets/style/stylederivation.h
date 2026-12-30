#pragma once

#include "animatedwidgets/style/styleprimitives.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QString>
#include <QVariant>
#include <QtGlobal>

#include <optional>

namespace animatedwidgets {

// Same-layer Auto fallback source strategy used only when the target state's derivation coefficient is unset.
enum class AutoFallbackPolicy {
    // Derive Hover/Pressed/Checked directly from the current layer's Normal base.
    BaseOnly,
    // Legacy button Auto: Pressed falls back to same-layer Hover (1 step), Checked reuses Pressed or shifts Hover (1 step).
    ButtonLegacy
};

// Fallback parameters used when a derivation coefficient is unspecified across all layers.
struct AutoDerivationConfig {
    int hoverDarkerFactor = 108;
    int pressedDarkerFactor = 116;
    int pressedFromHoverFactor = 108;
    int checkedDarkerFactor = 116;
    int checkedFromHoverFactor = 108;
    qreal disabledOpacity = 0.45;
    AutoFallbackPolicy fallbackPolicy = AutoFallbackPolicy::BaseOnly;

    static AutoDerivationConfig forButton(int darkerStep = 15, qreal disabledOpacity = 0.45);
    static AutoDerivationConfig forInput(int hoverDarkerFactor = 110, qreal disabledOpacity = 0.45);

    bool operator==(const AutoDerivationConfig& other) const;
    bool operator!=(const AutoDerivationConfig& other) const;
};

// Resolved per-property derivation coefficients; std::nullopt preserves Auto behavior.
struct DerivationCoefficients {
    std::optional<qreal> hoverIntensity;
    std::optional<qreal> pressedIntensity;
    std::optional<qreal> checkedIntensity;
    std::optional<qreal> disabledOpacity;

    bool operator==(const DerivationCoefficients& other) const;
    bool operator!=(const DerivationCoefficients& other) const;
};

// Pure-data bidirectional color and fill derivation helpers shared by StyleResolverV2.
class StyleDerivationUtils final {
public:
    static SurfaceFill deriveFill(const SurfaceFill& base,
                                  StyleState interaction,
                                  const DerivationCoefficients& coefficients,
                                  const AutoDerivationConfig& autoConfig = {},
                                  QString* derivationNoteOut = nullptr);

    static QColor deriveColorValue(const QColor& base,
                                   StyleState interaction,
                                   const DerivationCoefficients& coefficients,
                                   const AutoDerivationConfig& autoConfig = {},
                                   QString* derivationNoteOut = nullptr);

    static QVariant derivePropertyValue(const QVariant& baseValue,
                                        StyleState interaction,
                                        const DerivationCoefficients& coefficients,
                                        const AutoDerivationConfig& autoConfig = {},
                                        QString* derivationNoteOut = nullptr);

    // Applies an Auto darkerFactor directly to a SurfaceFill or QColor (used by same-layer Auto sibling fallback).
    static QVariant deriveAutoFactor(const QVariant& baseValue, int darkerFactor);
};

} // namespace animatedwidgets
