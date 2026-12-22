#pragma once

#include "animatedwidgets/style/patchvalue.h"

#include <QString>
#include <QVariant>
#include <QVariantMap>

#include <optional>

namespace animatedwidgets {

enum class EffectOperation {
    Add,
    Patch,
    Disable,
    Remove
};

// Pure-data declarative effect operation without any dependency on VisualEffect subclasses.
struct EffectSpec {
    QString effectId;
    EffectOperation operation = EffectOperation::Add;
    std::optional<bool> enabled;
    std::optional<int> zOrder;
    QVariantMap properties;

    static EffectSpec add(const QString& effectId);
    static EffectSpec patch(const QString& effectId);
    static EffectSpec disable(const QString& effectId);
    static EffectSpec remove(const QString& effectId);

    EffectSpec& setEnabled(bool value);
    EffectSpec& setZOrder(int order);
    EffectSpec& setProperty(const QString& name, const QVariant& value);
    EffectSpec& setTokenProperty(const QString& name, const TokenRef& ref);

    bool operator==(const EffectSpec& other) const;
    bool operator!=(const EffectSpec& other) const;
};

} // namespace animatedwidgets
