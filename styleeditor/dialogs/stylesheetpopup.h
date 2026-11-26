#pragma once

#include "stylepopupdialog.h"
#include "ui_stylesheetpopup.h"

class StyleSheetPopup : public StylePopupDialog {
    Q_OBJECT

public:
    explicit StyleSheetPopup(const QString& styleName, const QString& styleSheet, QWidget* parent = nullptr);

signals:
    void styleSheetEdited(const QString& styleSheet);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void blockInputOnClose() override;

private slots:
    void on_closeButton_clicked();

private:
    void createEditor(const QString& styleSheet);

    Ui::StyleSheetPopup ui;

    QPoint m_dragOffset;
    bool m_dragging = false;
};
