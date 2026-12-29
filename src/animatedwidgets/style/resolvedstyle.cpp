#include "animatedwidgets/style/resolvedstyle.h"

#include <QHash>

namespace animatedwidgets {

namespace {

class StyleDiffDetail {
public:
    static void computeSurface(const ResolvedSurface& previous, const ResolvedSurface& next, StyleDiff& diff) {
        for (const StateSlot slot : kAllStateSlots) {
            if (!ResolvedSurface::fillsEqual(previous.background.at(slot), next.background.at(slot))) {
                diff.background.at(slot) = next.background.at(slot);
                diff.categories |= StyleChangeCategory::Fill;
            }
            if (previous.border.at(slot) != next.border.at(slot)) {
                diff.border.at(slot) = next.border.at(slot);
                diff.categories |= StyleChangeCategory::Color;
            }
            if (previous.content.at(slot) != next.content.at(slot)) {
                diff.content.at(slot) = next.content.at(slot);
                diff.categories |= StyleChangeCategory::Color;
            }
        }

        if (previous.cornerRadius != next.cornerRadius) {
            diff.cornerRadius = next.cornerRadius;
            diff.categories |= StyleChangeCategory::Geometry;
        }
        if (!qFuzzyCompare(previous.borderWidth + 1.0, next.borderWidth + 1.0)) {
            diff.borderWidth = next.borderWidth;
            diff.categories |= StyleChangeCategory::Geometry;
        }
        if (previous.animationDuration != next.animationDuration) {
            diff.animationDuration = next.animationDuration;
            diff.categories |= StyleChangeCategory::Animation;
        }
    }

    static void computeGlass(const ResolvedGlass& previous, const ResolvedGlass& next, StyleDiff& diff) {
        if (previous.enabled != next.enabled)
            diff.glass.enabled = next.enabled;
        if (!qFuzzyCompare(previous.blurRadius + 1.0, next.blurRadius + 1.0))
            diff.glass.blurRadius = next.blurRadius;
        if (!qFuzzyCompare(previous.downsampleRatio + 1.0, next.downsampleRatio + 1.0))
            diff.glass.downsampleRatio = next.downsampleRatio;
        if (previous.tint != next.tint)
            diff.glass.tint = next.tint;
        if (!qFuzzyCompare(previous.saturation + 1.0, next.saturation + 1.0))
            diff.glass.saturation = next.saturation;
        if (!qFuzzyCompare(previous.brightness + 1.0, next.brightness + 1.0))
            diff.glass.brightness = next.brightness;
        if (!qFuzzyCompare(previous.hueDegrees + 1.0, next.hueDegrees + 1.0))
            diff.glass.hueDegrees = next.hueDegrees;
        if (previous.edgeHighlight != next.edgeHighlight)
            diff.glass.edgeHighlight = next.edgeHighlight;
        if (previous.edgeHighlightColor != next.edgeHighlightColor)
            diff.glass.edgeHighlightColor = next.edgeHighlightColor;
        if (previous.realtime != next.realtime)
            diff.glass.realtime = next.realtime;
        if (previous.blurAlgorithm != next.blurAlgorithm)
            diff.glass.blurAlgorithm = next.blurAlgorithm;
        if (previous.blurOutput != next.blurOutput)
            diff.glass.blurOutput = next.blurOutput;

        if (!diff.glass.isEmpty())
            diff.categories |= StyleChangeCategory::Glass;
    }

    static void computeShadow(const ResolvedShadow& previous, const ResolvedShadow& next, StyleDiff& diff) {
        if (previous.visible != next.visible)
            diff.shadow.visible = next.visible;
        if (previous.color != next.color)
            diff.shadow.color = next.color;
        if (previous.radius != next.radius)
            diff.shadow.radius = next.radius;
        if (previous.offset != next.offset)
            diff.shadow.offset = next.offset;

        if (!diff.shadow.isEmpty()) {
            diff.categories |= StyleChangeCategory::Shadow;
            if (diff.shadow.affectsGeometry())
                diff.categories |= StyleChangeCategory::Geometry;
        }
    }

