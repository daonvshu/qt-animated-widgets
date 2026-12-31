#include "animatedwidgets/style/internal/legacythemeprojection.h"

#include "animatedwidgets/style/effectstyledata.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/internal/stylesnapshotutils.h"
#include "animatedwidgets/style/rendererref.h"
#include "animatedwidgets/style/shadowstyle.h"
#include "animatedwidgets/style/stylerule.h"
#include "animatedwidgets/style/themepatch.h"
#include "animatedwidgets/style/themetokens.h"

#include <QMutex>
#include <QMutexLocker>
#include <QPointF>
#include <QWeakPointer>

#include <utility>
#include <vector>

namespace animatedwidgets {

namespace {

class ProjectionDetail final {
public:
    static bool resolveColor(const StyleValue<QColor>& val, const ThemeTokens& tokens, QColor* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found || raw.userType() != QMetaType::QColor)
            return false;
        *out = raw.value<QColor>();
        return true;
    }

    static bool resolveFill(const StyleValue<SurfaceFill>& val, const ThemeTokens& tokens, SurfaceFill* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found)
            return false;
        if (raw.userType() == qMetaTypeId<SurfaceFill>()) {
            *out = raw.value<SurfaceFill>();
            return true;
        }
        if (raw.userType() == QMetaType::QColor) {
            const QColor c = raw.value<QColor>();
            *out = c.isValid() ? SurfaceFill::solid(c) : SurfaceFill::none();
            return true;
        }
        return false;
    }

