#pragma once

#include <QMargins>
#include <QRect>

class QAbstractItemModel;
class QAbstractItemView;
class QLayout;
class QListView;
class QModelIndex;
class QTreeView;

namespace animatedwidgets {

struct PopupMenuSizingContext {
    QAbstractItemView* view = nullptr;
    QAbstractItemModel* model = nullptr;
    QLayout* layout = nullptr;
    QMargins listMargins;
    QMargins bodyMargins;
    QMargins shadowMargins;
    QRect screenAvailableRect;
    bool overlayScrollBar = false;
    int maximumVisibleItems = 0;
};

class PopupMenuSizing final {
public:
    static int measureAdaptiveWidth(const PopupMenuSizingContext& context);
    static int measureAdaptiveHeight(const PopupMenuSizingContext& context, int resolvedWidth);

private:
    struct ViewWidthMetrics {
        int width = 0;
        int visibleRows = 0;
    };

    static ViewWidthMetrics measureTreeViewWidth(const QTreeView& treeView, const QAbstractItemModel& model,
                                                 const QModelIndex& root);
    static ViewWidthMetrics measureListViewWidth(const QAbstractItemView& view, const QListView* listView,
                                                 const QAbstractItemModel& model, const QModelIndex& root,
                                                 int maximumVisibleItems);
    static int verticalScrollBarWidth(const QAbstractItemView& view, bool overlayScrollBar,
                                      int visibleRows, int maximumVisibleItems);
    static int measureAuxiliaryWidgetsWidth(const QLayout* layout, const QAbstractItemView* view);
    static int measureTreeViewHeight(const QTreeView& treeView, const QAbstractItemModel& model,
                                     const QModelIndex& root, int maximumVisibleItems);
    static int measureListViewHeight(const QAbstractItemView& view, const QListView* listView,
                                     const QAbstractItemModel& model, const QModelIndex& root,
                                     int maximumVisibleItems);
    static int measureAuxiliaryWidgetsHeight(const QLayout* layout, const QAbstractItemView* view, int availableWidth);
};

} // namespace animatedwidgets
