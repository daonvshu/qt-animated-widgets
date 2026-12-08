#pragma once

#include <QModelIndex>
#include <QStandardItemModel>
#include <QStringList>

class StylePreviewData {
public:
    static QStringList choices();
    static QStringList treePaths();
    static QStandardItemModel* tree(QObject* parent);
    static QStandardItemModel* treeFromPaths(const QStringList& paths, QObject* parent);
    static QModelIndex firstLeafIndex(const QAbstractItemModel* model, const QModelIndex& parent = {});
};
