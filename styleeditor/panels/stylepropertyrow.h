#pragma once

#include "animatedwidgets/styleeditor/api/styleproperty.h"
#include "animatedwidgets/buttons/borderedbutton.h"
#include "ui_stylepropertyrow.h"

#include <functional>

class StylePropertyRow : public QWidget {
    Q_OBJECT

public:
    explicit StylePropertyRow(const animatedwidgets::styleeditor::StyleProperty& property, QWidget* parent = nullptr);
    void setValue(const QVariant& value, const QString& iconPreviewPath);
    void setColor(const QColor& color);
    void setIconReference(const QString& reference, const QString& previewPath);
    void setIconPreview(const QString& previewPath);
    void setAutomaticColorBackground(const QColor& color);
    int baseRowHeight() const;
    int rowHeight() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void valueEdited(const QVariant& value);
    void colorRequested(const QColor& color);
    void iconRequested(const QString& reference);
    void resetRequested();
    void rowHeightChanged(int height);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void on_resetButton_clicked();

private:
    void createLayout();
    void scheduleRowHeightUpdate();
    void refreshColor();

    Ui::StylePropertyRow ui;

    animatedwidgets::styleeditor::StyleProperty m_property;
    std::function<void(const QVariant&)> m_setEditorValue;
    animatedwidgets::BorderedButton* m_colorButton = nullptr;
    animatedwidgets::BorderedButton* m_iconButton = nullptr;
    QColor m_automaticColorBackground;
};
