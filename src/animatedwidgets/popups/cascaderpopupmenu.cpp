#include "animatedwidgets/popups/cascaderpopupmenu.h"
#include <QPersistentModelIndex>

#include "animatedwidgets/comboboxes/internal/treepopupmodel.h"
#include "animatedwidgets/popups/cascadercolumnview.h"
#include "animatedwidgets/popups/internal/cascaderitemdelegate.h"
#include "animatedwidgets/scrollbars/overlayscrollbar.h"
#include "animatedwidgets/popups/ipopupmenustyle.h"
#include "animatedwidgets/popups/popupmenuliststyle.h"
#include "animatedwidgets/style/styleresolverv2.h"
#include "animatedwidgets/theme/themebinding.h"
#include "animatedwidgets/utils/treemodelutils.h"

#include <QKeyEvent>
#include <QLayout>
#include <QListView>
#include <QScrollBar>

namespace animatedwidgets {

struct CascaderPopupMenu::Private {
    CascaderColumnView* m_columns = nullptr;
    QPersistentModelIndex m_lastTriggeredIndex;
    int m_columnWidth = 180;
    int m_popupWidth = 560;
    int m_maximumVisibleItems = 8;
    bool m_closing = false;
    bool m_updatingLayout = false;
};

CascaderPopupMenu::CascaderPopupMenu(QWidget* parent)
    : ComboListPopup(new TreePopupModel, parent, true)
    , d(new Private)
{
    d->m_columns = new CascaderColumnView(this);
    setView(d->m_columns);
    setItemDelegate(new CascaderItemDelegate(this));
    setAutoClose(false);
    disconnect(d->m_columns, &QAbstractItemView::clicked, this, nullptr);

    connect(d->m_columns, &CascaderColumnView::columnCreated, this, [this](QAbstractItemView* column) {
        configureColumn(column);
        OverlayScrollBar::installOn(*column, Qt::Vertical);
        applyScrollBarStyleTo(*column);
    });
    connect(d->m_columns, &CascaderColumnView::columnsChanged, this, &CascaderPopupMenu::updateColumnLayout);
    connect(d->m_columns, &CascaderColumnView::columnTriggered, this, [this](const QModelIndex& index) {
        if (d->m_closing || !index.flags().testFlag(Qt::ItemIsEnabled))
            return;

        const bool repeated = d->m_lastTriggeredIndex == index;
        d->m_lastTriggeredIndex = index;
        if (!TreeModelUtils::isLeaf(index) && !repeated)
            return;

        if (index.flags().testFlag(Qt::ItemIsSelectable))
            emit itemTriggered(index);
    });
    connect(d->m_columns, &CascaderColumnView::dismissRequested, this, &QWidget::close);
    connect(this, &BasePopupDlg::closeRequested, this, [this] { d->m_closing = true; });
    initThemeBinding();
}

CascaderPopupMenu::~CascaderPopupMenu() {
    d->m_closing = true;
    // Detach the model before QObject destroys child models ahead of child views.
    disconnect(d->m_columns, nullptr, this, nullptr);
    PopupMenu::setModel(nullptr);
}

CascaderColumnView* CascaderPopupMenu::columnView() const {
    return d->m_columns;
}

void CascaderPopupMenu::setLeafOnly(bool enabled) {
    static_cast<TreePopupModel*>(selectionModel())->setLeafOnly(enabled);
}

void CascaderPopupMenu::setColumnWidth(int width) {
    d->m_columnWidth = qMax(80, width);
    d->m_columns->setColumnWidth(d->m_columnWidth);
    updateColumnLayout();
}

WidgetThemeSpec CascaderPopupMenu::buildSurfaceWidgetSpec() const {
    WidgetThemeSpec spec = PopupMenu::buildSurfaceWidgetSpec();
    spec.typeChain = QStringList{
        QStringLiteral("CascaderPopupMenu"),
        QStringLiteral("PopupMenu"),
        QStringLiteral("Popup"),
        QStringLiteral("ShadowWidget")
    };
    spec.semanticBindings = StyleResolverV2::standardPopupBindings(QStringLiteral("CascaderPopupMenu"));
    return spec;
}

void CascaderPopupMenu::onStyleApplied() {
    ComboListPopup::onStyleApplied();
    if (!d || !d->m_columns || !listStyle())
        return;
    listStyle()->apply(d->m_columns);
    for (auto* column : d->m_columns->columns())
        configureColumn(column);
}

void CascaderPopupMenu::configureColumn(QAbstractItemView* column) {
    column->setItemDelegate(itemDelegate());
    listStyle()->apply(column);
}

void CascaderPopupMenu::applyScrollBarStyle() {
    PopupMenu::applyScrollBarStyle();
    for (auto* column : d->m_columns->columns())
        applyScrollBarStyleTo(*column);
}

void CascaderPopupMenu::setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) {
    d->m_popupWidth = width > 0 ? width : 0;
    d->m_maximumVisibleItems = visibleRows;
    ComboListPopup::setItems(model, root, column, currentRow, visibleRows, width);
}

