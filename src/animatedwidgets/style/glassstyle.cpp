#include "animatedwidgets/style/glassstyle.h"

#include <QtMath>

#include <cmath>
#include <limits>

namespace animatedwidgets {

namespace {

class GlassStyleDetail final {
public:
    static bool fuzzyEqual(qreal lhs, qreal rhs) {
        return qFuzzyCompare(lhs + 1.0, rhs + 1.0);
    }

    static bool extractStrictReal(const QVariant& value, double& out) {
        switch (value.userType()) {
            case QMetaType::Double:
            case QMetaType::Float:
            case QMetaType::Int:
            case QMetaType::UInt:
            case QMetaType::LongLong:
            case QMetaType::ULongLong:
            case QMetaType::Short:
            case QMetaType::UShort: {
                bool ok = false;
                const double num = value.toDouble(&ok);
                if (!ok || !std::isfinite(num))
                    return false;
                out = num;
                return true;
            }
            default:
                return false;
        }
    }

    static bool extractStrictColor(const QVariant& value, QColor& out) {
        if (value.userType() == QMetaType::QColor) {
            const QColor c = value.value<QColor>();
            if (!c.isValid())
                return false;
            out = c;
            return true;
        }
        if (value.userType() == QMetaType::QString) {
            const QColor c(value.toString());
            if (!c.isValid())
                return false;
            out = c;
            return true;
        }
        return false;
    }

    static bool isSignedIntegerType(int type) {
        return type == QMetaType::Int || type == QMetaType::Short || type == QMetaType::LongLong;
    }

    static bool isUnsignedIntegerType(int type) {
        return type == QMetaType::UInt || type == QMetaType::UShort || type == QMetaType::ULongLong;
    }

    static bool tryExtractInt(const QVariant& value, int& out) {
        const int type = value.userType();
        if (isSignedIntegerType(type)) {
            bool ok = false;
            const qint64 wide = value.toLongLong(&ok);
            if (!ok || wide < std::numeric_limits<int>::min() || wide > std::numeric_limits<int>::max())
                return false;
            out = static_cast<int>(wide);
            return true;
        }
        if (isUnsignedIntegerType(type)) {
            bool ok = false;
            const quint64 wide = value.toULongLong(&ok);
            if (!ok || wide > static_cast<quint64>(std::numeric_limits<int>::max()))
                return false;
            out = static_cast<int>(wide);
            return true;
        }
        return false;
    }

    static bool isValidBlurAlgorithmCode(int code) {
        return code >= static_cast<int>(GlassStyle::BlurAlgorithm::Auto)
            && code <= static_cast<int>(GlassStyle::BlurAlgorithm::SimdGaussian);
    }

    static bool isValidBlurOutputCode(int code) {
        return code >= static_cast<int>(GlassStyle::BlurOutput::FullResolution)
            && code <= static_cast<int>(GlassStyle::BlurOutput::SampledResolution);
    }

    static qreal clampFinite(qreal value, qreal minVal, qreal maxVal, qreal fallback) {
        return qIsFinite(value) ? qBound(minVal, value, maxVal) : fallback;
    }

    static void appendError(QVector<StyleValidationError>& errors,
                            const QString& themeName,
                            const QString& selector,
                            const QString& propertyName,
                            const QString& message) {
        StyleValidationError err;
        err.themeId = themeName;
        err.selector = selector;
        err.effectId = GlassStyle::staticEffectId();
        err.field = propertyName.isEmpty()
            ? QStringLiteral("effects.glass")
            : (QStringLiteral("effects.glass.") + propertyName);
        err.message = message;
        errors.append(std::move(err));
    }

