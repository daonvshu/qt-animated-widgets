#pragma once

#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/effectstyledata.h"

#include <QColor>
#include <QFlags>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVector>
#include <QtGlobal>

#include <utility>

namespace animatedwidgets {

// Shared numeric bounds enforced by both theme resolution and GlassSurface sanitization.
struct GlassConstraints {
    static constexpr qreal minBlurRadius = 0.0;
    static constexpr qreal maxBlurRadius = 48.0;
    static constexpr qreal minDownsampleRatio = 0.125;
    static constexpr qreal maxDownsampleRatio = 1.0;
    static constexpr qreal minSaturation = 0.0;
    static constexpr qreal maxSaturation = 3.0;
    static constexpr qreal minBrightness = 0.0;
    static constexpr qreal maxBrightness = 3.0;
    static constexpr qreal minHueDegrees = -360.0;
    static constexpr qreal maxHueDegrees = 360.0;
};

struct ResolvedGlass;

// Unified glass effect configuration shared by pure-data Theme/Style rules and GlassSurface runtime.
struct GlassStyle : public EffectStyleTag {
    Q_GADGET

public:
    enum class BlurAlgorithm {
        Auto,
        OriginalGaussian,
        OptimizedGaussian,
        BoxGaussian,
        SimdGaussian,
    };
    Q_ENUM(BlurAlgorithm)

    enum class BlurOutput {
        FullResolution,
        SampledResolution,
    };
    Q_ENUM(BlurOutput)

    enum class BackdropMode {
        Widget,
        Window,
        Image,
    };
    Q_ENUM(BackdropMode)

    enum class Field : quint32 {
        None = 0,
        Enabled = 1u << 0,
        BlurRadius = 1u << 1,
        DownsampleRatio = 1u << 2,
        Tint = 1u << 3,
        Saturation = 1u << 4,
        Brightness = 1u << 5,
        HueDegrees = 1u << 6,
        EdgeHighlight = 1u << 7,
        EdgeHighlightColor = 1u << 8,
        Realtime = 1u << 9,
        BlurAlgorithm = 1u << 10,
        BlurOutput = 1u << 11,
    };
    Q_DECLARE_FLAGS(Fields, Field)

    static constexpr int maxBlurRadius = static_cast<int>(GlassConstraints::maxBlurRadius);

    static constexpr BlurAlgorithm defaultBlurAlgorithm() {
        return BlurAlgorithm::Auto;
    }

    static QString staticEffectId();

    bool enabled = false;
    qreal blurRadius = 6.0;
    qreal downsampleRatio = 0.5;
    QColor tint = Qt::transparent;
    qreal saturation = 1.15;
    qreal brightness = 1.0;
    qreal hueDegrees = 0.0;
    bool edgeHighlight = false;
    QColor edgeHighlightColor = QColor(255, 255, 255, 84);
    bool realtime = true;
    BlurAlgorithm blurAlgorithm = defaultBlurAlgorithm();
    BlurOutput blurOutput = BlurOutput::FullResolution;

    GlassStyle& setEnabled(bool value) &;
    GlassStyle&& setEnabled(bool value) &&;
    GlassStyle& setEnabled(InheritTag) &;
    GlassStyle&& setEnabled(InheritTag) &&;

    GlassStyle& setBlurRadius(qreal radius) &;
    GlassStyle&& setBlurRadius(qreal radius) &&;
    GlassStyle& setBlurRadius(InheritTag) &;
    GlassStyle&& setBlurRadius(InheritTag) &&;

    GlassStyle& setDownsampleRatio(qreal ratio) &;
    GlassStyle&& setDownsampleRatio(qreal ratio) &&;
    GlassStyle& setDownsampleRatio(InheritTag) &;
    GlassStyle&& setDownsampleRatio(InheritTag) &&;

    GlassStyle& setTint(const QColor& color) &;
    GlassStyle&& setTint(const QColor& color) &&;
    GlassStyle& setTint(InheritTag) &;
    GlassStyle&& setTint(InheritTag) &&;

    GlassStyle& setSaturation(qreal value) &;
    GlassStyle&& setSaturation(qreal value) &&;
    GlassStyle& setSaturation(InheritTag) &;
    GlassStyle&& setSaturation(InheritTag) &&;

    GlassStyle& setBrightness(qreal value) &;
    GlassStyle&& setBrightness(qreal value) &&;
    GlassStyle& setBrightness(InheritTag) &;
    GlassStyle&& setBrightness(InheritTag) &&;

    GlassStyle& setHueDegrees(qreal degrees) &;
    GlassStyle&& setHueDegrees(qreal degrees) &&;
    GlassStyle& setHueDegrees(InheritTag) &;
    GlassStyle&& setHueDegrees(InheritTag) &&;

    GlassStyle& setEdgeHighlight(bool value) &;
    GlassStyle&& setEdgeHighlight(bool value) &&;
    GlassStyle& setEdgeHighlight(InheritTag) &;
    GlassStyle&& setEdgeHighlight(InheritTag) &&;