    static bool resolveInt(const StyleValue<int>& val, const ThemeTokens& tokens, int* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found)
            return false;
        bool ok = false;
        const int parsed = raw.toInt(&ok);
        if (!ok)
            return false;
        *out = parsed;
        return true;
    }

    static bool resolveReal(const StyleValue<qreal>& val, const ThemeTokens& tokens, qreal* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found)
            return false;
        bool ok = false;
        const qreal parsed = raw.toDouble(&ok);
        if (!ok)
            return false;
        *out = parsed;
        return true;
    }

    static bool resolveBool(const StyleValue<bool>& val, const ThemeTokens& tokens, bool* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found || raw.userType() != QMetaType::Bool)
            return false;
        *out = raw.toBool();
        return true;
    }

    static bool resolvePoint(const StyleValue<QPoint>& val, const ThemeTokens& tokens, QPoint* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found)
            return false;
        if (raw.userType() == QMetaType::QPoint) {
            *out = raw.toPoint();
            return true;
        }
        if (raw.userType() == QMetaType::QPointF) {
            *out = raw.toPointF().toPoint();
            return true;
        }
        return false;
    }

    static bool resolveVariant(const StyleValue<QVariant>& val, const ThemeTokens& tokens, QVariant* out) {
        if (val.isFixed()) {
            *out = val.value();
            return true;
        }
        bool found = false;
        const QVariant raw = tokens.lookup(val.tokenRef(), &found);
        if (!found)
            return false;
        *out = raw;
        return true;
    }

    static QVariant resolveEffectProperty(const QVariant& raw, const ThemeTokens& tokens) {
        if (raw.userType() == qMetaTypeId<TokenRef>()) {
            bool found = false;
            const QVariant resolved = tokens.lookup(raw.value<TokenRef>(), &found);
            return found ? resolved : raw;
        }
        return raw;
    }

    static void projectSurface(const SurfaceStylePatch& surface, const ThemeTokens& tokens,
                               bool mapInputStates, WidgetStyleData& out) {
        const StateSet pressedState = mapInputStates ? StateSet(StyleState::Focus) : StateSet(StyleState::Pressed);
        const StateSet checkedState = mapInputStates ? StateSet(StyleState::Error) : StateSet(StyleState::Checked);

        auto writeFill = [&](const StylePatchValue<SurfaceFill>& field, StateSet state) {
            if (!field.isSet())
                return;
            SurfaceFill resolved;
            if (!resolveFill(field.value(), tokens, &resolved))
                return;
            if (state.isEmpty())
                out.setProperty(StylePropertyNames::backgroundColor(), QVariant::fromValue(resolved));
            else
                out.setStateProperty(state, StylePropertyNames::backgroundColor(), QVariant::fromValue(resolved));
        };

        writeFill(surface.background.normal, {});
        writeFill(surface.background.hover, StateSet(StyleState::Hover));
        writeFill(surface.background.pressed, pressedState);
        writeFill(surface.background.checked, checkedState);
        writeFill(surface.background.disabled, StateSet(StyleState::Disabled));

        auto writeColor = [&](const StylePatchValue<QColor>& field, const QString& propName, StateSet state) {
            if (!field.isSet())
                return;
            QColor resolved;
            if (!resolveColor(field.value(), tokens, &resolved))
                return;
            if (state.isEmpty())
                out.setProperty(propName, resolved);
            else
                out.setStateProperty(state, propName, resolved);
        };

        writeColor(surface.border.normal, StylePropertyNames::borderColor(), {});
        writeColor(surface.border.hover, StylePropertyNames::borderColor(), StateSet(StyleState::Hover));
        writeColor(surface.border.pressed, StylePropertyNames::borderColor(), pressedState);
        writeColor(surface.border.checked, StylePropertyNames::borderColor(), checkedState);
        writeColor(surface.border.disabled, StylePropertyNames::borderColor(), StateSet(StyleState::Disabled));

        writeColor(surface.content.normal, StylePropertyNames::textColor(), {});
        writeColor(surface.content.hover, StylePropertyNames::textColor(), StateSet(StyleState::Hover));
        writeColor(surface.content.pressed, StylePropertyNames::textColor(), pressedState);
        writeColor(surface.content.checked, StylePropertyNames::textColor(), checkedState);
        writeColor(surface.content.disabled, StylePropertyNames::textColor(), StateSet(StyleState::Disabled));

        if (surface.cornerRadius.isSet()) {
            int radius = 0;
            if (resolveInt(surface.cornerRadius.value(), tokens, &radius))
                out.setProperty(StylePropertyNames::cornerRadius(), radius);
        }
        if (surface.borderWidth.isSet()) {
            qreal width = 0.0;
            if (resolveReal(surface.borderWidth.value(), tokens, &width))
                out.setProperty(StylePropertyNames::borderWidth(), width);
        }
        if (surface.animationDuration.isSet()) {
            int duration = 0;
            if (resolveInt(surface.animationDuration.value(), tokens, &duration))
                out.setProperty(StylePropertyNames::animationDuration(), duration);
        }
    }

    static void projectGlass(const GlassPatch& glass, const ThemeTokens& tokens, WidgetStyleData& out) {
        if (glass.isEmpty())
            return;

        bool explicitlyDisabled = false;
        if (glass.enabled.isSet()) {
            bool enabled = true;
            if (resolveBool(glass.enabled.value(), tokens, &enabled) && !enabled)
                explicitlyDisabled = true;
        }

        EffectStyleData fx = EffectStyleData::enabled(GlassStyle::staticEffectId());
        qreal rVal = 0.0;
        QColor cVal;
        bool bVal = false;
        if (glass.blurRadius.isSet() && resolveReal(glass.blurRadius.value(), tokens, &rVal))
            fx.setProperty(QStringLiteral("blurRadius"), rVal);
        if (glass.downsampleRatio.isSet() && resolveReal(glass.downsampleRatio.value(), tokens, &rVal))
            fx.setProperty(QStringLiteral("downsampleRatio"), rVal);
        if (glass.tint.isSet() && resolveColor(glass.tint.value(), tokens, &cVal))
            fx.setProperty(QStringLiteral("tint"), cVal);
        if (glass.saturation.isSet() && resolveReal(glass.saturation.value(), tokens, &rVal))
            fx.setProperty(QStringLiteral("saturation"), rVal);
        if (glass.brightness.isSet() && resolveReal(glass.brightness.value(), tokens, &rVal))
            fx.setProperty(QStringLiteral("brightness"), rVal);
        if (glass.hueDegrees.isSet() && resolveReal(glass.hueDegrees.value(), tokens, &rVal))
            fx.setProperty(QStringLiteral("hueDegrees"), rVal);
        if (glass.edgeHighlight.isSet() && resolveBool(glass.edgeHighlight.value(), tokens, &bVal))
            fx.setProperty(QStringLiteral("edgeHighlight"), bVal);
        if (glass.edgeHighlightColor.isSet() && resolveColor(glass.edgeHighlightColor.value(), tokens, &cVal))
            fx.setProperty(QStringLiteral("edgeHighlightColor"), cVal);
        if (glass.realtime.isSet() && resolveBool(glass.realtime.value(), tokens, &bVal))
            fx.setProperty(QStringLiteral("realtime"), bVal);
        if (glass.blurAlgorithm.isSet() && glass.blurAlgorithm.value().isFixed())
            fx.setProperty(QStringLiteral("blurAlgorithm"), QVariant::fromValue(glass.blurAlgorithm.value().value()));
        if (glass.blurOutput.isSet() && glass.blurOutput.value().isFixed())
            fx.setProperty(QStringLiteral("blurOutput"), QVariant::fromValue(glass.blurOutput.value().value()));

        if (explicitlyDisabled) {
            if (fx.properties.isEmpty()) {
                out.disableEffect(GlassStyle::staticEffectId());
                return;
            }
            // Preserve preconfigured disabled glass parameters for lazy enablement.
            fx.setProperty(QStringLiteral("enabled"), false);
        }

        out.setEffect(fx);
    }

    static void projectShadow(const ShadowPatch& shadow, const ThemeTokens& tokens, WidgetStyleData& out) {
        if (shadow.isEmpty())
            return;

        if (shadow.visible.isSet()) {
            bool visible = true;
            if (resolveBool(shadow.visible.value(), tokens, &visible) && !visible) {
                out.disableEffect(ShadowStyle::staticEffectId());
                return;
            }
        }

        EffectStyleData fx = EffectStyleData::enabled(ShadowStyle::staticEffectId());
        QColor cVal;
        int iVal = 0;
        QPoint pVal;
        if (shadow.color.isSet() && resolveColor(shadow.color.value(), tokens, &cVal))
            fx.setProperty(QStringLiteral("color"), cVal);
        if (shadow.radius.isSet() && resolveInt(shadow.radius.value(), tokens, &iVal))
            fx.setProperty(QStringLiteral("blurRadius"), qreal(iVal));
        if (shadow.offset.isSet() && resolvePoint(shadow.offset.value(), tokens, &pVal))
            fx.setProperty(QStringLiteral("offset"), QPointF(pVal));

        out.setEffect(fx);
    }

    static void projectEffects(const QVector<EffectSpec>& specs, const ThemeTokens& tokens, WidgetStyleData& out) {
        QStringList removedIds;
        for (const EffectSpec& spec : specs) {
            const QString id = spec.effectId.trimmed();
            if (id.isEmpty())
                continue;

            switch (spec.operation) {
            case EffectOperation::Add: {
                removedIds.removeAll(id);
                EffectStyleData fx = EffectStyleData::enabled(id);
                if (spec.zOrder.has_value())
                    fx.zOrder = *spec.zOrder;
                for (auto it = spec.properties.constBegin(); it != spec.properties.constEnd(); ++it)
                    fx.setProperty(it.key(), resolveEffectProperty(it.value(), tokens));
                if (spec.enabled.has_value() && !*spec.enabled)
                    fx.policy = EffectPolicy::Disable;
                out.setEffect(fx);
                break;
            }
            case EffectOperation::Patch: {
                if (removedIds.contains(id))
                    break;
                const EffectStyleData* existing = out.findEffect(id);
                EffectStyleData fx = existing ? existing->detachedCopy() : EffectStyleData::enabled(id);
                if (spec.zOrder.has_value())
                    fx.zOrder = *spec.zOrder;
                for (auto it = spec.properties.constBegin(); it != spec.properties.constEnd(); ++it)
                    fx.setProperty(it.key(), resolveEffectProperty(it.value(), tokens));
                if (spec.enabled.has_value())
                    fx.policy = *spec.enabled ? EffectPolicy::Enable : EffectPolicy::Disable;
                out.setEffect(fx);
                break;
            }
            case EffectOperation::Disable:
                if (removedIds.contains(id))
                    break;
                out.disableEffect(id);
                break;
            case EffectOperation::Remove:
                out.removeEffect(id);
                if (!removedIds.contains(id))
                    removedIds.append(id);
                break;
            }
        }

        // Preserve V1 cascade removal across family -> variant rules by blocking any un-readded effect IDs (D-052).
        for (const QString& removedId : removedIds)
            out.disableEffect(removedId);
    }

    static void projectRenderer(const PatchValue<RendererSpec>& renderer, WidgetStyleData& out) {
        if (renderer.isClear()) {
            // Preserve V1 explicit clearRenderer() as an explicit default-renderer override (D-053).
            out.setRenderer(RendererRef::none());
            return;
        }
        if (!renderer.isSet())
            return;
        const RendererSpec& spec = renderer.value();
        if (spec.isDefault()) {
            out.setRenderer(RendererRef::none());
        } else if (spec.runtimeIdentity != 0) {
            out.setRenderer(RendererRef::runtimeHandle(spec.runtimeIdentity));
        } else {
            out.setRenderer(RendererRef::byId(spec.rendererId, spec.properties));
        }
    }

    static void projectExtras(const QMap<QString, StylePatchValue<QVariant>>& extras,
                              const ThemeTokens& tokens, WidgetStyleData& out) {
        // Legacy snapshots still feed the pre-codec migration tests and preview tools.
        static const QMap<QString, QPair<QString, StateSet>> properties = {
            {QStringLiteral("thumbNormal"), {StylePropertyNames::thumbColor(), {}}},
            {QStringLiteral("thumbChecked"), {StylePropertyNames::thumbColor(), StyleState::Checked}},
            {QStringLiteral("thumbDisabled"), {StylePropertyNames::thumbColor(), StyleState::Disabled}},
            {QStringLiteral("trackNormal"), {StylePropertyNames::trackColor(), {}}},
            {QStringLiteral("trackHover"), {StylePropertyNames::trackColor(), StyleState::Hover}},
            {QStringLiteral("trackPressed"), {StylePropertyNames::trackColor(), StyleState::Pressed}},
            {QStringLiteral("trackDisabled"), {StylePropertyNames::trackColor(), StyleState::Disabled}},
            {QStringLiteral("handleNormal"), {StylePropertyNames::handleColor(), {}}},
            {QStringLiteral("handleHover"), {StylePropertyNames::handleColor(), StyleState::Hover}},
            {QStringLiteral("handlePressed"), {StylePropertyNames::handleColor(), StyleState::Pressed}},
            {QStringLiteral("handleDisabled"), {StylePropertyNames::handleColor(), StyleState::Disabled}},
            {QStringLiteral("handleFocusRing"), {StylePropertyNames::focusRingColor(), {}}},
            {QStringLiteral("tooltipBackground"), {StylePropertyNames::tooltipBackgroundColor(), {}}},
            {QStringLiteral("tooltipText"), {StylePropertyNames::tooltipTextColor(), {}}},
            {QStringLiteral("fillNormal"), {StylePropertyNames::progressColor(), {}}},
            {QStringLiteral("fillSuccess"), {StylePropertyNames::successProgressColor(), {}}},
            {QStringLiteral("fillWarning"), {StylePropertyNames::warningProgressColor(), {}}},
            {QStringLiteral("fillError"), {StylePropertyNames::errorProgressColor(), {}}},
            {QStringLiteral("fillDisabled"), {StylePropertyNames::progressColor(), StyleState::Disabled}},
            {QStringLiteral("fillBuffer"), {StylePropertyNames::bufferColor(), {}}},
            {QStringLiteral("textInside"), {StylePropertyNames::insideTextColor(), {}}}
        };
        for (auto it = extras.constBegin(); it != extras.constEnd(); ++it) {
            if (!it.value().isSet())
                continue;
            QVariant resolved;
            if (!resolveVariant(it.value().value(), tokens, &resolved))
                continue;
            const auto mapped = properties.constFind(it.key());
            if (mapped == properties.constEnd())
                out.setProperty(it.key(), resolved);
            else if (mapped->second.isEmpty())
                out.setProperty(mapped->first, resolved);
            else
                out.setStateProperty(mapped->second, mapped->first, resolved);
        }
    }

    static ThemeSnapshotPtr buildProjection(const ThemeSnapshot& source) {
        const ThemeTokens* tokens = LegacyThemeBridge::tokens(source);
        const ThemePatch* rules = LegacyThemeBridge::rules(source);
        if (!tokens || !rules)
            return {};

        Theme projected = Theme::create(source.name());
        projected.setColorScheme(source.colorScheme());
        if (source.hasNativeStyleSheet())
            projected.setNativeStyleSheet(source.nativeStyleSheet());

        // Project V1 tokens into V2 global properties.
        projected.setBackgroundColor(tokens->surface);
        projected.setSurfaceColor(tokens->surfaceRaised);
        projected.setAccentColor(tokens->accent);
        projected.setTextColor(tokens->textPrimary);
        projected.setBorderColor(tokens->border);
        projected.setSuccessColor(tokens->success);
        projected.setWarningColor(tokens->warning);
        projected.setErrorColor(tokens->error);
        projected.setCornerRadius(tokens->cornerRadius);
        projected.setBorderWidth(tokens->borderWidth);
        projected.setAnimationDuration(tokens->animationDuration);
        projected.setEasingCurve(tokens->easingCurve);

        // Project V1 rules into V2 WidgetStyleData entries.
        const auto& ruleMap = rules->rules();
        for (auto it = ruleMap.constBegin(); it != ruleMap.constEnd(); ++it) {
            const StyleSelector& selector = it.key();
            const StyleRulePatch& rule = it.value();
            const QString widgetType = LegacyThemeProjection::mapLegacySelectorType(selector.family, selector.variant);
            if (widgetType.isEmpty())
                continue;

            WidgetStyleData data(StyleTargetKey::make(widgetType, selector.role));
            const bool mapInputStates =
                (selector.family == QLatin1String("input") || selector.family == QLatin1String("combobox"));
            projectSurface(rule.surface(), *tokens, mapInputStates, data);
            projectGlass(rule.glass(), *tokens, data);
            projectShadow(rule.shadow(), *tokens, data);
            projectEffects(rule.effects(), *tokens, data);
            projectRenderer(rule.renderer(), data);
            projectExtras(rule.extras(), *tokens, data);

            if (!data.isEmpty())
                projected.addWidgetStyle(data);
        }

        // Overlay any explicit V2 fields present on a mixed snapshot on top of projected legacy fields.
        for (auto it = source.globalProperties().constBegin(); it != source.globalProperties().constEnd(); ++it)
            projected.setGlobalProperty(it.key(), it.value());

        for (auto it = source.globalStateProperties().constBegin();
             it != source.globalStateProperties().constEnd(); ++it) {
            for (auto pit = it.value().properties.constBegin(); pit != it.value().properties.constEnd(); ++pit)
                projected.setGlobalStateProperty(it.key(), pit.key(), pit.value());
        }

        for (auto it = source.widgetStyles().constBegin(); it != source.widgetStyles().constEnd(); ++it)
            projected.addWidgetStyle(it.value());

        for (const EffectStyleData& fx : source.themeEffects())
            projected.addEffect(fx);

        return projected.snapshot();
    }
};

