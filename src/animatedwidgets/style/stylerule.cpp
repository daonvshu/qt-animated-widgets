#include "animatedwidgets/style/stylerule.h"

#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/resolvedstyle.h"

#include <tuple>

namespace animatedwidgets {

bool StyleSelector::isValidSegment(const QString& segment) {
    if (segment.isEmpty())
        return false;

    for (const QChar ch : segment) {
        if (!ch.isLetterOrNumber() && ch != QLatin1Char('-') && ch != QLatin1Char('_'))
            return false;
    }
    return true;
}

StyleSelector StyleSelector::parse(const QString& text, bool* ok) {
    StyleSelector result;
    if (text.isEmpty()) {
        if (ok)
            *ok = false;
        return result;
    }

    const int colonIndex = text.indexOf(QLatin1Char(':'));
    const int dotIndex = text.indexOf(QLatin1Char('.'));

    if (colonIndex >= 0 && text.indexOf(QLatin1Char(':'), colonIndex + 1) >= 0) {
        if (ok)
            *ok = false;
        return result;
    }
    if (dotIndex >= 0 && text.indexOf(QLatin1Char('.'), dotIndex + 1) >= 0) {
        if (ok)
            *ok = false;
        return result;
    }
    if (colonIndex >= 0 && dotIndex >= 0 && dotIndex < colonIndex) {
        if (ok)
            *ok = false;
        return result;
    }

    if (colonIndex >= 0 && dotIndex >= 0) {
        result.family = text.left(colonIndex);
        result.variant = text.mid(colonIndex + 1, dotIndex - colonIndex - 1);
        result.role = text.mid(dotIndex + 1);
        if (!isValidSegment(result.variant) || !isValidSegment(result.role)) {
            if (ok)
                *ok = false;
            return {};
        }
    } else if (colonIndex >= 0) {
        result.family = text.left(colonIndex);
        result.variant = text.mid(colonIndex + 1);
        if (!isValidSegment(result.variant)) {
            if (ok)
                *ok = false;
            return {};
        }
    } else if (dotIndex >= 0) {
        result.family = text.left(dotIndex);
        result.role = text.mid(dotIndex + 1);
        if (!isValidSegment(result.role)) {
            if (ok)
                *ok = false;
            return {};
        }
    } else {
        result.family = text;
    }

    if (!isValidSegment(result.family)) {
        if (ok)
            *ok = false;
        return {};
    }

    if (ok)
        *ok = true;
    return result;
}

StyleSelector StyleSelector::make(const QString& family, const QString& variant, const QString& role) {
    StyleSelector selector;
    selector.family = family;
    selector.variant = variant;
    selector.role = role;
    return selector;
}

bool StyleSelector::isValid() const {
    if (!isValidSegment(family))
        return false;
    if (!variant.isEmpty() && !isValidSegment(variant))
        return false;
    if (!role.isEmpty() && !isValidSegment(role))
        return false;
    return true;
}

QString StyleSelector::toString() const {
    QString result = family;
    if (!variant.isEmpty())
        result += QLatin1Char(':') + variant;
    if (!role.isEmpty())
        result += QLatin1Char('.') + role;
    return result;
}

int StyleSelector::specificity() const {
    const bool hasVariant = !variant.isEmpty();
    const bool hasRole = !role.isEmpty();
    if (hasVariant && hasRole)
        return 3;
    if (hasRole)
        return 2;
    if (hasVariant)
        return 1;
    return 0;
}

bool StyleSelector::matches(const StyleSelector& target) const {
    if (!isValid() || !target.isValid())
        return false;
    if (family != target.family)
        return false;
    if (!variant.isEmpty() && variant != target.variant)
        return false;
    if (!role.isEmpty() && role != target.role)
        return false;
    return true;
}

bool StyleSelector::operator==(const StyleSelector& other) const {
    return family == other.family && variant == other.variant && role == other.role;
}

bool StyleSelector::operator!=(const StyleSelector& other) const {
    return !(*this == other);
}

bool StyleSelector::operator<(const StyleSelector& other) const {
    return std::tie(family, variant, role) < std::tie(other.family, other.variant, other.role);
}

bool SurfaceStylePatch::isEmpty() const {
    return background.normal.isInherit() && background.hover.isInherit()
        && background.pressed.isInherit() && background.checked.isInherit()
        && background.disabled.isInherit()
        && border.normal.isInherit() && border.hover.isInherit()
        && border.pressed.isInherit() && border.checked.isInherit()
        && border.disabled.isInherit()
        && content.normal.isInherit() && content.hover.isInherit()
        && content.pressed.isInherit() && content.checked.isInherit()
        && content.disabled.isInherit()
        && cornerRadius.isInherit() && borderWidth.isInherit() && animationDuration.isInherit();
}

void SurfaceStylePatch::mergeFrom(const SurfaceStylePatch& other) {
    if (this == &other)
        return;

    for (const StateSlot slot : kAllStateSlots) {
        if (!other.background.at(slot).isInherit())
            background.at(slot) = other.background.at(slot);
        if (!other.border.at(slot).isInherit())
            border.at(slot) = other.border.at(slot);
        if (!other.content.at(slot).isInherit())
            content.at(slot) = other.content.at(slot);
    }

    if (!other.cornerRadius.isInherit())
        cornerRadius = other.cornerRadius;
    if (!other.borderWidth.isInherit())
        borderWidth = other.borderWidth;
    if (!other.animationDuration.isInherit())
        animationDuration = other.animationDuration;
}

bool SurfaceStylePatch::operator==(const SurfaceStylePatch& other) const {
    return background == other.background && border == other.border && content == other.content
        && cornerRadius == other.cornerRadius && borderWidth == other.borderWidth
        && animationDuration == other.animationDuration;
}

bool SurfaceStylePatch::operator!=(const SurfaceStylePatch& other) const {
    return !(*this == other);
}

SurfaceStylePatch& StyleRulePatch::surface() {
    return m_surface;
}

const SurfaceStylePatch& StyleRulePatch::surface() const {
    return m_surface;
}

GlassPatch& StyleRulePatch::glass() {
    return m_glass;
}

const GlassPatch& StyleRulePatch::glass() const {
    return m_glass;
}

ShadowPatch& StyleRulePatch::shadow() {
    return m_shadow;
}

const ShadowPatch& StyleRulePatch::shadow() const {
    return m_shadow;
}

PatchValue<RendererSpec>& StyleRulePatch::renderer() {
    return m_renderer;
}

const PatchValue<RendererSpec>& StyleRulePatch::renderer() const {
    return m_renderer;
}

const QVector<EffectSpec>& StyleRulePatch::effects() const {
    return m_effects;
}

const QMap<QString, StylePatchValue<QVariant>>& StyleRulePatch::extras() const {
    return m_extras;
}

StyleRulePatch& StyleRulePatch::setRenderer(const RendererSpec& spec) {
    m_renderer = PatchValue<RendererSpec>::set(spec);
    return *this;
}

StyleRulePatch& StyleRulePatch::clearRenderer() {
    m_renderer = PatchValue<RendererSpec>::clear();
    return *this;
}

StyleRulePatch& StyleRulePatch::addEffect(EffectSpec spec) {
    spec.operation = EffectOperation::Add;
    if (!spec.enabled.has_value())
        spec.enabled = true;
    m_effects.append(std::move(spec));
    return *this;
}

StyleRulePatch& StyleRulePatch::patchEffect(const QString& effectId, const QVariantMap& properties) {
    EffectSpec spec = EffectSpec::patch(effectId);
    spec.properties = properties;
    m_effects.append(std::move(spec));
    return *this;
}

StyleRulePatch& StyleRulePatch::patchEffect(EffectSpec spec) {
    spec.operation = EffectOperation::Patch;
    m_effects.append(std::move(spec));
    return *this;
}

StyleRulePatch& StyleRulePatch::disableEffect(const QString& effectId) {
    m_effects.append(EffectSpec::disable(effectId));
    return *this;
}

StyleRulePatch& StyleRulePatch::removeEffect(const QString& effectId) {
    m_effects.append(EffectSpec::remove(effectId));
    return *this;
}

StyleRulePatch& StyleRulePatch::setExtra(const QString& key, const StylePatchValue<QVariant>& value) {
    m_extras.insert(key, value);
    return *this;
}

StyleRulePatch& StyleRulePatch::setExtraValue(const QString& key, const QVariant& value) {
    m_extras.insert(key, StylePatchValue<QVariant>::set(StyleValue<QVariant>::fixed(value)));
    return *this;
}

StyleRulePatch& StyleRulePatch::setExtraToken(const QString& key, const TokenRef& ref) {
    m_extras.insert(key, StylePatchValue<QVariant>::set(StyleValue<QVariant>(ref)));
    return *this;
}

StyleRulePatch& StyleRulePatch::clearExtra(const QString& key) {
    m_extras.insert(key, StylePatchValue<QVariant>::clear());
    return *this;
}

bool StyleRulePatch::isEmpty() const {
    return m_surface.isEmpty() && m_glass.isEmpty() && m_shadow.isEmpty()
        && m_renderer.isInherit() && m_effects.isEmpty() && m_extras.isEmpty();
}

void StyleRulePatch::mergeFrom(const StyleRulePatch& other) {
    if (this == &other)
        return;

    m_surface.mergeFrom(other.m_surface);
    m_glass.mergeFrom(other.m_glass);
    m_shadow.mergeFrom(other.m_shadow);

    if (!other.m_renderer.isInherit())
        m_renderer = other.m_renderer;

    for (const EffectSpec& spec : other.m_effects)
        m_effects.append(spec);

    for (auto it = other.m_extras.cbegin(); it != other.m_extras.cend(); ++it) {
        if (!it.value().isInherit())
            m_extras.insert(it.key(), it.value());
    }
}

StyleRulePatch StyleRulePatch::detachedCopy() const {
    StyleRulePatch copy;
    copy.m_surface = m_surface;
    copy.m_glass = m_glass;
    copy.m_shadow = m_shadow;

    if (m_renderer.isSet()) {
        RendererSpec detachedRenderer = m_renderer.value();
        detachedRenderer.properties = StyleSnapshotUtils::detachedMap(detachedRenderer.properties);
        copy.m_renderer = PatchValue<RendererSpec>::set(std::move(detachedRenderer));
    } else {
        copy.m_renderer = m_renderer;
    }

    copy.m_effects.reserve(m_effects.size());
    for (const EffectSpec& spec : m_effects) {
        EffectSpec independentSpec = spec;
        independentSpec.properties = StyleSnapshotUtils::detachedMap(spec.properties);
        copy.m_effects.append(std::move(independentSpec));
    }

    for (auto it = m_extras.cbegin(); it != m_extras.cend(); ++it) {
        if (it.value().isSet() && it.value().value().isFixed()) {
            const QVariant detached = StyleSnapshotUtils::detachedValue(it.value().value().value());
            copy.m_extras.insert(it.key(), StylePatchValue<QVariant>::set(StyleValue<QVariant>::fixed(detached)));
        } else {
            copy.m_extras.insert(it.key(), it.value());
        }
    }

    return copy;
}

bool StyleRulePatch::operator==(const StyleRulePatch& other) const {
    if (!(m_surface == other.m_surface && m_glass == other.m_glass && m_shadow == other.m_shadow
          && m_renderer == other.m_renderer && m_effects == other.m_effects
          && m_extras.size() == other.m_extras.size())) {
        return false;
    }
    for (auto it = m_extras.cbegin(); it != m_extras.cend(); ++it) {
        const auto otherIt = other.m_extras.constFind(it.key());
        if (otherIt == other.m_extras.cend())
            return false;
        const StylePatchValue<QVariant>& lhs = it.value();
        const StylePatchValue<QVariant>& rhs = otherIt.value();
        if (lhs.mode() != rhs.mode())
            return false;
        if (lhs.isSet()) {
            if (lhs.value().isToken() != rhs.value().isToken())
                return false;
            if (lhs.value().isToken()) {
                if (lhs.value().tokenRef() != rhs.value().tokenRef())
                    return false;
            } else if (!ResolvedStyle::variantsEqual(lhs.value().value(), rhs.value().value())) {
                return false;
            }
        }
    }
    return true;
}

bool StyleRulePatch::operator!=(const StyleRulePatch& other) const {
    return !(*this == other);
}

} // namespace animatedwidgets