    GlassStyle& setEdgeHighlightColor(const QColor& color) &;
    GlassStyle&& setEdgeHighlightColor(const QColor& color) &&;
    GlassStyle& setEdgeHighlightColor(InheritTag) &;
    GlassStyle&& setEdgeHighlightColor(InheritTag) &&;

    GlassStyle& setRealtime(bool value) &;
    GlassStyle&& setRealtime(bool value) &&;
    GlassStyle& setRealtime(InheritTag) &;
    GlassStyle&& setRealtime(InheritTag) &&;

    GlassStyle& setBlurAlgorithm(BlurAlgorithm algorithm) &;
    GlassStyle&& setBlurAlgorithm(BlurAlgorithm algorithm) &&;
    GlassStyle& setBlurAlgorithm(InheritTag) &;
    GlassStyle&& setBlurAlgorithm(InheritTag) &&;

    GlassStyle& setBlurOutput(BlurOutput output) &;
    GlassStyle&& setBlurOutput(BlurOutput output) &&;
    GlassStyle& setBlurOutput(InheritTag) &;
    GlassStyle&& setBlurOutput(InheritTag) &&;

    Fields explicitFields() const {
        return m_explicitFields;
    }

    Fields clearedFields() const {
        return m_clearedFields;
    }

    bool hasExplicitField(Field field) const {
        return m_explicitFields.testFlag(field);
    }

    bool hasClearedField(Field field) const {
        return m_clearedFields.testFlag(field);
    }

    bool hasExplicitFields() const {
        return m_explicitFields != Fields(Field::None);
    }

    bool hasClearedFields() const {
        return m_clearedFields != Fields(Field::None);
    }

    void clearExplicitFields() {
        m_explicitFields = Field::None;
        m_clearedFields = Field::None;
    }

    GlassStyle sanitized() const;
    EffectStyleData styleData() const;
    ResolvedGlass toResolved() const;

    static GlassStyle fromResolved(const ResolvedGlass& resolved);
    static ResolvedGlass resolveFromEffectData(const EffectStyleData& data);
    static ResolvedGlass resolveFromEffectData(const EffectStyleData& data,
                                               const ResolvedGlass& fallbackDefaults);
    static bool validateEffectData(const EffectStyleData& data,
                                   const QString& themeName,
                                   const QString& selector,
                                   QVector<StyleValidationError>& errors);

    static bool isValidBlurAlgorithm(BlurAlgorithm algorithm);
    static QString blurAlgorithmName(BlurAlgorithm algorithm);
    static bool parseBlurAlgorithm(const QVariant& value, BlurAlgorithm& out);
    static bool isValidBlurOutput(BlurOutput output);
    static QString blurOutputName(BlurOutput output);
    static bool parseBlurOutput(const QVariant& value, BlurOutput& out);

    bool operator==(const GlassStyle& other) const {
        return enabled == other.enabled
            && qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            && qFuzzyCompare(downsampleRatio + 1.0, other.downsampleRatio + 1.0)
            && tint == other.tint
            && qFuzzyCompare(saturation + 1.0, other.saturation + 1.0)
            && qFuzzyCompare(brightness + 1.0, other.brightness + 1.0)
            && qFuzzyCompare(hueDegrees + 1.0, other.hueDegrees + 1.0)
            && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor
            && realtime == other.realtime
            && blurAlgorithm == other.blurAlgorithm
            && blurOutput == other.blurOutput;
    }

    bool operator!=(const GlassStyle& other) const {
        return !(*this == other);
    }

private:
    Fields m_explicitFields = Field::None;
    Fields m_clearedFields = Field::None;
};

struct ResolvedGlass {
    bool enabled = false;
    qreal blurRadius = 6.0;
    qreal downsampleRatio = 0.5;
    QColor tint = Qt::transparent;
    qreal saturation = 1.15;
    qreal brightness = 1.0;
    qreal hueDegrees = 0.0;
    bool edgeHighlight = false;
    QColor edgeHighlightColor = QColor(255, 255, 255, 84);
    bool realtime = true;
    GlassStyle::BlurAlgorithm blurAlgorithm = GlassStyle::defaultBlurAlgorithm();
    GlassStyle::BlurOutput blurOutput = GlassStyle::BlurOutput::FullResolution;

    bool operator==(const ResolvedGlass& other) const {
        return enabled == other.enabled
            && qFuzzyCompare(blurRadius + 1.0, other.blurRadius + 1.0)
            && qFuzzyCompare(downsampleRatio + 1.0, other.downsampleRatio + 1.0)
            && tint == other.tint
            && qFuzzyCompare(saturation + 1.0, other.saturation + 1.0)
            && qFuzzyCompare(brightness + 1.0, other.brightness + 1.0)
            && qFuzzyCompare(hueDegrees + 1.0, other.hueDegrees + 1.0)
            && edgeHighlight == other.edgeHighlight
            && edgeHighlightColor == other.edgeHighlightColor
            && realtime == other.realtime
            && blurAlgorithm == other.blurAlgorithm
            && blurOutput == other.blurOutput;
    }

    bool operator!=(const ResolvedGlass& other) const {
        return !(*this == other);
    }
};

Q_DECLARE_OPERATORS_FOR_FLAGS(GlassStyle::Fields)

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::GlassStyle)