    static void computeEffects(const ResolvedStyle& previous, const ResolvedStyle& next, StyleDiff& diff) {
        QStringList previousOrder;
        previousOrder.reserve(previous.effects.size());
        for (const ResolvedEffect& effect : previous.effects) {
            previousOrder.append(effect.effectId);
            if (!next.findEffect(effect.effectId))
                diff.removedEffects.append(effect.effectId);
        }

        QStringList nextOrder;
        nextOrder.reserve(next.effects.size());
        for (const ResolvedEffect& nextEffect : next.effects) {
            nextOrder.append(nextEffect.effectId);
            const ResolvedEffect* prevEffect = previous.findEffect(nextEffect.effectId);
            if (!prevEffect) {
                diff.addedEffects.append(nextEffect);
                continue;
            }

            EffectDiff itemDiff;
            itemDiff.effectId = nextEffect.effectId;
            if (prevEffect->enabled != nextEffect.enabled)
                itemDiff.enabled = nextEffect.enabled;
            if (prevEffect->zOrder != nextEffect.zOrder)
                itemDiff.zOrder = nextEffect.zOrder;

            for (auto it = prevEffect->properties.cbegin(); it != prevEffect->properties.cend(); ++it) {
                if (!nextEffect.properties.contains(it.key()))
                    itemDiff.removedProperties.append(it.key());
            }
            for (auto it = nextEffect.properties.cbegin(); it != nextEffect.properties.cend(); ++it) {
                const auto prevIt = prevEffect->properties.constFind(it.key());
                if (prevIt == prevEffect->properties.cend()
                    || !ResolvedStyle::variantsEqual(prevIt.value(), it.value())) {
                    itemDiff.updatedProperties.insert(it.key(), it.value());
                }
            }

            if (!itemDiff.isEmpty())
                diff.updatedEffects.append(std::move(itemDiff));
        }

        if (previousOrder != nextOrder) {
            diff.effectOrderChanged = true;
            diff.effectOrder = nextOrder;
        }
        if (!diff.addedEffects.isEmpty() || !diff.removedEffects.isEmpty()
            || !diff.updatedEffects.isEmpty() || diff.effectOrderChanged) {
            diff.categories |= StyleChangeCategory::Effects;
        }
    }

    static void computeExtras(const QMap<QString, QVariant>& previous, const QMap<QString, QVariant>& next,
                              StyleDiff& diff) {
        for (auto it = previous.cbegin(); it != previous.cend(); ++it) {
            if (!next.contains(it.key()))
                diff.removedExtras.append(it.key());
        }
        for (auto it = next.cbegin(); it != next.cend(); ++it) {
            const auto prevIt = previous.constFind(it.key());
            if (prevIt == previous.cend()
                || !ResolvedStyle::variantsEqual(prevIt.value(), it.value())) {
                diff.updatedExtras.insert(it.key(), it.value());
            }
        }
        if (!diff.updatedExtras.isEmpty() || !diff.removedExtras.isEmpty())
            diff.categories |= StyleChangeCategory::Extras;
    }
};

} // namespace

bool ResolvedSurface::fillsEqual(const SurfaceFill& a, const SurfaceFill& b) {
    if (a.type() != b.type())
        return false;

    if (a.type() == SurfaceFill::Type::Image) {
        if (!qFuzzyCompare(a.opacity() + 1.0, b.opacity() + 1.0)
            || !qFuzzyCompare(a.grainStrength() + 1.0, b.grainStrength() + 1.0)
            || !qFuzzyCompare(a.grainScale() + 1.0, b.grainScale() + 1.0)
            || a.imageFillMode() != b.imageFillMode()
            || a.ninePatchMargins() != b.ninePatchMargins()
            || a.imageOverlay() != b.imageOverlay()) {
            return false;
        }
        if (!a.imageSource().isEmpty() || !b.imageSource().isEmpty())
            return a.imageSource() == b.imageSource();
        return a == b;
    }

    return a == b;
}

bool ResolvedSurface::operator==(const ResolvedSurface& other) const {
    for (const StateSlot slot : kAllStateSlots) {
        if (!fillsEqual(background.at(slot), other.background.at(slot)))
            return false;
    }
    return border == other.border
        && content == other.content
        && cornerRadius == other.cornerRadius
        && qFuzzyCompare(borderWidth + 1.0, other.borderWidth + 1.0)
        && animationDuration == other.animationDuration;
}

bool ResolvedSurface::operator!=(const ResolvedSurface& other) const {
    return !(*this == other);
}

bool ResolvedEffect::operator==(const ResolvedEffect& other) const {
    if (effectId != other.effectId || enabled != other.enabled || zOrder != other.zOrder
        || properties.size() != other.properties.size()) {
        return false;
    }

    for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
        const auto otherIt = other.properties.constFind(it.key());
        if (otherIt == other.properties.cend()
            || !ResolvedStyle::variantsEqual(it.value(), otherIt.value())) {
            return false;
        }
    }
    return true;
}

