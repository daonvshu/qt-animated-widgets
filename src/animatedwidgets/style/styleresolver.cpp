#include "animatedwidgets/style/styleresolver.h"

#include <cmath>
#include <limits>

namespace animatedwidgets {

namespace {

enum class FieldConstraint {
    None,
    NonNegativeInt,
    FiniteNonNegativeReal,
    GlassBlurRadius,
    GlassDownsampleRatio,
    GlassSaturation,
    GlassBrightness,
    GlassHueDegrees
};

struct ResolveContext {
    QString themeId;
    const ThemeTokens* tokens = nullptr;
    const EffectSchemaTable* effectSchemas = nullptr;
    bool rejectDropShadowEffect = false;
    QVector<StyleValidationError>* errors = nullptr;

    void recordError(const QString& selector, const QString& field, const QString& effectId,
                     const QString& tokenKey, const QString& message) const {
        if (!errors)
            return;
        StyleValidationError err;
        err.themeId = themeId;
        err.selector = selector;
        err.field = field;
        err.effectId = effectId;
        err.tokenKey = tokenKey;
        err.message = message;
        errors->append(std::move(err));
    }
};

class TokenConverter {
public:
    static bool isSignedIntegerType(int userType) {
        return userType == QMetaType::Int || userType == QMetaType::Short || userType == QMetaType::LongLong;
    }

    static bool isUnsignedIntegerType(int userType) {
        return userType == QMetaType::UInt || userType == QMetaType::UShort || userType == QMetaType::ULongLong;
    }

    static bool isNumberType(int userType) {
        return isSignedIntegerType(userType) || isUnsignedIntegerType(userType)
            || userType == QMetaType::Double || userType == QMetaType::Float;
    }

    static bool tryExtractInt(const QVariant& raw, int* out, bool* outOfRange = nullptr) {
        if (outOfRange)
            *outOfRange = false;

        const int type = raw.userType();
        if (isSignedIntegerType(type)) {
            bool ok = false;
            const qint64 wide = raw.toLongLong(&ok);
            if (!ok)
                return false;
            if (wide < std::numeric_limits<int>::min() || wide > std::numeric_limits<int>::max()) {
                if (outOfRange)
                    *outOfRange = true;
                return false;
            }
            if (out)
                *out = static_cast<int>(wide);
            return true;
        }

        if (isUnsignedIntegerType(type)) {
            bool ok = false;
            const quint64 wide = raw.toULongLong(&ok);
            if (!ok)
                return false;
            if (wide > static_cast<quint64>(std::numeric_limits<int>::max())) {
                if (outOfRange)
                    *outOfRange = true;
                return false;
            }
            if (out)
                *out = static_cast<int>(wide);
            return true;
        }

        return false;
    }

    static bool lookup(const TokenRef& ref, const ResolveContext& ctx, const QString& selector,
                       const QString& field, const QString& effectId, QVariant* outValue) {
        const QString keyName = ThemeTokens::tokenName(ref);
        if (!ref.isValid()) {
            ctx.recordError(selector, field, effectId, keyName, QStringLiteral("Invalid empty token reference"));
            return false;
        }
        if (!ctx.tokens) {
            ctx.recordError(selector, field, effectId, keyName,
                            QStringLiteral("Cannot resolve token reference without an active theme"));
            return false;
        }

        bool found = false;
        const QVariant value = ctx.tokens->lookup(ref, &found);
        if (!found) {
            ctx.recordError(selector, field, effectId, keyName,
                            QStringLiteral("Token '%1' is not defined in theme '%2'").arg(keyName, ctx.themeId));
            return false;
        }

        if (outValue)
            *outValue = value;
        return true;
    }