struct ProjectionCacheEntry {
    QWeakPointer<const ThemeSnapshot> sourceWeak;
    const ThemeSnapshot* sourcePtr = nullptr;
    ThemeSnapshotPtr projected;
};

QMutex& cacheMutex() {
    static QMutex mutex;
    return mutex;
}

std::vector<ProjectionCacheEntry>& projectionCache() {
    static std::vector<ProjectionCacheEntry> entries;
    return entries;
}

} // namespace

QString LegacyThemeProjection::mapLegacySelectorType(const QString& family, const QString& variant) {
    if (family == QLatin1String("button")) {
        if (variant.isEmpty())
            return QStringLiteral("Button");
        if (variant == QLatin1String("bordered"))
            return QStringLiteral("BorderedButton");
        if (variant == QLatin1String("bordered-icon"))
            return QStringLiteral("BorderedIconButton");
        if (variant == QLatin1String("filled"))
            return QStringLiteral("FilledButton");
        if (variant == QLatin1String("filled-icon"))
            return QStringLiteral("FilledIconButton");
        if (variant == QLatin1String("outline"))
            return QStringLiteral("OutlineButton");
        if (variant == QLatin1String("outline-icon"))
            return QStringLiteral("OutlineIconButton");
        if (variant == QLatin1String("hover"))
            return QStringLiteral("HoverButton");
        if (variant == QLatin1String("hover-icon"))
            return QStringLiteral("HoverIconButton");
        return QStringLiteral("button:") + variant;
    }
    if (family == QLatin1String("input")) {
        if (variant.isEmpty())
            return QStringLiteral("Input");
        if (variant == QLatin1String("line"))
            return QStringLiteral("LineEdit");
        if (variant == QLatin1String("multiline"))
            return QStringLiteral("MultilineInput");
        return QStringLiteral("input:") + variant;
    }
    if (family == QLatin1String("combobox"))
        return variant.isEmpty() ? QStringLiteral("ComboBox") : (QStringLiteral("combobox:") + variant);
    if (family == QLatin1String("shadow"))
        return QStringLiteral("ShadowWidget");
    if (family == QLatin1String("card"))
        return QStringLiteral("CardBox");
    if (family == QLatin1String("popup"))
        return QStringLiteral("Popup");
    if (family == QLatin1String("tag"))
        return QStringLiteral("TagWidget");
    if (family == QLatin1String("switch"))
        return QStringLiteral("Switch");
    if (family == QLatin1String("progressbar"))
        return QStringLiteral("ProgressBar2");
    if (family == QLatin1String("slider")) {
        if (variant.isEmpty())
            return QStringLiteral("Slider");
        if (variant == QLatin1String("single"))
            return QStringLiteral("Slider2");
        if (variant == QLatin1String("range"))
            return QStringLiteral("RangeSlider");
        return QStringLiteral("slider:") + variant;
    }
    if (family == QLatin1String("scrollbar"))
        return QStringLiteral("ScrollBar");
    return variant.isEmpty() ? family : (family + QLatin1Char(':') + variant);
}

ThemeSnapshotPtr LegacyThemeProjection::projectToV2Snapshot(const ThemeSnapshotPtr& snapshot) {
    if (!snapshot || !snapshot->isValid() || !LegacyThemeBridge::hasPayload(*snapshot))
        return snapshot;

    QMutexLocker locker(&cacheMutex());
    auto& cache = projectionCache();
    for (auto it = cache.begin(); it != cache.end();) {
        if (it->sourceWeak.isNull()) {
            it = cache.erase(it);
            continue;
        }
        if (it->sourcePtr == snapshot.data())
            return it->projected;
        ++it;
    }

    ThemeSnapshotPtr projected = ProjectionDetail::buildProjection(*snapshot);
    if (!projected)
        return snapshot;

    if (cache.size() >= 64)
        cache.erase(cache.begin());
    cache.push_back(ProjectionCacheEntry{snapshot.toWeakRef(), snapshot.data(), projected});
    return projected;
}

} // namespace animatedwidgets
