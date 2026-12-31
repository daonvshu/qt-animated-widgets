#pragma once

#include "workspacepage.h"
#include "ui_thememanagerpage.h"

#include <QJsonObject>
#include <QPointer>

class StylePluginRegistry;

class ThemeManagerPage : public WorkspacePage {
    Q_OBJECT

public:
    Q_INVOKABLE explicit ThemeManagerPage(const QVariant& data, QWidget* parent = nullptr);

    void setTheme(const QString& theme);
    void loadDocument(const StyleDocument& document) override;
    void collectDocument(StyleDocument& document) const override;

signals:
    void themeRequested(const QString& theme);

private slots:
    void on_themeCombo_activated(int index);
    void on_themeJson_textChanged();
    void on_importButton_clicked();
    void on_applyButton_clicked();
    void on_clearButton_clicked();

private:
    void createLayout();
    void showTheme(const QString& draft = {});
    void applyJson(const QByteArray& bytes);

    QPointer<StylePluginRegistry> m_registry;
    QJsonObject m_theme;
    QString m_draft;

    Ui::ThemeManagerPage ui;
};

Q_DECLARE_METATYPE(ThemeManagerPage*)
