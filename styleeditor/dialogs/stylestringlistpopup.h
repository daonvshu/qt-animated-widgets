#pragma once

#include "stylepopupdialog.h"
#include "ui_stylestringlistpopup.h"

#include <QStringList>

class StyleStringListPopup : public StylePopupDialog {
    Q_OBJECT

public:
    explicit StyleStringListPopup(const QString& title, const QString& hint, const QStringList& items, QWidget* parent = nullptr);

signals:
    void itemsAccepted(const QStringList& items);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void blockInputOnClose() override;

private slots:
    void on_itemsEdit_textChanged();
    void on_clearButton_clicked();
    void on_cancelButton_clicked();
    void on_acceptButton_clicked();

private:
    void createLayout();
    QStringList parsedItems() const;
    void refreshCount();

    Ui::StyleStringListPopup ui;

    QStringList m_items;
};
