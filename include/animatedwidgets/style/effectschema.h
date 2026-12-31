#pragma once

#include <QColor>
#include <QHash>
#include <QJsonValue>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

namespace animatedwidgets {

enum class EffectPropertyType {
    Bool,
    Int,
    Double,
    Color,
    String,
    Enum,
    PointF,
    Flags
};

struct EffectPropertySchema {
    QString name;
    EffectPropertyType type = EffectPropertyType::Double;
    QVariant defaultValue;
    bool hasRange = false;
    double minValue = 0.0;
    double maxValue = 0.0;
    QStringList allowedEnumNames;
    QVector<int> allowedEnumValues;
    int allowedFlagMask = 0;

    static EffectPropertySchema boolean(const QString& name, bool defaultVal);
    static EffectPropertySchema integer(const QString& name, int defaultVal, int minVal, int maxVal);
    static EffectPropertySchema real(const QString& name, double defaultVal, double minVal, double maxVal);
    static EffectPropertySchema color(const QString& name, const QColor& defaultVal);
    static EffectPropertySchema string(const QString& name, const QString& defaultVal);
    static EffectPropertySchema enumeration(const QString& name, const QString& defaultName,
                                            const QStringList& names, const QVector<int>& values = {});
    static EffectPropertySchema pointF(const QString& name, const QPointF& defaultVal);
    static EffectPropertySchema flags(const QString& name, int defaultVal, int allowedMask);
};

struct EffectSchema {
    QString effectId;
    int defaultZOrder = 0;
    QVector<EffectPropertySchema> properties;

    const EffectPropertySchema* findProperty(const QString& name) const;
    QVariantMap defaultPropertyValues() const;
};

struct StyleValidationError {
    QString themeId;
    QString selector;
    QString field;
    QString effectId;
    QString path;
    QString message;
    QJsonValue value = QJsonValue::Undefined;

    bool isValid() const {
        return !message.isEmpty();
    }

    bool operator==(const StyleValidationError& other) const {
        return themeId == other.themeId && selector == other.selector && field == other.field
            && effectId == other.effectId && path == other.path && message == other.message && value == other.value;
    }

    bool operator!=(const StyleValidationError& other) const {
        return !(*this == other);
    }
};

// Pure-data registry of effect default snapshots and property validation constraints.
class EffectSchemaTable {
public:
    // Built-in pure-data schemas for sheen, spotlight, and drop shadow without depending on Qt::Widgets.
    static const EffectSchemaTable& builtIn();

    bool registerSchema(const EffectSchema& schema, QString* error = nullptr);
    bool contains(const QString& effectId) const;
    const EffectSchema* find(const QString& effectId) const;
    QVector<QString> registeredIds() const;
    bool isEmpty() const;

    bool validateProperty(const QString& effectId, const QString& propertyName, const QVariant& value,
                          QVariant* normalizedOut = nullptr, QString* errorOut = nullptr) const;

private:
    QHash<QString, EffectSchema> m_schemas;
    QVector<QString> m_order;
};

} // namespace animatedwidgets
