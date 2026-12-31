#pragma once

#include "animatedwidgets/effects/visualeffect.h"
#include "animatedwidgets/style/effectschema.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>
#include <memory>
#include <typeindex>

namespace animatedwidgets {

class ThemeCodecContext;

struct EffectPropertyConstraint {
    bool hasRange = false;
    double minValue = 0.0;
    double maxValue = 0.0;
    int allowedFlagMask = 0;

    static EffectPropertyConstraint range(double minVal, double maxVal) {
        EffectPropertyConstraint c;
        c.hasRange = true;
        c.minValue = minVal;
        c.maxValue = maxVal;
        return c;
    }

    static EffectPropertyConstraint flagMask(int mask) {
        EffectPropertyConstraint c;
        c.allowedFlagMask = mask;
        return c;
    }
};

// Runtime VisualEffect registry that builds pure-data EffectSchemaTable entries from QMetaObject metadata.
class EffectRegistry {
public:
    using EffectFactory = std::function<std::unique_ptr<VisualEffect>()>;

    explicit EffectRegistry(ThemeCodecContext* catalog = nullptr);

    bool registerEffect(const QString& effectId, EffectFactory factory,
                        const QHash<QString, EffectPropertyConstraint>& constraints = {},
                        QString* errorOut = nullptr);

    template <typename T>
    bool registerEffect(const QHash<QString, EffectPropertyConstraint>& constraints = {},
                        QString* errorOut = nullptr) {
        return registerEffect(T::staticEffectId(), [] { return std::make_unique<T>(); }, constraints, errorOut);
    }

    bool unregisterEffect(const QString& effectId);
    bool contains(const QString& effectId) const;
    QStringList registeredEffectIds() const;

    const EffectSchemaTable& schemaTable() const;
    quint64 revision() const;
    quintptr registryIdentity() const;
    quint64 effectGeneration(const QString& effectId) const;

    std::unique_ptr<VisualEffect> createEffect(const QString& effectId, QString* errorOut = nullptr) const;
    bool validateAndNormalizeProperties(const QString& effectId, const QVariantMap& properties,
                                        QVariantMap* normalizedOut = nullptr, QString* errorOut = nullptr) const;
    bool applyValidatedProperties(VisualEffect* effect, const QVariantMap& normalizedProperties,
                                  QString* errorOut = nullptr, bool* changedOut = nullptr,
                                  QVariantMap* previousValuesOut = nullptr,
                                  const std::function<bool()>& continueGuard = {}) const;
    bool applyProperties(VisualEffect* effect, const QVariantMap& properties,
                         QString* errorOut = nullptr, bool* changedOut = nullptr) const;

private:
    void registerBuiltInEffects();
    void rebuildSchemaTable();

    struct Entry {
        EffectFactory factory;
        EffectSchema schema;
        quint64 generation = 0;
        std::type_index type = typeid(void);
    };

    ThemeCodecContext* m_catalog = nullptr;
    QHash<QString, Entry> m_entries;
    QHash<QString, quint64> m_lastGenerations;
    QVector<QString> m_order;
    EffectSchemaTable m_schemaTable;
    quint64 m_revision = 1;
};

} // namespace animatedwidgets