void CascaderPopupMenu::updateColumnLayout() {
    if (d->m_lastTriggeredIndex != d->m_columns->currentIndex())
        d->m_lastTriggeredIndex = QModelIndex();
    setAdaptiveHeight(d->m_popupWidth, d->m_maximumVisibleItems);
}

void CascaderPopupMenu::setAdaptiveHeight(int width, int maximumVisibleItems) {
    if (d->m_closing || d->m_updatingLayout)
        return;
    if (!ensureThemeCurrent(true))
        return;
    d->m_updatingLayout = true;
    d->m_popupWidth = width > 0 ? width : 0;
    d->m_maximumVisibleItems = maximumVisibleItems;
    const QSize previousSize = size();

    ensureShadowSizeExpanded();
    ensurePolished();
    d->m_columns->setColumnWidth(d->m_columnWidth);
    if (auto* delegate = qobject_cast<CascaderItemDelegate*>(itemDelegate()))
        delegate->setPathEndIndex(d->m_columns->currentIndex());
    listStyle()->apply(d->m_columns);
    for (auto* column : d->m_columns->columns())
        configureColumn(column);

    const QMargins margins = layout()->contentsMargins() + popupStyle()->margins() + d->m_columns->contentsMargins();
    int resolvedWidth = d->m_popupWidth;
    if (resolvedWidth <= 0) {
        resolvedWidth = qMax(1, d->m_columns->contentWidth() + margins.left() + margins.right());
        const QRect available = screenAvailableRectForPlacement();
        if (available.isValid()) {
            const QMargins shadow = shadowMargins();
            const int maxWidth = available.width() - shadow.left() - shadow.right();
            if (maxWidth > 0)
                resolvedWidth = qMin(resolvedWidth, maxWidth);
        }
    }
    setContentFixedWidth(qMax(1, resolvedWidth));

    int height = 1;
    for (const QModelIndex& root : d->m_columns->columnRoots()) {
        if (!model())
            break;
        int columnHeight = 0;
        const int rows = model()->rowCount(root);
        const int count = maximumVisibleItems > 0 ? qMin(rows, maximumVisibleItems) : rows;
        for (int row = 0; row < count; ++row)
            columnHeight += qMax(0, d->m_columns->sizeHintForIndex(model()->index(row, 0, root)).height());
        height = qMax(height, columnHeight);
    }

    if (layout())
        layout()->activate();
    if (d->m_columns->contentWidth() > d->m_columns->viewport()->width())
        height += d->m_columns->horizontalScrollBar()->sizeHint().height();
    setContentFixedHeight(height + margins.top() + margins.bottom());
    if (layout())
        layout()->activate();
    d->m_updatingLayout = false;

    // Resizing an upward popup must keep its bottom edge attached to the owner.
    if (isVisible() && size() != previousSize)
        updatePopupPlacement();
}

bool CascaderPopupMenu::eventFilter(QObject* watched, QEvent* event) {
    if (watched == d->m_columns && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Right || key == Qt::Key_Left)
            return false;
    }
    return ComboListPopup::eventFilter(watched, event);
}

void CascaderPopupMenu::showEvent(QShowEvent* event) {
    const QModelIndex current = d->m_columns->currentIndex();
    d->m_lastTriggeredIndex = current.data(Qt::CheckStateRole).toInt() == Qt::Checked ? current : QModelIndex();
    updateColumnLayout();
    ComboListPopup::showEvent(event);
}

} // namespace animatedwidgets
