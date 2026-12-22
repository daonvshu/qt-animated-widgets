#pragma once

#include <QFont>
#include <QSize>
#include <QString>

namespace animatedwidgets {

struct SwitchLayoutOption {
    QSize trackSize = QSize(44, 24);
    int thumbMargin = 3;
    int handleRadius = 9;
    int textSpacing = 8;
    QString text;
    QFont font;
    Qt::Alignment alignment = Qt::AlignLeading | Qt::AlignVCenter;
    Qt::LayoutDirection direction = Qt::LeftToRight;
};

} // namespace animatedwidgets
