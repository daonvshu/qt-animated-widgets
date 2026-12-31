#include "animatedwidgets/style/effectschema.h"
#include "animatedwidgets/style/themecodeccontext.h"

#include <cmath>
#include <limits>

namespace animatedwidgets {

namespace {

class EffectSchemaDetail {
public:
    static bool isReservedEffectProperty(const QString& name) {
        return name == QLatin1String("objectName")
            || name == QLatin1String("enabled")
            || name == QLatin1String("zOrder");
    }

    static bool isSignedIntegerType(int type) {
        return type == QMetaType::Int || type == QMetaType::Short || type == QMetaType::LongLong;
    }

    static bool isUnsignedIntegerType(int type) {
        return type == QMetaType::UInt || type == QMetaType::UShort || type == QMetaType::ULongLong;
    }

    static bool tryExtractInt(const QVariant& value, int* out, bool* outOfRange = nullptr) {
        if (outOfRange)
            *outOfRange = false;

        const int type = value.userType();
        if (isSignedIntegerType(type)) {
            bool ok = false;
            const qint64 wide = value.toLongLong(&ok);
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
            const quint64 wide = value.toULongLong(&ok);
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

    static bool isNumericVariant(const QVariant& value) {
        const int type = value.userType();
        return isSignedIntegerType(type) || isUnsignedIntegerType(type)
            || type == QMetaType::Double || type == QMetaType::Float;
    }

    static bool validateValueForProperty(const EffectPropertySchema& prop, const QVariant& value,
                                         QVariant* normalizedOut, QString* errorOut) {
        switch (prop.type) {
            case EffectPropertyType::Bool: {
                if (value.userType() != QMetaType::Bool) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' expects a boolean value.").arg(prop.name);
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = value.toBool();
                return true;
            }
            case EffectPropertyType::Int: {
                int v = 0;
                bool outOfRange = false;
                if (!tryExtractInt(value, &v, &outOfRange)) {
                    if (errorOut) {
                        *errorOut = outOfRange
                            ? QStringLiteral("Property '%1' integer value is out of int range.").arg(prop.name)
                            : QStringLiteral("Property '%1' expects an integer value.").arg(prop.name);
                    }
                    return false;
                }
                if (prop.hasRange && (double(v) < prop.minValue || double(v) > prop.maxValue)) {
                    if (errorOut) {
                        *errorOut = QStringLiteral("Property '%1' value %2 is out of range [%3, %4].")
                                        .arg(prop.name)
                                        .arg(v)
                                        .arg(prop.minValue)
                                        .arg(prop.maxValue);
                    }
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = v;
                return true;
            }
            case EffectPropertyType::Double: {
                if (!isNumericVariant(value)) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' expects a numeric value.").arg(prop.name);
                    return false;
                }
                const double v = value.toDouble();
                if (!std::isfinite(v)) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' must be a finite number.").arg(prop.name);
                    return false;
                }
                if (prop.hasRange && (v < prop.minValue || v > prop.maxValue)) {
                    if (errorOut) {
                        *errorOut = QStringLiteral("Property '%1' value %2 is out of range [%3, %4].")
                                        .arg(prop.name)
                                        .arg(v)
                                        .arg(prop.minValue)
                                        .arg(prop.maxValue);
                    }
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = v;
                return true;
            }
            case EffectPropertyType::Color: {
                QColor color;
                if (value.userType() == QMetaType::QColor) {
                    color = value.value<QColor>();
                } else if (value.userType() == QMetaType::QString) {
                    color = QColor(value.toString());
                } else {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' expects a QColor or color string.").arg(prop.name);
                    return false;
                }
                if (!color.isValid()) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' has an invalid color.").arg(prop.name);
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = color;
                return true;
            }
            case EffectPropertyType::String: {
                if (value.userType() != QMetaType::QString) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' expects a string value.").arg(prop.name);
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = value.toString();
                return true;
            }
            case EffectPropertyType::Enum: {
                if (value.userType() == QMetaType::QString) {
                    const QString name = value.toString();
                    if (!prop.allowedEnumNames.contains(name)) {
                        if (errorOut)
                            *errorOut = QStringLiteral("Invalid enum value '%1' for property '%2'.").arg(name, prop.name);
                        return false;
                    }
                    if (normalizedOut)
                        *normalizedOut = name;
                    return true;
                }
                if (!prop.allowedEnumValues.isEmpty()) {
                    int code = 0;
                    bool outOfRange = false;
                    if (tryExtractInt(value, &code, &outOfRange)) {
                        const int idx = prop.allowedEnumValues.indexOf(code);
                        if (idx < 0) {
                            if (errorOut)
                                *errorOut = QStringLiteral("Invalid enum code %1 for property '%2'.").arg(code).arg(prop.name);
                            return false;
                        }
                        if (normalizedOut) {
                            *normalizedOut = idx < prop.allowedEnumNames.size()
                                ? QVariant(prop.allowedEnumNames.at(idx))
                                : QVariant(code);
                        }
                        return true;
                    }
                    if (outOfRange) {
                        if (errorOut)
                            *errorOut = QStringLiteral("Enum code for property '%1' is out of int range.").arg(prop.name);
                        return false;
                    }
                }
                if (errorOut)
                    *errorOut = QStringLiteral("Property '%1' expects a valid enum value.").arg(prop.name);
                return false;
            }
            case EffectPropertyType::PointF: {
                QPointF pt;
                if (value.userType() == QMetaType::QPointF) {
                    pt = value.toPointF();
                } else if (value.userType() == QMetaType::QPoint) {
                    pt = QPointF(value.toPoint());
                } else {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' expects a QPointF value.").arg(prop.name);
                    return false;
                }
                if (!std::isfinite(pt.x()) || !std::isfinite(pt.y())) {
                    if (errorOut)
                        *errorOut = QStringLiteral("Property '%1' coordinates must be finite.").arg(prop.name);
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = pt;
                return true;
            }
            case EffectPropertyType::Flags: {
                int mask = 0;
                bool outOfRange = false;
                if (!tryExtractInt(value, &mask, &outOfRange)) {
                    if (errorOut) {
                        *errorOut = outOfRange
                            ? QStringLiteral("Flag value for property '%1' is out of int range.").arg(prop.name)
                            : QStringLiteral("Property '%1' expects a flag bitmask.").arg(prop.name);
                    }
                    return false;
                }
                if ((mask & ~prop.allowedFlagMask) != 0) {
                    if (errorOut) {
                        *errorOut = QStringLiteral("Property '%1' flag value %2 contains unsupported bits.")
                                        .arg(prop.name)
                                        .arg(mask);
                    }
                    return false;
                }
                if (normalizedOut)
                    *normalizedOut = mask;
                return true;
            }
        }

        return false;
    }

    static bool validatePropertyDefinition(EffectPropertySchema& prop, const QString& effectId, QString* error) {
        if (prop.name.isEmpty() || isReservedEffectProperty(prop.name)) {
            if (error)
                *error = QStringLiteral("Invalid or reserved effect property name: %1").arg(prop.name);
            return false;
        }

        if (prop.hasRange) {
            if (!std::isfinite(prop.minValue) || !std::isfinite(prop.maxValue) || prop.minValue > prop.maxValue) {
                if (error) {
                    *error = QStringLiteral("Invalid range [%1, %2] for property '%3' on effect '%4'.")
                                 .arg(prop.minValue)
                                 .arg(prop.maxValue)
                                 .arg(prop.name, effectId);
                }
                return false;
            }
            if (prop.type == EffectPropertyType::Int
                && (prop.minValue < double(std::numeric_limits<int>::min())
                    || prop.maxValue > double(std::numeric_limits<int>::max()))) {
                if (error) {
                    *error = QStringLiteral("Integer range for property '%1' on effect '%2' exceeds int bounds.")
                                 .arg(prop.name, effectId);
                }
                return false;
            }
        }

        if (prop.type == EffectPropertyType::Enum) {
            if (prop.allowedEnumNames.isEmpty()) {
                if (error)
                    *error = QStringLiteral("Enum property '%1' on effect '%2' must define allowed names.")
                                 .arg(prop.name, effectId);
                return false;
            }
            QStringList seenNames;
            for (const QString& name : prop.allowedEnumNames) {
                if (name.isEmpty() || seenNames.contains(name)) {
                    if (error)
                        *error = QStringLiteral("Invalid or duplicate enum name '%1' on property '%2'.")
                                     .arg(name, prop.name);
                    return false;
                }
                seenNames.append(name);
            }
            if (!prop.allowedEnumValues.isEmpty()) {
                if (prop.allowedEnumValues.size() != prop.allowedEnumNames.size()) {
                    if (error)
                        *error = QStringLiteral("Enum values count does not match names count on property '%1'.")
                                     .arg(prop.name);
                    return false;
                }
                QVector<int> seenCodes;
                for (const int code : prop.allowedEnumValues) {
                    if (seenCodes.contains(code)) {
                        if (error)
                            *error = QStringLiteral("Duplicate enum code %1 on property '%2'.").arg(code).arg(prop.name);
                        return false;
                    }
                    seenCodes.append(code);
                }
            }
        }

        if (prop.type == EffectPropertyType::Flags && prop.allowedFlagMask == 0) {
            if (error) {
                *error = QStringLiteral("Flag property '%1' on effect '%2' must define a non-zero allowed mask.")
                             .arg(prop.name, effectId);
            }
            return false;
        }

        QVariant normalizedDefault;
        QString defaultErr;
        if (!validateValueForProperty(prop, prop.defaultValue, &normalizedDefault, &defaultErr)) {
            if (error) {
                *error = QStringLiteral("Invalid default value for property '%1' on effect '%2': %3")
                             .arg(prop.name, effectId, defaultErr);
            }
            return false;
        }
        prop.defaultValue = std::move(normalizedDefault);
        return true;
    }
};

} // namespace

EffectPropertySchema EffectPropertySchema::boolean(const QString& name, bool defaultVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Bool;
    schema.defaultValue = defaultVal;
    return schema;
}

EffectPropertySchema EffectPropertySchema::integer(const QString& name, int defaultVal, int minVal, int maxVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Int;
    schema.defaultValue = defaultVal;
    schema.hasRange = true;
    schema.minValue = double(minVal);
    schema.maxValue = double(maxVal);
    return schema;
}

EffectPropertySchema EffectPropertySchema::real(const QString& name, double defaultVal, double minVal, double maxVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Double;
    schema.defaultValue = defaultVal;
    schema.hasRange = true;
    schema.minValue = minVal;
    schema.maxValue = maxVal;
    return schema;
}

EffectPropertySchema EffectPropertySchema::color(const QString& name, const QColor& defaultVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Color;
    schema.defaultValue = defaultVal;
    return schema;
}

EffectPropertySchema EffectPropertySchema::string(const QString& name, const QString& defaultVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::String;
    schema.defaultValue = defaultVal;
    return schema;
}

EffectPropertySchema EffectPropertySchema::enumeration(const QString& name, const QString& defaultName,
                                                       const QStringList& names, const QVector<int>& values) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Enum;
    schema.defaultValue = defaultName;
    schema.allowedEnumNames = names;
    schema.allowedEnumValues = values;
    return schema;
}

EffectPropertySchema EffectPropertySchema::pointF(const QString& name, const QPointF& defaultVal) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::PointF;
    schema.defaultValue = defaultVal;
    return schema;
}

EffectPropertySchema EffectPropertySchema::flags(const QString& name, int defaultVal, int allowedMask) {
    EffectPropertySchema schema;
    schema.name = name;
    schema.type = EffectPropertyType::Flags;
    schema.defaultValue = defaultVal;
    schema.allowedFlagMask = allowedMask;
    return schema;
}

const EffectPropertySchema* EffectSchema::findProperty(const QString& name) const {
    for (const EffectPropertySchema& prop : properties) {
        if (prop.name == name)
            return &prop;
    }
    return nullptr;
}

QVariantMap EffectSchema::defaultPropertyValues() const {
    QVariantMap defaults;
    for (const EffectPropertySchema& prop : properties)
        defaults.insert(prop.name, prop.defaultValue);
    return defaults;
}

bool EffectSchemaTable::registerSchema(const EffectSchema& schema, QString* error) {
    if (schema.effectId.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("Effect ID cannot be empty.");
        return false;
    }

    if (m_schemas.contains(schema.effectId)) {
        if (error)
            *error = QStringLiteral("Duplicate effect ID: %1").arg(schema.effectId);
        return false;
    }

    EffectSchema validated = schema;
    QStringList seenProps;
    for (EffectPropertySchema& prop : validated.properties) {
        if (seenProps.contains(prop.name)) {
            if (error)
                *error = QStringLiteral("Duplicate property '%1' on effect '%2'.").arg(prop.name, schema.effectId);
            return false;
        }
        if (!EffectSchemaDetail::validatePropertyDefinition(prop, schema.effectId, error))
            return false;
        seenProps.push_back(prop.name);
    }

    m_schemas.insert(validated.effectId, std::move(validated));
    m_order.push_back(schema.effectId);
    return true;
}

const EffectSchemaTable& EffectSchemaTable::builtIn() {
    static const EffectSchemaTable table = [] {
        EffectSchemaTable built;

        EffectSchema sheen;
        sheen.effectId = QStringLiteral("sheen");
        sheen.defaultZOrder = 20;
        sheen.properties = {
            EffectPropertySchema::enumeration(
                QStringLiteral("trigger"),
                QStringLiteral("OnHover"),
                QStringList{QStringLiteral("Manual"), QStringLiteral("OnHover"), QStringLiteral("Loop")},
                QVector<int>{0, 1, 2}),
            EffectPropertySchema::color(QStringLiteral("color"), QColor(255, 255, 255, 115)),
            EffectPropertySchema::real(QStringLiteral("angle"), 25.0, -75.0, 75.0),
            EffectPropertySchema::real(QStringLiteral("width"), 0.35, 0.05, 1.0),
            EffectPropertySchema::integer(QStringLiteral("duration"), 750, 50, 10000),
            EffectPropertySchema::integer(QStringLiteral("interval"), 2200, 0, 60000),
        };
        built.registerSchema(sheen);

        EffectSchema spotlight;
        spotlight.effectId = QStringLiteral("spotlight");
        spotlight.defaultZOrder = 10;
        spotlight.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(147, 197, 253, 105)),
            EffectPropertySchema::real(QStringLiteral("radius"), 120.0, 12.0, 600.0),
            EffectPropertySchema::boolean(QStringLiteral("borderHighlight"), true),
            EffectPropertySchema::color(QStringLiteral("borderColor"), QColor(191, 219, 254, 185)),
            EffectPropertySchema::integer(QStringLiteral("fadeDuration"), 220, 0, 3000),
        };
        built.registerSchema(spotlight);

