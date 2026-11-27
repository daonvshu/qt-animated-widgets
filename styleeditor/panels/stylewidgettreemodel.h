#pragma once

#include "../document/styledocument.h"

#include "animatedwidgets/styleeditor/api/styleeditorplugin.h"

#include <QHash>
#include <QStandardItemModel>
#include <QStringList>

class StyleWidgetTreeModel : public QStandardItemModel {
public:
    enum Role {
        CategoryRole = Qt::UserRole + 1,
        ItemIdRole,
        TypeIdRole,
        DetailRole,
        ActionEnabledRole
    };

    explicit StyleWidgetTreeModel(QObject* parent = nullptr);

    void rebuild(const QList<animatedwidgets::styleeditor::StyleEditorWidgetType>& types,
                 const QList<StyleDocumentItem>& items, const QString& filter);
    QModelIndex appendStyle(const StyleDocumentItem& style);
    bool removeStyle(const QString& id);
    QModelIndex indexForItem(const QString& id) const;

    static QString categoryName(const animatedwidgets::styleeditor::StyleEditorWidgetType& type);

private:
    struct TypeInfo {
        QString name;
        QString category;
    };

    QStandardItem* categoryItem(const QString& category) const;
    QStandardItem* insertCategory(const QString& category);
    bool keepEmptyCategory(const QString& category) const;
    static void updateCategoryCount(QStandardItem* group);

    QHash<QString, TypeInfo> m_types;
    QStringList m_categories;
    QString m_filter;
};
