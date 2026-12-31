#pragma once

#include "workspacepage.h"
#include "ui_exportprojectpage.h"

#include <QJsonObject>

class ExportProjectPage : public WorkspacePage {
    Q_OBJECT

public:
    Q_INVOKABLE explicit ExportProjectPage(const QVariant& data, QWidget* parent = nullptr);
    void loadDocument(const StyleDocument& document) override;
    void setEditorTheme(const QString& name);

private slots:
    void on_copyButton_clicked();
    void on_saveButton_clicked();

private:
    void createLayout();

    Ui::ExportProjectPage ui;
    QJsonObject m_theme;
    QString m_editorTheme;
    QString m_documentPath;
    bool m_followEditor = true;
};

Q_DECLARE_METATYPE(ExportProjectPage*)
