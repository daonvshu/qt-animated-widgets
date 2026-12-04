#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"

#include <QHash>
#include <QList>
#include <QPersistentModelIndex>
#include <QStandardItemModel>

#include <functional>

class StylePropertyTreeModel : public QStandardItemModel {
public:
    enum Role {
        GroupNameRole = Qt::UserRole + 1,
        PropertyNameRole,
        PropertyIndexRole,
        EnabledRole,
        IconPreviewPathRole
    };

    explicit StylePropertyTreeModel(QObject* parent = nullptr);

    void rebuild(const QList<animatedwidgets::styleeditor::StyleProperty>& properties,
                 const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    bool updatePropertyValue(const QString& name, const QVariant& value, const QString& iconPreviewPath);
    bool updateValues(const QList<animatedwidgets::styleeditor::StyleProperty>& properties,
                      const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    void updateIconPreviews(const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    void refreshEnabledStates();

    const QList<animatedwidgets::styleeditor::StyleProperty>& properties() const;
    const animatedwidgets::styleeditor::StyleProperty* propertyForIndex(const QModelIndex& index) const;
    const animatedwidgets::styleeditor::StyleProperty* propertyByName(const QString& name) const;
    QModelIndex indexForProperty(const QString& name) const;
    bool isPropertyEnabled(const QString& name) const;

private:
    QList<animatedwidgets::styleeditor::StyleProperty> m_properties;
    QHash<QString, int> m_propertyPositions;
    QHash<QString, QPersistentModelIndex> m_propertyIndexes;
};
