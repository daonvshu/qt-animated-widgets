#pragma once

#include "animatedwidgets/style/glasspatch.h"
#include "animatedwidgets/style/patchvalue.h"
#include "animatedwidgets/style/rendererspec.h"
#include "animatedwidgets/style/shadowpatch.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QFlags>
#include <QMap>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <optional>

namespace animatedwidgets {

struct ResolvedSurface {
    StateValues<SurfaceFill> background;
    StateValues<QColor> border;
    StateValues<QColor> content;
    int cornerRadius = 6;
    qreal borderWidth = 1.0;
    int animationDuration = 300;

    // Compares image fills by source path and fill parameters when imageSource is set.
    static bool fillsEqual(const SurfaceFill& a, const SurfaceFill& b);

    bool operator==(const ResolvedSurface& other) const;
    bool operator!=(const ResolvedSurface& other) const;
};

struct ResolvedEffect {
    QString effectId;
    bool enabled = true;
    int zOrder = 0;
    QVariantMap properties;

    bool operator==(const ResolvedEffect& other) const;
    bool operator!=(const ResolvedEffect& other) const;
};

struct ResolvedStyle {
    ResolvedSurface surface;
    ResolvedGlass glass;
    ResolvedShadow shadow;
    RendererSpec renderer;
    QVector<ResolvedEffect> effects;
    QMap<QString, QVariant> extras;

    static bool variantsEqual(const QVariant& a, const QVariant& b);

    const ResolvedEffect* findEffect(const QString& effectId) const;
    int indexOfEffect(const QString& effectId) const;

    bool operator==(const ResolvedStyle& other) const;
    bool operator!=(const ResolvedStyle& other) const;
};

enum class StyleChangeCategory : quint32 {
    None = 0,
    Geometry = 1u << 0,
    Color = 1u << 1,
    Fill = 1u << 2,
    Glass = 1u << 3,
    Shadow = 1u << 4,
    Effects = 1u << 5,
    Renderer = 1u << 6,
    Animation = 1u << 7,
    Extras = 1u << 8
};
Q_DECLARE_FLAGS(StyleChangeCategories, StyleChangeCategory)
Q_DECLARE_OPERATORS_FOR_FLAGS(StyleChangeCategories)

struct GlassDiff {
    std::optional<bool> enabled;
    std::optional<qreal> blurRadius;
    std::optional<qreal> downsampleRatio;
    std::optional<QColor> tint;
    std::optional<qreal> saturation;
    std::optional<qreal> brightness;
    std::optional<qreal> hueDegrees;
    std::optional<bool> edgeHighlight;
    std::optional<QColor> edgeHighlightColor;
    std::optional<bool> realtime;
    std::optional<GlassStyle::BlurAlgorithm> blurAlgorithm;
    std::optional<GlassStyle::BlurOutput> blurOutput;

    bool isEmpty() const;
    void applyTo(ResolvedGlass& target) const;
};

struct ShadowDiff {
    std::optional<bool> visible;
    std::optional<QColor> color;
    std::optional<int> radius;
    std::optional<QPoint> offset;

    bool isEmpty() const;
    bool affectsGeometry() const;
    void applyTo(ResolvedShadow& target) const;
};

struct EffectDiff {
    QString effectId;
    std::optional<bool> enabled;
    std::optional<int> zOrder;
    QVariantMap updatedProperties;
    QStringList removedProperties;

    bool isEmpty() const;
};

// Union diff between two complete ResolvedStyle snapshots; applying it reproduces the target snapshot.
struct StyleDiff {
    StyleChangeCategories categories = StyleChangeCategory::None;

    StateValues<std::optional<SurfaceFill>> background;
    StateValues<std::optional<QColor>> border;
    StateValues<std::optional<QColor>> content;
    std::optional<int> cornerRadius;
    std::optional<qreal> borderWidth;
    std::optional<int> animationDuration;

    GlassDiff glass;
    ShadowDiff shadow;
    std::optional<RendererSpec> renderer;

    QVector<ResolvedEffect> addedEffects;
    QStringList removedEffects;
    QVector<EffectDiff> updatedEffects;
    bool effectOrderChanged = false;
    QStringList effectOrder;

    QMap<QString, QVariant> updatedExtras;
    QStringList removedExtras;

    bool isEmpty() const;
    static StyleDiff compute(const ResolvedStyle& previous, const ResolvedStyle& next);
    void applyTo(ResolvedStyle& target) const;
};

} // namespace animatedwidgets
