#pragma once

#include "ui_stylewidgettreerow.h"

#include <QPersistentModelIndex>
#include <QPointer>
#include <QWidget>

namespace animatedwidgets {
class PopupMenu;
}

class StyleWidgetTreeRow : public QWidget {
    Q_OBJECT

public:
    explicit StyleWidgetTreeRow(QWidget* parent = nullptr);

    void bind(const QModelIndex& index);
    void unbind();

signals:
    void actionRequested(QPersistentModelIndex index);
    void removeRequested(QPersistentModelIndex index);

private slots:
    void on_actionButton_clicked();

private:
    void createLayout();
    void showActionMenu();

    Ui::StyleWidgetTreeRow ui;

    QPersistentModelIndex m_index;
    QPointer<animatedwidgets::PopupMenu> m_actionMenu;
};
