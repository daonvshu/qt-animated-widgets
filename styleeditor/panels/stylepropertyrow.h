#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"
#include "animatedwidgets/buttons/borderedbutton.h"
#include "ui_stylepropertyrow.h"

#include <functional>

class StylePropertyRow : public QWidget {
    Q_OBJECT

public:
    explicit StylePropertyRow(animatedwidgets::styleeditor::StylePropertyType type, QWidget* parent = nullptr);

    void bind(const animatedwidgets::styleeditor::StyleProperty& property, const QString& iconPreviewPath, bool enabled);
    void unbind();
    void setAutomaticColorBackground(const QColor& color);

    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void valueEdited(const QString& propertyName, const QVariant& value);
    void colorRequested(const QString& propertyName, const QColor& color);
    void iconRequested(const QString& propertyName, const QString& reference);
    void stringListRequested(const QString& propertyName, const QString& label, const QString& description, const QStringList& items);
    void surfaceFillRequested(const QString& propertyName, const QString& label, const QString& css);
    void resetRequested(const QString& propertyName);

private slots:
    void on_resetButton_clicked();

private:
    void createLayout();
    int baseRowHeight() const;
    int labelWidthForRowWidth(int rowWidth) const;
    void refreshColor(bool immediate = false);
    void setIconPreview(const QString& previewPath);
    void refreshStringList();
    void refreshSurfaceFill(const QString& previewPath, bool immediate = false);

    Ui::StylePropertyRow ui;

    animatedwidgets::styleeditor::StylePropertyType m_type;
    animatedwidgets::styleeditor::StyleProperty m_property;
    QString m_propertyName;
    std::function<void(const animatedwidgets::styleeditor::StyleProperty&, bool)> m_bindEditor;
    animatedwidgets::BorderedButton* m_colorButton = nullptr;
    animatedwidgets::BorderedButton* m_iconButton = nullptr;
    animatedwidgets::BorderedButton* m_listButton = nullptr;
    animatedwidgets::BorderedButton* m_fillButton = nullptr;
    QString m_fillPreviewPath;
    QColor m_automaticColorBackground;
    bool m_binding = false;
};