    static bool convert(const QVariant& raw, SurfaceFill* out, QString* error) {
        if (raw.userType() == qMetaTypeId<SurfaceFill>()) {
            *out = raw.value<SurfaceFill>();
            return true;
        }
        if (raw.userType() == QMetaType::QColor) {
            const QColor color = raw.value<QColor>();
            if (!color.isValid()) {
                if (error)
                    *error = QStringLiteral("Color token holds an invalid QColor");
                return false;
            }
            *out = SurfaceFill::solid(color);
            return true;
        }
        if (error)
            *error = QStringLiteral("Expected SurfaceFill or QColor token");
        return false;
    }

    static bool convert(const QVariant& raw, QColor* out, QString* error) {
        if (raw.userType() != QMetaType::QColor) {
            if (error)
                *error = QStringLiteral("Expected QColor token");
            return false;
        }
        const QColor color = raw.value<QColor>();
        if (!color.isValid()) {
            if (error)
                *error = QStringLiteral("Color token holds an invalid QColor");
            return false;
        }
        *out = color;
        return true;
    }

    static bool convert(const QVariant& raw, bool* out, QString* error) {
        if (raw.userType() != QMetaType::Bool) {
            if (error)
                *error = QStringLiteral("Expected bool token");
            return false;
        }
        *out = raw.toBool();
        return true;
    }

    static bool convert(const QVariant& raw, int* out, QString* error) {
        bool outOfRange = false;
        if (!tryExtractInt(raw, out, &outOfRange)) {
            if (error) {
                *error = outOfRange
                    ? QStringLiteral("Integer token value is out of int range")
                    : QStringLiteral("Expected int token");
            }
            return false;
        }
        return true;
    }

    static bool convert(const QVariant& raw, qreal* out, QString* error) {
        if (!isNumberType(raw.userType())) {
            if (error)
                *error = QStringLiteral("Expected numeric token");
            return false;
        }
        const qreal val = raw.toDouble();
        if (!std::isfinite(val)) {
            if (error)
                *error = QStringLiteral("Numeric token must be finite");
            return false;
        }
        *out = val;
        return true;
    }

    static bool convert(const QVariant& raw, QPoint* out, QString* error) {
        if (raw.userType() != QMetaType::QPoint) {
            if (error)
                *error = QStringLiteral("Expected QPoint token");
            return false;
        }
        *out = raw.toPoint();
        return true;
    }

    static bool convert(const QVariant& raw, GlassStyle::BlurAlgorithm* out, QString* error) {
        GlassStyle::BlurAlgorithm parsed = GlassStyle::defaultBlurAlgorithm();
        if (!GlassStyle::parseBlurAlgorithm(raw, parsed)) {
            if (error)
                *error = QStringLiteral("Expected valid GlassStyle::BlurAlgorithm token");
            return false;
        }
        *out = parsed;
        return true;
    }

    static bool convert(const QVariant& raw, GlassStyle::BlurOutput* out, QString* error) {
        GlassStyle::BlurOutput parsed = GlassStyle::BlurOutput::FullResolution;
        if (!GlassStyle::parseBlurOutput(raw, parsed)) {
            if (error)
                *error = QStringLiteral("Expected valid GlassStyle::BlurOutput token");
            return false;
        }
        *out = parsed;
        return true;
    }

    static bool convert(const QVariant& raw, QVariant* out, QString* error) {
        if (!raw.isValid()) {
            if (error)
                *error = QStringLiteral("Token holds an invalid QVariant");
            return false;
        }
        *out = raw;
        return true;
    }
};

class FieldProcessor {
public:
    static bool checkConstraint(int value, FieldConstraint constraint, QString* error) {
        if (constraint == FieldConstraint::NonNegativeInt && value < 0) {
            if (error)
                *error = QStringLiteral("Value must be non-negative");
            return false;
        }
        return true;
    }

    static bool checkRealRange(qreal value, qreal minVal, qreal maxVal, QString* error) {
        if (value < minVal || value > maxVal) {
            if (error) {
                *error = QStringLiteral("Value %1 is out of range [%2, %3]")
                             .arg(value)
                             .arg(minVal)
                             .arg(maxVal);
            }
            return false;
        }
        return true;
    }

