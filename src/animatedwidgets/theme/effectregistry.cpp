#include "animatedwidgets/theme/effectregistry.h"

#include "animatedwidgets/effects/dropshadoweffect.h"
#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/style/glassstyle.h"
#include "animatedwidgets/style/themecodeccontext.h"

#include <QMetaEnum>
#include <QMetaObject>
#include <QMetaProperty>
#include <QPointF>
#include <QPointer>
#include <QSet>

#include <utility>

namespace animatedwidgets {

namespace {

class EffectMetaUtils final {
public:
    static bool isBaseProperty(const QString& name) {
        return name == QLatin1String("objectName")
            || name == QLatin1String("enabled")
            || name == QLatin1String("zOrder");
    }

    static bool buildPropertySchema(const QMetaProperty& prop, const QVariant& defaultValue,
                                    const EffectPropertyConstraint* constraint,
                                    EffectPropertySchema* outSchema, QString* errorOut) {
        const QString propName = QString::fromLatin1(prop.name());
        if (prop.isFlagType()) {
            const QMetaEnum metaEnum = prop.enumerator();
            int mask = constraint ? constraint->allowedFlagMask : 0;
            if (mask == 0 && metaEnum.isValid()) {
                for (int i = 0; i < metaEnum.keyCount(); ++i)
                    mask |= metaEnum.value(i);
            }
            if (mask == 0) {
                if (errorOut)
                    *errorOut = QStringLiteral("Flag property '%1' has no allowed flag bits").arg(propName);
                return false;
            }
            *outSchema = EffectPropertySchema::flags(propName, defaultValue.toInt(), mask);
            return true;
        }

        if (prop.isEnumType()) {
            const QMetaEnum metaEnum = prop.enumerator();
            if (!metaEnum.isValid() || metaEnum.keyCount() == 0) {
                if (errorOut)
                    *errorOut = QStringLiteral("Enum property '%1' has invalid QMetaEnum metadata").arg(propName);
                return false;
            }
            QStringList names;
            QVector<int> values;
            names.reserve(metaEnum.keyCount());
            values.reserve(metaEnum.keyCount());
            for (int i = 0; i < metaEnum.keyCount(); ++i) {
                names.append(QString::fromLatin1(metaEnum.key(i)));
                values.append(metaEnum.value(i));
            }
            const int defaultCode = defaultValue.toInt();
            const int idx = values.indexOf(defaultCode);
            if (idx < 0) {
                if (errorOut) {
                    *errorOut = QStringLiteral("Default enum code %1 for property '%2' is not a valid enumerator.")
                                    .arg(defaultCode)
                                    .arg(propName);
                }
                return false;
            }
            const QString defaultName = names.at(idx);
            *outSchema = EffectPropertySchema::enumeration(propName, defaultName, names, values);
            return true;
        }

        const int type = prop.userType();
        switch (type) {
            case QMetaType::Bool:
                *outSchema = EffectPropertySchema::boolean(propName, defaultValue.toBool());
                return true;
            case QMetaType::Int: {
                EffectPropertySchema s;
                s.name = propName;
                s.type = EffectPropertyType::Int;
                s.defaultValue = defaultValue.toInt();
                if (constraint && constraint->hasRange) {
                    s.hasRange = true;
                    s.minValue = constraint->minValue;
                    s.maxValue = constraint->maxValue;
                }
                *outSchema = std::move(s);
                return true;
            }
            case QMetaType::Double:
            case QMetaType::Float: {
                EffectPropertySchema s;
                s.name = propName;
                s.type = EffectPropertyType::Double;
                s.defaultValue = defaultValue.toDouble();
                if (constraint && constraint->hasRange) {
                    s.hasRange = true;
                    s.minValue = constraint->minValue;
                    s.maxValue = constraint->maxValue;
                }
                *outSchema = std::move(s);
                return true;
            }
            case QMetaType::QColor:
                *outSchema = EffectPropertySchema::color(propName, defaultValue.value<QColor>());
                return true;
            case QMetaType::QString:
                *outSchema = EffectPropertySchema::string(propName, defaultValue.toString());
                return true;
            case QMetaType::QPointF:
            case QMetaType::QPoint:
                *outSchema = EffectPropertySchema::pointF(propName, defaultValue.toPointF());
                return true;
            default:
                if (errorOut) {
                    *errorOut = QStringLiteral("Unsupported property type '%1' on property '%2'")
                                    .arg(QString::fromLatin1(prop.typeName()), propName);
                }
                return false;
        }
    }