    static bool validateRealRange(const QString& propName,
                                  const QVariant& value,
                                  qreal minVal,
                                  qreal maxVal,
                                  const QString& themeName,
                                  const QString& selector,
                                  QVector<StyleValidationError>& errors) {
        double num = 0.0;
        if (!extractStrictReal(value, num)) {
            appendError(errors, themeName, selector, propName,
                        QStringLiteral("Glass property '%1' expects a finite numeric value.").arg(propName));
            return false;
        }
        if (num < minVal || num > maxVal) {
            appendError(errors, themeName, selector, propName,
                        QStringLiteral("Glass property '%1' value %2 is out of range [%3, %4].")
                            .arg(propName)
                            .arg(num)
                            .arg(minVal)
                            .arg(maxVal));
            return false;
        }
        return true;
    }
};

} // namespace

QString GlassStyle::staticEffectId() {
    return QStringLiteral("glass");
}

GlassStyle& GlassStyle::setEnabled(bool value) & {
    enabled = value;
    m_explicitFields |= Field::Enabled;
    m_clearedFields &= ~Fields(Field::Enabled);
    return *this;
}

GlassStyle&& GlassStyle::setEnabled(bool value) && {
    setEnabled(value);
    return std::move(*this);
}

GlassStyle& GlassStyle::setEnabled(InheritTag) & {
    enabled = GlassStyle{}.enabled;
    m_explicitFields &= ~Fields(Field::Enabled);
    m_clearedFields |= Field::Enabled;
    return *this;
}

GlassStyle&& GlassStyle::setEnabled(InheritTag) && {
    setEnabled(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurRadius(qreal radius) & {
    blurRadius = radius;
    m_explicitFields |= Field::BlurRadius;
    m_clearedFields &= ~Fields(Field::BlurRadius);
    return *this;
}

GlassStyle&& GlassStyle::setBlurRadius(qreal radius) && {
    setBlurRadius(radius);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurRadius(InheritTag) & {
    blurRadius = GlassStyle{}.blurRadius;
    m_explicitFields &= ~Fields(Field::BlurRadius);
    m_clearedFields |= Field::BlurRadius;
    return *this;
}

GlassStyle&& GlassStyle::setBlurRadius(InheritTag) && {
    setBlurRadius(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setDownsampleRatio(qreal ratio) & {
    downsampleRatio = ratio;
    m_explicitFields |= Field::DownsampleRatio;
    m_clearedFields &= ~Fields(Field::DownsampleRatio);
    return *this;
}

GlassStyle&& GlassStyle::setDownsampleRatio(qreal ratio) && {
    setDownsampleRatio(ratio);
    return std::move(*this);
}

GlassStyle& GlassStyle::setDownsampleRatio(InheritTag) & {
    downsampleRatio = GlassStyle{}.downsampleRatio;
    m_explicitFields &= ~Fields(Field::DownsampleRatio);
    m_clearedFields |= Field::DownsampleRatio;
    return *this;
}

GlassStyle&& GlassStyle::setDownsampleRatio(InheritTag) && {
    setDownsampleRatio(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setTint(const QColor& color) & {
    tint = color;
    m_explicitFields |= Field::Tint;
    m_clearedFields &= ~Fields(Field::Tint);
    return *this;
}

GlassStyle&& GlassStyle::setTint(const QColor& color) && {
    setTint(color);
    return std::move(*this);
}

GlassStyle& GlassStyle::setTint(InheritTag) & {
    tint = GlassStyle{}.tint;
    m_explicitFields &= ~Fields(Field::Tint);
    m_clearedFields |= Field::Tint;
    return *this;
}

GlassStyle&& GlassStyle::setTint(InheritTag) && {
    setTint(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setSaturation(qreal value) & {
    saturation = value;
    m_explicitFields |= Field::Saturation;
    m_clearedFields &= ~Fields(Field::Saturation);
    return *this;
}

GlassStyle&& GlassStyle::setSaturation(qreal value) && {
    setSaturation(value);
    return std::move(*this);
}

GlassStyle& GlassStyle::setSaturation(InheritTag) & {
    saturation = GlassStyle{}.saturation;
    m_explicitFields &= ~Fields(Field::Saturation);
    m_clearedFields |= Field::Saturation;
    return *this;
}

GlassStyle&& GlassStyle::setSaturation(InheritTag) && {
    setSaturation(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBrightness(qreal value) & {
    brightness = value;
    m_explicitFields |= Field::Brightness;
    m_clearedFields &= ~Fields(Field::Brightness);
    return *this;
}

GlassStyle&& GlassStyle::setBrightness(qreal value) && {
    setBrightness(value);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBrightness(InheritTag) & {
    brightness = GlassStyle{}.brightness;
    m_explicitFields &= ~Fields(Field::Brightness);
    m_clearedFields |= Field::Brightness;
    return *this;
}

GlassStyle&& GlassStyle::setBrightness(InheritTag) && {
    setBrightness(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setHueDegrees(qreal degrees) & {
    hueDegrees = degrees;
    m_explicitFields |= Field::HueDegrees;
    m_clearedFields &= ~Fields(Field::HueDegrees);
    return *this;
}

GlassStyle&& GlassStyle::setHueDegrees(qreal degrees) && {
    setHueDegrees(degrees);
    return std::move(*this);
}

GlassStyle& GlassStyle::setHueDegrees(InheritTag) & {
    hueDegrees = GlassStyle{}.hueDegrees;
    m_explicitFields &= ~Fields(Field::HueDegrees);
    m_clearedFields |= Field::HueDegrees;
    return *this;
}

GlassStyle&& GlassStyle::setHueDegrees(InheritTag) && {
    setHueDegrees(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setEdgeHighlight(bool value) & {
    edgeHighlight = value;
    m_explicitFields |= Field::EdgeHighlight;
    m_clearedFields &= ~Fields(Field::EdgeHighlight);
    return *this;
}

GlassStyle&& GlassStyle::setEdgeHighlight(bool value) && {
    setEdgeHighlight(value);
    return std::move(*this);
}

GlassStyle& GlassStyle::setEdgeHighlight(InheritTag) & {
    edgeHighlight = GlassStyle{}.edgeHighlight;
    m_explicitFields &= ~Fields(Field::EdgeHighlight);
    m_clearedFields |= Field::EdgeHighlight;
    return *this;
}

GlassStyle&& GlassStyle::setEdgeHighlight(InheritTag) && {
    setEdgeHighlight(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setEdgeHighlightColor(const QColor& color) & {
    edgeHighlightColor = color;
    m_explicitFields |= Field::EdgeHighlightColor;
    m_clearedFields &= ~Fields(Field::EdgeHighlightColor);
    return *this;
}

GlassStyle&& GlassStyle::setEdgeHighlightColor(const QColor& color) && {
    setEdgeHighlightColor(color);
    return std::move(*this);
}

GlassStyle& GlassStyle::setEdgeHighlightColor(InheritTag) & {
    edgeHighlightColor = GlassStyle{}.edgeHighlightColor;
    m_explicitFields &= ~Fields(Field::EdgeHighlightColor);
    m_clearedFields |= Field::EdgeHighlightColor;
    return *this;
}

GlassStyle&& GlassStyle::setEdgeHighlightColor(InheritTag) && {
    setEdgeHighlightColor(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setRealtime(bool value) & {
    realtime = value;
    m_explicitFields |= Field::Realtime;
    m_clearedFields &= ~Fields(Field::Realtime);
    return *this;
}

GlassStyle&& GlassStyle::setRealtime(bool value) && {
    setRealtime(value);
    return std::move(*this);
}

GlassStyle& GlassStyle::setRealtime(InheritTag) & {
    realtime = GlassStyle{}.realtime;
    m_explicitFields &= ~Fields(Field::Realtime);
    m_clearedFields |= Field::Realtime;
    return *this;
}

GlassStyle&& GlassStyle::setRealtime(InheritTag) && {
    setRealtime(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurAlgorithm(BlurAlgorithm algorithm) & {
    blurAlgorithm = algorithm;
    m_explicitFields |= Field::BlurAlgorithm;
    m_clearedFields &= ~Fields(Field::BlurAlgorithm);
    return *this;
}

GlassStyle&& GlassStyle::setBlurAlgorithm(BlurAlgorithm algorithm) && {
    setBlurAlgorithm(algorithm);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurAlgorithm(InheritTag) & {
    blurAlgorithm = GlassStyle{}.blurAlgorithm;
    m_explicitFields &= ~Fields(Field::BlurAlgorithm);
    m_clearedFields |= Field::BlurAlgorithm;
    return *this;
}

GlassStyle&& GlassStyle::setBlurAlgorithm(InheritTag) && {
    setBlurAlgorithm(Inherit);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurOutput(BlurOutput output) & {
    blurOutput = output;
    m_explicitFields |= Field::BlurOutput;
    m_clearedFields &= ~Fields(Field::BlurOutput);
    return *this;
}

GlassStyle&& GlassStyle::setBlurOutput(BlurOutput output) && {
    setBlurOutput(output);
    return std::move(*this);
}

GlassStyle& GlassStyle::setBlurOutput(InheritTag) & {
    blurOutput = GlassStyle{}.blurOutput;
    m_explicitFields &= ~Fields(Field::BlurOutput);
    m_clearedFields |= Field::BlurOutput;
    return *this;
}

GlassStyle&& GlassStyle::setBlurOutput(InheritTag) && {
    setBlurOutput(Inherit);
    return std::move(*this);
}

GlassStyle GlassStyle::sanitized() const {
    const GlassStyle defaults;
    GlassStyle out = *this;
    out.blurRadius = GlassStyleDetail::clampFinite(
        blurRadius, GlassConstraints::minBlurRadius, GlassConstraints::maxBlurRadius, defaults.blurRadius);
    out.downsampleRatio = GlassStyleDetail::clampFinite(
        downsampleRatio, GlassConstraints::minDownsampleRatio, GlassConstraints::maxDownsampleRatio, defaults.downsampleRatio);
    out.saturation = GlassStyleDetail::clampFinite(
        saturation, GlassConstraints::minSaturation, GlassConstraints::maxSaturation, defaults.saturation);
    out.brightness = GlassStyleDetail::clampFinite(
        brightness, GlassConstraints::minBrightness, GlassConstraints::maxBrightness, defaults.brightness);
    out.hueDegrees = GlassStyleDetail::clampFinite(
        hueDegrees, GlassConstraints::minHueDegrees, GlassConstraints::maxHueDegrees, defaults.hueDegrees);
    if (!isValidBlurAlgorithm(out.blurAlgorithm))
        out.blurAlgorithm = defaults.blurAlgorithm;
    if (!isValidBlurOutput(out.blurOutput))
        out.blurOutput = defaults.blurOutput;
    out.clearExplicitFields();
    return out;
}

EffectStyleData GlassStyle::styleData() const {
    const GlassStyle defaults;
    EffectStyleData data = EffectStyleData::enabled(staticEffectId());

    if (hasExplicitField(Field::BlurRadius) || (!hasClearedField(Field::BlurRadius) && !GlassStyleDetail::fuzzyEqual(blurRadius, defaults.blurRadius)))
        data.setProperty(QStringLiteral("blurRadius"), blurRadius);
    if (hasExplicitField(Field::DownsampleRatio) || (!hasClearedField(Field::DownsampleRatio) && !GlassStyleDetail::fuzzyEqual(downsampleRatio, defaults.downsampleRatio)))
        data.setProperty(QStringLiteral("downsampleRatio"), downsampleRatio);
    if (hasExplicitField(Field::Tint) || (!hasClearedField(Field::Tint) && tint != defaults.tint))
        data.setProperty(QStringLiteral("tint"), tint);
    if (hasExplicitField(Field::Saturation) || (!hasClearedField(Field::Saturation) && !GlassStyleDetail::fuzzyEqual(saturation, defaults.saturation)))
        data.setProperty(QStringLiteral("saturation"), saturation);
    if (hasExplicitField(Field::Brightness) || (!hasClearedField(Field::Brightness) && !GlassStyleDetail::fuzzyEqual(brightness, defaults.brightness)))
        data.setProperty(QStringLiteral("brightness"), brightness);
    if (hasExplicitField(Field::HueDegrees) || (!hasClearedField(Field::HueDegrees) && !GlassStyleDetail::fuzzyEqual(hueDegrees, defaults.hueDegrees)))
        data.setProperty(QStringLiteral("hueDegrees"), hueDegrees);
    if (hasExplicitField(Field::EdgeHighlight) || (!hasClearedField(Field::EdgeHighlight) && edgeHighlight != defaults.edgeHighlight))
        data.setProperty(QStringLiteral("edgeHighlight"), edgeHighlight);
    if (hasExplicitField(Field::EdgeHighlightColor) || (!hasClearedField(Field::EdgeHighlightColor) && edgeHighlightColor != defaults.edgeHighlightColor))
        data.setProperty(QStringLiteral("edgeHighlightColor"), edgeHighlightColor);
    if (hasExplicitField(Field::Realtime) || (!hasClearedField(Field::Realtime) && realtime != defaults.realtime))
        data.setProperty(QStringLiteral("realtime"), realtime);
    if (hasExplicitField(Field::BlurAlgorithm) || (!hasClearedField(Field::BlurAlgorithm) && blurAlgorithm != defaults.blurAlgorithm)) {
        // Preserve out-of-range enum values verbatim so validation reports them instead of silently defaulting.
        data.setProperty(QStringLiteral("blurAlgorithm"),
                         isValidBlurAlgorithm(blurAlgorithm)
                             ? QVariant(blurAlgorithmName(blurAlgorithm))
                             : QVariant::fromValue(blurAlgorithm));
    }
    if (hasExplicitField(Field::BlurOutput) || (!hasClearedField(Field::BlurOutput) && blurOutput != defaults.blurOutput)) {
        data.setProperty(QStringLiteral("blurOutput"),
                         isValidBlurOutput(blurOutput)
                             ? QVariant(blurOutputName(blurOutput))
                             : QVariant::fromValue(blurOutput));
    }

    return data;
}

ResolvedGlass GlassStyle::toResolved() const {
    const GlassStyle clean = sanitized();
    ResolvedGlass resolved;
    resolved.enabled = clean.enabled;
    resolved.blurRadius = clean.blurRadius;
    resolved.downsampleRatio = clean.downsampleRatio;
    resolved.tint = clean.tint;
    resolved.saturation = clean.saturation;
    resolved.brightness = clean.brightness;
    resolved.hueDegrees = clean.hueDegrees;
    resolved.edgeHighlight = clean.edgeHighlight;
    resolved.edgeHighlightColor = clean.edgeHighlightColor;
    resolved.realtime = clean.realtime;
    resolved.blurAlgorithm = clean.blurAlgorithm;
    resolved.blurOutput = clean.blurOutput;
    return resolved;
}

GlassStyle GlassStyle::fromResolved(const ResolvedGlass& resolved) {
    GlassStyle style;
    style.enabled = resolved.enabled;
    style.blurRadius = resolved.blurRadius;
    style.downsampleRatio = resolved.downsampleRatio;
    style.tint = resolved.tint;
    style.saturation = resolved.saturation;
    style.brightness = resolved.brightness;
    style.hueDegrees = resolved.hueDegrees;
    style.edgeHighlight = resolved.edgeHighlight;
    style.edgeHighlightColor = resolved.edgeHighlightColor;
    style.realtime = resolved.realtime;
    style.blurAlgorithm = resolved.blurAlgorithm;
    style.blurOutput = resolved.blurOutput;
    return style.sanitized();
}

ResolvedGlass GlassStyle::resolveFromEffectData(const EffectStyleData& data) {
    return resolveFromEffectData(data, ResolvedGlass{});
}

ResolvedGlass GlassStyle::resolveFromEffectData(const EffectStyleData& data,
                                                const ResolvedGlass& fallbackDefaults) {
    if (data.policy == EffectPolicy::Inherit)
        return fallbackDefaults;
    if (data.policy == EffectPolicy::Disable)
        return ResolvedGlass{};

    // Whole-replacement semantics: start from GlassStyle's own defaults and overlay only this declaration's fields.
    GlassStyle resolved;
    resolved.enabled = true;

    const auto& props = data.properties;
    double num = 0.0;
    QColor color;

    if (const auto it = props.constFind(QStringLiteral("enabled"));
        it != props.constEnd() && it.value().userType() == QMetaType::Bool) {
        resolved.enabled = it.value().toBool();
    }

    if (const auto it = props.constFind(QStringLiteral("blurRadius"));
        it != props.constEnd() && GlassStyleDetail::extractStrictReal(it.value(), num)) {
        resolved.blurRadius = num;
    }
    if (const auto it = props.constFind(QStringLiteral("downsampleRatio"));
        it != props.constEnd() && GlassStyleDetail::extractStrictReal(it.value(), num)) {
        resolved.downsampleRatio = num;
    }
    if (const auto it = props.constFind(QStringLiteral("tint"));
        it != props.constEnd() && GlassStyleDetail::extractStrictColor(it.value(), color)) {
        resolved.tint = color;
    }
    if (const auto it = props.constFind(QStringLiteral("saturation"));
        it != props.constEnd() && GlassStyleDetail::extractStrictReal(it.value(), num)) {
        resolved.saturation = num;
    }
    if (const auto it = props.constFind(QStringLiteral("brightness"));
        it != props.constEnd() && GlassStyleDetail::extractStrictReal(it.value(), num)) {
        resolved.brightness = num;
    }
    if (const auto it = props.constFind(QStringLiteral("hueDegrees"));
        it != props.constEnd() && GlassStyleDetail::extractStrictReal(it.value(), num)) {
        resolved.hueDegrees = num;
    }
    if (const auto it = props.constFind(QStringLiteral("edgeHighlight"));
        it != props.constEnd() && it.value().userType() == QMetaType::Bool) {
        resolved.edgeHighlight = it.value().toBool();
    }
    if (const auto it = props.constFind(QStringLiteral("edgeHighlightColor"));
        it != props.constEnd() && GlassStyleDetail::extractStrictColor(it.value(), color)) {
        resolved.edgeHighlightColor = color;
    }
    if (const auto it = props.constFind(QStringLiteral("realtime"));
        it != props.constEnd() && it.value().userType() == QMetaType::Bool) {
        resolved.realtime = it.value().toBool();
    }
    if (const auto it = props.constFind(QStringLiteral("blurAlgorithm")); it != props.constEnd()) {
        BlurAlgorithm alg = defaultBlurAlgorithm();
        if (parseBlurAlgorithm(it.value(), alg))
            resolved.blurAlgorithm = alg;
    }
    if (const auto it = props.constFind(QStringLiteral("blurOutput")); it != props.constEnd()) {
        BlurOutput outMode = BlurOutput::FullResolution;
        if (parseBlurOutput(it.value(), outMode))
            resolved.blurOutput = outMode;
    }

    return resolved.toResolved();
}

bool GlassStyle::validateEffectData(const EffectStyleData& data,
                                    const QString& themeName,
                                    const QString& selector,
                                    QVector<StyleValidationError>& errors) {
    if (data.policy != EffectPolicy::Enable)
        return true;

    bool ok = true;
    for (auto it = data.properties.constBegin(); it != data.properties.constEnd(); ++it) {
        const QString& key = it.key();
        const QVariant& val = it.value();

        if (key == QLatin1String("blurRadius")) {
            ok &= GlassStyleDetail::validateRealRange(
                key, val, GlassConstraints::minBlurRadius, GlassConstraints::maxBlurRadius, themeName, selector, errors);
        } else if (key == QLatin1String("downsampleRatio")) {
            ok &= GlassStyleDetail::validateRealRange(
                key, val, GlassConstraints::minDownsampleRatio, GlassConstraints::maxDownsampleRatio, themeName, selector, errors);
        } else if (key == QLatin1String("saturation")) {
            ok &= GlassStyleDetail::validateRealRange(
                key, val, GlassConstraints::minSaturation, GlassConstraints::maxSaturation, themeName, selector, errors);
        } else if (key == QLatin1String("brightness")) {
            ok &= GlassStyleDetail::validateRealRange(
                key, val, GlassConstraints::minBrightness, GlassConstraints::maxBrightness, themeName, selector, errors);
        } else if (key == QLatin1String("hueDegrees")) {
            ok &= GlassStyleDetail::validateRealRange(
                key, val, GlassConstraints::minHueDegrees, GlassConstraints::maxHueDegrees, themeName, selector, errors);
        } else if (key == QLatin1String("tint") || key == QLatin1String("edgeHighlightColor")) {
            QColor color;
            if (!GlassStyleDetail::extractStrictColor(val, color)) {
                GlassStyleDetail::appendError(errors, themeName, selector, key,
                                              QStringLiteral("Glass property '%1' expects a valid QColor.").arg(key));
                ok = false;
            }
        } else if (key == QLatin1String("enabled") || key == QLatin1String("edgeHighlight")
                   || key == QLatin1String("realtime")) {
            if (val.userType() != QMetaType::Bool) {
                GlassStyleDetail::appendError(errors, themeName, selector, key,
                                              QStringLiteral("Glass property '%1' expects a boolean value.").arg(key));
                ok = false;
            }
        } else if (key == QLatin1String("blurAlgorithm")) {
            BlurAlgorithm alg = defaultBlurAlgorithm();
            if (!parseBlurAlgorithm(val, alg)) {
                GlassStyleDetail::appendError(errors, themeName, selector, key,
                                              QStringLiteral("Glass property 'blurAlgorithm' has an invalid enum value."));
                ok = false;
            }
        } else if (key == QLatin1String("blurOutput")) {
            BlurOutput outMode = BlurOutput::FullResolution;
            if (!parseBlurOutput(val, outMode)) {
                GlassStyleDetail::appendError(errors, themeName, selector, key,
                                              QStringLiteral("Glass property 'blurOutput' has an invalid enum value."));
                ok = false;
            }
        } else {
            GlassStyleDetail::appendError(errors, themeName, selector, key,
                                          QStringLiteral("Unknown glass property '%1'.").arg(key));
            ok = false;
        }
    }

    return ok;
}

bool GlassStyle::isValidBlurAlgorithm(BlurAlgorithm algorithm) {
    return GlassStyleDetail::isValidBlurAlgorithmCode(static_cast<int>(algorithm));
}

QString GlassStyle::blurAlgorithmName(BlurAlgorithm algorithm) {
    switch (algorithm) {
        case BlurAlgorithm::Auto:
            return QStringLiteral("Auto");
        case BlurAlgorithm::OriginalGaussian:
            return QStringLiteral("OriginalGaussian");
        case BlurAlgorithm::OptimizedGaussian:
            return QStringLiteral("OptimizedGaussian");
        case BlurAlgorithm::BoxGaussian:
            return QStringLiteral("BoxGaussian");
        case BlurAlgorithm::SimdGaussian:
            return QStringLiteral("SimdGaussian");
    }
    return {};
}

bool GlassStyle::parseBlurAlgorithm(const QVariant& value, BlurAlgorithm& out) {
    if (value.userType() == qMetaTypeId<BlurAlgorithm>()) {
        const BlurAlgorithm candidate = value.value<BlurAlgorithm>();
        if (!isValidBlurAlgorithm(candidate))
            return false;
        out = candidate;
        return true;
    }
    if (value.userType() == QMetaType::QString) {
        const QString name = value.toString();
        if (name == QLatin1String("Auto")) {
            out = BlurAlgorithm::Auto;
            return true;
        }
        if (name == QLatin1String("OriginalGaussian")) {
            out = BlurAlgorithm::OriginalGaussian;
            return true;
        }
        if (name == QLatin1String("OptimizedGaussian")) {
            out = BlurAlgorithm::OptimizedGaussian;
            return true;
        }
        if (name == QLatin1String("BoxGaussian")) {
            out = BlurAlgorithm::BoxGaussian;
            return true;
        }
        if (name == QLatin1String("SimdGaussian")) {
            out = BlurAlgorithm::SimdGaussian;
            return true;
        }
        return false;
    }
    int code = 0;
    if (GlassStyleDetail::tryExtractInt(value, code) && GlassStyleDetail::isValidBlurAlgorithmCode(code)) {
        out = static_cast<BlurAlgorithm>(code);
        return true;
    }
    return false;
}

bool GlassStyle::isValidBlurOutput(BlurOutput output) {
    return GlassStyleDetail::isValidBlurOutputCode(static_cast<int>(output));
}

QString GlassStyle::blurOutputName(BlurOutput output) {
    switch (output) {
        case BlurOutput::FullResolution:
            return QStringLiteral("FullResolution");
        case BlurOutput::SampledResolution:
            return QStringLiteral("SampledResolution");
    }
    return {};
}

bool GlassStyle::parseBlurOutput(const QVariant& value, BlurOutput& out) {
    if (value.userType() == qMetaTypeId<BlurOutput>()) {
        const BlurOutput candidate = value.value<BlurOutput>();
        if (!isValidBlurOutput(candidate))
            return false;
        out = candidate;
        return true;
    }
    if (value.userType() == QMetaType::QString) {
        const QString name = value.toString();
        if (name == QLatin1String("FullResolution")) {
            out = BlurOutput::FullResolution;
            return true;
        }
        if (name == QLatin1String("SampledResolution")) {
            out = BlurOutput::SampledResolution;
            return true;
        }
        return false;
    }
    int code = 0;
    if (GlassStyleDetail::tryExtractInt(value, code) && GlassStyleDetail::isValidBlurOutputCode(code)) {
        out = static_cast<BlurOutput>(code);
        return true;
    }
    return false;
}

} // namespace animatedwidgets
