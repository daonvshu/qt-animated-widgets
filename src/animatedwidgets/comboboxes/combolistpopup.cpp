#include "animatedwidgets/comboboxes/combolistpopup.h"
#include <QPersistentModelIndex>
#include "animatedwidgets/popups/popupmenurowtype.h"
#include "animatedwidgets/comboboxes/combopopupmodel.h"
#include "animatedwidgets/popups/defaultpopupmenuliststyle.h"
#include "animatedwidgets/popups/popupmenufiltermodel.h"

#include <QAbstractItemModel>
#include <QEvent>
#include <QListView>
#include <QLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

namespace animatedwidgets {

struct ComboListPopup::Private {
    ComboPopupModel* m_popupModel = nullptr;
    PopupMenuFilterModel* m_filterModel = nullptr;
    QPointer<QWidget> m_emptyWidget;
    QPointer<QLabel> m_defaultEmptyLabel;
    QString m_emptyText = ComboListPopup::tr("No results");
    QPersistentModelIndex m_root;
    int m_column = 0;
    int m_visibleRows = 0;
    int m_width = 0;
    bool m_heightUpdatePending = false;
    bool m_closing = false;
};

ComboListPopup::ComboListPopup(QWidget* parent)
    : ComboListPopup(new ComboPopupModel, parent)
{
}

ComboListPopup::ComboListPopup(ComboPopupModel* model, QWidget* parent)
    : ComboListPopup(model, parent, false)
{
}

ComboListPopup::ComboListPopup(ComboPopupModel* model, QWidget* parent, bool deferThemeInit)
    : PopupMenu(parent, true)
    , d(new Private)
{
    Q_INIT_RESOURCE(comboboxes);
    d->m_popupModel = model;
    d->m_popupModel->setParent(this);
    if (auto* style = dynamic_cast<DefaultPopupMenuListStyle*>(listStyle())) {
        style->checkedIcon = QIcon(QStringLiteral(":/animatedwidgets/comboboxes/checked.svg"));
        style->checkedIconAlignment = Qt::AlignRight;
        refreshStyle();
    }

    connect(this, &BasePopupDlg::closeRequested, this, [this] {
        // Preserve the last frame while the hide animation is running.
        d->m_closing = true;
        setUpdatesEnabled(false);
        layout()->setEnabled(false);
    });

    connect(this, &PopupMenu::itemTriggered, this, [this](const QModelIndex& index) {
        const Qt::ItemFlags flags = index.flags();
        if (!flags.testFlag(Qt::ItemIsEnabled) || !flags.testFlag(Qt::ItemIsSelectable))
            return;
        const QPersistentModelIndex source = mapToSource(index);
        if (source.isValid()) {
            QPointer<ComboListPopup> guard(this);
            emit itemChosen(source.row());
            if (guard && source.isValid())
                emit modelIndexChosen(source);
        }
    });

    if (!deferThemeInit)
        initThemeBinding();
}

ComboListPopup::~ComboListPopup() {
    d->m_closing = true;
    disconnect(this, &BasePopupDlg::closeRequested, this, nullptr);
    disconnect(this, &PopupMenu::itemTriggered, this, nullptr);
    if (auto* filter = findChild<PopupMenuFilterModel*>(QString(), Qt::FindDirectChildrenOnly))
        disconnect(filter, nullptr, this, nullptr);
}

void ComboListPopup::setItems(QAbstractItemModel* model, const QModelIndex& root, int column, int currentRow, int visibleRows, int width) {
    d->m_root = root;
    d->m_column = column;
    d->m_visibleRows = qMax(1, visibleRows);
    d->m_width = width > 0 ? qMax(80, width) : 0;
    d->m_popupModel->setSourceModel(model);
    setModel(d->m_popupModel);
    view()->setRootIndex(d->m_popupModel->mapFromSource(root));
    view()->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if (auto* list = qobject_cast<QListView*>(view()))
        list->setModelColumn(column);

    setAdaptiveHeight(d->m_width, qMax(1, visibleRows));
    setCurrentRow(currentRow);
}

void ComboListPopup::setCurrentRow(int row) {
    auto* sourceModel = d->m_popupModel->sourceModel();
    const QModelIndex source = sourceModel ? sourceModel->index(row, d->m_column, d->m_root) : QModelIndex();
    setCurrentModelIndex(source);
}

void ComboListPopup::setCurrentModelIndex(const QModelIndex& source) {
    if (d->m_closing)
        return;

    d->m_popupModel->setCurrentIndex(source);
    const QModelIndex current = mapFromSource(source);
    view()->setCurrentIndex(current);
    if (isVisible() && current.isValid())
        view()->scrollTo(current, QAbstractItemView::EnsureVisible);
}

ComboPopupModel* ComboListPopup::selectionModel() const {
    return d->m_popupModel;
}

PopupMenuFilterModel* ComboListPopup::enableFiltering() {
    if (d->m_filterModel)
        return d->m_filterModel;

    d->m_filterModel = new PopupMenuFilterModel(this);
    d->m_filterModel->setRecursiveFilteringEnabled(true);
    d->m_filterModel->setFilterKeyColumn(d->m_column);
    d->m_filterModel->setSourceModel(d->m_popupModel);
    setModel(d->m_filterModel);
    view()->setRootIndex(mapFromSource(d->m_root));
    auto* label = new QLabel(d->m_emptyText, this);
    label->setObjectName(QStringLiteral("emptyLabel"));
    label->setAlignment(Qt::AlignCenter);
    label->setMinimumHeight(64);
    d->m_defaultEmptyLabel = label;
    setEmptyWidget(label);
    updateDefaultEmptyLabelStyle();

    connect(d->m_filterModel, &QAbstractItemModel::rowsInserted, this, &ComboListPopup::scheduleFilteredLayout);
    connect(d->m_filterModel, &QAbstractItemModel::rowsRemoved, this, &ComboListPopup::scheduleFilteredLayout);
    connect(d->m_filterModel, &QAbstractItemModel::modelReset, this, &ComboListPopup::scheduleFilteredLayout);
    connect(d->m_filterModel, &QAbstractItemModel::layoutChanged, this, &ComboListPopup::scheduleFilteredLayout);
    connect(d->m_filterModel, &QAbstractItemModel::dataChanged, this, &ComboListPopup::scheduleFilteredLayout);
    updateFilteredLayout();
    return d->m_filterModel;
}

void ComboListPopup::setSearchText(const QString& text) {
    if (d->m_closing || !d->m_filterModel)
        return;
    d->m_filterModel->setSearchText(text);
    updateFilteredLayout();
}

QModelIndex ComboListPopup::mapToSource(const QModelIndex& index) const {
    return d->m_popupModel->mapToSource(d->m_filterModel ? d->m_filterModel->mapToSource(index) : index);
}

QModelIndex ComboListPopup::mapFromSource(const QModelIndex& index) const {
    const QModelIndex comboIndex = d->m_popupModel->mapFromSource(index);
    return d->m_filterModel ? d->m_filterModel->mapFromSource(comboIndex) : comboIndex;
}

void ComboListPopup::moveSelection(int direction) {
    if (direction != -1 && direction != 1)
        return;
    if (view()->isHidden())
        return;
    const int count = model()->rowCount(view()->rootIndex());
    const QModelIndex current = view()->currentIndex();
    int row = current.isValid() ? current.row() + direction : direction > 0 ? 0 : count - 1;
    for (; row >= 0 && row < count; row += direction) {
        const QModelIndex index = model()->index(row, d->m_column, view()->rootIndex());
        if (index.flags().testFlag(Qt::ItemIsEnabled) && index.flags().testFlag(Qt::ItemIsSelectable)) {
            view()->setCurrentIndex(index);
            view()->scrollTo(index, QAbstractItemView::EnsureVisible);
            return;
        }
    }
}

void ComboListPopup::triggerCurrentItem() {
    const QModelIndex index = view()->currentIndex();
    if (index.isValid() && index.flags().testFlag(Qt::ItemIsEnabled)
        && index.flags().testFlag(Qt::ItemIsSelectable))
        emit itemTriggered(index);
}

QWidget* ComboListPopup::emptyWidget() const {
    return d->m_emptyWidget;
}

void ComboListPopup::setEmptyWidget(QWidget* widget) {
    if (!widget || widget == d->m_emptyWidget || widget == this || widget == view()
        || widget == topWidget() || widget == bottomWidget() || widget->isAncestorOf(this))
        return;
    if (d->m_emptyWidget) {
        if (d->m_emptyWidget == d->m_defaultEmptyLabel)
            d->m_defaultEmptyLabel = nullptr;
        layout()->removeWidget(d->m_emptyWidget);
        d->m_emptyWidget->hide();
        d->m_emptyWidget->deleteLater();
    }
    d->m_emptyWidget = widget;
    widget->setParent(this);
    widget->ensurePolished();
    auto* box = qobject_cast<QVBoxLayout*>(layout());
    box->insertWidget(box->indexOf(view()), widget, 1);
    updateFilteredLayout();
}

void ComboListPopup::releaseEmptyWidget() {
    if (!d->m_emptyWidget)
        return;
    if (d->m_emptyWidget == d->m_defaultEmptyLabel)
        d->m_defaultEmptyLabel = nullptr;
    layout()->removeWidget(d->m_emptyWidget);
    d->m_emptyWidget->hide();
    d->m_emptyWidget = nullptr;
}

QString ComboListPopup::emptyText() const {
    return d->m_emptyText;
}

void ComboListPopup::setEmptyText(const QString& text) {
    d->m_emptyText = text;
    if (d->m_defaultEmptyLabel) {
        d->m_defaultEmptyLabel->setText(text);
        if (!d->m_defaultEmptyLabel->isHidden())
            updateFilteredLayout();
    }
}

void ComboListPopup::onStyleApplied() {
    PopupMenu::onStyleApplied();
    updateDefaultEmptyLabelStyle();
}

void ComboListPopup::updateDefaultEmptyLabelStyle() {
    if (!d->m_defaultEmptyLabel)
        return;
    const auto* style = dynamic_cast<const DefaultPopupMenuListStyle*>(listStyle());
    if (!style)
        return;
    QPalette pal = d->m_defaultEmptyLabel->palette();
    pal.setColor(QPalette::WindowText, style->itemDisabledText);
    d->m_defaultEmptyLabel->setPalette(pal);
}

bool ComboListPopup::includeListInAdaptiveHeight() const {
    return !d->m_filterModel || !view()->isHidden();
}

void ComboListPopup::scheduleFilteredLayout() {
    if (d->m_closing || d->m_heightUpdatePending)
        return;
    d->m_heightUpdatePending = true;
    QTimer::singleShot(0, this, [this] {
        d->m_heightUpdatePending = false;
        updateFilteredLayout();
    });
}

void ComboListPopup::updateFilteredLayout() {
    if (d->m_closing || !d->m_filterModel)
        return;

    const QModelIndex root = mapFromSource(d->m_root);
    view()->setRootIndex(root);
    bool hasOptions = false;
    const int rows = d->m_root.isValid() && !root.isValid() ? 0 : model()->rowCount(root);
    for (int row = 0; row < rows; ++row) {
        if (model()->index(row, d->m_column, view()->rootIndex()).data(PopupMenuItem::TypeRole).toInt() == static_cast<int>(PopupMenuRowType::Option)) {
            hasOptions = true;
            break;
        }
    }
    view()->setVisible(hasOptions);
    if (d->m_emptyWidget) {
        if (!hasOptions)
            updateDefaultEmptyLabelStyle();
        d->m_emptyWidget->setVisible(!hasOptions);
    }
    setAdaptiveHeight(d->m_width, d->m_visibleRows);
}

bool ComboListPopup::event(QEvent* event) {
    const bool handled = PopupMenu::event(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::Polish)
        updateDefaultEmptyLabelStyle();
    return handled;
}

void ComboListPopup::showEvent(QShowEvent* event) {
    PopupMenu::showEvent(event);

    // Shadow margins are expanded on show; use the final viewport size for initial scrolling.
    if (layout())
        layout()->activate();
    view()->doItemsLayout();
    view()->scrollToTop();

    const QModelIndex current = view()->currentIndex();
    if (current.isValid())
        view()->scrollTo(current, QAbstractItemView::EnsureVisible);
}

} // namespace animatedwidgets
