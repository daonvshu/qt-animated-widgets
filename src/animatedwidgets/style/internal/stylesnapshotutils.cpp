#include "animatedwidgets/style/internal/stylesnapshotutils.h"

#include "animatedwidgets/style/patchvalue.h"
#include "animatedwidgets/style/surfacefill.h"

#include <QByteArray>
#include <QColor>
#include <QEasingCurve>
#include <QFont>
#include <QImage>
#include <QMargins>
#include <QPoint>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace animatedwidgets {

namespace {

class SnapshotDetachHelpers final {
public:
    static QByteArray detachedByteArray(const QByteArray& bytes) {
        if (bytes.isNull())
            return {};
        if (bytes.isEmpty())
            return QByteArray("", 0);
        return QByteArray(bytes.constData(), bytes.size());
    }
};

} // namespace

QString StyleSnapshotUtils::detachedString(const QString& text) {
    if (text.isNull())
        return {};
    if (text.isEmpty())
        return QStringLiteral("");
    return QString(text.constData(), text.size());
}

QVariant StyleSnapshotUtils::detachedValue(const QVariant& value) {
    if (!value.isValid())
        return {};

    const int type = value.userType();
    if (type == qMetaTypeId<SurfaceFill>())
        return QVariant::fromValue(value.value<SurfaceFill>().detachedCopy());

    switch (type) {
        case QMetaType::QVariantMap:
            return detachedMap(value.toMap());
        case QMetaType::QVariantHash:
            return detachedHash(value.toHash());
        case QMetaType::QVariantList:
            return detachedList(value.toList());
        case QMetaType::QString:
            return detachedString(value.toString());
        case QMetaType::QByteArray:
            return SnapshotDetachHelpers::detachedByteArray(value.toByteArray());
        case QMetaType::QStringList: {
            const QStringList original = value.toStringList();
            QStringList copy;
            copy.reserve(original.size());
            for (const QString& item : original)
                copy.append(detachedString(item));
            return copy;
        }
        case QMetaType::QImage: {
            const QImage image = value.value<QImage>();
            return image.isNull() ? QVariant::fromValue(QImage()) : QVariant::fromValue(image.copy());
        }
        default: {
            // Reconstruct a fresh QVariant payload so shared out-of-line storage cannot be mutated
            // through a caller-held pointer obtained from QVariant::data() prior to insertion.
            const void* raw = value.constData();
            if (!raw)
                return value;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            return QVariant(value.metaType(), raw);
#else
            return QVariant(type, raw);
#endif
        }
    }
}

QVariantMap StyleSnapshotUtils::detachedMap(const QVariantMap& values) {
    QVariantMap copy;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        copy.insert(detachedString(it.key()), detachedValue(it.value()));
    return copy;
}

QVariantHash StyleSnapshotUtils::detachedHash(const QVariantHash& values) {
    QVariantHash copy;
    copy.reserve(values.size());
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        copy.insert(detachedString(it.key()), detachedValue(it.value()));
    return copy;
}

QVariantList StyleSnapshotUtils::detachedList(const QVariantList& values) {
    QVariantList copy;
    copy.reserve(values.size());
    for (const QVariant& item : values)
        copy.append(detachedValue(item));
    return copy;
}

bool StyleSnapshotUtils::variantsEqual(const QVariant& a, const QVariant& b) {
    if (!a.isValid() && !b.isValid())
        return true;
    if (a.isValid() != b.isValid())
        return false;
    if (a.userType() != b.userType())
        return false;

    const int type = a.userType();
    if (type == qMetaTypeId<SurfaceFill>()) {
        const SurfaceFill fillA = a.value<SurfaceFill>();
        const SurfaceFill fillB = b.value<SurfaceFill>();
        if (fillA.type() != fillB.type())
            return false;
        if (fillA.type() == SurfaceFill::Type::Image) {
            if (fillA.imageFillMode() != fillB.imageFillMode()
                || fillA.ninePatchMargins() != fillB.ninePatchMargins()
                || fillA.imageOverlay() != fillB.imageOverlay()
                || !qFuzzyCompare(fillA.opacity() + 1.0, fillB.opacity() + 1.0)
                || !qFuzzyCompare(fillA.grainStrength() + 1.0, fillB.grainStrength() + 1.0)
                || !qFuzzyCompare(fillA.grainScale() + 1.0, fillB.grainScale() + 1.0)) {
                return false;
            }
            if (!fillA.imageSource().isEmpty() || !fillB.imageSource().isEmpty())
                return fillA.imageSource() == fillB.imageSource();
        }
        return fillA == fillB;
    }

    if (type == qMetaTypeId<TokenRef>())
        return a.value<TokenRef>() == b.value<TokenRef>();
    if (type == QMetaType::Double || type == QMetaType::Float)
        return qFuzzyCompare(a.toDouble() + 1.0, b.toDouble() + 1.0);
    if (type == QMetaType::QColor)
        return a.value<QColor>() == b.value<QColor>();
    if (type == QMetaType::QVariantMap)
        return mapsEqual(a.toMap(), b.toMap());

    if (type == QMetaType::QVariantHash) {
        const QVariantHash hashA = a.toHash();
        const QVariantHash hashB = b.toHash();
        if (hashA.size() != hashB.size())
            return false;
        for (auto it = hashA.cbegin(); it != hashA.cend(); ++it) {
            const auto otherIt = hashB.constFind(it.key());
            if (otherIt == hashB.cend() || !variantsEqual(it.value(), otherIt.value()))
                return false;
        }
        return true;
    }

    if (type == QMetaType::QVariantList) {
        const QVariantList listA = a.toList();
        const QVariantList listB = b.toList();
        if (listA.size() != listB.size())
            return false;
        for (int i = 0; i < listA.size(); ++i) {
            if (!variantsEqual(listA.at(i), listB.at(i)))
                return false;
        }
        return true;
    }

    return a == b;
}

bool StyleSnapshotUtils::mapsEqual(const QVariantMap& a, const QVariantMap& b) {
    if (a.size() != b.size())
        return false;
    for (auto it = a.cbegin(); it != a.cend(); ++it) {
        const auto otherIt = b.constFind(it.key());
        if (otherIt == b.cend() || !variantsEqual(it.value(), otherIt.value()))
            return false;
    }
    return true;
}

} // namespace animatedwidgets
