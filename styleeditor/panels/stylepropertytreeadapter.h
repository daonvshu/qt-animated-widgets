#pragma once

#include <virtualitemviews/widgetadapter.h>

#include <QColor>
#include <QObject>
#include <QVariant>

class StylePropertyTreeModel;

class StylePropertyTreeAdapter : public QObject, public viv::WidgetAdapter {
    Q_OBJECT

public:
    explicit StylePropertyTreeAdapter(const StylePropertyTreeModel* model, QObject* parent = nullptr);

    viv::WidgetType widgetType(const QModelIndex& index) const override;
    QWidget* createWidget(viv::WidgetType type, QWidget* parent) override;
    void bindWidget(viv::WidgetType type, QWidget* widget, const QModelIndex& index) override;
    void unbindWidget(viv::WidgetType type, QWidget* widget, const QModelIndex& index) override;
    QSize estimatedSize(viv::WidgetType type, const QModelIndex& index) const override;

signals:
    void valueEdited(const QString& name, const QVariant& value);
    void colorRequested(const QString& name, const QColor& color);
    void iconRequested(const QString& name, const QString& reference);
    void stringListRequested(const QString& name, const QString& label, const QString& description, const QStringList& items);
    void surfaceFillRequested(const QString& name, const QString& label, const QString& css);
    void resetRequested(const QString& name);
    void effectAddRequested();
    void effectSettingsRequested(const QString& effectId);
    void effectRemoveRequested(const QString& effectId);

private:
    const StylePropertyTreeModel* m_model = nullptr;
};
