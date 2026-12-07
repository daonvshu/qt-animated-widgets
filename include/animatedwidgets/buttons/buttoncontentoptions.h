#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QSize>
#include <QString>

namespace animatedwidgets {

struct ButtonContentOptions {
    QIcon icon;
    QSize iconSize;
    QString text;
    QFont font;
    QColor color;
    int spacing = 6;
    bool iconOnly = false;
    enum class Placement { BeforeText, AfterText, AboveText, BelowText } placement = Placement::BeforeText;
    Qt::Alignment alignment = Qt::AlignCenter;
    int horizontalPadding = 0;
    int verticalPadding = 0;
    Qt::LayoutDirection direction = Qt::LeftToRight;
    bool iconHint = false;
    bool enabled = true;
    bool iconVisible = true;
    double iconRotation = 0.0; // Clockwise degrees around the icon center.
};

} // namespace animatedwidgets
