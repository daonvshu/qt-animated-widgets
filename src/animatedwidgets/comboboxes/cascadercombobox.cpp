#include "animatedwidgets/comboboxes/cascadercombobox.h"

#include "animatedwidgets/popups/cascaderpopupmenu.h"

namespace animatedwidgets {

struct CascaderComboBox::Private {
    QString m_pathSeparator = QStringLiteral(" / ");
    int m_columnWidth = 180;
    bool m_showFullPath = true;
};

CascaderComboBox::CascaderComboBox(QWidget* parent)
    : HierarchicalComboBox(parent)
    , d(new Private)
{
    setPopupWidth(560);
}

CascaderComboBox::~CascaderComboBox() = default;

int CascaderComboBox::columnWidth() const {
    return d->m_columnWidth;
}

void CascaderComboBox::setColumnWidth(int width) {
    d->m_columnWidth = qMax(80, width);
    if (auto* popup = qobject_cast<CascaderPopupMenu*>(currentPopup()))
        popup->setColumnWidth(d->m_columnWidth);
}

bool CascaderComboBox::showFullPath() const {
    return d->m_showFullPath;
}

void CascaderComboBox::setShowFullPath(bool enabled) {
    d->m_showFullPath = enabled;
    updateGeometry();
    update();
}

QString CascaderComboBox::pathSeparator() const {
    return d->m_pathSeparator;
}

void CascaderComboBox::setPathSeparator(const QString& separator) {
    d->m_pathSeparator = separator;
    updateGeometry();
    update();
}

QStringList CascaderComboBox::currentPathTexts() const {
    QStringList texts;
    for (const QModelIndex& index : currentPath())
        texts.append(index.sibling(index.row(), modelColumn()).data().toString());
    return texts;
}

ComboListPopup* CascaderComboBox::createPopup() {
    return new CascaderPopupMenu(this);
}

void CascaderComboBox::configurePopup(ComboListPopup* popup) {
    ComboBox::configurePopup(popup);
    auto* cascader = qobject_cast<CascaderPopupMenu*>(popup);
    if (!cascader)
        return;
    cascader->setLeafOnly(leafOnly());
    cascader->setColumnWidth(d->m_columnWidth);
    cascader->setCurrentModelIndex(currentModelIndex());
    cascader->setAdaptiveHeight(resolvedPopupWidth(), maxVisibleItems());
}

QString CascaderComboBox::displayText() const {
    return d->m_showFullPath && currentModelIndex().isValid()
        ? currentPathTexts().join(d->m_pathSeparator) : ComboBox::displayText();
}

} // namespace animatedwidgets
