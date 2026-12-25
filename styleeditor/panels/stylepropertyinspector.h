#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"
#include "../document/styleresourceentry.h"
#include "../document/styleresourcesettings.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QSet>

class ColorPickerDialog;
class StyleEffectPopup;
class StyleIconResourcePopup;
class StylePopupDialog;
class StylePropertyTreeAdapter;
class StylePropertyTreeModel;
class StyleStringListPopup;
class StyleSurfaceFillPopup;

namespace viv {
class VirtualTreeView;
}

class StylePropertyInspector : public QObject {
    Q_OBJECT

public:
    explicit StylePropertyInspector(viv::VirtualTreeView* tree, QObject* parent = nullptr);

    void setProperties(const QList<animatedwidgets::styleeditor::StyleProperty>& properties);
    void updateValues(const QList<animatedwidgets::styleeditor::StyleProperty>& properties);
    void clear();
    void setResourceSettings(const StyleResourceSettings& settings);
    void dismissEffectPopup();

signals:
    void valueEdited(const QString& name, const QVariant& value);
    void valuesEdited(const QList<QPair<QString, QVariant>>& changes);
    void effectPreviewChanged(const QList<QPair<QString, QVariant>>& previewOverrides);
    void dialogRequested(StylePopupDialog* dialog);
    void resourceSettingsEdited(const StyleResourceSettings& settings);

private:
    QString previewPathForProperty(const animatedwidgets::styleeditor::StyleProperty& property) const;
    void changeValue(const QString& name, const QVariant& value);
    void changeValues(const QList<QPair<QString, QVariant>>& changes, bool force = false);
    QList<QPair<QString, QVariant>> effectResetChanges(const QString& effectId, bool disableEffect) const;
    QList<QPair<QString, QVariant>> effectPropertySnapshot(const QString& effectId) const;
    void captureAddOriginals(const QString& effectId);
    void restoreAddOriginals();
    void updateLocalPreviewValues(const QList<QPair<QString, QVariant>>& changes, const QString& activeEffectId);
    void closeEffectPopupSilently();
    void showAddEffectPopup(quint64 generation);
    void showEditEffectPopup(const QString& effectId, quint64 generation);
    void removeEffect(const QString& effectId);
    void showColorPopup(const QString& name, const QColor& color, quint64 generation);
    void showIconPopup(const QString& name, const QString& reference, quint64 generation);
    void showStringListPopup(const QString& name, const QString& label, const QString& description, const QStringList& items, quint64 generation);
    void showSurfaceFillPopup(const QString& name, const QString& label, const QString& css, quint64 generation);

    viv::VirtualTreeView* m_tree = nullptr;
    StylePropertyTreeModel* m_model = nullptr;
    StylePropertyTreeAdapter* m_adapter = nullptr;

    QPointer<ColorPickerDialog> m_colorPopup;
    QPointer<StyleEffectPopup> m_effectPopup;
    QPointer<StyleIconResourcePopup> m_iconPopup;
    QPointer<StyleStringListPopup> m_stringListPopup;
    QPointer<StyleSurfaceFillPopup> m_surfaceFillPopup;
    StyleResourceSettings m_resources;
    QList<StyleResourceEntry> m_resourceEntries;
    QSet<QString> m_collapsedGroups;
    QHash<QString, QList<QPair<QString, QVariant>>> m_addOriginals;
    quint64 m_generation = 0;
};
