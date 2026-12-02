#include "animatedwidgets/labels/labelbase.h"

namespace animatedwidgets {

LabelBase::LabelBase(QWidget* parent)
    : QAbstractButton(parent)
{
    setFocusPolicy(Qt::NoFocus);
}

} // namespace animatedwidgets
