#pragma once

#include "animatedwidgets/style/effectspec.h"
#include "animatedwidgets/style/glasspatch.h"
#include "animatedwidgets/style/patchvalue.h"
#include "animatedwidgets/style/rendererspec.h"
#include "animatedwidgets/style/shadowpatch.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QColor>
#include <QMap>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

namespace animatedwidgets {

// Structured selector (family, variant, role) with canonical syntax "family[:variant][.role]".
struct StyleSelector {
    QString family;
    QString variant;
    QString role;

    static StyleSelector parse(const QString& text, bool* ok = nullptr);
    static StyleSelector make(const QString& family, const QString& variant = {}, const QString& role = {});

    bool isValid() const;
    QString toString() const;
    int specificity() const;
    bool matches(const StyleSelector& target) const;

    bool operator==(const StyleSelector& other) const;
    bool operator!=(const StyleSelector& other) const;
    bool operator<(const StyleSelector& other) const;

private:
    static bool isValidSegment(const QString& segment);
};

struct SurfaceStylePatch {
    StateValues<StylePatchValue<SurfaceFill>> background;
    StateValues<StylePatchValue<QColor>> border;
    StateValues<StylePatchValue<QColor>> content;
    StylePatchValue<int> cornerRadius;
    StylePatchValue<qreal> borderWidth;
    StylePatchValue<int> animationDuration;

    bool isEmpty() const;
    void mergeFrom(const SurfaceStylePatch& other);

    bool operator==(const SurfaceStylePatch& other) const;
    bool operator!=(const SurfaceStylePatch& other) const;
};

// Declarative patch for a single selector across surface, glass, shadow, renderer, effects, and extras.
class StyleRulePatch {
public:
    SurfaceStylePatch& surface();
    const SurfaceStylePatch& surface() const;

    GlassPatch& glass();
    const GlassPatch& glass() const;

    ShadowPatch& shadow();
    const ShadowPatch& shadow() const;

    PatchValue<RendererSpec>& renderer();
    const PatchValue<RendererSpec>& renderer() const;

    const QVector<EffectSpec>& effects() const;
    const QMap<QString, StylePatchValue<QVariant>>& extras() const;

    StyleRulePatch& setRenderer(const RendererSpec& spec);
    StyleRulePatch& clearRenderer();

    StyleRulePatch& addEffect(EffectSpec spec);
    StyleRulePatch& patchEffect(const QString& effectId, const QVariantMap& properties);
    StyleRulePatch& patchEffect(EffectSpec spec);
    StyleRulePatch& disableEffect(const QString& effectId);
    StyleRulePatch& removeEffect(const QString& effectId);

    StyleRulePatch& setExtra(const QString& key, const StylePatchValue<QVariant>& value);
    StyleRulePatch& setExtraValue(const QString& key, const QVariant& value);
    StyleRulePatch& setExtraToken(const QString& key, const TokenRef& ref);
    StyleRulePatch& clearExtra(const QString& key);

    bool isEmpty() const;
    void mergeFrom(const StyleRulePatch& other);
    StyleRulePatch detachedCopy() const;

    bool operator==(const StyleRulePatch& other) const;
    bool operator!=(const StyleRulePatch& other) const;

private:
    SurfaceStylePatch m_surface;
    GlassPatch m_glass;
    ShadowPatch m_shadow;
    PatchValue<RendererSpec> m_renderer;
    QVector<EffectSpec> m_effects;
    QMap<QString, StylePatchValue<QVariant>> m_extras;
};

} // namespace animatedwidgets
