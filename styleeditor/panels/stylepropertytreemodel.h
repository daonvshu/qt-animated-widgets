#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"

#include <QHash>
#include <QList>
#include <QPair>
#include <QPersistentModelIndex>
#include <QStandardItemModel>
#include <QStringList>

#include <functional>

class StylePropertyTreeModel : public QStandardItemModel {
public:
    enum class RowKind {
        Group,
        Property,
        EffectItem,
        AddEffect
    };

    struct EffectDefinition {
        QString id;
        QString title;
        QString enabledProperty;
        QStringList propertyNames;
        QStringList paramPropertyNames;
    };

    enum Role {
        GroupNameRole = Qt::UserRole + 1,
        PropertyNameRole,
        PropertyIndexRole,
        EnabledRole,
        IconPreviewPathRole,
        RowKindRole,
        EffectIdRole
    };

    explicit StylePropertyTreeModel(QObject* parent = nullptr);

    void rebuild(const QList<animatedwidgets::styleeditor::StyleProperty>& properties,
                 const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    bool updatePropertyValue(const QString& name, const QVariant& value, const QString& iconPreviewPath);
    bool updatePropertyValues(const QList<QPair<QString, QVariant>>& changes,
                              const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver,
                              bool force = false);
    bool updateValues(const QList<animatedwidgets::styleeditor::StyleProperty>& properties,
                      const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    void updateIconPreviews(const std::function<QString(const animatedwidgets::styleeditor::StyleProperty&)>& previewResolver);
    void refreshEnabledStates();

    void setPreviewingEffectId(const QString& effectId);
    QString previewingEffectId() const;

    const QList<animatedwidgets::styleeditor::StyleProperty>& properties() const;
    const animatedwidgets::styleeditor::StyleProperty* propertyForIndex(const QModelIndex& index) const;
    const animatedwidgets::styleeditor::StyleProperty* propertyByName(const QString& name) const;
    QModelIndex indexForProperty(const QString& name) const;
    bool isPropertyEnabled(const QString& name) const;

    RowKind rowKind(const QModelIndex& index) const;
    const QList<EffectDefinition>& effects() const;
    const EffectDefinition* effectById(const QString& effectId) const;
    QList<EffectDefinition> availableEffects() const;
    bool isEffectActive(const QString& effectId) const;
    QList<animatedwidgets::styleeditor::StyleProperty> effectParameters(const QString& effectId) const;

private:
    void syncEffectsGroupRows();

    QList<animatedwidgets::styleeditor::StyleProperty> m_properties;
    QHash<QString, int> m_propertyPositions;
    QHash<QString, QPersistentModelIndex> m_propertyIndexes;

    QList<EffectDefinition> m_effects;
    QHash<QString, int> m_effectPositions;
    QPersistentModelIndex m_effectsGroupIndex;
    QString m_previewingEffectId;
};
