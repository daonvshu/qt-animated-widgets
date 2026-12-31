#include "animatedwidgets/comboboxes/cascadercombobox.h"

#include "animatedwidgets/popups/cascaderpopupmenu.h"

namespace animatedwidgets {

struct CascaderComboBox::Private {
    int m_columnWidth = 180;
};

CascaderComboBox::CascaderComboBox(QWidget* parent)
    : HierarchicalComboBox(InitMode::Subclassed, parent)
    , d(new Private)
{
    setShowFullPath(true);
    setPopupWidth(560);
    initThemeBinding();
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

QStringList CascaderComboBox::themeTypeChain() const {
    return QStringList{QStringLiteral("CascaderComboBox"), QStringLiteral("ComboBox"), QStringLiteral("Input")};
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

} // namespace animatedwidgets
