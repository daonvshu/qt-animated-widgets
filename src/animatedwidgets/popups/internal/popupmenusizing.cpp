#include "animatedwidgets/popups/internal/popupmenusizing.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QLayout>
#include <QListView>
#include <QScrollBar>
#include <QStyle>
#include <QTreeView>
#include <QWidget>

namespace animatedwidgets {
namespace {

constexpr int kMaxMeasuredRows = 1024;

} // namespace

PopupMenuSizing::ViewWidthMetrics PopupMenuSizing::measureTreeViewWidth(const QTreeView& treeView,
                                                                        const QAbstractItemModel& model,
                                                                        const QModelIndex& root) {
    ViewWidthMetrics result;
    const int column = qMax(0, treeView.treePosition());
    const int rootIndent = treeView.rootIsDecorated() ? 1 : 0;
    const int indentation = qMax(0, treeView.indentation());

    QModelIndex index = model.index(0, 0, root);
    while (index.isValid() && result.visibleRows < kMaxMeasuredRows) {
        if (!treeView.isRowHidden(index.row(), index.parent())) {
            int depth = 0;
            for (QModelIndex ancestor = index.parent(); ancestor.isValid() && ancestor != root; ancestor = ancestor.parent())
                ++depth;
            const int rowWidth = (depth + rootIndent) * indentation
                + qMax(0, treeView.sizeHintForIndex(index.sibling(index.row(), column)).width());
            result.width = qMax(result.width, rowWidth);
            ++result.visibleRows;
        }
        index = treeView.indexBelow(index);
    }
    if (index.isValid())
        ++result.visibleRows;

    return result;
}

PopupMenuSizing::ViewWidthMetrics PopupMenuSizing::measureListViewWidth(const QAbstractItemView& view,
                                                                        const QListView* listView,
                                                                        const QAbstractItemModel& model,
                                                                        const QModelIndex& root,
                                                                        int maximumVisibleItems) {
    ViewWidthMetrics result;
    const int column = listView ? listView->modelColumn() : 0;
    const int spacing = listView ? 2 * qMax(0, listView->spacing()) : 0;
    const int rowCount = model.rowCount(root);

    int row = 0;
    for (; row < rowCount && result.visibleRows < kMaxMeasuredRows; ++row) {
        if (listView && listView->isRowHidden(row))
            continue;
        const int rowWidth = qMax(0, view.sizeHintForIndex(model.index(row, column, root)).width()) + spacing;
        result.width = qMax(result.width, rowWidth);
        ++result.visibleRows;
    }
    if (row < rowCount && maximumVisibleItems > 0 && result.visibleRows <= maximumVisibleItems)
        result.visibleRows = maximumVisibleItems + 1;

    return result;
}

int PopupMenuSizing::verticalScrollBarWidth(const QAbstractItemView& view, bool overlayScrollBar,
                                            int visibleRows, int maximumVisibleItems) {
    const Qt::ScrollBarPolicy policy = view.verticalScrollBarPolicy();
    const bool hasScrollBar = !overlayScrollBar
        && (policy == Qt::ScrollBarAlwaysOn
            || (policy == Qt::ScrollBarAsNeeded && maximumVisibleItems > 0 && visibleRows > maximumVisibleItems));
    if (!hasScrollBar || !view.verticalScrollBar())
        return 0;

    int scrollBarWidth = view.verticalScrollBar()->sizeHint().width();
    if (scrollBarWidth <= 0)
        scrollBarWidth = view.style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, &view);
    return qMax(0, scrollBarWidth);
}

int PopupMenuSizing::measureAuxiliaryWidgetsWidth(const QLayout* layout, const QAbstractItemView* view) {
    int width = 0;
    for (int item = 0; layout && item < layout->count(); ++item) {
        auto* widget = layout->itemAt(item)->widget();
        if (!widget || widget == view || widget->isHidden())
            continue;
        const int widgetWidth = qBound(widget->minimumWidth(),
                                       qMax(widget->minimumSizeHint().width(), widget->sizeHint().width()),
                                       widget->maximumWidth());
        width = qMax(width, widgetWidth);
    }
    return width;
}

