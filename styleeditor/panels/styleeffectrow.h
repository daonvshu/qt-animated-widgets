#pragma once

#include "ui_styleeffectrow.h"

#include <QWidget>

class StyleEffectRow : public QWidget {
    Q_OBJECT

public:
    explicit StyleEffectRow(QWidget* parent = nullptr);

    void bind(const QString& effectId, const QString& title);
    void unbind();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void settingsRequested(const QString& effectId);
    void removeRequested(const QString& effectId);

private slots:
    void on_settingsButton_clicked();
    void on_removeButton_clicked();

private:
    void createLayout();

    Ui::StyleEffectRow ui;
    QString m_effectId;
};
