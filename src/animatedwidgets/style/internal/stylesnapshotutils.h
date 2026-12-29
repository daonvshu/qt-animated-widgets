#pragma once

#include <QString>
#include <QVariant>
#include <QVariantHash>
#include <QVariantList>
#include <QVariantMap>

namespace animatedwidgets {

// Recursively detaches Qt implicitly shared QVariant containers at snapshot publication boundaries
// and provides Qt 5 / Qt 6 consistent value equality across SurfaceFill and nested containers.
class StyleSnapshotUtils final {
public:
    static QString detachedString(const QString& text);
    static QVariant detachedValue(const QVariant& value);
    static QVariantMap detachedMap(const QVariantMap& values);
    static QVariantHash detachedHash(const QVariantHash& values);
    static QVariantList detachedList(const QVariantList& values);

    static bool variantsEqual(const QVariant& a, const QVariant& b);
    static bool mapsEqual(const QVariantMap& a, const QVariantMap& b);
};

} // namespace animatedwidgets