int PopupMenuSizing::measureAdaptiveWidth(const PopupMenuSizingContext& context) {
    if (!context.view)
        return 1;

    const QMargins viewMargins = context.view->contentsMargins();
    const int horizontalMargins = context.listMargins.left() + context.listMargins.right()
        + context.bodyMargins.left() + context.bodyMargins.right();

    int contentWidth = 0;
    if (context.model) {
        const QModelIndex root = context.view->rootIndex();
        const auto* treeView = qobject_cast<const QTreeView*>(context.view);
        const auto* listView = qobject_cast<const QListView*>(context.view);
        const ViewWidthMetrics metrics = treeView
            ? measureTreeViewWidth(*treeView, *context.model, root)
            : measureListViewWidth(*context.view, listView, *context.model, root, context.maximumVisibleItems);

        const int viewWidth = metrics.width
            + verticalScrollBarWidth(*context.view, context.overlayScrollBar, metrics.visibleRows, context.maximumVisibleItems);
        contentWidth = qMax(contentWidth, viewWidth + viewMargins.left() + viewMargins.right());
    }

    contentWidth = qMax(contentWidth, measureAuxiliaryWidgetsWidth(context.layout, context.view));
    int resolvedWidth = qMax(1, contentWidth + horizontalMargins);

    if (context.screenAvailableRect.isValid()) {
        const int maxWidth = context.screenAvailableRect.width() - context.shadowMargins.left() - context.shadowMargins.right();
        if (maxWidth > 0)
            resolvedWidth = qMin(resolvedWidth, maxWidth);
    }
    return resolvedWidth;
}

int PopupMenuSizing::measureTreeViewHeight(const QTreeView& treeView, const QAbstractItemModel& model,
                                           const QModelIndex& root, int maximumVisibleItems) {
    int height = 0;
    int visibleItems = 0;
    const int column = qMax(0, treeView.treePosition());

    QModelIndex index = model.index(0, 0, root);
    while (index.isValid() && (maximumVisibleItems <= 0 || visibleItems < maximumVisibleItems)) {
        if (!treeView.isRowHidden(index.row(), index.parent())) {
            height += qMax(0, treeView.sizeHintForIndex(index.sibling(index.row(), column)).height());
            ++visibleItems;
        }
        index = treeView.indexBelow(index);
    }
    return height;
}

int PopupMenuSizing::measureListViewHeight(const QAbstractItemView& view, const QListView* listView,
                                           const QAbstractItemModel& model, const QModelIndex& root,
                                           int maximumVisibleItems) {
    int height = 0;
    int visibleItems = 0;
    const int rowCount = model.rowCount(root);

    for (int row = 0; row < rowCount; ++row) {
        if (listView && listView->isRowHidden(row))
            continue;
        if (maximumVisibleItems > 0 && visibleItems >= maximumVisibleItems)
            break;
        height += qMax(0, view.sizeHintForRow(row));
        if (listView)
            height += 2 * qMax(0, listView->spacing());
        ++visibleItems;
    }
    return height;
}

int PopupMenuSizing::measureAuxiliaryWidgetsHeight(const QLayout* layout, const QAbstractItemView* view, int availableWidth) {
    int height = 0;
    for (int item = 0; layout && item < layout->count(); ++item) {
        auto* widget = layout->itemAt(item)->widget();
        if (!widget || widget == view || widget->isHidden())
            continue;
        const int hint = widget->hasHeightForWidth() ? widget->heightForWidth(availableWidth) : widget->sizeHint().height();
        height += qBound(widget->minimumHeight(), qMax(widget->minimumSizeHint().height(), hint), widget->maximumHeight());
        height += qMax(0, layout->spacing());
    }
    return height;
}

int PopupMenuSizing::measureAdaptiveHeight(const PopupMenuSizingContext& context, int resolvedWidth) {
    if (!context.view)
        return 1;

    int height = 0;
    if (context.model) {
        const QModelIndex root = context.view->rootIndex();
        const auto* treeView = qobject_cast<const QTreeView*>(context.view);
        const auto* listView = qobject_cast<const QListView*>(context.view);
        height = treeView
            ? measureTreeViewHeight(*treeView, *context.model, root, context.maximumVisibleItems)
            : measureListViewHeight(*context.view, listView, *context.model, root, context.maximumVisibleItems);
    }

    const QMargins viewMargins = context.view->contentsMargins();
    height += context.listMargins.top() + context.listMargins.bottom()
        + context.bodyMargins.top() + context.bodyMargins.bottom()
        + viewMargins.top() + viewMargins.bottom();

    const int horizontalMargins = context.listMargins.left() + context.listMargins.right()
        + context.bodyMargins.left() + context.bodyMargins.right();
    const int availableWidth = qMax(1, resolvedWidth - horizontalMargins);
    height += measureAuxiliaryWidgetsHeight(context.layout, context.view, availableWidth);
    return qMax(1, height);
}

} // namespace animatedwidgets