        const int allEdges = int(Qt::LeftEdge | Qt::RightEdge | Qt::TopEdge | Qt::BottomEdge);
        EffectSchema shadow;
        shadow.effectId = QStringLiteral("animatedwidgets.dropshadow");
        shadow.defaultZOrder = -100;
        shadow.properties = {
            EffectPropertySchema::color(QStringLiteral("color"), QColor(QStringLiteral("#a9acb6"))),
            EffectPropertySchema::real(QStringLiteral("blurRadius"), 12.0, 0.0, 128.0),
            EffectPropertySchema::pointF(QStringLiteral("offset"), QPointF()),
            EffectPropertySchema::flags(QStringLiteral("edges"), allEdges, allEdges),
        };
        built.registerSchema(shadow);

        return built;
    }();
    return table;
}

bool EffectSchemaTable::contains(const QString& effectId) const {
    return m_schemas.contains(effectId);
}

const EffectSchema* EffectSchemaTable::find(const QString& effectId) const {
    const auto it = m_schemas.constFind(effectId);
    return it != m_schemas.constEnd() ? &it.value() : nullptr;
}

QVector<QString> EffectSchemaTable::registeredIds() const {
    return m_order;
}

bool EffectSchemaTable::isEmpty() const {
    return m_schemas.isEmpty();
}

