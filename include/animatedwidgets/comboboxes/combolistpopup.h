#pragma once

#include "animatedwidgets/popups/popupmenu.h"

#include <QScopedPointer>
#include <QModelIndex>

class QAbstractItemModel;

namespace animatedwidgets {

class ComboPopupModel;
class PopupMenuFilterModel;

class ComboListPopup : public PopupMenu {
    Q_OBJECT

public:
    explicit ComboListPopup(QWidget* parent = nullptr);
    ~ComboListPopup() override;
    virtual void setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width);
    void setCurrentRow(int row);
    void setCurrentModelIndex(const QModelIndex& index);
    PopupMenuFilterModel* enableFiltering();
    void setSearchText(const QString& text);
    virtual void moveSelection(int direction);
    virtual void triggerCurrentItem();
    QWidget* emptyWidget() const;
    void setEmptyWidget(QWidget* widget);
    void releaseEmptyWidget();

signals:
    void itemChosen(int row);
    void modelIndexChosen(const QModelIndex& index);

protected:
    ComboListPopup(ComboPopupModel* model, QWidget* parent);
    void showEvent(QShowEvent* event) override;
    bool includeListInAdaptiveHeight() const override;
    ComboPopupModel* selectionModel() const;
    QModelIndex mapToSource(const QModelIndex& index) const;
    QModelIndex mapFromSource(const QModelIndex& index) const;

private:

    void updateFilteredLayout();
    void scheduleFilteredLayout();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