    static bool variantsEqual(const QVariant& lhs, const QVariant& rhs, const QMetaProperty& prop) {
        if (prop.isFlagType() || prop.isEnumType())
            return lhs.toInt() == rhs.toInt();
        if (prop.userType() == QMetaType::Double || prop.userType() == QMetaType::Float)
            return qFuzzyCompare(lhs.toDouble() + 1.0, rhs.toDouble() + 1.0);
        if (prop.userType() == QMetaType::QPointF || prop.userType() == QMetaType::QPoint) {
            const QPointF a = lhs.toPointF();
            const QPointF b = rhs.toPointF();
            return qFuzzyCompare(a.x() + 1.0, b.x() + 1.0) && qFuzzyCompare(a.y() + 1.0, b.y() + 1.0);
        }
        return lhs == rhs;
    }

    static bool writeMetaProperty(VisualEffect* effect, const QMetaProperty& prop,
                                  const QVariant& normalizedValue, QString* errorOut,
                                  bool* changedOut, QVariant* previousOut = nullptr,
                                  const std::function<bool()>& continueGuard = {}) {
        const QString propName = QString::fromLatin1(prop.name());
        QVariant valueToWrite = normalizedValue;

        if (prop.isFlagType()) {
            if (normalizedValue.userType() == prop.userType()) {
                valueToWrite = normalizedValue;
            } else {
                const int bits = normalizedValue.toInt();
                if (prop.userType() == qMetaTypeId<Qt::Edges>())
                    valueToWrite = QVariant::fromValue(Qt::Edges(bits));
                else
                    valueToWrite = bits;
            }
        } else if (prop.isEnumType()) {
            if (normalizedValue.userType() == prop.userType()) {
                valueToWrite = normalizedValue;
            } else {
                const QMetaEnum metaEnum = prop.enumerator();
                int code = 0;
                if (normalizedValue.userType() == QMetaType::QString) {
                    bool ok = false;
                    code = metaEnum.keyToValue(normalizedValue.toString().toLatin1().constData(), &ok);
                    if (!ok) {
                        if (errorOut) {
                            *errorOut = QStringLiteral("Unknown enum key '%1' for property '%2'")
                                            .arg(normalizedValue.toString(), propName);
                        }
                        return false;
                    }
                } else {
                    code = normalizedValue.toInt();
                }
                valueToWrite = code;
            }
        }

        const QVariant before = prop.read(effect);
        if (variantsEqual(before, valueToWrite, prop))
            return true;

        const QPointer<VisualEffect> effectGuard(effect);
        if (!prop.write(effect, valueToWrite)) {
            if (errorOut)
                *errorOut = QStringLiteral("Failed to write property '%1' on effect '%2'")
                                .arg(propName, effectGuard ? effectGuard->effectId() : QString());
            return false;
        }

        // If a synchronous changed() slot destroyed, replaced, or took ownership of the effect,
        // stop treating it as a theme-managed write failure and let the caller halt immediately.
        if (!effectGuard || (continueGuard && !continueGuard())) {
            if (previousOut)
                *previousOut = before;
            if (changedOut)
                *changedOut = true;
            return true;
        }

        // Schema-validated writes that leave the property value unchanged indicate runtime setter rejection.
        const QVariant after = prop.read(effect);
        if (variantsEqual(after, before, prop)) {
            if (errorOut) {
                *errorOut = QStringLiteral("Setter rejected validated value for property '%1' on effect '%2'")
                                .arg(propName, effect->effectId());
            }
            return false;
        }

        if (previousOut)
            *previousOut = before;
        if (changedOut)
            *changedOut = true;
        return true;
    }
};

} // namespace

EffectRegistry::EffectRegistry(ThemeCodecContext* catalog)
    : m_catalog(catalog)
{
    registerBuiltInEffects();
}

void EffectRegistry::registerBuiltInEffects() {
    registerEffect<SheenEffect>({
        {QStringLiteral("angle"), EffectPropertyConstraint::range(-75.0, 75.0)},
        {QStringLiteral("width"), EffectPropertyConstraint::range(0.05, 1.0)},
        {QStringLiteral("duration"), EffectPropertyConstraint::range(50.0, 10000.0)},
        {QStringLiteral("interval"), EffectPropertyConstraint::range(0.0, 60000.0)},
    });

    registerEffect<SpotlightEffect>({
        {QStringLiteral("radius"), EffectPropertyConstraint::range(12.0, 600.0)},
        {QStringLiteral("fadeDuration"), EffectPropertyConstraint::range(0.0, 3000.0)},
    });

    const int allEdges = int(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge);
    registerEffect<DropShadowEffect>({
        {QStringLiteral("blurRadius"), EffectPropertyConstraint::range(0.0, 128.0)},
        {QStringLiteral("edges"), EffectPropertyConstraint::flagMask(allEdges)},
    });
}

bool EffectRegistry::registerEffect(const QString& effectId, EffectFactory factory,
                                    const QHash<QString, EffectPropertyConstraint>& constraints,
                                    QString* errorOut) {
    if (effectId.trimmed().isEmpty()) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect ID cannot be empty.");
        return false;
    }
    if (effectId.trimmed() == GlassStyle::staticEffectId()) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect ID 'glass' is reserved for GlassStyle.");
        return false;
    }
    if (!factory) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect factory for '%1' cannot be null.").arg(effectId);
        return false;
    }
    std::unique_ptr<VisualEffect> prototype = factory();
    if (!prototype) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect factory for '%1' returned null.").arg(effectId);
        return false;
    }
    if (prototype->effectId() != effectId) {
        if (errorOut) {
            *errorOut = QStringLiteral("Prototype effectId '%1' does not match registration ID '%2'.")
                            .arg(prototype->effectId(), effectId);
        }
        return false;
    }

    const std::type_index type(typeid(*prototype));
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        if ((it.key() == effectId) != (it->type == type)) {
            if (errorOut)
                *errorOut = QStringLiteral("Conflicting effect ID or type '%1'").arg(effectId);
            return false;
        }
    }

    EffectSchema schema;
    schema.effectId = effectId;
    schema.defaultZOrder = prototype->zOrder();

    const QMetaObject* meta = prototype->metaObject();
    const int baseCount = VisualEffect::staticMetaObject.propertyCount();
    QSet<QString> configurableProperties;
    for (int i = baseCount; i < meta->propertyCount(); ++i) {
        const QMetaProperty prop = meta->property(i);
        if (!prop.isReadable() || !prop.isWritable())
            continue;
        const QString propName = QString::fromLatin1(prop.name());
        if (EffectMetaUtils::isBaseProperty(propName))
            continue;

        configurableProperties.insert(propName);

        const auto constraintIt = constraints.constFind(propName);
        const EffectPropertyConstraint* constraintPtr =
            constraintIt != constraints.cend() ? &constraintIt.value() : nullptr;

        EffectPropertySchema propSchema;
        if (!EffectMetaUtils::buildPropertySchema(prop, prop.read(prototype.get()), constraintPtr,
                                                  &propSchema, errorOut)) {
            return false;
        }
        schema.properties.append(std::move(propSchema));
    }

    for (auto it = constraints.cbegin(); it != constraints.cend(); ++it) {
        if (!configurableProperties.contains(it.key())) {
            if (errorOut) {
                *errorOut = QStringLiteral("Constraint key '%1' does not match any configurable property on effect '%2'.")
                                .arg(it.key(), effectId);
            }
            return false;
        }
    }

    EffectSchemaTable validation;
    if (!validation.registerSchema(schema, errorOut))
        return false;

    const quint64 nextGeneration = m_lastGenerations.value(effectId, 0) + 1;
    m_lastGenerations.insert(effectId, nextGeneration);
    if (!m_entries.contains(effectId))
        m_order.append(effectId);
    m_entries.insert(effectId, Entry{std::move(factory), std::move(schema), nextGeneration, type});
    rebuildSchemaTable();
    ++m_revision;
    return true;
}

