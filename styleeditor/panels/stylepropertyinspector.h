#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"
#include "../document/styleresourceentry.h"
#include "../document/styleresourcesettings.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>

class ColorPickerDialog;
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

signals:
    void valueEdited(const QString& name, const QVariant& value);
    void dialogRequested(StylePopupDialog* dialog);
    void resourceSettingsEdited(const StyleResourceSettings& settings);

private:
    QString previewPathForProperty(const animatedwidgets::styleeditor::StyleProperty& property) const;
    void changeValue(const QString& name, const QVariant& value);
    void showColorPopup(const QString& name, const QColor& color, quint64 generation);
    void showIconPopup(const QString& name, const QString& reference, quint64 generation);
    void showStringListPopup(const QString& name, const QString& label, const QString& description, const QStringList& items, quint64 generation);
    void showSurfaceFillPopup(const QString& name, const QString& label, const QString& css, quint64 generation);

    viv::VirtualTreeView* m_tree = nullptr;
    StylePropertyTreeModel* m_model = nullptr;
    StylePropertyTreeAdapter* m_adapter = nullptr;

    QPointer<ColorPickerDialog> m_colorPopup;
    QPointer<StyleIconResourcePopup> m_iconPopup;
    QPointer<StyleStringListPopup> m_stringListPopup;
    QPointer<StyleSurfaceFillPopup> m_surfaceFillPopup;
    StyleResourceSettings m_resources;
    QList<StyleResourceEntry> m_resourceEntries;
    QSet<QString> m_collapsedGroups;
    quint64 m_generation = 0;
};
