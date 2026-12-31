#pragma once

#include "animatedwidgets/style/styleprimitives.h"

#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <optional>
#include <utility>

namespace animatedwidgets {

enum class EffectPolicy {
    Inherit,
    Enable,
    Disable
};

// Pure-data sparse declaration of a single effect at a theme, scope, or widget style layer.
struct EffectStyleData {
    QString effectId;
    EffectPolicy policy = EffectPolicy::Enable;
    std::optional<int> zOrder;
    QVariantMap properties;
    bool deferred = false;

    static EffectStyleData enabled(const QString& effectId);
    static EffectStyleData disabled(const QString& effectId);

    bool isValid() const;
    bool isEnabled() const;
    bool isDisabled() const;

    void setProperty(const QString& name, const QVariant& value);
    void clearProperty(const QString& name);
    bool hasProperty(const QString& name) const;
    QVariant property(const QString& name) const;

    void setZOrder(int zOrder);
    void clearZOrder();

    EffectStyleData detachedCopy() const;

    // Maintains declaration order while replacing an existing entry with the same effectId in place.
    // An Inherit policy normalizes to removal so inherited effects never occupy a slot in declaration order.
    static void upsertInOrder(QVector<EffectStyleData>& list, const EffectStyleData& effect);
    static bool removeFromList(QVector<EffectStyleData>& list, const QString& effectId);
    static const EffectStyleData* findInList(const QVector<EffectStyleData>& list, const QString& effectId);

    bool operator==(const EffectStyleData& other) const;
    bool operator!=(const EffectStyleData& other) const;
};

template <typename Derived>
class EffectStyleBase : public EffectStyleTag {
public:
    QString effectId() const {
        return m_data.effectId;
    }

    const EffectStyleData& styleData() const {
        return m_data;
    }

    Derived& setZOrder(int zOrder) & {
        m_data.setZOrder(zOrder);
        return self();
    }

    Derived&& setZOrder(int zOrder) && {
        m_data.setZOrder(zOrder);
        return std::move(self());
    }

    Derived& setZOrder(InheritTag) & {
        m_data.clearZOrder();
        return self();
    }

    Derived&& setZOrder(InheritTag) && {
        m_data.clearZOrder();
        return std::move(self());
    }

    bool operator==(const Derived& other) const {
        return m_data == other.m_data;
    }

    bool operator!=(const Derived& other) const {
        return m_data != other.m_data;
    }

protected:
    explicit EffectStyleBase(const QString& effectId)
        : m_data(EffectStyleData::enabled(effectId))
    {
    }

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    Derived& setEffectProperty(const QString& name, const QVariant& value) {
        m_data.setProperty(name, value);
        return self();
    }

    Derived& clearEffectProperty(const QString& name) {
        m_data.clearProperty(name);
        return self();
    }

private:
    EffectStyleData m_data;
};

} // namespace animatedwidgets