    static bool checkConstraint(qreal value, FieldConstraint constraint, QString* error) {
        if (constraint == FieldConstraint::None)
            return true;
        if (!std::isfinite(value)) {
            if (error)
                *error = QStringLiteral("Numeric value must be finite");
            return false;
        }

        switch (constraint) {
            case FieldConstraint::FiniteNonNegativeReal:
                if (value < 0.0) {
                    if (error)
                        *error = QStringLiteral("Value must be non-negative");
                    return false;
                }
                return true;
            case FieldConstraint::GlassBlurRadius:
                return checkRealRange(value, GlassConstraints::minBlurRadius, GlassConstraints::maxBlurRadius, error);
            case FieldConstraint::GlassDownsampleRatio:
                return checkRealRange(value, GlassConstraints::minDownsampleRatio,
                                      GlassConstraints::maxDownsampleRatio, error);
            case FieldConstraint::GlassSaturation:
                return checkRealRange(value, GlassConstraints::minSaturation, GlassConstraints::maxSaturation, error);
            case FieldConstraint::GlassBrightness:
                return checkRealRange(value, GlassConstraints::minBrightness, GlassConstraints::maxBrightness, error);
            case FieldConstraint::GlassHueDegrees:
                return checkRealRange(value, GlassConstraints::minHueDegrees, GlassConstraints::maxHueDegrees, error);
            case FieldConstraint::None:
            case FieldConstraint::NonNegativeInt:
                break;
        }
        return true;
    }

    static bool checkConstraint(const SurfaceFill& fill, FieldConstraint, QString* error) {
        if (!std::isfinite(fill.opacity()) || !std::isfinite(fill.grainStrength())
            || !std::isfinite(fill.grainScale()) || !std::isfinite(fill.angle())
            || !std::isfinite(fill.radius()) || !std::isfinite(fill.center().x())
            || !std::isfinite(fill.center().y())) {
            if (error)
                *error = QStringLiteral("SurfaceFill numeric parameters must be finite");
            return false;
        }
        return true;
    }

    static bool checkConstraint(GlassStyle::BlurAlgorithm value, FieldConstraint, QString* error) {
        if (!GlassStyle::isValidBlurAlgorithm(value)) {
            if (error)
                *error = QStringLiteral("Invalid GlassStyle::BlurAlgorithm enum value");
            return false;
        }
        return true;
    }

    static bool checkConstraint(GlassStyle::BlurOutput value, FieldConstraint, QString* error) {
        if (!GlassStyle::isValidBlurOutput(value)) {
            if (error)
                *error = QStringLiteral("Invalid GlassStyle::BlurOutput enum value");
            return false;
        }
        return true;
    }

    template <typename T>
    static bool checkConstraint(const T&, FieldConstraint, QString*) {
        return true;
    }

    // Unified evaluation shared by both validation-only and full resolution passes.
    template <typename T>
    static void processField(const StylePatchValue<T>& patchVal, const T* defaultValue, T* target,
                             FieldConstraint constraint, const ResolveContext& ctx,
                             const QString& selector, const QString& field, bool requireTokens) {
        if (patchVal.isInherit())
            return;

        if (patchVal.isClear()) {
            if (target && defaultValue)
                *target = *defaultValue;
            return;
        }

        const StyleValue<T>& styleVal = patchVal.value();
        T resolved{};
        QString tokenKey;

        if (styleVal.isFixed()) {
            resolved = styleVal.value();
        } else {
            const TokenRef& ref = styleVal.tokenRef();
            tokenKey = ThemeTokens::tokenName(ref);
            if (!ref.isValid()) {
                ctx.recordError(selector, field, {}, tokenKey, QStringLiteral("Invalid empty token reference"));
                return;
            }
            if (!ctx.tokens && !requireTokens)
                return;

            QVariant raw;
            if (!TokenConverter::lookup(ref, ctx, selector, field, {}, &raw))
                return;

            QString convertError;
            if (!TokenConverter::convert(raw, &resolved, &convertError)) {
                ctx.recordError(selector, field, {}, tokenKey, convertError);
                return;
            }
        }

        QString constraintError;
        if (!checkConstraint(resolved, constraint, &constraintError)) {
            ctx.recordError(selector, field, {}, tokenKey, constraintError);
            return;
        }

        if (target)
            *target = std::move(resolved);
    }

