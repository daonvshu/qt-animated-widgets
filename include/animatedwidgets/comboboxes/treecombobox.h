#pragma once

#include "animatedwidgets/namespacealias.h"

#include <QScopedPointer>

#include "animatedwidgets/comboboxes/hierarchicalcombobox.h"

namespace animatedwidgets {

class TreeComboBox : public HierarchicalComboBox {
    Q_OBJECT
    Q_PROPERTY(bool searchable READ searchable WRITE setSearchable)

public:
    explicit TreeComboBox(QWidget* parent = nullptr);
    ~TreeComboBox() override;

    bool searchable() const;
    void setSearchable(bool enabled);

protected:
    ComboListPopup* createPopup() override;
    void configurePopup(ComboListPopup* popup) override;

private:
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

#ifndef ANIMATEDWIDGETS_DESIGNER_PLUGIN
using TreeComboBox = animatedwidgets::TreeComboBox;
#endif
