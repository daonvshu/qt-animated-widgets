#include "animatedwidgets/style/internal/stylesnapshotutils.h"

namespace animatedwidgets {

QVariant StyleSnapshotUtils::detachedValue(const QVariant& value) {
    switch (value.userType()) {
        case QMetaType::QVariantMap:
            return detachedMap(value.toMap());
        case QMetaType::QVariantHash:
            return detachedHash(value.toHash());
        case QMetaType::QVariantList:
            return detachedList(value.toList());
        default:
            return value;
    }
}

QVariantMap StyleSnapshotUtils::detachedMap(const QVariantMap& values) {
    QVariantMap copy;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        copy.insert(it.key(), detachedValue(it.value()));
    return copy;
}

QVariantHash StyleSnapshotUtils::detachedHash(const QVariantHash& values) {
    QVariantHash copy;
    copy.reserve(values.size());
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        copy.insert(it.key(), detachedValue(it.value()));
    return copy;
}

QVariantList StyleSnapshotUtils::detachedList(const QVariantList& values) {
    QVariantList copy;
    copy.reserve(values.size());
    for (const QVariant& item : values)
        copy.append(detachedValue(item));
    return copy;
}

} // namespace animatedwidgets