    static QString slotName(StateSlot slot) {
        switch (slot) {
            case StateSlot::Hover: return QStringLiteral("hover");
            case StateSlot::Pressed: return QStringLiteral("pressed");
            case StateSlot::Checked: return QStringLiteral("checked");
            case StateSlot::Disabled: return QStringLiteral("disabled");
            case StateSlot::Normal: break;
        }
        return QStringLiteral("normal");
    }
};

class EffectProcessor {
public:
    static bool isReservedProperty(const QString& name) {
        return name == QLatin1String("objectName")
            || name == QLatin1String("enabled")
            || name == QLatin1String("zOrder");
    }

    static bool resolveProperties(const EffectSpec& spec, const ResolveContext& ctx,
                                  const QString& selector, bool requireTokens,
                                  QVariantMap* normalizedOut) {
        if (spec.effectId.trimmed().isEmpty()) {
            ctx.recordError(selector, QStringLiteral("effects"), spec.effectId, {},
                            QStringLiteral("Effect ID must not be empty"));
            return false;
        }

        if (ctx.rejectDropShadowEffect && spec.effectId == QLatin1String("animatedwidgets.dropshadow")) {
            ctx.recordError(selector, QStringLiteral("effects"), spec.effectId, {},
                            QStringLiteral("Shadow-capable widgets must configure shadows through ShadowPatch"));
            return false;
        }

        if (!ctx.effectSchemas) {
            ctx.recordError(selector, QStringLiteral("effects"), spec.effectId, {},
                            QStringLiteral("EffectSchemaTable is required to validate or resolve effect '%1'")
                                .arg(spec.effectId));
            return false;
        }

        const EffectSchema* schema = ctx.effectSchemas->find(spec.effectId);
        if (!schema) {
            ctx.recordError(selector, QStringLiteral("effects"), spec.effectId, {},
                            QStringLiteral("Effect ID '%1' is not registered").arg(spec.effectId));
            return false;
        }

        bool ok = true;
        QVariantMap normalized;
        for (auto it = spec.properties.cbegin(); it != spec.properties.cend(); ++it) {
            const QString& propName = it.key();
            const QVariant& rawValue = it.value();
            const QString fieldPath = QStringLiteral("effects.%1.%2").arg(spec.effectId, propName);

            if (isReservedProperty(propName)) {
                ctx.recordError(selector, fieldPath, spec.effectId, {},
                                QStringLiteral("Property '%1' must not be set in effect properties map").arg(propName));
                ok = false;
                continue;
            }

            QVariant resolvedValue = rawValue;
            QString tokenKey;
            if (rawValue.userType() == qMetaTypeId<TokenRef>()) {
                const TokenRef ref = rawValue.value<TokenRef>();
                tokenKey = ThemeTokens::tokenName(ref);
                if (!ref.isValid()) {
                    ctx.recordError(selector, fieldPath, spec.effectId, tokenKey,
                                    QStringLiteral("Invalid empty token reference"));
                    ok = false;
                    continue;
                }
                if (ctx.tokens || requireTokens) {
                    if (!TokenConverter::lookup(ref, ctx, selector, fieldPath, spec.effectId, &resolvedValue)) {
                        ok = false;
                        continue;
                    }
                } else {
                    if (!schema->findProperty(propName)) {
                        ctx.recordError(selector, fieldPath, spec.effectId, tokenKey,
                                        QStringLiteral("Unknown property '%1' on effect '%2'")
                                            .arg(propName, spec.effectId));
                        ok = false;
                    }
                    continue;
                }
            }

            QVariant validatedValue;
            QString propError;
            if (!ctx.effectSchemas->validateProperty(spec.effectId, propName, resolvedValue,
                                                     &validatedValue, &propError)) {
                ctx.recordError(selector, fieldPath, spec.effectId, tokenKey, propError);
                ok = false;
                continue;
            }
            normalized.insert(propName, validatedValue);
        }

        if (normalizedOut)
            *normalizedOut = std::move(normalized);
        return ok;
    }