bool ResolvedEffect::operator!=(const ResolvedEffect& other) const {
    return !(*this == other);
}

bool ResolvedStyle::variantsEqual(const QVariant& a, const QVariant& b) {
    if (!a.isValid() && !b.isValid())
        return true;
    if (a.isValid() != b.isValid())
        return false;
    if (a.userType() != b.userType())
        return false;

    const int type = a.userType();
    if (type == qMetaTypeId<SurfaceFill>())
        return ResolvedSurface::fillsEqual(a.value<SurfaceFill>(), b.value<SurfaceFill>());
    if (type == qMetaTypeId<TokenRef>())
        return a.value<TokenRef>() == b.value<TokenRef>();
    if (type == QMetaType::Double || type == QMetaType::Float)
        return qFuzzyCompare(a.toDouble() + 1.0, b.toDouble() + 1.0);
    if (type == QMetaType::QColor)
        return a.value<QColor>() == b.value<QColor>();

    if (type == QMetaType::QVariantMap) {
        const QVariantMap mapA = a.toMap();
        const QVariantMap mapB = b.toMap();
        if (mapA.size() != mapB.size())
            return false;
        for (auto it = mapA.cbegin(); it != mapA.cend(); ++it) {
            const auto otherIt = mapB.constFind(it.key());
            if (otherIt == mapB.cend() || !variantsEqual(it.value(), otherIt.value()))
                return false;
        }
        return true;
    }

    if (type == QMetaType::QVariantList) {
        const QVariantList listA = a.toList();
        const QVariantList listB = b.toList();
        if (listA.size() != listB.size())
            return false;
        for (int i = 0; i < listA.size(); ++i) {
            if (!variantsEqual(listA.at(i), listB.at(i)))
                return false;
        }
        return true;
    }

    return a == b;
}

const ResolvedEffect* ResolvedStyle::findEffect(const QString& effectId) const {
    const int index = indexOfEffect(effectId);
    return index >= 0 ? &effects.at(index) : nullptr;
}

int ResolvedStyle::indexOfEffect(const QString& effectId) const {
    for (int i = 0; i < effects.size(); ++i) {
        if (effects.at(i).effectId == effectId)
            return i;
    }
    return -1;
}

bool ResolvedStyle::operator==(const ResolvedStyle& other) const {
    if (surface != other.surface || glass != other.glass || shadow != other.shadow
        || renderer != other.renderer || effects != other.effects
        || extras.size() != other.extras.size()) {
        return false;
    }

    for (auto it = extras.cbegin(); it != extras.cend(); ++it) {
        const auto otherIt = other.extras.constFind(it.key());
        if (otherIt == other.extras.cend() || !variantsEqual(it.value(), otherIt.value()))
            return false;
    }
    return true;
}

bool ResolvedStyle::operator!=(const ResolvedStyle& other) const {
    return !(*this == other);
}

bool GlassDiff::isEmpty() const {
    return !enabled.has_value() && !blurRadius.has_value() && !downsampleRatio.has_value()
        && !tint.has_value() && !saturation.has_value() && !brightness.has_value()
        && !hueDegrees.has_value() && !edgeHighlight.has_value()
        && !edgeHighlightColor.has_value() && !realtime.has_value()
        && !blurAlgorithm.has_value() && !blurOutput.has_value();
}

void GlassDiff::applyTo(ResolvedGlass& target) const {
    if (enabled.has_value()) target.enabled = *enabled;
    if (blurRadius.has_value()) target.blurRadius = *blurRadius;
    if (downsampleRatio.has_value()) target.downsampleRatio = *downsampleRatio;
    if (tint.has_value()) target.tint = *tint;
    if (saturation.has_value()) target.saturation = *saturation;
    if (brightness.has_value()) target.brightness = *brightness;
    if (hueDegrees.has_value()) target.hueDegrees = *hueDegrees;
    if (edgeHighlight.has_value()) target.edgeHighlight = *edgeHighlight;
    if (edgeHighlightColor.has_value()) target.edgeHighlightColor = *edgeHighlightColor;
    if (realtime.has_value()) target.realtime = *realtime;
    if (blurAlgorithm.has_value()) target.blurAlgorithm = *blurAlgorithm;
    if (blurOutput.has_value()) target.blurOutput = *blurOutput;
}

