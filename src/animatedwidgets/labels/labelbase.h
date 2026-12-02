#pragma once

#include <QAbstractButton>

namespace animatedwidgets {

class LabelBase : public QAbstractButton {
    Q_OBJECT

protected:
    explicit LabelBase(QWidget* parent);
};

} // namespace animatedwidgets
