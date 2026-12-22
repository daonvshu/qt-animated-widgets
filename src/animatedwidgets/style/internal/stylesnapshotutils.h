#pragma once

#include <QVariant>
#include <QVariantHash>
#include <QVariantList>
#include <QVariantMap>

namespace animatedwidgets {

// Recursively detaches Qt implicitly shared QVariant containers at snapshot publication boundaries.
class StyleSnapshotUtils final {
public:
    static QVariant detachedValue(const QVariant& value);
    static QVariantMap detachedMap(const QVariantMap& values);
    static QVariantHash detachedHash(const QVariantHash& values);
    static QVariantList detachedList(const QVariantList& values);
};

} // namespace animatedwidgets