bool EffectRegistry::unregisterEffect(const QString& effectId) {
    if (!m_entries.remove(effectId))
        return false;
    m_order.removeAll(effectId);
    rebuildSchemaTable();
    ++m_revision;
    return true;
}

bool EffectRegistry::contains(const QString& effectId) const {
    return m_entries.contains(effectId);
}

QStringList EffectRegistry::registeredEffectIds() const {
    QStringList ids;
    ids.reserve(m_order.size());
    for (const QString& id : m_order)
        ids.append(id);
    return ids;
}

const EffectSchemaTable& EffectRegistry::schemaTable() const {
    return m_schemaTable;
}

quint64 EffectRegistry::revision() const {
    return m_revision;
}

quintptr EffectRegistry::registryIdentity() const {
    return reinterpret_cast<quintptr>(this);
}

quint64 EffectRegistry::effectGeneration(const QString& effectId) const {
    const auto it = m_entries.constFind(effectId);
    return it != m_entries.cend() ? it.value().generation : 0;
}

std::unique_ptr<VisualEffect> EffectRegistry::createEffect(const QString& effectId, QString* errorOut) const {
    const auto it = m_entries.constFind(effectId);
    if (it == m_entries.cend()) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect ID '%1' is not registered.").arg(effectId);
        return {};
    }

    const Entry entry = it.value();
    std::unique_ptr<VisualEffect> instance = entry.factory();
    if (!instance) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect factory for '%1' returned null.").arg(effectId);
        return {};
    }
    if (std::type_index(typeid(*instance)) != entry.type) {
        if (errorOut)
            *errorOut = QStringLiteral("Effect factory '%1' returned a different type").arg(effectId);
        return {};
    }
    if (instance->effectId() != effectId) {
        if (errorOut) {
            *errorOut = QStringLiteral("Created effect ID '%1' does not match registered ID '%2'.")
                            .arg(instance->effectId(), effectId);
        }
        return {};
    }
    return instance;
}

