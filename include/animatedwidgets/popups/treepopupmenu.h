#pragma once

#include "animatedwidgets/comboboxes/combolistpopup.h"

#include <QScopedPointer>

class QTreeView;

namespace animatedwidgets {

class IconLineEdit;

class TreePopupMenu : public ComboListPopup {
    Q_OBJECT

public:
    explicit TreePopupMenu(QWidget* parent = nullptr);
    ~TreePopupMenu() override;

    QTreeView* treeView() const;
    IconLineEdit* searchEditor() const;
    void setIconHint(bool enabled) override;

    bool leafOnly() const;
    void setLeafOnly(bool enabled);
    bool searchable() const;
    void setSearchable(bool enabled);

    void setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) override;
    void setAdaptiveHeight(int width, int maximumVisibleItems = 0) override;
    void moveSelection(int direction) override;
    void triggerCurrentItem() override;
    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    void showEvent(QShowEvent* event) override;

private:
    void updateTreeLayout();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