    static void apply(const EffectSpec& spec, const ResolveContext& ctx, const QString& selector,
                      ResolvedStyle& current) {
        QVariantMap normalizedProps;
        if (!resolveProperties(spec, ctx, selector, true, &normalizedProps))
            return;

        const EffectSchema* schema = ctx.effectSchemas->find(spec.effectId);
        const int existingIndex = current.indexOfEffect(spec.effectId);

        switch (spec.operation) {
            case EffectOperation::Add: {
                // Re-declaring an existing effect removes the old item and appends the rebuilt item at the end.
                if (existingIndex >= 0)
                    current.effects.removeAt(existingIndex);

                ResolvedEffect rebuilt;
                rebuilt.effectId = spec.effectId;
                rebuilt.enabled = spec.enabled.value_or(true);
                rebuilt.zOrder = spec.zOrder.value_or(schema->defaultZOrder);
                rebuilt.properties = schema->defaultPropertyValues();
                for (auto it = normalizedProps.cbegin(); it != normalizedProps.cend(); ++it)
                    rebuilt.properties.insert(it.key(), it.value());

                current.effects.append(std::move(rebuilt));
                break;
            }
            case EffectOperation::Patch: {
                if (existingIndex < 0)
                    return;
                ResolvedEffect& existing = current.effects[existingIndex];
                if (spec.enabled.has_value())
                    existing.enabled = *spec.enabled;
                if (spec.zOrder.has_value())
                    existing.zOrder = *spec.zOrder;
                for (auto it = normalizedProps.cbegin(); it != normalizedProps.cend(); ++it)
                    existing.properties.insert(it.key(), it.value());
                break;
            }
            case EffectOperation::Disable: {
                if (existingIndex < 0)
                    return;
                current.effects[existingIndex].enabled = false;
                break;
            }
            case EffectOperation::Remove: {
                if (existingIndex >= 0)
                    current.effects.removeAt(existingIndex);
                break;
            }
        }
    }
};

class RuleProcessor {
public:
    static void process(const StyleRulePatch& rule, const ResolvedStyle* defaults, ResolvedStyle* current,
                        const ResolveContext& ctx, const QString& selector, bool requireTokens) {
        const SurfaceStylePatch& surface = rule.surface();
        for (const StateSlot slot : kAllStateSlots) {
            const QString state = FieldProcessor::slotName(slot);
            FieldProcessor::processField(
                surface.background.at(slot),
                defaults ? &defaults->surface.background.at(slot) : nullptr,
                current ? &current->surface.background.at(slot) : nullptr,
                FieldConstraint::None, ctx, selector, QStringLiteral("surface.background.") + state, requireTokens);
            FieldProcessor::processField(
                surface.border.at(slot),
                defaults ? &defaults->surface.border.at(slot) : nullptr,
                current ? &current->surface.border.at(slot) : nullptr,
                FieldConstraint::None, ctx, selector, QStringLiteral("surface.border.") + state, requireTokens);
            FieldProcessor::processField(
                surface.content.at(slot),
                defaults ? &defaults->surface.content.at(slot) : nullptr,
                current ? &current->surface.content.at(slot) : nullptr,
                FieldConstraint::None, ctx, selector, QStringLiteral("surface.content.") + state, requireTokens);
        }

        FieldProcessor::processField(
            surface.cornerRadius,
            defaults ? &defaults->surface.cornerRadius : nullptr,
            current ? &current->surface.cornerRadius : nullptr,
            FieldConstraint::NonNegativeInt, ctx, selector, QStringLiteral("surface.cornerRadius"), requireTokens);
        FieldProcessor::processField(
            surface.borderWidth,
            defaults ? &defaults->surface.borderWidth : nullptr,
            current ? &current->surface.borderWidth : nullptr,
            FieldConstraint::FiniteNonNegativeReal, ctx, selector, QStringLiteral("surface.borderWidth"), requireTokens);
        FieldProcessor::processField(
            surface.animationDuration,
            defaults ? &defaults->surface.animationDuration : nullptr,
            current ? &current->surface.animationDuration : nullptr,
            FieldConstraint::NonNegativeInt, ctx, selector, QStringLiteral("surface.animationDuration"), requireTokens);

        const GlassPatch& glass = rule.glass();
        FieldProcessor::processField(
            glass.enabled,
            defaults ? &defaults->glass.enabled : nullptr,
            current ? &current->glass.enabled : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.enabled"), requireTokens);
        FieldProcessor::processField(
            glass.blurRadius,
            defaults ? &defaults->glass.blurRadius : nullptr,
            current ? &current->glass.blurRadius : nullptr,
            FieldConstraint::GlassBlurRadius, ctx, selector, QStringLiteral("glass.blurRadius"), requireTokens);
        FieldProcessor::processField(
            glass.downsampleRatio,
            defaults ? &defaults->glass.downsampleRatio : nullptr,
            current ? &current->glass.downsampleRatio : nullptr,
            FieldConstraint::GlassDownsampleRatio, ctx, selector, QStringLiteral("glass.downsampleRatio"), requireTokens);
        FieldProcessor::processField(
            glass.tint,
            defaults ? &defaults->glass.tint : nullptr,
            current ? &current->glass.tint : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.tint"), requireTokens);
        FieldProcessor::processField(
            glass.saturation,
            defaults ? &defaults->glass.saturation : nullptr,
            current ? &current->glass.saturation : nullptr,
            FieldConstraint::GlassSaturation, ctx, selector, QStringLiteral("glass.saturation"), requireTokens);
        FieldProcessor::processField(
            glass.brightness,
            defaults ? &defaults->glass.brightness : nullptr,
            current ? &current->glass.brightness : nullptr,
            FieldConstraint::GlassBrightness, ctx, selector, QStringLiteral("glass.brightness"), requireTokens);
        FieldProcessor::processField(
            glass.hueDegrees,
            defaults ? &defaults->glass.hueDegrees : nullptr,
            current ? &current->glass.hueDegrees : nullptr,
            FieldConstraint::GlassHueDegrees, ctx, selector, QStringLiteral("glass.hueDegrees"), requireTokens);
        FieldProcessor::processField(
            glass.edgeHighlight,
            defaults ? &defaults->glass.edgeHighlight : nullptr,
            current ? &current->glass.edgeHighlight : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.edgeHighlight"), requireTokens);
        FieldProcessor::processField(
            glass.edgeHighlightColor,
            defaults ? &defaults->glass.edgeHighlightColor : nullptr,
            current ? &current->glass.edgeHighlightColor : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.edgeHighlightColor"), requireTokens);
        FieldProcessor::processField(
            glass.realtime,
            defaults ? &defaults->glass.realtime : nullptr,
            current ? &current->glass.realtime : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.realtime"), requireTokens);
        FieldProcessor::processField(
            glass.blurAlgorithm,
            defaults ? &defaults->glass.blurAlgorithm : nullptr,
            current ? &current->glass.blurAlgorithm : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.blurAlgorithm"), requireTokens);
        FieldProcessor::processField(
            glass.blurOutput,
            defaults ? &defaults->glass.blurOutput : nullptr,
            current ? &current->glass.blurOutput : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("glass.blurOutput"), requireTokens);

        const ShadowPatch& shadow = rule.shadow();
        FieldProcessor::processField(
            shadow.visible,
            defaults ? &defaults->shadow.visible : nullptr,
            current ? &current->shadow.visible : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("shadow.visible"), requireTokens);
        FieldProcessor::processField(
            shadow.color,
            defaults ? &defaults->shadow.color : nullptr,
            current ? &current->shadow.color : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("shadow.color"), requireTokens);
        FieldProcessor::processField(
            shadow.radius,
            defaults ? &defaults->shadow.radius : nullptr,
            current ? &current->shadow.radius : nullptr,
            FieldConstraint::NonNegativeInt, ctx, selector, QStringLiteral("shadow.radius"), requireTokens);
        FieldProcessor::processField(
            shadow.offset,
            defaults ? &defaults->shadow.offset : nullptr,
            current ? &current->shadow.offset : nullptr,
            FieldConstraint::None, ctx, selector, QStringLiteral("shadow.offset"), requireTokens);

        if (current) {
            if (rule.renderer().isClear() && defaults)
                current->renderer = defaults->renderer;
            else if (rule.renderer().isSet())
                current->renderer = rule.renderer().value();
        }

        for (const EffectSpec& spec : rule.effects()) {
            if (current)
                EffectProcessor::apply(spec, ctx, selector, *current);
            else
                EffectProcessor::resolveProperties(spec, ctx, selector, requireTokens, nullptr);
        }

        for (auto it = rule.extras().cbegin(); it != rule.extras().cend(); ++it) {
            const QString& key = it.key();
            const StylePatchValue<QVariant>& patchVal = it.value();
            if (patchVal.isInherit())
                continue;

            if (patchVal.isClear()) {
                if (current) {
                    if (defaults && defaults->extras.contains(key))
                        current->extras.insert(key, defaults->extras.value(key));
                    else
                        current->extras.remove(key);
                }
                continue;
            }

            QVariant resolved;
            FieldProcessor::processField(
                patchVal, static_cast<const QVariant*>(nullptr), &resolved,
                FieldConstraint::None, ctx, selector, QStringLiteral("extras.") + key, requireTokens);
            if (current && resolved.isValid())
                current->extras.insert(key, resolved);
        }
    }

    static QVector<StyleSelector> candidateSelectors(const StyleSelector& target) {
        QVector<StyleSelector> candidates;
        candidates.reserve(4);
        candidates.append(StyleSelector::make(target.family));
        if (!target.variant.isEmpty())
            candidates.append(StyleSelector::make(target.family, target.variant));
        if (!target.role.isEmpty())
            candidates.append(StyleSelector::make(target.family, {}, target.role));
        if (!target.variant.isEmpty() && !target.role.isEmpty())
            candidates.append(StyleSelector::make(target.family, target.variant, target.role));
        return candidates;
    }

    static void applyPatch(const ThemePatch& patch, const QVector<StyleSelector>& candidates,
                           const ResolvedStyle& defaults, const ResolveContext& ctx, ResolvedStyle& current) {
        for (const QString& invalidSelector : patch.invalidSelectors()) {
            ctx.recordError(invalidSelector, QStringLiteral("selector"), {}, {},
                            QStringLiteral("Invalid style selector syntax '%1'").arg(invalidSelector));
        }

        for (const StyleSelector& candidate : candidates) {
            const StyleRulePatch* matched = patch.findRule(candidate);
            if (matched)
                process(*matched, &defaults, &current, ctx, candidate.toString(), true);
        }
    }
};

} // namespace

StyleResolveResult StyleResolver::resolve(const StyleResolveInput& input) {
    StyleResolveResult result;
    if (!input.target.isValid()) {
        StyleValidationError err;
        err.selector = input.target.toString();
        err.field = QStringLiteral("target");
        err.message = QStringLiteral("Target selector must have a valid family name");
        result.ok = false;
        result.errors.append(std::move(err));
        return result;
    }

    int activeScopeStart = 0;
    ThemeSnapshotPtr effectiveTheme = input.globalTheme;
    for (int i = input.scopes.size() - 1; i >= 0; --i) {
        if (input.scopes.at(i).mode == ScopeMode::Replace) {
            activeScopeStart = i;
            effectiveTheme = input.scopes.at(i).theme;
            break;
        }
    }

    result.effectiveThemeId = effectiveTheme ? effectiveTheme->name() : QString();

    ResolveContext ctx;
    ctx.themeId = result.effectiveThemeId;
    ctx.tokens = effectiveTheme ? LegacyThemeBridge::tokens(*effectiveTheme) : nullptr;
    ctx.effectSchemas = input.effectSchemas;
    ctx.rejectDropShadowEffect = input.supportsShadowPatch;
    ctx.errors = &result.errors;

    const QVector<StyleSelector> candidates = RuleProcessor::candidateSelectors(input.target);
    ResolvedStyle current = input.defaults;

    if (effectiveTheme) {
        if (const ThemePatch* themeRules = LegacyThemeBridge::rules(*effectiveTheme))
            RuleProcessor::applyPatch(*themeRules, candidates, input.defaults, ctx, current);
    }

    for (int i = activeScopeStart; i < input.scopes.size(); ++i) {
        const ScopeLayer& scope = input.scopes.at(i);
        RuleProcessor::applyPatch(scope.fixedPatch, candidates, input.defaults, ctx, current);

        if (!result.effectiveThemeId.isEmpty()) {
            const auto it = scope.themePatches.constFind(result.effectiveThemeId);
            if (it != scope.themePatches.cend())
                RuleProcessor::applyPatch(it.value(), candidates, input.defaults, ctx, current);
        }

        if (scope.customizer && effectiveTheme) {
            const Theme customizerTheme = Theme::fromSnapshot(effectiveTheme);
            ThemePatch customPatch;
            scope.customizer(customizerTheme, customPatch);
            RuleProcessor::applyPatch(customPatch, candidates, input.defaults, ctx, current);
        }
    }

    if (!input.explicitOverrides.isEmpty()) {
        RuleProcessor::process(input.explicitOverrides, &input.defaults, &current, ctx,
                               input.target.toString(), true);
    }

    if (!result.errors.isEmpty()) {
        result.ok = false;
        result.style = ResolvedStyle{};
        return result;
    }

    result.ok = true;
    result.style = std::move(current);
    return result;
}

QVector<StyleValidationError> StyleResolver::validatePatch(const ThemePatch& patch,
                                                           const ThemeTokens* tokens,
                                                           const EffectSchemaTable* effectSchemas,
                                                           const QString& themeId,
                                                           bool rejectDropShadowEffect) {
    QVector<StyleValidationError> errors;
    ResolveContext ctx;
    ctx.themeId = themeId;
    ctx.tokens = tokens;
    ctx.effectSchemas = effectSchemas;
    ctx.rejectDropShadowEffect = rejectDropShadowEffect;
    ctx.errors = &errors;

    for (const QString& invalidSelector : patch.invalidSelectors()) {
        ctx.recordError(invalidSelector, QStringLiteral("selector"), {}, {},
                        QStringLiteral("Invalid style selector syntax '%1'").arg(invalidSelector));
    }

    for (auto it = patch.rules().cbegin(); it != patch.rules().cend(); ++it)
        RuleProcessor::process(it.value(), nullptr, nullptr, ctx, it.key().toString(), false);

    return errors;
}

QVector<StyleValidationError> StyleResolver::validateRule(const StyleRulePatch& rule,
                                                          const QString& selectorText,
                                                          const ThemeTokens* tokens,
                                                          const EffectSchemaTable* effectSchemas,
                                                          const QString& themeId,
                                                          bool rejectDropShadowEffect) {
    QVector<StyleValidationError> errors;
    ResolveContext ctx;
    ctx.themeId = themeId;
    ctx.tokens = tokens;
    ctx.effectSchemas = effectSchemas;
    ctx.rejectDropShadowEffect = rejectDropShadowEffect;
    ctx.errors = &errors;

    RuleProcessor::process(rule, nullptr, nullptr, ctx, selectorText, false);
    return errors;
}

} // namespace animatedwidgets