bool EffectSchemaTable::validateProperty(const QString& effectId, const QString& propertyName, const QVariant& value,
                                         QVariant* normalizedOut, QString* errorOut) const {
    const EffectSchema* schema = find(effectId);
    if (!schema) {
        if (errorOut)
            *errorOut = QStringLiteral("Unknown effect ID '%1'.").arg(effectId);
        return false;
    }

    if (EffectSchemaDetail::isReservedEffectProperty(propertyName)) {
        if (errorOut)
            *errorOut = QStringLiteral("Property '%1' must not be set via generic effect properties.").arg(propertyName);
        return false;
    }

    const EffectPropertySchema* prop = schema->findProperty(propertyName);
    if (!prop) {
        if (errorOut)
            *errorOut = QStringLiteral("Unknown property '%1' on effect '%2'.").arg(propertyName, effectId);
        return false;
    }

    if (value.userType() == QMetaType::QJsonValue) {
        const auto raw = value.value<QJsonValue>();
        QVariant decoded = raw.isDouble() ? QVariant(raw.toDouble()) : raw.toVariant();
        if (raw.isDouble() && prop->type != EffectPropertyType::Double) {
            const double number = raw.toDouble();
            if (number >= std::numeric_limits<int>::min() && number <= std::numeric_limits<int>::max()
                && std::trunc(number) == number)
                decoded = static_cast<int>(number);
        }
        if (prop->type == EffectPropertyType::PointF || prop->type == EffectPropertyType::Color) {
            const int type = prop->type == EffectPropertyType::PointF ? QMetaType::QPointF : QMetaType::QColor;
            const auto* codec = ThemeCodecContext::builtIn().propertyCodec(type);
            if (!codec)
                return false;
            decoded = codec->decode(raw, errorOut);
        }
        return EffectSchemaDetail::validateValueForProperty(*prop, decoded, normalizedOut, errorOut);
    }
    return EffectSchemaDetail::validateValueForProperty(*prop, value, normalizedOut, errorOut);
}

} // namespace animatedwidgets
