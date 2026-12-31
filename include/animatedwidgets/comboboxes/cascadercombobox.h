#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/comboboxes/hierarchicalcombobox.h"

namespace animatedwidgets {

class CascaderComboBox : public HierarchicalComboBox {
    Q_OBJECT
    Q_PROPERTY(int columnWidth READ columnWidth WRITE setColumnWidth)

public:
    explicit CascaderComboBox(QWidget* parent = nullptr);
    ~CascaderComboBox() override;

    int columnWidth() const;
    void setColumnWidth(int width);

protected:
    QStringList themeTypeChain() const override;
    ComboListPopup* createPopup() override;
    void configurePopup(ComboListPopup* popup) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using CascaderComboBox = animatedwidgets::CascaderComboBox;
#endif