bool EffectRegistry::validateAndNormalizeProperties(const QString& effectId, const QVariantMap& properties,
                                                    QVariantMap* normalizedOut, QString* errorOut) const {
    QVariantMap normalized;
    for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
        QVariant validated;
        if (!m_schemaTable.validateProperty(effectId, it.key(), it.value(), &validated, errorOut))
            return false;
        normalized.insert(it.key(), std::move(validated));
    }
    if (normalizedOut)
        *normalizedOut = std::move(normalized);
    return true;
}

bool EffectRegistry::applyValidatedProperties(VisualEffect* effect, const QVariantMap& normalizedProperties,
                                              QString* errorOut, bool* changedOut,
                                              QVariantMap* previousValuesOut,
                                              const std::function<bool()>& continueGuard) const {
    if (changedOut)
        *changedOut = false;
    if (previousValuesOut)
        previousValuesOut->clear();
    if (!effect) {
        if (errorOut)
            *errorOut = QStringLiteral("Cannot apply properties to a null VisualEffect.");
        return false;
    }

    const QString effectId = effect->effectId();
    const QMetaObject* meta = effect->metaObject();

    QVector<QPair<QMetaProperty, QVariant>> resolvedProps;
    resolvedProps.reserve(normalizedProperties.size());
    for (auto it = normalizedProperties.cbegin(); it != normalizedProperties.cend(); ++it) {
        const int propIndex = meta->indexOfProperty(it.key().toLatin1().constData());
        if (propIndex < VisualEffect::staticMetaObject.propertyCount()) {
            if (errorOut) {
                *errorOut = QStringLiteral("Writable property '%1' not found on effect '%2'.")
                                .arg(it.key(), effectId);
            }
            return false;
        }
        const QMetaProperty prop = meta->property(propIndex);
        if (!prop.isReadable() || !prop.isWritable()) {
            if (errorOut) {
                *errorOut = QStringLiteral("Property '%1' on effect '%2' is not readable and writable.")
                                .arg(it.key(), effectId);
            }
            return false;
        }
        resolvedProps.append({prop, it.value()});
    }

    const QPointer<VisualEffect> effectGuard(effect);
    QVector<QPair<QMetaProperty, QVariant>> appliedOriginals;
    appliedOriginals.reserve(resolvedProps.size());
    bool anyChanged = false;

    for (const auto& pair : resolvedProps) {
        if (!effectGuard || (continueGuard && !continueGuard()))
            break;

        bool propChanged = false;
        QVariant previous;
        if (!EffectMetaUtils::writeMetaProperty(effect, pair.first, pair.second, errorOut,
                                                &propChanged, &previous, continueGuard)) {
            for (int i = appliedOriginals.size() - 1; i >= 0; --i) {
                if (!effectGuard || (continueGuard && !continueGuard()))
                    break;
                appliedOriginals.at(i).first.write(effect, appliedOriginals.at(i).second);
            }
            return false;
        }
        if (propChanged) {
            anyChanged = true;
            appliedOriginals.append({pair.first, previous});
            if (previousValuesOut)
                previousValuesOut->insert(QString::fromLatin1(pair.first.name()), previous);
        }
    }

    if (changedOut)
        *changedOut = anyChanged;
    return true;
}

bool EffectRegistry::applyProperties(VisualEffect* effect, const QVariantMap& properties,
                                     QString* errorOut, bool* changedOut) const {
    if (changedOut)
        *changedOut = false;
    if (!effect) {
        if (errorOut)
            *errorOut = QStringLiteral("Cannot apply properties to a null VisualEffect.");
        return false;
    }

    QVariantMap normalized;
    if (!validateAndNormalizeProperties(effect->effectId(), properties, &normalized, errorOut))
        return false;

    return applyValidatedProperties(effect, normalized, errorOut, changedOut);
}

void EffectRegistry::rebuildSchemaTable() {
    EffectSchemaTable rebuilt;
    for (const QString& id : m_order) {
        const auto it = m_entries.constFind(id);
        if (it != m_entries.cend())
            rebuilt.registerSchema(it.value().schema);
    }
    m_schemaTable = std::move(rebuilt);
    if (m_catalog)
        m_catalog->setEffectSchemas(m_schemaTable);
}

} // namespace animatedwidgets
