#include "animatedwidgets/comboboxes/hierarchicalcombobox.h"
#include <QPersistentModelIndex>

#include "animatedwidgets/comboboxes/combolistpopup.h"
#include "animatedwidgets/utils/treemodelutils.h"

namespace animatedwidgets {

struct HierarchicalComboBox::Private {
    QPersistentModelIndex m_treeRoot;
    QPersistentModelIndex m_lastSelection;
    QString m_pathSeparator = QStringLiteral(" / ");
    bool m_leafOnly = true;
    bool m_showFullPath = false;
    bool m_changingSelection = false;
    bool m_hadSelection = false;
};

HierarchicalComboBox::HierarchicalComboBox(QWidget* parent)
    : HierarchicalComboBox(InitMode::Standalone, parent)
{
}

HierarchicalComboBox::HierarchicalComboBox(InitMode initMode, QWidget* parent)
    : ComboBox(initMode, parent)
    , d(new Private)
{
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (d->m_changingSelection)
            return;
        const QModelIndex index = currentModelIndex();
        if (index.isValid() && !TreeModelUtils::isSelectable(index, d->m_leafOnly)) {
            setCurrentIndex(-1);
            return;
        }
        notifySelection();
    });
}

HierarchicalComboBox::~HierarchicalComboBox() = default;

void HierarchicalComboBox::setModel(QAbstractItemModel* model) {
    if (!model || model == this->model())
        return;
    hidePopup();
    d->m_treeRoot = QModelIndex();
    d->m_changingSelection = true;
    QComboBox::setModel(model);
    setRootModelIndex(QModelIndex());
    setCurrentIndex(-1);
    d->m_changingSelection = false;
    notifySelection();
}

QModelIndex HierarchicalComboBox::treeRootIndex() const {
    return d->m_treeRoot;
}

void HierarchicalComboBox::setTreeRootIndex(const QModelIndex& index) {
    if ((index.isValid() && (index.model() != model() || index.column() != 0)) || d->m_treeRoot == index)
        return;
    hidePopup();
    d->m_treeRoot = index;
    if (!TreeModelUtils::belongsToRoot(currentModelIndex(), index))
        setCurrentModelIndex(QModelIndex());
}

QModelIndex HierarchicalComboBox::currentModelIndex() const {
    return model()->index(currentIndex(), modelColumn(), rootModelIndex());
}

void HierarchicalComboBox::setCurrentModelIndex(const QModelIndex& index) {
    if (index.isValid() && (index.model() != model() || index.column() != modelColumn()
        || !TreeModelUtils::belongsToRoot(index, d->m_treeRoot) || !TreeModelUtils::isSelectable(index, d->m_leafOnly)))
        return;
    d->m_changingSelection = true;
    // The native combo stores a row relative to its root; preserve the full tree root separately.
    setRootModelIndex(index.isValid() ? index.parent() : QModelIndex(d->m_treeRoot));
    setCurrentIndex(index.isValid() ? index.row() : -1);
    d->m_changingSelection = false;
    QPointer<HierarchicalComboBox> guard(this);
    notifySelection();
    if (!guard)
        return;
    if (auto* popup = currentPopup())
        popup->setCurrentModelIndex(index);
}

QList<QModelIndex> HierarchicalComboBox::currentPath() const {
    return TreeModelUtils::path(currentModelIndex(), d->m_treeRoot);
}

QStringList HierarchicalComboBox::currentPathTexts() const {
    QStringList texts;
    for (const QModelIndex& index : currentPath())
        texts.append(index.sibling(index.row(), modelColumn()).data().toString());
    return texts;
}

bool HierarchicalComboBox::leafOnly() const {
    return d->m_leafOnly;
}

void HierarchicalComboBox::setLeafOnly(bool enabled) {
    if (d->m_leafOnly == enabled)
        return;
    hidePopup();
    d->m_leafOnly = enabled;
    if (currentModelIndex().isValid() && !TreeModelUtils::isSelectable(currentModelIndex(), enabled))
        setCurrentModelIndex(QModelIndex());
}

bool HierarchicalComboBox::showFullPath() const {
    return d->m_showFullPath;
}

void HierarchicalComboBox::setShowFullPath(bool enabled) {
    d->m_showFullPath = enabled;
    updateGeometry();
    update();
}

QString HierarchicalComboBox::pathSeparator() const {
    return d->m_pathSeparator;
}

void HierarchicalComboBox::setPathSeparator(const QString& separator) {
    d->m_pathSeparator = separator;
    updateGeometry();
    update();
}

QString HierarchicalComboBox::displayText() const {
    return d->m_showFullPath && currentModelIndex().isValid()
        ? currentPathTexts().join(d->m_pathSeparator) : ComboBox::displayText();
}

QModelIndex HierarchicalComboBox::popupRootModelIndex() const {
    return d->m_treeRoot;
}

void HierarchicalComboBox::choosePopupIndex(const QModelIndex& index) {
    QPointer<HierarchicalComboBox> guard(this);
    setCurrentModelIndex(index);
    if (guard && currentModelIndex() == index)
        emit modelIndexActivated(currentModelIndex());
}

void HierarchicalComboBox::notifySelection() {
    const QModelIndex index = currentModelIndex();
    if (d->m_lastSelection == index && d->m_hadSelection == index.isValid())
        return;
    d->m_lastSelection = index;
    d->m_hadSelection = index.isValid();
    emit currentModelIndexChanged(index);
}

} // namespace animatedwidgets
