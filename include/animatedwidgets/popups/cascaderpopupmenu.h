#pragma once

#include "animatedwidgets/comboboxes/combolistpopup.h"

#include <QScopedPointer>

namespace animatedwidgets {

class CascaderColumnView;

class CascaderPopupMenu : public ComboListPopup {
    Q_OBJECT

public:
    explicit CascaderPopupMenu(QWidget* parent = nullptr);
    ~CascaderPopupMenu() override;

    CascaderColumnView* columnView() const;
    void setLeafOnly(bool enabled);
    void setColumnWidth(int width);
    void setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) override;
    void setAdaptiveHeight(int width, int maximumVisibleItems = 0) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    WidgetThemeSpec buildSurfaceWidgetSpec() const override;
    void onStyleApplied() override;
    void showEvent(QShowEvent* event) override;
    void applyScrollBarStyle() override;

private:
    void configureColumn(QAbstractItemView* column);
    void updateColumnLayout();
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets
