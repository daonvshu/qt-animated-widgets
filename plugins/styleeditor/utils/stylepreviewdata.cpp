#include "stylepreviewdata.h"

QStringList StylePreviewData::choices() {
    return {QStringLiteral("Aurora"), QStringLiteral("Orbit"), QStringLiteral("Horizon"), QStringLiteral("Nova")};
}

QStringList StylePreviewData::treePaths() {
    return {
        QStringLiteral("Studio/Artwork/Illustration"),
        QStringLiteral("Studio/Artwork/Motion"),
        QStringLiteral("Studio/Audio"),
        QStringLiteral("Platform/Desktop"),
        QStringLiteral("Platform/Mobile")
    };
}

QStandardItemModel* StylePreviewData::tree(QObject* parent) {
    return treeFromPaths(treePaths(), parent);
}

QStandardItemModel* StylePreviewData::treeFromPaths(const QStringList& paths, QObject* parent) {
    auto* model = new QStandardItemModel(parent);
    for (const QString& path : paths) {
        QStandardItem* parentItem = model->invisibleRootItem();
        const QStringList segments = path.split(QLatin1Char('/'));
        for (const QString& rawSegment : segments) {
            const QString segment = rawSegment.trimmed();
            if (segment.isEmpty())
                continue;

            QStandardItem* match = nullptr;
            for (int row = 0; row < parentItem->rowCount(); ++row) {
                if (QStandardItem* child = parentItem->child(row); child && child->text() == segment) {
                    match = child;
                    break;
                }
            }
            if (!match) {
                match = new QStandardItem(segment);
                parentItem->appendRow(match);
            }
            parentItem = match;
        }
    }
    return model;
}

QModelIndex StylePreviewData::firstLeafIndex(const QAbstractItemModel* model, const QModelIndex& parent) {
    if (!model || model->rowCount(parent) <= 0)
        return {};
    const QModelIndex first = model->index(0, 0, parent);
    if (!first.isValid())
        return {};
    if (model->rowCount(first) > 0)
        return firstLeafIndex(model, first);
    return first;
}