bool ShadowDiff::isEmpty() const {
    return !visible.has_value() && !color.has_value() && !radius.has_value() && !offset.has_value();
}

bool ShadowDiff::affectsGeometry() const {
    return visible.has_value() || radius.has_value() || offset.has_value();
}

void ShadowDiff::applyTo(ResolvedShadow& target) const {
    if (visible.has_value()) target.visible = *visible;
    if (color.has_value()) target.color = *color;
    if (radius.has_value()) target.radius = *radius;
    if (offset.has_value()) target.offset = *offset;
}

bool EffectDiff::isEmpty() const {
    return !enabled.has_value() && !zOrder.has_value()
        && updatedProperties.isEmpty() && removedProperties.isEmpty();
}

bool StyleDiff::isEmpty() const {
    return categories == StyleChangeCategories();
}

StyleDiff StyleDiff::compute(const ResolvedStyle& previous, const ResolvedStyle& next) {
    StyleDiff diff;
    StyleDiffDetail::computeSurface(previous.surface, next.surface, diff);
    StyleDiffDetail::computeGlass(previous.glass, next.glass, diff);
    StyleDiffDetail::computeShadow(previous.shadow, next.shadow, diff);

    if (previous.renderer != next.renderer) {
        diff.renderer = next.renderer;
        diff.categories |= StyleChangeCategory::Renderer;
    }

    StyleDiffDetail::computeEffects(previous, next, diff);
    StyleDiffDetail::computeExtras(previous.extras, next.extras, diff);
    return diff;
}

void StyleDiff::applyTo(ResolvedStyle& target) const {
    for (const StateSlot slot : kAllStateSlots) {
        if (background.at(slot).has_value())
            target.surface.background.at(slot) = *background.at(slot);
        if (border.at(slot).has_value())
            target.surface.border.at(slot) = *border.at(slot);
        if (content.at(slot).has_value())
            target.surface.content.at(slot) = *content.at(slot);
    }

    if (cornerRadius.has_value())
        target.surface.cornerRadius = *cornerRadius;
    if (borderWidth.has_value())
        target.surface.borderWidth = *borderWidth;
    if (animationDuration.has_value())
        target.surface.animationDuration = *animationDuration;

    glass.applyTo(target.glass);
    shadow.applyTo(target.shadow);

    if (renderer.has_value())
        target.renderer = *renderer;

    for (const QString& removedId : removedEffects) {
        const int idx = target.indexOfEffect(removedId);
        if (idx >= 0)
            target.effects.removeAt(idx);
    }

    for (const EffectDiff& itemDiff : updatedEffects) {
        const int idx = target.indexOfEffect(itemDiff.effectId);
        if (idx < 0)
            continue;
        ResolvedEffect& effect = target.effects[idx];
        if (itemDiff.enabled.has_value())
            effect.enabled = *itemDiff.enabled;
        if (itemDiff.zOrder.has_value())
            effect.zOrder = *itemDiff.zOrder;
        for (const QString& key : itemDiff.removedProperties)
            effect.properties.remove(key);
        for (auto it = itemDiff.updatedProperties.cbegin(); it != itemDiff.updatedProperties.cend(); ++it)
            effect.properties.insert(it.key(), it.value());
    }

    for (const ResolvedEffect& added : addedEffects)
        target.effects.append(added);

    if (effectOrderChanged) {
        QHash<QString, ResolvedEffect> byId;
        byId.reserve(target.effects.size());
        for (ResolvedEffect& effect : target.effects)
            byId.insert(effect.effectId, std::move(effect));

        QVector<ResolvedEffect> reordered;
        reordered.reserve(effectOrder.size());
        for (const QString& id : effectOrder) {
            const auto it = byId.find(id);
            if (it != byId.end())
                reordered.append(std::move(it.value()));
        }
        target.effects = std::move(reordered);
    }

    for (const QString& removedKey : removedExtras)
        target.extras.remove(removedKey);
    for (auto it = updatedExtras.cbegin(); it != updatedExtras.cend(); ++it)
        target.extras.insert(it.key(), it.value());
}

} // namespace animatedwidgets
